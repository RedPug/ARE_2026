// Input manager handles the input from buttons and sensors, including debouncing and state management.

#pragma once
#include <cstdint>
#include <Arduino.h>


class InputDeviceBase {
private:
    pin_size_t pin = 0;
    PinMode mode = INPUT;

    PinStatus interrupt_mode = static_cast<PinStatus>(-1);

    volatile bool physical_state_temp = 0;
    bool logical_state = 0;
    uint32_t last_trigger_time = 0;
    uint32_t last_release_time = 0;
    bool invert_input = false;

    uint16_t max_hold_time = 0;
    uint16_t debounce_time = 0;

    volatile bool did_interrupt_trigger = false;

    static void isrWrapper(void* arg);

    void readSensor();

    void onInterrupt();

public:
    InputDeviceBase() = default;

    InputDeviceBase(pin_size_t pin, PinMode mode, bool invert_input, uint16_t max_hold_time, uint16_t debounce_time, PinStatus interrupt_mode = static_cast<PinStatus>(-1));

    void setupPinConfig();

    void update();

    bool getValue() const {
        return logical_state;
    }
};

constexpr bool isValidPin(pin_size_t pin, PinStatus interrupt_mode){
    if(interrupt_mode != static_cast<PinStatus>(-1)){
        return pin == 2 || pin == 3 || pin == 8 || pin == 12 || pin == 13;
    }else{
        return pin >= 2 && pin <= 13;
    }
}

constexpr bool isValidInterruptMode(PinStatus interrupt_mode){
    return interrupt_mode == CHANGE || interrupt_mode == FALLING || interrupt_mode == RISING || interrupt_mode == static_cast<PinStatus>(-1);
}

constexpr bool isValidPinMode(PinMode mode){
    return mode == INPUT || mode == INPUT_PULLUP;
}

template<pin_size_t _pin, PinMode _mode, PinStatus _interrupt_mode = static_cast<PinStatus>(-1)>
class InputDevice : public InputDeviceBase {
    static_assert(isValidPin(_pin, _interrupt_mode), "Invalid pin number. Pins can only be 2-13, and interrupts are only allowed on pins 2, 3, 8, 12, and 13.");
    static_assert(isValidInterruptMode(_interrupt_mode), "Invalid interrupt mode");
    static_assert(isValidPinMode(_mode), "Invalid pin mode. Must be INPUT or INPUT_PULLUP");
public:
    InputDevice(bool invert_input = false, uint16_t max_hold_time = 2000, uint16_t debounce_time = 50) : InputDeviceBase(_pin, _mode, invert_input, max_hold_time, debounce_time, _interrupt_mode) {}
};

class InputManager {
private:
    inline static InputDeviceBase devices[5] = {
        InputDevice<2, INPUT_PULLUP>(true),
        InputDevice<3, INPUT_PULLUP>(true),
        InputDevice<8, INPUT_PULLUP>(true),
        InputDevice<12, INPUT_PULLUP>(true),
        InputDevice<13, INPUT_PULLUP>(true)
    };
public:
    static void setup();
    static void loop();

    static bool isButtonPressed();
};