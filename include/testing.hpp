// Includes the testing cycle and user confirmations.

#pragma once
#include "rideManager.hpp"
#include "eventManager.hpp"
#include <variant>
#include <cstdint>
#include "Arduino.h"

using CoasterState = std::variant<LiftState, StationState, TrackState>;

struct TestEvent {
    const CoasterState state;

    PGM_P label;
    PGM_P user_prompt;

    bool is_instant = false;

    bool has_started = false;
    bool has_completed = false;
    bool is_confirmed = false;
    bool did_fail = false;
};



class TestHandler {
    inline static TestEvent all_events[] = {
        {LiftState::TEST_LOCK, PSTR("Lift Lock"), PSTR("lift is locked"), true},
        {LiftState::TEST_UNLOCK, PSTR("Lift Unlock"), PSTR("lift is unlocked"), true},
        {LiftState::TEST_RAISE, PSTR("Lift Raise"), PSTR("lift has raised")},
        {LiftState::TEST_LOWER, PSTR("Lift Lower"), PSTR("lift has lowered")},
        {StationState::TEST_BRAKE_DOWN, PSTR("Station Brake Down"), PSTR("station brake is down"), true},
        {StationState::TEST_BRAKE_UP, PSTR("Station Brake Up"), PSTR("station brake is up"), true},
        {TrackState::TEST_BRAKE_DOWN, PSTR("Track Brake Down"), PSTR("track brake is down"), true},
        {TrackState::TEST_BRAKE_UP, PSTR("Track Brake Up"), PSTR("track brake is up"), true}
    };

    inline static TestEvent* current_event = nullptr;
    inline static bool confirmation_prompt_sent = false;

public:
    static size_t getEventCount(){
        return sizeof(all_events) / sizeof(all_events[0]);
    }

    static const TestEvent& getEvent(size_t index){
        return all_events[index];
    }

    static bool isEventCompleted(){
        return current_event != nullptr && current_event->has_completed;
    }

    static bool isEventConfirmed(){
        return current_event != nullptr && current_event->is_confirmed;
    }

    static bool isEventFailed(){
        return current_event != nullptr && current_event->did_fail;
    }

    static bool startEvent(size_t index){
        if (index >= getEventCount()) {
            return false;
        }

        current_event = &all_events[index];
        current_event->has_completed = false;
        current_event->has_started = true;
        current_event->did_fail = false;
        current_event->is_confirmed = false;
        confirmation_prompt_sent = false;

        RideManager::rideMode = RideMode::TESTING;

        EventManager::setTestTimer(millis() + 1000);

        std::visit([&](auto state) {
            using T = decltype(state);

            if constexpr (std::is_same_v<T, StationState>) {
                RideManager::requestSetStationState(state);
            }
            else if constexpr (std::is_same_v<T, LiftState>) {
                RideManager::requestSetLiftState(state);
            }
            else if constexpr (std::is_same_v<T, TrackState>) {
                RideManager::requestSetTrackState(state);
            }

        }, current_event->state);
        return true;
    }

    static bool takeCompletionPrompt(char* buffer, size_t buffer_size){
        if (!isEventCompleted() || confirmation_prompt_sent) {
            return false;
        }

        strncpy_P(buffer, current_event->user_prompt, buffer_size - 1);
        buffer[buffer_size - 1] = '\0';
        confirmation_prompt_sent = true;
        return true;
    }

    static bool confirmCurrentEvent(bool confirmed){
        if (!isEventCompleted()) {
            return false;
        }

        current_event->is_confirmed = confirmed;
        current_event->did_fail = !confirmed;
        return true;
    }

    static void loop(){
        if(EventManager::test_timer.isExpired()){
            EventManager::test_timer.reset();
            if(current_event != nullptr && current_event->has_started){
                current_event->has_completed = true;
            }
        }

        if (current_event != nullptr && !current_event->has_completed) {
            std::visit([&](auto state) {
                using T = decltype(state);

                if constexpr (std::is_same_v<T, StationState>) {
                    if (RideManager::stationState == StationState::TEST_COMPLETE) {
                        current_event->has_completed = true;
                    }
                }
                else if constexpr (std::is_same_v<T, LiftState>) {
                    if (RideManager::liftState == LiftState::TEST_COMPLETE) {
                        current_event->has_completed = true;
                    }
                }
                else if constexpr (std::is_same_v<T, TrackState>) {
                    if (RideManager::trackState == TrackState::TEST_COMPLETE) {
                        current_event->has_completed = true;
                    }
                }

            }, current_event->state);
        }

        if (current_event != nullptr && current_event->has_completed && current_event->is_confirmed) {
            current_event = nullptr;
            RideManager::rideMode = RideMode::IDLE;
        }
    }
};