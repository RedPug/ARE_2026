let socket;
let reconnectTimer;
let statusElement;
let timeElement;
const reconnectDelay = 2000;

let testEventIndexes = {};
let testEvents = [];
let testEventsKnown = false;
let currentRideMode = null;
let autoCycleEnabled = false;
let autoCycleStateKnown = false;
let completeAllActive = false;
let completeAllAwaitingIndex = null;

const testControls = [
    {index: 0, label: 'Lift Unlock'},
    {index: 1, label: 'Lift Raise'},
    {index: 2, label: 'Lift Lower'},
    {index: 3, label: 'Station Brake'},
    {index: 4, label: 'Track Brake'},
];

const manualControls = [
    {buttonId: 'lower-station-brakes', eventLabel: 'Station Brake'},
    {buttonId: 'lower-main-brakes', eventLabel: 'Track Brake'},
    {buttonId: 'unlock-lift', eventLabel: 'Lift Unlock'},
    {buttonId: 'raise-lift', eventLabel: 'Lift Raise'},
    {buttonId: 'lower-lift', eventLabel: 'Lift Lower'},
];

function isSocketConnected() {
    return Boolean(socket && socket.readyState === WebSocket.OPEN);
}

function updateConnectionAvailability() {
    const connected = isSocketConnected();
    const status = document.getElementById('status');
    if (status) {
        status.textContent = connected
            ? 'Connected'
            : socket && socket.readyState === WebSocket.CONNECTING
                ? 'Connecting...'
                : 'Disconnected';
    }

    document.querySelectorAll('button').forEach(button => {
        button.disabled = !connected;
    });

    if (!connected) {
        currentRideMode = null;
        autoCycleEnabled = false;
        autoCycleStateKnown = false;
        testEventsKnown = false;
        completeAllActive = false;
        completeAllAwaitingIndex = null;
        for (const elementId of [
            'ride-mode-status',
            'lift-state-status',
            'station-state-status',
            'track-state-status',
            'fault-status',
            'auto-cycle-status',
            'time'
        ]) {
            const element = document.getElementById(elementId);
            if (element) {
                element.textContent = '?';
                if (elementId === 'fault-status') {
                    element.style.color = 'black';
                }
            }
        }

        const autoButton = document.getElementById('auto-cycle');
        const autoIndicator = document.getElementById('auto-cycle-indicator');
        if (autoButton) {
            autoButton.setAttribute('aria-pressed', 'mixed');
            autoButton.classList.remove('is-on');
        }
        if (autoIndicator) {
            autoIndicator.className = 'auto-indicator off';
        }

        const confirmationModal = document.getElementById('test-confirmation');
        const confirmationMessage = document.getElementById('test-confirmation-message');
        if (confirmationModal) {
            confirmationModal.hidden = true;
        }
        if (confirmationMessage) {
            confirmationMessage.textContent = '';
        }
        for (const checkbox of document.querySelectorAll('#test-event-list input[type="checkbox"]')) {
            checkbox.checked = false;
            checkbox.indeterminate = true;
            checkbox.setAttribute('aria-label', `${checkbox.dataset.testLabel} completion unknown`);
        }
        for (const elementId of ['control-status', 'test-status']) {
            const element = document.getElementById(elementId);
            if (element) {
                element.textContent = '';
            }
        }
        return;
    }

    const confirmationModal = document.getElementById('test-confirmation');
    const confirmationDisabled = !confirmationModal || confirmationModal.hidden;
    for (const buttonId of ['test-confirm-yes', 'test-confirm-no']) {
        const button = document.getElementById(buttonId);
        if (button) {
            button.disabled = confirmationDisabled;
        }
    }
    updateManualControlAvailability();
    updateAutoCycleIndicator();
    updateTestControlAvailability();
}

function updateManualControlAvailability() {
    const isTesting = currentRideMode === 'testing' && isSocketConnected();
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
        updateConnectionAvailability();
    } catch (error) {
        console.warn('Unable to connect to the WebSocket server.', error);
        scheduleReconnect();
        return;
    }

    socket.addEventListener('open', () => {
        updateConnectionAvailability();
    });

    socket.addEventListener('error', () => {
        updateConnectionAvailability();
        if (statusElement) {
            statusElement.textContent = 'Connection error';
        }
        console.warn('WebSocket connection failed.');
    });

    socket.addEventListener('close', () => {
        updateConnectionAvailability();
        scheduleReconnect();
    });

    socket.addEventListener('message', handleSocketMessage);
}

function handleSocketMessage(event) {
    if (!isSocketConnected()) {
        return;
    }

    console.log('Received WebSocket message:', event.data);
    const message = JSON.parse(event.data);

    if (message.type === 'test_events') {
        testEventsKnown = true;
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
    if (!isSocketConnected()) {
        return;
    }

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

    button.disabled = !isSocketConnected() ||
        !autoCycleStateKnown ||
        currentRideMode === 'testing' ||
        currentRideMode === 'fault';
    if (!autoCycleStateKnown) {
        button.setAttribute('aria-pressed', 'mixed');
        button.classList.remove('is-on');
        indicator.className = 'auto-indicator off';
        status.textContent = '?';
        return;
    }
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
    const eventsByIndex = new Map(events.map(event => [Number(event.index), event]));
    testEvents = testControls.map(control => {
        testEventIndexes[control.label] = control.index;
        const event = eventsByIndex.get(control.index) || {};
        return {
            ...event,
            ...control,
            hasStarted: Boolean(event.hasStarted),
            hasCompleted: Boolean(event.hasCompleted),
            isConfirmed: Boolean(event.isConfirmed),
            didFail: Boolean(event.didFail)
        };
    });
    list.replaceChildren();
    for (const testEvent of testEvents) {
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
        checkbox.dataset.testLabel = testEvent.label;
        checkbox.checked = testEventsKnown && Boolean(testEvent.hasCompleted);
        checkbox.indeterminate = !testEventsKnown;
        checkbox.setAttribute(
            'aria-label',
            testEventsKnown ? `${testEvent.label} completed` : `${testEvent.label} completion unknown`
        );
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
        !testEventsKnown ||
        testEvents.length === 0 ||
        !isSocketConnected() ||
        testInProgress;

    for (const button of list.querySelectorAll('button')) {
        button.disabled = completeAllActive || testInProgress ||
            !testEventsKnown ||
            !isSocketConnected();
    }
}

function setTestStatus(message) {
    const status = document.getElementById('test-status');
    if (status) {
        status.textContent = message;
    }
}

function startTestEvent(index) {
    if (!testEventsKnown || !isSocketConnected()) {
        return false;
    }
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
    if (completeAllActive || !testEventsKnown || !isSocketConnected() || testEvents.length === 0) {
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
    updateConnectionAvailability();
}

function hideTestConfirmation() {
    const modal = document.getElementById('test-confirmation');
    if (modal) {
        modal.hidden = true;
    }
    updateConnectionAvailability();
}

window.addEventListener('DOMContentLoaded', () => {
    statusElement = document.getElementById('status');
    timeElement = document.getElementById('time');
    updateConnectionAvailability();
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

    renderTestEvents([]);
    connectSocket();
});