// IOManager handles the management of physical input and output devices for the ride,
// including digital inputs, interrupt inputs, digital outputs, analog inputs, and PWM outputs.
// It provides an interface for managing these I/O devices and monitoring their states.

#pragma once
#include <cstdint>
#include <Arduino.h>

constexpr uint8_t arduino_device_id = 0;

enum class IODevice : uint8_t {
    CONTROLLER = 0,
    MAIN_EXPANSION = 1,
    LED_EXPANSION = 2
};

// Each device interprets the pin as one of its physical pins or channels.
struct IOAddress {
    const IODevice device;
    const uint8_t pin;
    constexpr IOAddress(IODevice device, uint8_t pin) : device(device), pin(pin) {}

    constexpr bool operator==(const IOAddress& other) const {
        return device == other.device && pin == other.pin;
    }
};

class IOVariable {
protected:
    const IOAddress _address;

public:
    constexpr IOVariable(IOAddress address) : _address(address) {}

    virtual ~IOVariable() = default;

    constexpr const IOAddress& getAddress() const {
        return _address;
    }

    constexpr bool usesAddress(const IOAddress& other) const {
        return _address == other;
    }

    constexpr bool hasValidAddress() const {
        return false;
    }

    virtual void update();

    virtual void setup();
};




class DigitalInput : public IOVariable {
private:
    bool _state = false;
    const bool _is_pullup;

public:
    constexpr DigitalInput(IOAddress address, bool is_pullup) : IOVariable(address), _is_pullup(is_pullup) {}

    bool getState() const {
        return _state != _is_pullup;
    }

    constexpr bool hasValidAddress() const {
        return _address.device == IODevice::CONTROLLER && _address.pin >= 2 && _address.pin <= 13;
    }

    void update();

    void setup();
};




class InterruptInput : public IOVariable {
public:
    enum class Edge: uint8_t {
        RISING = static_cast<uint8_t>(RISING),
        FALLING = static_cast<uint8_t>(FALLING)
    };

private:
    bool _state = false;
    volatile bool _latch_state = false;

    const bool _is_pullup;
    const Edge _trigger_edge;

public:

    void handleInterrupt();

    constexpr InterruptInput(IOAddress address, bool is_pullup, Edge trigger_edge) : IOVariable(address), _is_pullup(is_pullup), _trigger_edge(trigger_edge) {}

    bool getTriggered() const {
        return _trigger_edge == Edge::RISING ? _state : !_state;
    }

    constexpr bool hasValidAddress() const {
        return _address.device == IODevice::CONTROLLER && (
            _address.pin == 2 ||
            _address.pin == 3 ||
            _address.pin == 8 ||
            _address.pin == 11 ||
            _address.pin == 12 ||
            _address.pin == A1 ||
            _address.pin == A2 ||
            _address.pin == A3
        );
    }

    void update();

    void setup();
};



class DigitalOutput : public IOVariable {
private:
    bool _state = false;
    bool _previous_state = false;

public:
    constexpr DigitalOutput(IOAddress address) : IOVariable(address) {}

    bool getState() const {
        return _previous_state;
    }

    void setState(bool state) {
        this->_state = state;
    }

    constexpr bool hasValidAddress() const {
        return (_address.device == IODevice::CONTROLLER && _address.pin >= 2 && _address.pin <= 13) ||
               (_address.device == IODevice::MAIN_EXPANSION && _address.pin >= 0 && _address.pin <= 15) ||
               (_address.device == IODevice::LED_EXPANSION && _address.pin >= 0 && _address.pin <= 15);
    }


    void update();
    void setup();
};

class AnalogInput : public IOVariable {
private:
    uint16_t _state = 0;

public:
    constexpr AnalogInput(IOAddress address) : IOVariable(address) {}


    // Get the current analog input state (0-1023).
    uint16_t getState() const {
        return _state;
    }

    constexpr bool hasValidAddress() const {
        return _address.device == IODevice::CONTROLLER && _address.pin >= A0 && _address.pin <= A3;
    }

    void update();
    void setup();
};





class PWMOutput : public IOVariable {
private:
    uint16_t _state = 0;
    uint16_t _previous_state = 0;

public:
    constexpr PWMOutput(IOAddress address) : IOVariable(address) {}

    uint16_t getState() const {
        return _previous_state;
    }

    // Set the PWM output state (0-4095). For controller outputs, 0-4095 automatically scales to 0-255.
    void setState(uint16_t state) {
        this->_state = state;
    }

    constexpr bool hasValidAddress() const {
        return  _address.device == IODevice::CONTROLLER && (
            _address.pin == 3 ||
            _address.pin == 5 ||
            _address.pin == 6 ||
            _address.pin == 9 ||
            _address.pin == 10 ||
            _address.pin == 11
        ) ||
                _address.device == IODevice::MAIN_EXPANSION && (_address.pin >= 0 && _address.pin <= 15) ||
                _address.device == IODevice::LED_EXPANSION && (_address.pin >= 0 && _address.pin <= 15);
    }

