#include "actuatorManager.hpp"


void LiftController::setup() {
    pinMode(motorPin1, OUTPUT);
    pinMode(motorPin2, OUTPUT);
    pinMode(potentiometerPin, INPUT);
}

const uint8_t liftMaxSpeed = 255; // duty cycle 0-255
const uint8_t liftMinSpeed = 20; // duty cycle 0-255
const float liftSlowDistance = 20.0f; // when within this angle (deg) of the target, start ramping down speed.

LiftController::LiftController(pin_size_t motorPin1, pin_size_t motorPin2, pin_size_t potentiometerPin) {
    this->motorPin1 = motorPin1;
    this->motorPin2 = motorPin2;
    this->potentiometerPin = potentiometerPin;
}

void LiftController::loop() {
    if (!isEnabled) return;

    uint32_t currentTime = millis();

    uint16_t currentPosition = analogRead(potentiometerPin);
    if (currentPosition != previousPosition) {
        previousPosition = currentPosition;
        previousPositionChangeTime = currentTime;
    }

    int16_t targetPositionError = (currentPosition - static_cast<uint16_t>(targetPosition))*330.0/1024;

    float t = min(abs(targetPositionError)/liftSlowDistance, 1.0f);
    t = t*t*(3-2*t); // smoothstep function
    
    const uint8_t speed = static_cast<uint8_t>(t * (liftMaxSpeed - liftMinSpeed) + liftMinSpeed);

    auto forwardPin = targetPositionError > 0 ? motorPin1 : motorPin2;
    auto reversePin = targetPositionError > 0 ? motorPin2 : motorPin1;

    if(motorState == MotorState::COAST_MOTION){
        analogWrite(forwardPin, speed);
        analogWrite(reversePin, 0);
    }else if(motorState == MotorState::BRAKE_MOTION){
        analogWrite(forwardPin, speed);
        analogWrite(reversePin, 255);
    }else if(motorState == MotorState::COAST){
        analogWrite(forwardPin, 0);
        analogWrite(reversePin, 0);
    }else if(motorState == MotorState::BRAKE){
        analogWrite(forwardPin, 255);
        analogWrite(reversePin, 255);
    }
}

void LiftController::setEnabled(bool enabled) {
    isEnabled = enabled;
}

void LiftController::onLimitTriggered(){
    onTargetReached();
}

void LiftController::onTargetReached() {
    motorState = MotorState::COAST;
    isEnabled = false;
}

LiftController ActuatorManager::liftController = LiftController(3,4,14);

void ActuatorManager::setup() {
    liftController.setup();
}

void ActuatorManager::loop() {
    liftController.loop();
}