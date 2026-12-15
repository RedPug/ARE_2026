#include "eventManager.hpp"
#include "faultManager.hpp"
#include "rideManager.hpp"

EventTimer<StationState> EventManager::station_timer;
EventTimer<LiftState> EventManager::lift_timer;
EventTimer<TrackState> EventManager::track_timer;
EventTimer<bool> EventManager::test_timer;

void EventManager::setup() {
    station_timer.reset();
    lift_timer.reset();
    track_timer.reset();
}

void EventManager::loop() {
    auto station_state = RideManager::getStationState();
    auto lift_state = RideManager::getLiftState();
    auto track_state = RideManager::getTrackState();

    if(station_state == StationState::DEPARTING) {
        setStationTimer(millis() + 5000, StationState::EMPTY);
    }else if(station_state == StationState::ARRIVING) {
        setStationTimer(millis() + 5000, StationState::HOLDING);
    }

    if(lift_state == LiftState::RAISING) {
        setLiftTimer(millis() + 8000, LiftState::RAISED);
    }else if(lift_state == LiftState::UNLOADING) {
        setLiftTimer(millis() + 5000, LiftState::UNLOADED);
    }else if(lift_state == LiftState::LOWERING) {
        setLiftTimer(millis() + 8000, LiftState::LOWERED);
    }

    if(track_state == TrackState::ARRIVING) {
        setTrackTimer(millis() + 5000, TrackState::HOLDING);
    }else if(track_state == TrackState::DEPARTING) {
        setTrackTimer(millis() + 5000, TrackState::EMPTY);
    }


    if (station_timer.isActive() && station_timer.getExpectedState() == station_state){
        station_timer.reset();
    }
    if (lift_timer.isActive() && lift_timer.getExpectedState() == lift_state){
        lift_timer.reset();
    }
    if (track_timer.isActive() && track_timer.getExpectedState() == track_state){
        track_timer.reset();
    }


    if (station_timer.isExpired()) {
        // Handle station timer expiration
        FaultManager::handleStationTimeout();
        station_timer.reset();
    }

    if (lift_timer.isExpired()) {
        // Handle lift timer expiration
        FaultManager::handleLiftTimeout();
        lift_timer.reset();
    }

    if (track_timer.isExpired()) {
        // Handle track timer expiration
        FaultManager::handleTrackTimeout();
        track_timer.reset();
    }
}