#pragma once
#include <Arduino.h>
#include "storage/StoredState.h"

class Storage {
public:
    // true, если на диске нашлись корректные данные
    bool begin(StoredState& out);
    // Отложенная запись: реальные I2C/флеш-операции тяжёлые,
    // поэтому сохраняем не чаще раза в SAVE_PERIOD_MS
    void scheduleSave(const StoredState& s);
    void tick(); // вызывать из loop()

private:
    void doSave();
    StoredState _staged;
    uint32_t _lastSaveMs = 0;
    bool _dirty = false;
    static constexpr uint32_t SAVE_PERIOD_MS = 5000;
};