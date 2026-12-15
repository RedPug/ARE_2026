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
    pin_size_t motor_pin_1 = 0;
    pin_size_t motor_pin_2 = 0;
    pin_size_t potentiometer_pin = 0;

    MotorState motor_state = MotorState::BRAKE;
    LiftPosition target_position = LiftPosition::BOTTOM;
    bool is_enabled = false;

    uint16_t previous_position = 0;
    uint32_t previous_position_change_time = 0;

    void onTargetReached();

public:
    LiftController() = default;
    LiftController(pin_size_t motor_pin_1, pin_size_t motor_pin_2, pin_size_t potentiometer_pin);

    void setup();
    void loop();

    void onLimitTriggered();

    void setTargetPosition(LiftPosition position);
    LiftPosition getTargetPosition() const;

    void setEnabled(bool enabled);
};

class ActuatorManager {
private:
    static LiftController lift_controller;
public:
    static void setup();
    static void loop();
};