#pragma once

#include "settings.hpp"
#include <Arduino.h>

class FaultBehavior {
public:
    enum Value : uint8_t {
        NONE = 0,
        DISABLE_BLOCK_ENTRY =       1, // indicates an unknown state, do not move between blocks
        DISABLE_LIFT_OPERATION = 1<<1, // disables the lift from operating
        REQUIRE_FULL_RESET = 1<<2, // doesn't continue automatically once reset. a counter example is a visual check.
        CUT_ACTUATOR_POWER = 1<<3 // cuts power to motors and solenoids
    };

private:
    uint8_t value;

public:
    constexpr FaultBehavior(Value value) : value(static_cast<uint8_t>(value)) {}
    constexpr FaultBehavior(uint8_t value) : value(value) {}

    constexpr FaultBehavior operator|(FaultBehavior other) const {
        return FaultBehavior(value | other.value);
    }
    
    constexpr FaultBehavior operator&(FaultBehavior other) const {
        return FaultBehavior(value & other.value);
    }

    constexpr bool hasBehavior(FaultBehavior behavior) const {
        return (value & behavior.value) != 0;
    }
};

enum class FaultReason {
    NONE,
    ESTOP,
    MOTOR,
    SENSOR_TIMEOUT,
    BUTTON_TIMEOUT
};

constexpr const FaultBehavior getFaultBehavior(FaultReason reason){
    switch(reason){
        case FaultReason::NONE:
            return  FaultBehavior::DISABLE_LIFT_OPERATION |
                    FaultBehavior::DISABLE_BLOCK_ENTRY;
        case FaultReason::ESTOP:
            return  FaultBehavior::CUT_ACTUATOR_POWER |
                    FaultBehavior::DISABLE_LIFT_OPERATION |
                    FaultBehavior::REQUIRE_FULL_RESET |
                    FaultBehavior::DISABLE_BLOCK_ENTRY |
                    FaultBehavior::CUT_ACTUATOR_POWER;
        case FaultReason::MOTOR:
            return  FaultBehavior::CUT_ACTUATOR_POWER |
                    FaultBehavior::REQUIRE_FULL_RESET |
                    FaultBehavior::DISABLE_LIFT_OPERATION |
                    FaultBehavior::DISABLE_BLOCK_ENTRY;
        case FaultReason::SENSOR_TIMEOUT:
            return FaultBehavior::DISABLE_BLOCK_ENTRY;
        case FaultReason::BUTTON_TIMEOUT:
            return FaultBehavior::DISABLE_BLOCK_ENTRY |
                   FaultBehavior::REQUIRE_FULL_RESET |
                   FaultBehavior::DISABLE_LIFT_OPERATION |
                   FaultBehavior::CUT_ACTUATOR_POWER;
    }
}

constexpr const char* toString(FaultReason reason){
    switch(reason){
        case FaultReason::NONE:
            return "none";
        case FaultReason::ESTOP:
            return "estop";
        case FaultReason::MOTOR:
            return "motor";
        case FaultReason::SENSOR_TIMEOUT:
            return "timeout";
        case FaultReason::BUTTON_TIMEOUT:
            return "button_timeout";
    }
}

class Fault {
private:
    FaultReason reason;
    int timestamp;

public:
    static const Fault& none_fault;


    Fault() : reason(FaultReason::NONE), timestamp(millis()) {}
    Fault(FaultReason fault_reason) : reason(fault_reason), timestamp(millis()) {}
    Fault(FaultReason fault_reason, int time_stamp) : reason(fault_reason), timestamp(time_stamp) {}

    Fault(const Fault& other) : reason(other.reason), timestamp(other.timestamp) {}

    FaultBehavior getBehavior() const {
        return getFaultBehavior(reason);
    }

    FaultReason getReason() const {
        return reason;
    }
    
    int getTimestamp() const {
        return timestamp;
    }
};

class FaultManager {
private:
    static Fault fault_history[max_fault_history];
    static int fault_count;

public:
    static bool setup();
    static void loop();
    static void addFault(Fault fault);
    static void acknowledgeFault();
    static void clearFaultHistory();
    static const Fault& getCurrentFault();
    static const Fault& getFaultHistory(int index);
    static int getFaultCount(){return fault_count;}
    static bool hasFault(){return fault_count > 0;}

    static FaultBehavior getFaultBehavior();

    static void handleStationTimeout();
    static void handleLiftTimeout();
    static void handleTrackTimeout();

    static void handleMaxButtonTimeExceeded();
};