#include "lcd/LcdUI.h"
#include <cstdio>

void LcdUI::begin() {
    _display.begin();
    _display.printLine(0, _title);
    redraw();
}

void LcdUI::poll() {
    int delta = _encoder.readDelta();
    if (delta != 0) {
        int v = _value + delta;
        if (v < _min) v = _min;
        if (v > _max) v = _max;
        if (v != _value) {
            _value = v;
            redraw();
        }
    }

    if (_buttonCb && _encoder.buttonPressed()) {
        _buttonCb();
    }
}

void LcdUI::setValue(int v) {
    if (v < _min) v = _min;
    if (v > _max) v = _max;
    if (v != _value) {
        _value = v;
        redraw();
    }
}

void LcdUI::setRange(int minValue, int maxValue) {
    _min = minValue;
    _max = maxValue;
    setValue(_value); // приведёт значение в новый диапазон, если надо
}

void LcdUI::setTitle(const char* title) {
    snprintf(_title, sizeof(_title), "%s", title);
    _display.printLine(0, _title);
}

void LcdUI::redraw() {
    char buf[17];
    snprintf(buf, sizeof(buf), "Target: %d C", _value);
    _display.printLine(1, buf);
    _lastDrawn = _value;
}
