#include "rideManager.hpp"
#include "settings.hpp"
#include "eventManager.hpp"
#include "faultManager.hpp"
#include <ioManager.hpp>

RideMode RideManager::ride_mode = RideMode::IDLE;
bool RideManager::auto_cycling = false;

LiftState RideManager::lift_state = LiftState::STANDBY;

StationState RideManager::station_state = StationState::HOLDING;

TrackState RideManager::track_state = TrackState::HOLDING;

bool cycle_in_progress = false;

bool RideManager::setup() {
    ride_mode = RideMode::IDLE;
    auto_cycling = false;
    cycle_in_progress = false;
    return true;
}

void handleIdle() {
    // Handle idle mode
}

void handleLift() {
    auto lift_state = RideManager::getLiftState();

    if(lift_state == LiftState::LOADING && IOManager::LIFT_VEHICLE_SENSOR.getTriggered()) {
        EventManager::delayLiftSet(millis() + 500, LiftState::LOADED);
    }

    if(lift_state == LiftState::UNLOADING && !IOManager::LIFT_VEHICLE_SENSOR.getTriggered()) {
        EventManager::delayLiftSet(millis() + 500, LiftState::UNLOADED);
    }

    if(lift_state == LiftState::LOADED){
        EventManager::delayLiftSet(millis() + 1000, LiftState::RAISING);
    }

    if(lift_state == LiftState::UNLOADED){
        EventManager::delayLiftSet(millis() + 1000, LiftState::LOWERING);
    }
    
    if(lift_state == LiftState::LOWERED){
        EventManager::delayLiftSet(millis() + 200, LiftState::STANDBY);
    }

}

void handleBlockTransitions(bool is_last_cycle) {
    auto station_state = RideManager::getStationState();
    auto lift_state = RideManager::getLiftState();
    auto track_state = RideManager::getTrackState();


    if(station_state == StationState::ARRIVING && IOManager::STATION_VEHICLE_SENSOR.getTriggered()) {
        RideManager::requestSetStationState(StationState::HOLDING);
    }
    if(station_state == StationState::DEPARTING && !IOManager::STATION_VEHICLE_SENSOR.getTriggered()) {
        EventManager::delayStationSet(millis() + 500, StationState::EMPTY);
    }


    if(track_state == TrackState::ACTIVE && IOManager::TRACK_VEHICLE_SENSOR.getTriggered()) {
        RideManager::requestSetTrackState(TrackState::HOLDING);
    }
    if(track_state == TrackState::DEPARTING && !IOManager::TRACK_VEHICLE_SENSOR.getTriggered()) {
        EventManager::delayTrackSet(millis() + 500, TrackState::EMPTY);
    }


    if(!is_last_cycle) {
        // cycle start timer is 2 seconds.
        if(station_state == StationState::HOLDING && lift_state == LiftState::STANDBY) {
            EventManager::delayStationSet(millis() + 2000, StationState::DEPARTING);
            EventManager::delayLiftSet(millis() + 2000, LiftState::LOADING);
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
    FaultBehavior behavior = FaultManager::getFaultBehavior();
    if(!(behavior.hasBehavior(FaultBehavior::DISABLE_LIFT_OPERATION))){
        handleLift();
    }

    if(!(behavior.hasBehavior(FaultBehavior::DISABLE_BLOCK_ENTRY))){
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
