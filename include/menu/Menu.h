#pragma once
#include "display/DisplayDevice.h"
#include "encoder/EncoderInput.h"
#include "incubationProfile/IncubationProfile.h"

// Совместимо с вашим DeviceMode из проекта
enum class IncubMode : uint8_t { AUTO = 0, MANUAL_ON = 1, MANUAL_OFF = 2 };

class Menu {
public:
    Menu(DisplayDevice& d, EncoderInput& e) : _displayDevice(d), _encoderInput(e) {}

    void begin();
    void poll();

    // Данные с датчиков для главного экрана
    void setCurrent(float tempC, uint8_t hum) { _curTemp = tempC; _curHum = hum; _dirty = true; }

    // Действия наружу
    void onTurnNow(void (*cb)()) { _turnNowCb = cb; }

    // Настройки — читает логика управления
    IncubMode mode() const         { return _mode; }
    uint8_t   day() const          { return _day; }
    float     manualTemp() const   { return _manTemp / 10.0f; } // хранится x10
    uint8_t   manualHum() const    { return _manHum; }
    uint8_t   turnIntervalH() const{ return _turnH; }
    uint8_t   coolingCount() const { return _cooling; }

private:
    enum class State : uint8_t { HOME, NAV, EDIT };
    static constexpr uint8_t ITEM_COUNT = 8;
    // 0 Режим, 1 День, 2 Т(руч), 3 Вл(руч), 4 Поворот ч, 5 Проветр., 6 Повернуть сейчас, 7 Выход

    // void handleClick();
    void handleLong();
    void applyDelta(int delta);
    void draw();

    DisplayDevice& _displayDevice;
    EncoderInput&  _encoderInput;

    State    _state = State::HOME;
    uint8_t  _cursor = 0;

    IncubMode _mode = IncubMode::AUTO;
    uint8_t   _day = 1;
    int16_t   _manTemp = 375;   // 37.5 * 10
    uint8_t   _manHum = 55;
    uint8_t   _turnH = 1;
    uint8_t   _cooling = 1;

    float   _curTemp = 0;
    uint8_t _curHum = 0;
    bool    _dirty = true;

    // обработка кнопки
    bool _wasDown = false;
    bool _longFired = true;
    uint32_t _downMs = 0;

    void (*_turnNowCb)() = nullptr;
};
