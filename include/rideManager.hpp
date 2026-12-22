// Ride manager handles the overall control of the ride,
// including the management of different states and modes.


#pragma once

#include "faultManager.hpp"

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
    TEST_COMPLETE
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
    TEST_COMPLETE,
};

class RideManager {
private:
    static RideMode ride_mode;
    static bool auto_cycling;

    static LiftState lift_state;
    static StationState station_state;
    static TrackState track_state;

public:
    static bool setup();

    static void loop();

    static void beginRide();

    static void emergencyStopRide();

    static void requestStart();

    static void requestStop();

    static bool toggleAutoCycling();

    static inline bool requestSetLiftState(LiftState state){
        lift_state = state;
        return true;
    }

    static inline LiftState getLiftState() {
        return lift_state;
    }

    static inline bool requestSetStationState(StationState state){
        station_state = state;
        return true;
    }

    static inline StationState getStationState() {
        return station_state;
    }

    static inline bool requestSetTrackState(TrackState state){
        track_state = state;
        return true;
    }

    static inline TrackState getTrackState() {
        return track_state;
    }

    static inline bool requestSetRideMode(RideMode mode){
        if(mode == RideMode::FAULT){
            ride_mode = mode;
            return true;
        }

        if(ride_mode == RideMode::FAULT){
            if(FaultManager::getFaultCount() > 0){
                return false;
            }
        }

        ride_mode = mode;
        return true;
    }

    static inline RideMode getRideMode() {
        return ride_mode;
    }

    static inline bool getAutoCycling() {
        return auto_cycling;
    }

    static inline bool setAutoCycling(bool enabled) {
        auto_cycling = enabled;
        return true;
    }

};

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
};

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
        case LiftState::TEST_UNLOCK:
            return "test_unlock";
        case LiftState::TEST_RAISE:
            return "test_raise";
        case LiftState::TEST_LOWER:
            return "test_lower";
        case LiftState::TEST_COMPLETE:
            return "test_complete";
    }
};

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
        case StationState::TEST_COMPLETE:
            return "test_complete";
    }
};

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
        case TrackState::TEST_COMPLETE:
            return "test_complete";
    }
};