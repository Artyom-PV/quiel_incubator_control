#include "encoder/EncoderInput.h"
#include <Arduino.h>

void EncoderInput::begin(uint8_t clk, uint8_t dt, uint8_t sw) {
    _swPin = sw;
    ESP32Encoder::useInternalWeakPullResistors = puType::up;
    _enc.attachHalfQuad(clk, dt);
    _enc.clearCount();
    _enc.setFilter(1023); // аппаратный антидребезг PCNT для KY-040

    pinMode(_swPin, INPUT_PULLUP);
    _lastSw = digitalRead(_swPin);
}

int32_t EncoderInput::readDelta() {
    int32_t raw = _enc.getCount();
    int32_t delta = raw - _lastRaw;
    _lastRaw = raw;
    return delta;
}

bool EncoderInput::buttonPressed() {
    bool now = digitalRead(_swPin);
    bool pressed = (_lastSw && !now); // фронт HIGH -> LOW
    _lastSw = now;
    return pressed;
}
