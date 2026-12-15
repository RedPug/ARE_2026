#include "faultManager.hpp"
#include "rideManager.hpp"
#include "settings.hpp"

Fault FaultManager::fault_history[max_fault_history];
int FaultManager::fault_count = 0;

static const Fault actual_none_fault(FaultReason::NONE, 0);
const Fault& Fault::none_fault = actual_none_fault;

void FaultManager::setup() {
    fault_count = 0;
}

void FaultManager::loop() {
    if (fault_count > 0) {
        RideManager::requestSetRideMode(RideMode::FAULT);
    }
}

void FaultManager::addFault(Fault fault) {
    if (fault_count < max_fault_history) {
        fault_history[fault_count] = fault;
        fault_count++;
    } else {
        for (int i = 0; i < max_fault_history - 1; i++) {
            fault_history[i] = fault_history[i + 1];
        }
        fault_history[max_fault_history - 1] = fault;
    }
}

void FaultManager::acknowledgeFault() {
    if (fault_count > 0) {
        fault_count--;
    }
}

void FaultManager::clearFaultHistory() {
    fault_count = 0;
}

const Fault& FaultManager::getCurrentFault() {
    if (fault_count > 0) {
        return fault_history[fault_count - 1];
    }

    return Fault::none_fault;
}

const Fault& FaultManager::getFaultHistory(int index) {
    if (index >= 0 && index < fault_count) {
        return fault_history[index];
    }
    return Fault::none_fault;
}

void FaultManager::handleStationTimeout() {
    addFault(Fault(FaultReason::SENSOR_TIMEOUT));
}

void FaultManager::handleLiftTimeout() {
    addFault(Fault(FaultReason::SENSOR_TIMEOUT));
}

void FaultManager::handleTrackTimeout() {
    addFault(Fault(FaultReason::SENSOR_TIMEOUT));
}

void FaultManager::handleMaxButtonTimeExceeded() {
    addFault(Fault(FaultReason::BUTTON_TIMEOUT));
}

FaultBehavior FaultManager::getFaultBehavior() {
    FaultBehavior max_severity = FaultBehavior::NONE;
    for (int i = 0; i < fault_count; i++) {
        FaultBehavior severity = fault_history[i].getBehavior();
        max_severity = max_severity | severity;
    }
    return max_severity;
}