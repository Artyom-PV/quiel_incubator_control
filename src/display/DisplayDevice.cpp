#include "display/DisplayDevice.h"
#include <cstdio>

void DisplayDevice::begin() {
    _lcd.init(_sda, _scl); // кастомные SDA/SCL — фишка форка iakop
    _lcd.backlight();
    clear();
}

void DisplayDevice::clear() {
    _lcd.clear();
}

void DisplayDevice::printLine(uint8_t row, const char* text) {
    char buf[17];
    snprintf(buf, sizeof(buf), "%-16s", text); // паддинг под 16 символов
    _lcd.setCursor(0, row);
    _lcd.print(buf);
}
