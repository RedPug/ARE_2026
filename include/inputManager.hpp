// Input manager handles the input from buttons and sensors, including debouncing and state management.

#pragma once
#include <cstdint>
#include <Arduino.h>


class InputDeviceBase {
private:
    pin_size_t pin = 0;
    PinMode mode = INPUT;

    PinStatus interruptMode = static_cast<PinStatus>(-1);

    volatile bool physicalStateTemp = 0;
    bool logicalState = 0;
    uint32_t lastTriggerTime = 0;
    uint32_t lastReleaseTime = 0;
    bool invertInput = false;

    uint16_t maxHoldTime = 0;
    uint16_t debounceTime = 0;

    volatile bool didInterruptTrigger = false;

    static void isrWrapper(void* arg);

    void readSensor();

    void onInterrupt();

public:
    InputDeviceBase() = default;

    InputDeviceBase(pin_size_t pin, PinMode mode, bool invertInput, uint16_t maxHoldTime, uint16_t debounceTime, PinStatus interruptMode = static_cast<PinStatus>(-1));

    void setupPinConfig();

    void update();

    bool getValue() const {
        return logicalState;
    }
};

constexpr bool isValidPin(pin_size_t pin, PinStatus interruptMode){
    if(interruptMode != static_cast<PinStatus>(-1)){
        return pin == 2 || pin == 3 || pin == 8 || pin == 12 || pin == 13;
    }else{
        return pin >= 2 && pin <= 13;
    }
}

constexpr bool isValidInterruptMode(PinStatus interruptMode){
    return interruptMode == CHANGE || interruptMode == FALLING || interruptMode == RISING || interruptMode == static_cast<PinStatus>(-1);
}

constexpr bool isValidPinMode(PinMode mode){
    return mode == INPUT || mode == INPUT_PULLUP;
}

template<pin_size_t PIN, PinMode MODE, PinStatus INTERRUPT_MODE = static_cast<PinStatus>(-1)>
class InputDevice : public InputDeviceBase {
    static_assert(isValidPin(PIN, INTERRUPT_MODE), "Invalid pin number. Pins can only be 2-13, and interrupts are only allowed on pins 2, 3, 8, 12, and 13.");
    static_assert(isValidInterruptMode(INTERRUPT_MODE), "Invalid interrupt mode");
    static_assert(isValidPinMode(MODE), "Invalid pin mode. Must be INPUT or INPUT_PULLUP");
public:
    InputDevice(bool invertInput = false, uint16_t maxHoldTime = 2000, uint16_t debounceTime = 50) : InputDeviceBase(PIN, MODE, invertInput, maxHoldTime, debounceTime, INTERRUPT_MODE) {}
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