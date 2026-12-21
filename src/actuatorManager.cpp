#include "actuatorManager.hpp"
#include <ioManager.hpp>
#include <rideManager.hpp>


void LiftController::setup() {}

const float lift_max_speed = 0.5f;
const float lift_min_speed = 0.2f;


void LiftController::loop() {
    if (IOManager::LIFT_LIMIT_SENSOR.getState()) {
        onLimitTriggered();
    }

    if (!is_enabled){
        IOManager::LIFT_MOTOR.setSpeed(0);
        return;
    };

    uint16_t current_position = IOManager::LIFT_POSITION_SENSOR.getState();

    // 0-1 normalized position relative to the lift's range
    const float position_relative = (current_position - static_cast<uint16_t>(LiftPosition::BOTTOM)) / static_cast<float>(static_cast<uint16_t>(LiftPosition::TOP) - static_cast<uint16_t>(LiftPosition::BOTTOM));
    // start and end at 0, peak at 1 in the middle.
    float t = 1.0f - abs(position_relative*2.0f - 1.0f);
    // smoothstep function
    t = t*t*(3-2*t);
    
    const float speed = t * (lift_max_speed - lift_min_speed) + lift_min_speed;

    IOManager::LIFT_MOTOR.setSpeed(speed);
}

void LiftController::setEnabled(bool enabled) {
    is_enabled = enabled;
}

void LiftController::onLimitTriggered(){
    onTargetReached();
}

void LiftController::onTargetReached() {
    IOManager::LIFT_MOTOR.setSpeed(0);
    is_enabled = false;
}

LiftController ActuatorManager::lift_controller {};

void ActuatorManager::setup() {
    lift_controller.setup();
}

void ActuatorManager::loop() {
    auto station_state = RideManager::getStationState();
    auto lift_state = RideManager::getLiftState();
    auto track_state = RideManager::getTrackState();


    lift_controller.loop();

    if (station_state == StationState::DEPARTING || station_state == StationState::TEST_BRAKE_DOWN) {
        IOManager::STATION_BRAKE_RETRACT.setState(true);
    }else{
        IOManager::STATION_BRAKE_RETRACT.setState(false);
    }

    if (lift_state == LiftState::TEST_UNLOCK || lift_state == LiftState::UNLOADING) {
        IOManager::LIFT_LOCK_RETRACT.setState(true);
    }else{
        IOManager::LIFT_LOCK_RETRACT.setState(false);
    }

    if (track_state == TrackState::TEST_BRAKE_DOWN || track_state == TrackState::DEPARTING) {
        IOManager::TRACK_BRAKE_RETRACT.setState(true);
    }else{
        IOManager::TRACK_BRAKE_RETRACT.setState(false);
    }
}