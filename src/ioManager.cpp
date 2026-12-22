#include "ioManager.hpp"
#include <Adafruit_PWMServoDriver.h>

auto main_pwm = Adafruit_PWMServoDriver(0x40);
auto led_pwm = Adafruit_PWMServoDriver(0x41); // make sure to physically set this i2c address

void DigitalInput::update() {
    if(_address.device == IODevice::CONTROLLER){
        _state = digitalRead(_address.pin);
    }
}

void DigitalInput::setup() {
    if(_is_pullup) {
        pinMode(_address.pin, INPUT_PULLUP);
    } else {
        pinMode(_address.pin, INPUT);
    }
}




void InterruptInput::update() {
    if(_address.device == IODevice::CONTROLLER){
        bool currentState = digitalRead(_address.pin);
        if(_trigger_edge == Edge::RISING){
            if(currentState && !_latch_state){
                _latch_state = true;
            }
        }
        if(_trigger_edge == Edge::FALLING){
            if(!currentState && _latch_state){
                _latch_state = false;
            }
        }

        _state = _latch_state;
        _latch_state = currentState;
    }
}

void InterruptInput::handleInterrupt() {
    switch(_trigger_edge) {
        case Edge::RISING:
            _latch_state = true;
            break;
        case Edge::FALLING:
            _latch_state = false;
            break;
    }
}

void routeISR(void* arg) {
    InterruptInput* interruptInput = static_cast<InterruptInput*>(arg);

    if (interruptInput) {
        interruptInput->handleInterrupt();
    }
}

void InterruptInput::setup() {
    if(_is_pullup) {
        pinMode(_address.pin, INPUT_PULLUP);
    } else {
        pinMode(_address.pin, INPUT);
    }

    attachInterruptParam(digitalPinToInterrupt(_address.pin), routeISR, static_cast<PinStatus>(_trigger_edge), this);
}



void DigitalOutput::update() {
    if(_previous_state == _state) return;

    switch(_address.device) {
        case IODevice::CONTROLLER:
            digitalWrite(_address.pin, _state);
            break;
        case IODevice::MAIN_EXPANSION:
            // Update for main expansion digital output
            main_pwm.setPin(_address.pin, _state ? 4095 : 0); // Set the PWM channel to full or off based on the state
            break;
        case IODevice::LED_EXPANSION:
            // Update for LED expansion digital output
            led_pwm.setPin(_address.pin, _state ? 4095 : 0); // Set the PWM channel to full or off based on the state
            break;
    }

    _previous_state = _state;
}
void DigitalOutput::setup() {
    switch(_address.device) {
        case IODevice::CONTROLLER:
            pinMode(_address.pin, OUTPUT);
            break;
        case IODevice::MAIN_EXPANSION:
            // Setup for main expansion digital output
            main_pwm.setPin(_address.pin, 0); // Initialize the PWM channel to 0
            break;
        case IODevice::LED_EXPANSION:
            // Setup for LED expansion digital output
            led_pwm.setPin(_address.pin, 0); // Initialize the PWM channel to 0
            break;
        default:
            break;
    }
}




void AnalogInput::update() {
    if(_address.device == IODevice::CONTROLLER){
        _state = analogRead(_address.pin);
    }
}
void AnalogInput::setup() {
    pinMode(_address.pin, INPUT);
}




void PWMOutput::update() {
    if(_previous_state == _state) return;

    switch(_address.device) {
        case IODevice::CONTROLLER:
            analogWrite(_address.pin, _state/16); // Scale 0-4095 to 0-255 for the controller PWM
            break;
        case IODevice::MAIN_EXPANSION:
            main_pwm.setPin(_address.pin, _state);
            break;
        case IODevice::LED_EXPANSION:
            led_pwm.setPin(_address.pin, _state);
            break;
        default:
            break;
    }
    
    _previous_state = _state;
}
void PWMOutput::setup() {
    switch(_address.device) {
        case IODevice::CONTROLLER:
            pinMode(_address.pin, OUTPUT);
            break;
        case IODevice::MAIN_EXPANSION:
            // Setup for main expansion PWM
            main_pwm.setPin(_address.pin, 0); // Initialize the PWM channel to 0
            break;
        case IODevice::LED_EXPANSION:
            // Setup for LED expansion PWM
            led_pwm.setPin(_address.pin, 0); // Initialize the PWM channel to 0
            break;
        default:
            break;
    }
}


void MotorOutput::update() {
    // Update the PWM outputs based on the current speed and mode
    switch(_mode) {
        case Mode::BRAKE:
            if (_speed > 0) {
                _pwm1.setState(4095 - _speed);
                _pwm2.setState(4095);
            } else {
                _pwm1.setState(4095);
                _pwm2.setState(4095 + _speed);
            }
            break;
        case Mode::COAST:
            if (_speed > 0) {
                _pwm1.setState(_speed);
                _pwm2.setState(0);
            } else {
                _pwm1.setState(0);
                _pwm2.setState(-_speed);
            }
            break;
    }

    _pwm1.update();
    _pwm2.update();
}

void MotorOutput::setup() {
    _pwm1.setup();
    _pwm2.setup();
}

void MotorOutput::setSpeed(float speed) {
    if (speed < -1.0f) speed = -1.0f;
    if (speed > 1.0f) speed = 1.0f;

    this->_speed = static_cast<int16_t>(speed*4095.0f);
}

bool IOManager::setup() {
    if (hasDuplicateIOAddress() || hasInvalidIOAddress()) {
        Serial.println("IOManager setup failed due to duplicate or invalid IO addresses.");
        return false;
    }

    const bool main_pwm_ready = main_pwm.begin();
    const bool led_pwm_ready = led_pwm.begin();
    if (!main_pwm_ready) {
        Serial.println("IOManager setup failed due to main PWM initialization failure.");
    }
    if (!led_pwm_ready) {
        Serial.println("IOManager setup failed due to LED PWM initialization failure.");
    }
    if (!main_pwm_ready || !led_pwm_ready) {
        return false;
    }

    main_pwm.setPWMFreq(1000); // Set the frequency to 1000 Hz for the main PWM

    led_pwm.setPWMFreq(1000); // Set the frequency to 1000 Hz for the LED PWM

    for (auto& device : ioVariables) {
        if (device) {
            device->setup();
        }
    }

    return true;
}

void IOManager::loop() {
    for (auto& device : ioVariables) {
        if (device) {
            device->update();
        }
    }
}