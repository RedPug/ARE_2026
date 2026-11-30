// Ride manager handles the overall control of the ride,
// including the management of different states and modes.


#pragma once

enum class RideMode {
    IDLE,
    RUNNING,
    LAST_CYCLE,
    TESTING,
    FAULT
};

enum class StationState {
    EMPTY,
    ARRIVING,
    HOLDING,
    DEPARTING,
    TEST_BRAKE_DOWN,
    TEST_BRAKE_UP,
    TEST_COMPLETE,
};

enum class LiftState {
    STANDBY,
    LOADING,
    LOADED,
    RAISING,
    RAISED,
    UNLOADING,
    UNLOADED,
    LOWERING,
    LOWERED,
    TEST_LOCK,
    TEST_UNLOCK,
    TEST_RAISE,
    TEST_LOWER,
    TEST_COMPLETE,
};

enum class TrackState {
    EMPTY,
    ARRIVING,
    ACTIVE,
    HOLDING,
    DEPARTING,
    TEST_BRAKE_DOWN,
    TEST_BRAKE_UP,
    TEST_COMPLETE,
};

namespace RideManager {
    extern RideMode rideMode;

    extern LiftState liftState;
    extern StationState stationState;
    extern TrackState trackState;

void setup();

void loop();

void beginRide();

void emergencyStopRide();

void requestStart();

void requestStop();

inline void requestSetLiftState(LiftState state){
    liftState = state;
}

inline void requestSetStationState(StationState state){
    stationState = state;
}

inline void requestSetTrackState(TrackState state){
    trackState = state;
}

}

constexpr const char* toString(RideMode mode){
    switch(mode){
        case RideMode::IDLE:
            return "idle";
        case RideMode::RUNNING:
            return "running";
        case RideMode::LAST_CYCLE:
            return "last_cycle";
        case RideMode::FAULT:
            return "fault";
        case RideMode::TESTING:
            return "testing";
    }
}

constexpr const char* toString(LiftState state){
    switch(state){
        case LiftState::STANDBY:
            return "standby";
        case LiftState::LOADING:
            return "loading";
        case LiftState::LOADED:
            return "loaded";
        case LiftState::RAISING:
            return "raising";
        case LiftState::RAISED:
            return "raised";
        case LiftState::UNLOADING:
            return "unloading";
        case LiftState::UNLOADED:
            return "unloaded";
        case LiftState::LOWERING:
            return "lowering";
        case LiftState::LOWERED:
            return "lowered";
        case LiftState::TEST_LOCK:
            return "test_lock";
        case LiftState::TEST_UNLOCK:
            return "test_unlock";
        case LiftState::TEST_RAISE:
            return "test_raise";
        case LiftState::TEST_LOWER:
            return "test_lower";
    }
}

constexpr const char* toString(StationState state){
    switch(state){
        case StationState::EMPTY:
            return "empty";
        case StationState::ARRIVING:
            return "arriving";
        case StationState::HOLDING:
            return "holding";
        case StationState::DEPARTING:
            return "departing";
        case StationState::TEST_BRAKE_DOWN:
            return "test_brake_down";
        case StationState::TEST_BRAKE_UP:
            return "test_brake_up";
    }
}

constexpr const char* toString(TrackState state){
    switch(state){
        case TrackState::EMPTY:
            return "empty";
        case TrackState::ARRIVING:
            return "arriving";
        case TrackState::ACTIVE:
            return "active";
        case TrackState::HOLDING:
            return "holding";
        case TrackState::DEPARTING:
            return "departing";
        case TrackState::TEST_BRAKE_DOWN:
            return "test_brake_down";
        case TrackState::TEST_BRAKE_UP:
            return "test_brake_up";
    }
}