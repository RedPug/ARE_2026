#include "inputManager.hpp"
#include "faultManager.hpp"
#include <Arduino.h>

void InputDeviceBase::isrWrapper(void* arg){
    InputDeviceBase* device = static_cast<InputDeviceBase*>(arg);
    if(device != nullptr){
        device->onInterrupt();
    }
}

InputDeviceBase::InputDeviceBase(pin_size_t pin, PinMode mode, bool invertInput, uint16_t maxHoldTime, uint16_t debounceTime, PinStatus interruptMode){
    this->mode = mode;
    this->pin = pin;
    this->invertInput = invertInput;
    this->maxHoldTime = maxHoldTime;
    this->debounceTime = debounceTime;
    this->interruptMode = interruptMode;
}

void InputDeviceBase::setupPinConfig(){
    pinMode(pin, mode);
    if(interruptMode != -1){
        attachInterruptParam(digitalPinToInterrupt(pin), InputDeviceBase::isrWrapper, interruptMode, this);
    }
}

void InputDeviceBase::update(){
    readSensor();
    bool physicalState = physicalStateTemp ^ invertInput;

    uint32_t currentTime = millis();

    // update last trigger time if the button has been pressed after being released
    if(physicalState && lastReleaseTime > lastTriggerTime){
        lastTriggerTime = currentTime;
        logicalState = true;
    }

    if(!physicalState && currentTime - lastTriggerTime >= debounceTime){
        lastReleaseTime = currentTime;
        logicalState = false;
    }

    if(lastTriggerTime > lastReleaseTime){
        //currently being pressed
        if(currentTime - lastTriggerTime >= maxHoldTime && maxHoldTime > 0){
            // if the button has been held for too long (i.e. stuck down or improperly wired), raise fault
            // mark the button as not pressed for safety.
            logicalState = false;
            FaultManager::handleMaxButtonTimeExceeded();
        }
    }
}


void InputDeviceBase::readSensor(){
    if(didInterruptTrigger){
        // if the interrupt triggered, use its recorded state instead of reading the sensor again
        didInterruptTrigger = false;
    }else{
        // only read state if the interrupt did not trigger
        physicalStateTemp = digitalRead(pin) == HIGH;
    }
}

void InputDeviceBase::onInterrupt(){
    switch(interruptMode){
        case CHANGE:
            physicalStateTemp = digitalRead(pin) == HIGH;
            break;
        case FALLING:
            physicalStateTemp = false;
            break;
        case RISING:
            physicalStateTemp = true;
            break;
    }
    didInterruptTrigger = true;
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