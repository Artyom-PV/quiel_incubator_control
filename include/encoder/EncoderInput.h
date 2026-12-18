#pragma once
#include <Arduino.h>
#include <ESP32Encoder.h>

class EncoderInput {
public:
    void begin(uint8_t clk, uint8_t dt, uint8_t sw);
    // Дельта щелчков с момента последнего чтения (полу-шаги PCNT)
    int32_t readDelta();
    // true — ровно один раз на нажатие (с антидребезгом по фронту)
    bool buttonPressed();
    bool buttonDown() const { return digitalRead(_swPin) == LOW; }

private:
    ESP32Encoder _enc;
    uint8_t _swPin = 0;
    int32_t _lastRaw = 0;
    bool _lastSw = true;
};
