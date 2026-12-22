// Event manager handles the timing of events for the ride,
// including station arrival, lift operation, and track movement.
// It uses EventTimer to manage the timing of these events and
// provides an interface for setting timers and checking their status.
// It also handles timeouts for expected events and triggers fault handling when necessary.


#pragma once
#include "rideManager.hpp"

template<typename T>
class EventTimer {
private:
    bool flag = false;
    uint64_t expire_time = 0;
    T next_state = T();
public:
    EventTimer() = default;
    EventTimer(uint64_t expire_time)
        : flag(true), expire_time(expire_time) {}

    bool isExpired() const {
        return flag && (millis() > expire_time);
    }

    void reset() {
        flag = false;
        expire_time = 0;
    }

    void set(uint64_t expire_time, T next_state) {
        this->expire_time = expire_time;
        this->next_state = next_state;
        flag = true;
    }

    bool setIfInactive(uint64_t expire_time, T next_state) {
        if(!flag) {
            set(expire_time, next_state);
            return true;
        }
        return false;
    }
    
    bool isActive() const {
        return flag;
    }

    T getExpectedState() const {
        return next_state;
    }
};

class EventManager {
private:
    static EventTimer<StationState> station_set_timer;

    static EventTimer<LiftState> lift_set_timer;

    static EventTimer<TrackState> track_set_timer;

public:
    static EventTimer<StationState> station_timer;

    static EventTimer<LiftState> lift_timer;

    static EventTimer<TrackState> track_timer;

    static EventTimer<bool> test_timer;


    static bool setup();
    static void loop();

    static void setStationTimer(uint64_t expire_time, StationState next_state, bool override = false){
        if(override || !station_timer.isActive()) {
            station_timer.set(expire_time, next_state);
        }
    }

    static void setLiftTimer(uint64_t expire_time, LiftState next_state, bool override = false){
        if(override || !lift_timer.isActive()) {
            lift_timer.set(expire_time, next_state);
        }
    }

    static void setTrackTimer(uint64_t expire_time, TrackState next_state, bool override = false){
        if(override || !track_timer.isActive()) {
            track_timer.set(expire_time, next_state);
        }
    }

    static bool delayStationSet(uint64_t expire_time, StationState next_state){
        return station_set_timer.setIfInactive(expire_time, next_state);
    }
    
    static bool delayLiftSet(uint64_t expire_time, LiftState next_state){
        return lift_set_timer.setIfInactive(expire_time, next_state);
    }

    static bool delayTrackSet(uint64_t expire_time, TrackState next_state){
        return track_set_timer.setIfInactive(expire_time, next_state);
    }

    static void setTestTimer(uint64_t expire_time){
        test_timer.set(expire_time, true);
    }
};