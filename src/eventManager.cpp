#include "eventManager.hpp"
#include "faultManager.hpp"
#include "rideManager.hpp"

EventTimer<StationState> EventManager::station_timer;
EventTimer<LiftState> EventManager::lift_timer;
EventTimer<TrackState> EventManager::track_timer;
EventTimer<bool> EventManager::test_timer;

EventTimer<StationState> EventManager::station_set_timer;
EventTimer<LiftState> EventManager::lift_set_timer;
EventTimer<TrackState> EventManager::track_set_timer;

bool EventManager::setup() {
    station_timer.reset();
    lift_timer.reset();
    track_timer.reset();
    station_set_timer.reset();
    lift_set_timer.reset();
    track_set_timer.reset();
    test_timer.reset();
    return true;
}

void EventManager::loop() {
    if(station_set_timer.isActive() && station_set_timer.isExpired()){
        station_set_timer.reset();
        RideManager::requestSetStationState(station_set_timer.getExpectedState());
    }

    if(lift_set_timer.isActive() && lift_set_timer.isExpired()){
        lift_set_timer.reset();
        RideManager::requestSetLiftState(lift_set_timer.getExpectedState());
    }

    if(track_set_timer.isActive() && track_set_timer.isExpired()){
        track_set_timer.reset();
        RideManager::requestSetTrackState(track_set_timer.getExpectedState());
    }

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