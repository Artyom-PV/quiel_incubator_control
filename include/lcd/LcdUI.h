#pragma once
#include "display/DisplayDevice.h"
#include "encoder/EncoderInput.h"

class LcdUI {
public:
    LcdUI(DisplayDevice& display, EncoderInput& encoder)
        : _display(display), _encoder(encoder) {}

    void begin();
    // Вызывать из loop(): читает энкодер, меняет значение, перерисовывает
    void poll();
    // Реакция на кнопку энкодера (например, вход в меню)
    void onButton(void (*callback)()) { _buttonCb = callback; }

    int  value() const { return _value; }
    void setValue(int v);
    void setRange(int minValue, int maxValue);
    void setTitle(const char* title);

private:
    void redraw();

    DisplayDevice& _display;
    EncoderInput&  _encoder;

    int  _value = 30;
    int  _min = 20;
    int  _max = 42;
    int  _lastDrawn = -32768; // заведомо «не рисовалось»
    char _title[17] = "Inkubator v1";
    void (*_buttonCb)() = nullptr;
};
