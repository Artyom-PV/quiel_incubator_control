#pragma once
#include <Arduino.h>

struct DayProfile {
    float   temp;        // целевая температура
    uint8_t humidity;    // % влажности
    bool    autoTurn;    // автоповорот включен
    uint8_t coolingTimes;// проветриваний в день (по 5 мин)
};

class IncubationProfile {
public:
    static const uint8_t DAYS = 19;
    static DayProfile get(uint8_t day) {
        if (day < 1 || day > DAYS) day = 1;
        return table[day - 1];
    }
private:
    static const DayProfile table[DAYS];
};
