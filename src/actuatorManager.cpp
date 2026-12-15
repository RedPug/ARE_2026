#include "actuatorManager.hpp"


void LiftController::setup() {
    pinMode(motor_pin_1, OUTPUT);
    pinMode(motor_pin_2, OUTPUT);
    pinMode(potentiometer_pin, INPUT);
}

const uint8_t lift_max_speed = 255; // duty cycle 0-255
const uint8_t lift_min_speed = 20; // duty cycle 0-255
const float lift_slow_distance = 20.0f; // when within this angle (deg) of the target, start ramping down speed.

LiftController::LiftController(pin_size_t motor_pin_1, pin_size_t motor_pin_2, pin_size_t potentiometer_pin) {
    this->motor_pin_1 = motor_pin_1;
    this->motor_pin_2 = motor_pin_2;
    this->potentiometer_pin = potentiometer_pin;
}

void LiftController::loop() {
    if (!is_enabled) return;

    uint32_t current_time = millis();

    uint16_t current_position = analogRead(potentiometer_pin);
    if (current_position != previous_position) {
        previous_position = current_position;
        previous_position_change_time = current_time;
    }

    int16_t target_position_error = (current_position - static_cast<uint16_t>(target_position))*330.0/1024;

    float t = min(abs(target_position_error)/lift_slow_distance, 1.0f);
    t = t*t*(3-2*t); // smoothstep function
    
    const uint8_t speed = static_cast<uint8_t>(t * (lift_max_speed - lift_min_speed) + lift_min_speed);

    auto forward_pin = target_position_error > 0 ? motor_pin_1 : motor_pin_2;
    auto reverse_pin = target_position_error > 0 ? motor_pin_2 : motor_pin_1;

    if(motor_state == MotorState::COAST_MOTION){
        analogWrite(forward_pin, speed);
        analogWrite(reverse_pin, 0);
    }else if(motor_state == MotorState::BRAKE_MOTION){
        analogWrite(forward_pin, speed);
        analogWrite(reverse_pin, 255);
    }else if(motor_state == MotorState::COAST){
        analogWrite(forward_pin, 0);
        analogWrite(reverse_pin, 0);
    }else if(motor_state == MotorState::BRAKE){
        analogWrite(forward_pin, 255);
        analogWrite(reverse_pin, 255);
    }
}

void LiftController::setEnabled(bool enabled) {
    is_enabled = enabled;
}

void LiftController::onLimitTriggered(){
    onTargetReached();
}

void LiftController::onTargetReached() {
    motor_state = MotorState::COAST;
    is_enabled = false;
}

LiftController ActuatorManager::lift_controller = LiftController(3,4,14);

void ActuatorManager::setup() {
    lift_controller.setup();
}

void ActuatorManager::loop() {
    lift_controller.loop();
}