    void update();
    void setup();
};

class MotorOutput : public IOVariable {
public:
    enum class Mode {
        BRAKE,
        COAST
    };

private:
    PWMOutput _pwm1;
    PWMOutput _pwm2;

    int16_t _speed = 0; // ranges from -4095 to +4095
    Mode _mode;

public:

    MotorOutput(IOAddress pwm1Address, IOAddress pwm2Address, Mode mode) : IOVariable(IOAddress{IODevice::CONTROLLER, 0}), _pwm1(pwm1Address), _pwm2(pwm2Address), _mode(mode) {}
    
    // Motor speed from -1.0 to 1.0
    void setSpeed(float speed);

    constexpr bool usesAddress(const IOAddress& other) const {
        return _pwm1.usesAddress(other) || _pwm2.usesAddress(other);
    }

    constexpr bool hasValidAddress() const {
        return _pwm1.hasValidAddress() && _pwm2.hasValidAddress();
    }

    void update();
    void setup();
};



class IOManager {
public:
    inline static InterruptInput STATION_VEHICLE_SENSOR {IOAddress{IODevice::CONTROLLER, 2}, true, InterruptInput::Edge::RISING};
    inline static InterruptInput TRACK_VEHICLE_SENSOR {IOAddress{IODevice::CONTROLLER, 3}, true, InterruptInput::Edge::RISING};
    inline static InterruptInput LIFT_VEHICLE_SENSOR {IOAddress{IODevice::CONTROLLER, 8}, true, InterruptInput::Edge::RISING};
    inline static DigitalInput LIFT_LIMIT_SENSOR {IOAddress{IODevice::CONTROLLER, 4}, true};
    inline static AnalogInput LIFT_POSITION_SENSOR {IOAddress{IODevice::CONTROLLER, A3}};
    inline static DigitalInput RESET_BUTTON {IOAddress{IODevice::CONTROLLER, 12}, false};
    // True indicates that safe power is on, False indicates that power is off.
    // Includes latch, not just E-Stop.
    inline static DigitalInput ESTOP_BUTTON {IOAddress{IODevice::CONTROLLER, 10}, true};
    inline static DigitalInput START_CYCLE_BUTTON {IOAddress{IODevice::CONTROLLER, 5}, true};
    inline static DigitalInput START_AUTO_BUTTON {IOAddress{IODevice::CONTROLLER, 6}, true};
    inline static DigitalInput STOP_CYCLE_BUTTON {IOAddress{IODevice::CONTROLLER, 7}, true};

    
    inline static MotorOutput LIFT_MOTOR {IOAddress{IODevice::MAIN_EXPANSION, 0}, IOAddress{IODevice::MAIN_EXPANSION, 1}, MotorOutput::Mode::COAST};
    inline static DigitalOutput LIFT_LOCK_RETRACT {IOAddress{IODevice::MAIN_EXPANSION, 2}};
    inline static DigitalOutput STATION_BRAKE_RETRACT {IOAddress{IODevice::MAIN_EXPANSION, 3}};
    inline static DigitalOutput TRACK_BRAKE_RETRACT {IOAddress{IODevice::MAIN_EXPANSION, 4}};
    // True indicates good, False indicates fault
    inline static DigitalOutput FAULT_RELAY {IOAddress{IODevice::CONTROLLER, 11}};


    static bool setup();
    static void loop();

    static bool hasDuplicateIOAddress() {
        // must check all pairs in order because for MotorOutput, there is no single address for others to compare.
        // Technically inefficient, but it only runs once with a small number of IO variables.
        for (int i = 0; i < sizeof(IOManager::ioVariables) / sizeof(IOManager::ioVariables[0]); i++) {
            for(int j = 0; j < sizeof(IOManager::ioVariables) / sizeof(IOManager::ioVariables[0]); j++) {
                if(i == j) continue;
                if(IOManager::ioVariables[i]->usesAddress(IOManager::ioVariables[j]->getAddress())) {
                    return true;
                }
            }
        }
        return false;
    }

    static bool hasInvalidIOAddress() {
        for (int i = 0; i < sizeof(IOManager::ioVariables) / sizeof(IOManager::ioVariables[0]); i++) {
            if(!IOManager::ioVariables[i]->hasValidAddress()) {
                return true;
            }
        }
        return false;
    }

private:
    inline constexpr static IOVariable* ioVariables[] = {
        &STATION_VEHICLE_SENSOR,
        &TRACK_VEHICLE_SENSOR,
        &LIFT_VEHICLE_SENSOR,
        &LIFT_LIMIT_SENSOR,
        &LIFT_POSITION_SENSOR,
        &RESET_BUTTON,
        &ESTOP_BUTTON,
        &START_CYCLE_BUTTON,
        &START_AUTO_BUTTON,
        &STOP_CYCLE_BUTTON,

        &LIFT_MOTOR,
        &LIFT_LOCK_RETRACT,
        &STATION_BRAKE_RETRACT,
        &TRACK_BRAKE_RETRACT,
        &FAULT_RELAY,
    };
};