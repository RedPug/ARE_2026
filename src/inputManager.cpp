#include "inputManager.hpp"
#include "faultManager.hpp"
#include <Arduino.h>

void InputDeviceBase::isrWrapper(void* arg){
    InputDeviceBase* device = static_cast<InputDeviceBase*>(arg);
    if(device != nullptr){
        device->onInterrupt();
    }
}

InputDeviceBase::InputDeviceBase(pin_size_t pin, PinMode mode, bool invert_input, uint16_t max_hold_time, uint16_t debounce_time, PinStatus interrupt_mode){
    this->mode = mode;
    this->pin = pin;
    this->invert_input = invert_input;
    this->max_hold_time = max_hold_time;
    this->debounce_time = debounce_time;
    this->interrupt_mode = interrupt_mode;
}

void InputDeviceBase::setupPinConfig(){
    pinMode(pin, mode);
    if(interrupt_mode != -1){
        attachInterruptParam(digitalPinToInterrupt(pin), InputDeviceBase::isrWrapper, interrupt_mode, this);
    }
}

void InputDeviceBase::update(){
    readSensor();
    bool physical_state = physical_state_temp ^ invert_input;

    uint32_t current_time = millis();

    // update last trigger time if the button has been pressed after being released
    if(physical_state && last_release_time > last_trigger_time){
        last_trigger_time = current_time;
        logical_state = true;
    }

    if(!physical_state && current_time - last_trigger_time >= debounce_time){
        last_release_time = current_time;
        logical_state = false;
    }

    if(last_trigger_time > last_release_time){
        //currently being pressed
        if(current_time - last_trigger_time >= max_hold_time && max_hold_time > 0){
            // if the button has been held for too long (i.e. stuck down or improperly wired), raise fault
            // mark the button as not pressed for safety.
            logical_state = false;
            FaultManager::handleMaxButtonTimeExceeded();
        }
    }
}


void InputDeviceBase::readSensor(){
    if(did_interrupt_trigger){
        // if the interrupt triggered, use its recorded state instead of reading the sensor again
        did_interrupt_trigger = false;
    }else{
        // only read state if the interrupt did not trigger
        physical_state_temp = digitalRead(pin) == HIGH;
    }
}

void InputDeviceBase::onInterrupt(){
    switch(interrupt_mode){
        case CHANGE:
            physical_state_temp = digitalRead(pin) == HIGH;
            break;
        case FALLING:
            physical_state_temp = false;
            break;
        case RISING:
            physical_state_temp = true;
            break;
    }
    did_interrupt_trigger = true;
}





void InputManager::setup(){
    for(auto& device : devices){
        device.setupPinConfig();
    }
}

void InputManager::loop(){
    for(auto& device : devices){
        device.update();
    }
}

bool InputManager::isButtonPressed(){
    for(auto& device : devices){
        if(device.getValue()){
            return true;
        }
    }
    return false;
}