// Actuator manager handles the control of the ride's actuators,
// such as the lift and brake systems.

#pragma once
#include <Arduino.h>

enum class LiftPosition {
    BOTTOM = 0,
    TOP = 500
};

class LiftController {
private:
    LiftPosition target_position = LiftPosition::BOTTOM;
    bool is_enabled = false;

    uint16_t previous_position = 0;
    uint32_t previous_position_change_time = 0;

    void onTargetReached();

public:
    LiftController() = default;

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
    static bool setup();
    static void loop();
};