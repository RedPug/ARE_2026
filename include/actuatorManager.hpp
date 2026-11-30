// Actuator manager handles the control of the ride's actuators,
// such as the lift and brake systems. It provides an interface
// for setting the state of these actuators and monitoring their status.

#pragma once
#include <Arduino.h>

enum class MotorState {
    BRAKE,
    COAST,
    BRAKE_MOTION,
    COAST_MOTION
};

enum class LiftPosition {
    BOTTOM = 0,
    TOP = 500
};

class LiftController {
private:
    pin_size_t motorPin1 = 0;
    pin_size_t motorPin2 = 0;
    pin_size_t potentiometerPin = 0;

    MotorState motorState = MotorState::BRAKE;
    LiftPosition targetPosition = LiftPosition::BOTTOM;
    bool isEnabled = false;

    uint16_t previousPosition = 0;
    uint32_t previousPositionChangeTime = 0;

    void onTargetReached();

public:
    LiftController() = default;
    LiftController(pin_size_t motorPin1, pin_size_t motorPin2, pin_size_t potentiometerPin);

    void setup();
    void loop();

    void onLimitTriggered();

    void setTargetPosition(LiftPosition position);
    LiftPosition getTargetPosition() const;

    void setEnabled(bool enabled);
};

class ActuatorManager {
private:
    static LiftController liftController;
public:
    static void setup();
    static void loop();
};