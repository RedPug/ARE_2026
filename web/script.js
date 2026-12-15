let socket;
let reconnectTimer;
let statusElement;
let timeElement;
const reconnectDelay = 2000;

let testEventIndexes = {};
let testEvents = [];
let currentRideMode = null;
let autoCycleEnabled = false;
let autoCycleStateKnown = false;
let completeAllActive = false;
let completeAllAwaitingIndex = null;

const manualControls = [
    {buttonId: 'lower-station-brakes', eventLabel: 'Station Brake Down'},
    {buttonId: 'lower-main-brakes', eventLabel: 'Track Brake Down'},
    {buttonId: 'unlock-lift', eventLabel: 'Lift Unlock'},
    {buttonId: 'raise-lift', eventLabel: 'Lift Raise'},
    {buttonId: 'lower-lift', eventLabel: 'Lift Lower'},
];

function updateManualControlAvailability() {
    const isTesting = currentRideMode === 'testing' && socket && socket.readyState === WebSocket.OPEN;
    for (const control of manualControls) {
        const button = document.getElementById(control.buttonId);
        if (button) {
            button.disabled = !isTesting ||
                !Object.prototype.hasOwnProperty.call(testEventIndexes, control.eventLabel);
        }
    }
}

function scheduleReconnect() {
    if (reconnectTimer) {
        return;
    }

    reconnectTimer = setTimeout(() => {
        reconnectTimer = undefined;
        connectSocket();
    }, reconnectDelay);
}

function connectSocket() {
    if (socket && (
        socket.readyState === WebSocket.CONNECTING ||
        socket.readyState === WebSocket.OPEN
    )) {
        return;
    }

    try {
        socket = new WebSocket(`ws://${window.location.hostname}:81/`);
    } catch (error) {
        console.warn('Unable to connect to the WebSocket server.', error);
        scheduleReconnect();
        return;
    }

    socket.addEventListener('open', () => {
        if (statusElement) {
            statusElement.textContent = 'Connected';
        }
        updateTestControlAvailability();
    });

    socket.addEventListener('error', () => {
        if (statusElement) {
            statusElement.textContent = 'Connection error';
        }
        console.warn('WebSocket connection failed.');
    });

    socket.addEventListener('close', () => {
        if (statusElement) {
            statusElement.textContent = 'Disconnected';
        }
        autoCycleStateKnown = false;
        const autoButton = document.getElementById('auto-cycle');
        if (autoButton) {
            autoButton.disabled = true;
        }
        updateManualControlAvailability();
        updateTestControlAvailability();
        scheduleReconnect();
    });

    socket.addEventListener('message', handleSocketMessage);
}

function handleSocketMessage(event) {
    console.log('Received WebSocket message:', event.data);
    const message = JSON.parse(event.data);

    if (message.type === 'test_events') {
        renderTestEvents(message.events);

    } else if (message.type === 'test_confirmation') {
        showTestConfirmation(message.prompt);

    } else if (message.type === 'error') {
        const status = document.getElementById('control-status');
        if (status) {
            status.textContent = message.message || 'The command was rejected.';
        }

    } else if (message.type === 'state_update') {
        renderStateUpdate(message);

    } else if (message.type === 'time' && timeElement) {
        timeElement.textContent = `Arduino time: ${message.millis} ms`;

    }
}

function renderStateUpdate(state) {
    currentRideMode = state.ride_mode;
    autoCycleEnabled = state.auto_cycling;
    autoCycleStateKnown = true;

    const stateElements = {
        ride_mode: 'ride-mode-status',
        lift_state: 'lift-state-status',
        station_state: 'station-state-status',
        track_state: 'track-state-status'
    };
    for (const [variable, elementId] of Object.entries(stateElements)) {
        const element = document.getElementById(elementId);
        if (element) {
            element.textContent = state[variable];
        }
    }

    const faultStatusElement = document.getElementById('fault-status');
    if (faultStatusElement) {
        const hasFault = state.fault && state.fault !== 'none';
        faultStatusElement.textContent = hasFault ? state.fault : 'None';
        faultStatusElement.style.color = hasFault ? 'red' : 'black';
    }

    updateManualControlAvailability();
    updateAutoCycleIndicator();
}

function sendSocketMessage(message) {
    if (!socket || socket.readyState !== WebSocket.OPEN) {
        console.warn('WebSocket is not connected; message was not sent.');
        return false;
    }

    socket.send(JSON.stringify(message));
    return true;
}

function updateAutoCycleIndicator() {
    const button = document.getElementById('auto-cycle');
    const indicator = document.getElementById('auto-cycle-indicator');
    const status = document.getElementById('auto-cycle-status');
    if (!button || !indicator || !status) {
        return;
    }

    button.disabled = !autoCycleStateKnown ||
        currentRideMode === 'testing' ||
        currentRideMode === 'fault';
    button.setAttribute('aria-pressed', String(autoCycleEnabled));
    button.classList.toggle('is-on', autoCycleEnabled);
    indicator.className = `auto-indicator ${autoCycleEnabled ? 'on' : 'off'}`;
    status.textContent = autoCycleEnabled ? 'On' : 'Off';
}

