#include <Arduino.h>
#include <WDT.h>
#include "webManager.hpp"
#include "rideManager.hpp"
#include "faultManager.hpp"
#include "eventManager.hpp"
#include "ioManager.hpp"
#include "actuatorManager.hpp"
#include "testing.hpp"
#include "settings.hpp"

constexpr size_t setup_failure_capacity = 7;
bool setup_failed = false;
const char* failed_setups[setup_failure_capacity] = {};
size_t failed_setup_count = 0;

void recordSetupResult(const char* setup_name, bool succeeded) {
    if (!succeeded) {
        setup_failed = true;
        if (failed_setup_count < setup_failure_capacity) {
            failed_setups[failed_setup_count++] = setup_name;
        }
    }
}

void setupFailureRoutine() {
    while (true) {
        for (size_t i = 0; i < failed_setup_count; ++i) {
            Serial.print("Setup failed: ");
            Serial.println(failed_setups[i]);
        }
        delay(1000);
    }
}

void setup() {

    Serial.begin(9600);

    delay(1000);

    setup_failed = false;
    failed_setup_count = 0;

    recordSetupResult("FaultManager", FaultManager::setup());
    recordSetupResult("IOManager", IOManager::setup());
    recordSetupResult("WebServer", WebServer::setup());
    recordSetupResult("RideManager", RideManager::setup());
    recordSetupResult("EventManager", EventManager::setup());
    recordSetupResult("ActuatorManager", ActuatorManager::setup());

    if (setup_failed) {
        setupFailureRoutine();
    }

    if(WDT.begin(wdt_timeout_ms)){
        Serial.print("Watchdog started. Actual timeout: ");
        Serial.print(WDT.getTimeout());
        Serial.println(" ms");
        WDT.refresh();
    } else {
        recordSetupResult("Watchdog", false);
        setupFailureRoutine();
    }
}


EventTimer<StationState> station_event_timer = EventTimer<StationState>();
EventTimer<LiftState> lift_event_timer = EventTimer<LiftState>();
EventTimer<TrackState> track_event_timer = EventTimer<TrackState>();

void simulateEvents(){

    uint32_t current_time = millis();
    auto ride_mode = RideManager::getRideMode();
    auto lift_state = RideManager::getLiftState();
    auto station_state = RideManager::getStationState();
    auto track_state = RideManager::getTrackState();


    if(ride_mode == RideMode::RUNNING ||
       ride_mode == RideMode::LAST_CYCLE) {
        if(lift_state == LiftState::RAISING) {
            if(!lift_event_timer.isActive()) {
                lift_event_timer.set(current_time+8000, LiftState::RAISED);
            }
        }else if(lift_state == LiftState::LOADING) {
            if(!lift_event_timer.isActive()) {
                lift_event_timer.set(current_time+5000, LiftState::LOADED);
            }
        }else if(lift_state == LiftState::UNLOADING) {
            if(!lift_event_timer.isActive()) {
                lift_event_timer.set(current_time+5000, LiftState::UNLOADED);
            }
        }else if(lift_state == LiftState::LOWERING) {
            if(!lift_event_timer.isActive()) {
                lift_event_timer.set(current_time+8000, LiftState::LOWERED);
            }
        }

        if(station_state == StationState::ARRIVING) {
            if(!station_event_timer.isActive()) {
                station_event_timer.set(current_time+5000, StationState::HOLDING);
            }
        }else if(station_state == StationState::DEPARTING) {
            if(!station_event_timer.isActive()) {
                station_event_timer.set(current_time+5000, StationState::EMPTY);
            }
        }

        if(track_state == TrackState::ARRIVING) {
            if(!track_event_timer.isActive()) {
                track_event_timer.set(current_time+5000, TrackState::ACTIVE);
            }
        }else if(track_state == TrackState::ACTIVE) {
            if(!track_event_timer.isActive()) {
                track_event_timer.set(current_time+10000, TrackState::HOLDING);
            }
        }else if(track_state == TrackState::DEPARTING) {
            if(!track_event_timer.isActive()) {
                track_event_timer.set(current_time+5000, TrackState::EMPTY);
            }
        }


        if(station_event_timer.isExpired()) {
            RideManager::requestSetStationState(station_event_timer.getExpectedState());
            station_event_timer.reset();
        }

        if(lift_event_timer.isExpired()) {
            RideManager::requestSetLiftState(lift_event_timer.getExpectedState());
            lift_event_timer.reset();
        }

        if(track_event_timer.isExpired()) {
            RideManager::requestSetTrackState(track_event_timer.getExpectedState());
            track_event_timer.reset();
        }
    }
}

uint32_t max_loop_time = 0;
uint32_t avg_loop_time = 0;

uint32_t num_cycles = 0;

void loop() {
    WDT.refresh();

    uint32_t start_time = millis();

    // simulateEvents();
    IOManager::loop();
    FaultManager::loop();
    RideManager::loop();
    EventManager::loop();
    ActuatorManager::loop();
    TestHandler::loop();

    uint32_t process_time = millis();

    if(process_time - start_time > wdt_timeout_ms*0.8) {
        Serial.println("Process time is too long, skipping web.");
    }else{
        // give extra leeway for the web code which may take more time to process.
        WDT.refresh();
        WebServer::loop();
        WDT.refresh();
    }

    uint32_t end_time = millis();

    avg_loop_time = (avg_loop_time + (end_time - start_time)) / 2;
    max_loop_time = max(max_loop_time, end_time - start_time);

    num_cycles++;
    if(num_cycles % 100 == 0) {
        Serial.print("Average loop time: ");
        Serial.print(avg_loop_time);
        Serial.print(" ms, Max loop time: ");
        Serial.print(max_loop_time);
        Serial.print(" ms, Number of cycles: ");
        Serial.println(num_cycles);
    }
}