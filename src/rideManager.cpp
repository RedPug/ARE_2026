#include "rideManager.hpp"
#include "settings.hpp"
#include "eventManager.hpp"
#include "faultManager.hpp"

RideMode RideManager::ride_mode = RideMode::IDLE;
bool RideManager::auto_cycling = false;

LiftState RideManager::lift_state = LiftState::STANDBY;

StationState RideManager::station_state = StationState::HOLDING;

TrackState RideManager::track_state = TrackState::HOLDING;

bool cycle_in_progress = false;

void RideManager::setup() {
    ride_mode = RideMode::IDLE;
    auto_cycling = false;
    cycle_in_progress = false;
}

void handleIdle() {
    // Handle idle mode
}

void handleLift() {
    auto lift_state = RideManager::getLiftState();

    if(lift_state == LiftState::LOADED){
        RideManager::requestSetLiftState(LiftState::RAISING);
    }

    if(lift_state == LiftState::UNLOADED){
        RideManager::requestSetLiftState(LiftState::LOWERING);
    }
    
    if(lift_state == LiftState::LOWERED){
        RideManager::requestSetLiftState(LiftState::STANDBY);
    }

}

void handleBlockTransitions(bool is_last_cycle) {
    auto station_state = RideManager::getStationState();
    auto lift_state = RideManager::getLiftState();
    auto track_state = RideManager::getTrackState();

    if(!is_last_cycle) {
        if(station_state == StationState::HOLDING && lift_state == LiftState::STANDBY) {
            RideManager::requestSetStationState(StationState::DEPARTING);
            RideManager::requestSetLiftState(LiftState::LOADING);
            cycle_in_progress = true;
        }
    }

    if(station_state == StationState::EMPTY && track_state == TrackState::HOLDING) {
        RideManager::requestSetStationState(StationState::ARRIVING);
        RideManager::requestSetTrackState(TrackState::DEPARTING);
    }

    if(lift_state == LiftState::RAISED && track_state == TrackState::EMPTY){
        RideManager::requestSetLiftState(LiftState::UNLOADING);
        RideManager::requestSetTrackState(TrackState::ARRIVING);
    }
}

bool isAtCycleStart() {
    auto station_state = RideManager::getStationState();
    auto lift_state = RideManager::getLiftState();
    auto track_state = RideManager::getTrackState();

    return station_state == StationState::HOLDING &&
        lift_state == LiftState::STANDBY &&
        track_state == TrackState::HOLDING;
}

void finishCycleIfComplete() {
    if (!cycle_in_progress || !isAtCycleStart()) {
        return;
    }

    cycle_in_progress = false;
    if (!RideManager::getAutoCycling()) {
        RideManager::requestSetRideMode(RideMode::IDLE);
    }
}

void handleFault() {
    FaultBehavior severity = FaultManager::getFaultBehavior();
    if(!(severity & FaultBehavior::DISABLE_LIFT_OPERATION)){
        handleLift();
    }

    if(!(severity & FaultBehavior::DISABLE_BLOCK_ENTRY)){
        handleBlockTransitions(true);
    }

}

void RideManager::loop() {
    switch (ride_mode) {
        case RideMode::IDLE:
            handleIdle();
            break;
        case RideMode::RUNNING:
            handleLift();
            finishCycleIfComplete();
            if (ride_mode == RideMode::RUNNING) {
                handleBlockTransitions(false);
            }
            break;
        case RideMode::LAST_CYCLE:
            handleLift();
            finishCycleIfComplete();
            if (ride_mode == RideMode::LAST_CYCLE) {
                handleBlockTransitions(true);
            }
            break;
        case RideMode::FAULT:
            handleFault();
            break;
    }
}

void RideManager::beginRide() {
    ride_mode = RideMode::RUNNING;
    Serial.println("Ride started");
}

void RideManager::emergencyStopRide() {
    auto_cycling = false;
    ride_mode = RideMode::FAULT;
    Serial.println("Ride emergency stopped");
}

void RideManager::requestStart() {
    if (ride_mode == RideMode::IDLE) {
        auto_cycling = false;
        cycle_in_progress = false;
        beginRide();
        Serial.println("Ride requested to start");
    }
}

void RideManager::requestStop() {
    if (ride_mode == RideMode::RUNNING) {
        auto_cycling = false;
        ride_mode = RideMode::LAST_CYCLE;
        Serial.println("Ride requested to stop");
    }
}

bool RideManager::toggleAutoCycling() {
    if (ride_mode == RideMode::TESTING || ride_mode == RideMode::FAULT) {
        return false;
    }

    auto_cycling = !auto_cycling;
    if (auto_cycling) {
        if (ride_mode == RideMode::IDLE) {
            cycle_in_progress = false;
            beginRide();
        } else if (ride_mode == RideMode::LAST_CYCLE) {
            ride_mode = RideMode::RUNNING;
        }
    } else if (ride_mode == RideMode::RUNNING) {
        ride_mode = RideMode::LAST_CYCLE;
    }

    return true;
}
