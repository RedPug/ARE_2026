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
};

class IOVariable {
protected:
    const IOAddress _address;
    static IOAddress invalidPinError(); // Intentionally undefined. Will throw compile error if used.

public:
    constexpr IOVariable(IOAddress address) : _address(address) {}

    virtual ~IOVariable() = default;

    const IOAddress& getAddress() const {
        return _address;
    }

    virtual void update() = 0;

    virtual void setup() = 0;
};




class DigitalInput : public IOVariable {
private:
    bool _state = false;
    const bool _is_pullup;

    constexpr static bool isValidAddress(IOAddress address) {
        return address.device == IODevice::CONTROLLER && address.pin >= 2 && address.pin <= 13;
    }

public:
    constexpr DigitalInput(IOAddress address, bool is_pullup) : IOVariable(isValidAddress(address) ? address : invalidPinError()), _is_pullup(is_pullup) {}


    bool getState() const {
        return _state;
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

    constexpr static bool isValidAddress(IOAddress address) {
        return address.device == IODevice::CONTROLLER && (
            address.pin == 2 ||
            address.pin == 3 ||
            address.pin == 8 ||
            address.pin == 11 ||
            address.pin == 12 ||
            address.pin == A1 ||
            address.pin == A2 ||
            address.pin == A3
        );
    }

public:

    void handleInterrupt();

    constexpr InterruptInput(IOAddress address, bool is_pullup, Edge trigger_edge) : IOVariable(isValidAddress(address) ? address : invalidPinError()), _is_pullup(is_pullup), _trigger_edge(trigger_edge) {}

    bool getTriggered() const {
        return _trigger_edge == Edge::RISING ? _state : !_state;
    }

    void update();

    void setup();
};



class DigitalOutput : public IOVariable {
private:
    bool _state = false;
    bool _previous_state = false;

    constexpr static bool isValidAddress(IOAddress address) {
        return address.device == IODevice::CONTROLLER && address.pin >= 2 && address.pin <= 13 ||
               address.device == IODevice::MAIN_EXPANSION && address.pin >= 0 && address.pin <= 15 ||
               address.device == IODevice::LED_EXPANSION && address.pin >= 0 && address.pin <= 15;
    }

public:
    explicit DigitalOutput(IOAddress address) : IOVariable(isValidAddress(address) ? address : invalidPinError()) {}

    bool getState() const {
        return _previous_state;
    }

    void setState(bool state) {
        this->_state = state;
    }

    void update();
    void setup();
};

class AnalogInput : public IOVariable {
private:
    uint16_t _state = 0;

    constexpr static bool isValidAddress(IOAddress address) {
        return address.device == IODevice::CONTROLLER && address.pin >= A0 && address.pin <= A3;
    }

public:
    explicit AnalogInput(IOAddress address) : IOVariable(isValidAddress(address) ? address : invalidPinError()) {}


    // Get the current analog input state (0-1023).
    uint16_t getState() const {
        return _state;
    }

    void update();
    void setup();
};

class PWMOutput : public IOVariable {
private:
    uint16_t _state = 0;
    uint16_t _previous_state = 0;

    constexpr static bool isValidAddress(IOAddress address) {
        return  address.device == IODevice::CONTROLLER && (
            address.pin == 3 ||
            address.pin == 5 ||
            address.pin == 6 ||
            address.pin == 9 ||
            address.pin == 10 ||
            address.pin == 11
        ) ||
                address.device == IODevice::MAIN_EXPANSION && (address.pin >= 0 && address.pin <= 15) ||
                address.device == IODevice::LED_EXPANSION && (address.pin >= 0 && address.pin <= 15);
    }

public:
    explicit PWMOutput(IOAddress address) : IOVariable(isValidAddress(address) ? address : invalidPinError()) {}

    uint16_t getState() const {
        return _previous_state;
    }

    // Set the PWM output state (0-4095). For controller outputs, 0-4095 automatically scales to 0-255.
    void setState(uint16_t state) {
        this->_state = state;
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

    int16_t _speed = 0; // ranges from -255 to 255
    Mode _mode;

public:

    explicit MotorOutput(IOAddress pwm1Address, IOAddress pwm2Address, Mode mode) : IOVariable(IOAddress{IODevice::CONTROLLER, 0}), _pwm1(pwm1Address), _pwm2(pwm2Address), _mode(mode) {}
    
    // Motor speed from -1.0 to 1.0
    void setSpeed(float speed) {
        if (speed < -1.0f) speed = -1.0f;
        if (speed > 1.0f) speed = 1.0f;

        this->_speed = static_cast<int16_t>(speed*255.0f);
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

    inline static MotorOutput LIFT_MOTOR {IOAddress{IODevice::CONTROLLER, 9}, IOAddress{IODevice::CONTROLLER, 10}, MotorOutput::Mode::COAST};
    inline static DigitalOutput LIFT_LOCK_RETRACT {IOAddress{IODevice::CONTROLLER, 5}};
    inline static DigitalOutput STATION_BRAKE_RETRACT {IOAddress{IODevice::CONTROLLER, 6}};
    inline static DigitalOutput TRACK_BRAKE_RETRACT {IOAddress{IODevice::CONTROLLER, 7}};


    static void setup();
    static void loop();

private:
    inline static IOVariable* ioVariables[] = {
        &STATION_VEHICLE_SENSOR,
        &TRACK_VEHICLE_SENSOR,
        &LIFT_VEHICLE_SENSOR,
        &LIFT_LIMIT_SENSOR,
        &LIFT_POSITION_SENSOR,
        &LIFT_MOTOR,
        &LIFT_LOCK_RETRACT,
        &STATION_BRAKE_RETRACT,
        &TRACK_BRAKE_RETRACT
    };
};
