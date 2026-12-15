#pragma once
#include <LiquidCrystal_I2C.h>

class DisplayDevice {
public:
    DisplayDevice(uint8_t addr, uint8_t cols, uint8_t rows, int sda, int scl)
        : _lcd(addr, cols, rows), _cols(cols), _sda(sda), _scl(scl) {}

    void begin();
    void clear();
    // Печатает строку в строку row, дополняя пробелами до ширины экрана,
    // чтобы не оставлять «хвосты» от предыдущего текста
    void printLine(uint8_t row, const char* text);

private:
    LiquidCrystal_I2C _lcd;
    uint8_t _cols;
    int _sda, _scl;
};