function renderTestEvents(events) {
    const list = document.getElementById('test-event-list');
    if (!list) {
        return;
    }

    testEventIndexes = {};
    testEvents = events;
    list.replaceChildren();
    for (const testEvent of events) {
        testEventIndexes[testEvent.label] = Number(testEvent.index);

        const row = document.createElement('div');
        row.className = 'test-event-row';

        const button = document.createElement('button');
        button.type = 'button';
        button.textContent = testEvent.label;
        button.addEventListener('click', () => startTestEvent(Number(testEvent.index)));
        row.appendChild(button);

        const checkbox = document.createElement('input');
        checkbox.type = 'checkbox';
        checkbox.disabled = true;
        checkbox.checked = Boolean(testEvent.hasCompleted);
        checkbox.setAttribute('aria-label', `${testEvent.label} completed`);
        row.appendChild(checkbox);

        list.appendChild(row);
    }

    const awaitingEvent = testEvents.find(event =>
        Number(event.index) === completeAllAwaitingIndex
    );
    if (completeAllActive && awaitingEvent) {
        if (awaitingEvent.didFail) {
            completeAllActive = false;
            completeAllAwaitingIndex = null;
            setTestStatus(`${awaitingEvent.label} was not confirmed. Complete All Tests stopped.`);
        } else if (awaitingEvent.hasCompleted && awaitingEvent.isConfirmed) {
            completeAllAwaitingIndex = null;
            advanceCompleteAllTests();
        }
    }

    updateTestControlAvailability();
    updateManualControlAvailability();
}

function updateTestControlAvailability() {
    const completeAllButton = document.getElementById('complete-all-tests');
    const list = document.getElementById('test-event-list');
    if (!completeAllButton || !list) {
        return;
    }

    const testInProgress = testEvents.some(testEvent =>
        testEvent.hasStarted &&
        (!testEvent.hasCompleted ||
            (!testEvent.isConfirmed && !testEvent.didFail))
    );
    completeAllButton.disabled = completeAllActive ||
        testEvents.length === 0 ||
        !socket ||
        socket.readyState !== WebSocket.OPEN ||
        testInProgress;

    for (const button of list.querySelectorAll('button')) {
        button.disabled = completeAllActive || testInProgress ||
            !socket ||
            socket.readyState !== WebSocket.OPEN;
    }
}

function setTestStatus(message) {
    const status = document.getElementById('test-status');
    if (status) {
        status.textContent = message;
    }
}

function startTestEvent(index) {
    const testEvent = testEvents.find(event => Number(event.index) === index);
    if (!testEvent) {
        setTestStatus('The selected test is unavailable.');
        return false;
    }

    const sent = sendSocketMessage({
        action: 'start_test_event',
        index
    });
    setTestStatus(sent ? `${testEvent.label} started.` : 'Not connected; test was not started.');
    return sent;
}

function startCompleteAllTests() {
    if (completeAllActive || testEvents.length === 0) {
        return;
    }

    completeAllActive = true;
    completeAllAwaitingIndex = null;
    setTestStatus('Starting tests in order.');
    advanceCompleteAllTests();
    updateTestControlAvailability();
}

function advanceCompleteAllTests() {
    if (!completeAllActive) {
        return;
    }

    const nextTest = testEvents.find(testEvent =>
        !testEvent.hasCompleted || testEvent.didFail
    );
    if (!nextTest) {
        completeAllActive = false;
        completeAllAwaitingIndex = null;
        setTestStatus('All tests are complete.');
        updateTestControlAvailability();
        return;
    }

    const index = Number(nextTest.index);
    if (!startTestEvent(index)) {
        completeAllActive = false;
        completeAllAwaitingIndex = null;
        updateTestControlAvailability();
        return;
    }

    completeAllAwaitingIndex = index;
    updateTestControlAvailability();
}

function startManualControl(eventLabel) {
    const status = document.getElementById('control-status');
    if (!Object.prototype.hasOwnProperty.call(testEventIndexes, eventLabel)) {
        if (status) {
            status.textContent = `Manual control unavailable: ${eventLabel} event was not provided.`;
        }
        return;
    }

    const sent = sendSocketMessage({
        action: 'start_test_event',
        index: testEventIndexes[eventLabel]
    });
    if (status) {
        status.textContent = sent ? `${eventLabel} command sent.` : 'Not connected; command was not sent.';
    }
}

function showTestConfirmation(prompt) {
    const modal = document.getElementById('test-confirmation');
    const message = document.getElementById('test-confirmation-message');
    if (!modal || !message) {
        return;
    }

    message.textContent = `Confirm: ${prompt}`;
    modal.hidden = false;
}

function hideTestConfirmation() {
    const modal = document.getElementById('test-confirmation');
    if (modal) {
        modal.hidden = true;
    }
}

window.addEventListener('DOMContentLoaded', () => {
    statusElement = document.getElementById('status');
    timeElement = document.getElementById('time');
    document.getElementById('begin_cycle').addEventListener('click', () => {
        sendSocketMessage({ action: 'request_start' });
    });
    document.getElementById('auto-cycle').addEventListener('click', () => {
        sendSocketMessage({ action: 'toggle_auto' });
    });

    for (const control of manualControls) {
        document.getElementById(control.buttonId).addEventListener('click', () => {
            startManualControl(control.eventLabel);
        });
    }

    document.getElementById('complete-all-tests').addEventListener('click', startCompleteAllTests);

    document.getElementById('test-confirm-yes').addEventListener('click', () => {
        sendSocketMessage({
            action: 'confirm_test_event',
            confirmed: true
        });
        hideTestConfirmation();
    });

    document.getElementById('test-confirm-no').addEventListener('click', () => {
        sendSocketMessage({
            action: 'confirm_test_event',
            confirmed: false
        });
        hideTestConfirmation();
    });

    connectSocket();
});