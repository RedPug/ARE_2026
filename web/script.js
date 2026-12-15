let socket;
let reconnectTimer;
let statusElement;
let timeElement;
const reconnectDelay = 2000;

let lastSelectedTestEventIndex = null;
let testEventIndexes = {};
let currentRideMode = null;
let autoCycleEnabled = false;
let autoCycleStateKnown = false;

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
    const select = document.getElementById('test-event-select');
    if (!select) {
        return;
    }

    testEventIndexes = {};
    select.replaceChildren();
    for (const testEvent of events) {
        testEventIndexes[testEvent.label] = Number(testEvent.index);
        const option = document.createElement('option');
        option.value = testEvent.index;
        option.textContent = testEvent.label;
        select.appendChild(option);
    }

    updateManualControlAvailability();

    select.value = lastSelectedTestEventIndex !== null ? lastSelectedTestEventIndex : '';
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

    document.getElementById('start-test-event').addEventListener('click', () => {
        lastSelectedTestEventIndex = document.getElementById('test-event-select').value;
    });

    document.getElementById('start-test-event').addEventListener('click', () => {
        const select = document.getElementById('test-event-select');
        if (select && select.value !== '') {
            sendSocketMessage({
                action: 'start_test_event',
                index: Number(select.value)
            });
        }
    });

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