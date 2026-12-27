#pragma once
#include <Arduino.h>
#include "menu/Menu.h"

struct StoredState {
    IncubMode   mode       = IncubMode::AUTO;
    int16_t     manTemp    = 375;   // x10
    uint8_t     manHum     = 55;
    uint8_t     turnH      = 1;
    uint8_t     cooling    = 1;
    float       tempCorr   = 0.0f;  // коррекция уставки из прошлого шага, если добавите
    // Дата закладки: epoch-секунды (UTC). 0 = «не задана»
    uint32_t    startEpoch = 0;
};