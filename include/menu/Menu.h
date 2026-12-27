#pragma once
#include "display/DisplayDevice.h"
#include "encoder/EncoderInput.h"
#include "incubationProfile/IncubationProfile.h"

// Режим инкубации (совместимо с вашим DeviceMode)
enum class IncubMode : uint8_t { AUTO = 0, MANUAL_ON = 1, MANUAL_OFF = 2 };

class Menu {
public:
    Menu(DisplayDevice& d, EncoderInput& e) : _displayDevice(d), _encoderInput(e) {}

    void begin();
    void poll();

    // Данные с датчиков для главного экрана
    void setCurrent(float tempC, float hum) { _curTemp = tempC; _curHum = hum; _dirty = true; }

    // Действия наружу
    void onTurnNow(void (*cb)()) { _turnNowCb = cb; }
    void onSaved(void (*cb)())   { _onSavedCb = cb; }

    // Поставщик и установщик дня инкубации (источник истины — IncubationState)
    void setDayProvider(uint8_t (*provider)()) { _dayProvider = provider; }
    void setDaySetter(void (*setter)(uint8_t)) { _daySetter = setter; }

    // Восстановление настроек из хранилища
    void loadFrom(IncubMode mode, int16_t manTemp, uint8_t manHum,
                  uint8_t turnH, uint8_t cooling) {
        _mode = mode; _manTemp = manTemp; _manHum = manHum;
        _turnH = turnH; _cooling = cooling;
        _dirty = true;
    }

    // Настройки — читает логика управления
    IncubMode mode() const          { return _mode; }
    uint8_t   day() const           { return _dayProvider ? _dayProvider() : 1; }
    float     manualTemp() const    { return _manTemp / 10.0f; } // хранится x10
    uint8_t   manualHum() const     { return _manHum; }
    uint8_t   turnIntervalH() const { return _turnH; }
    uint8_t   coolingCount() const  { return _cooling; }

private:
    enum class State : uint8_t { HOME, NAV, EDIT };
    static constexpr uint8_t ITEM_COUNT = 8;
    // 0 Mode, 1 Day, 2 Temp, 3 Hum, 4 Rotate h, 5 Airing, 6 Rotate now, 7 Exit

    void handleLong();
    void applyDelta(int delta);
    void handleClick();   // короткий клик — вызывается из poll() на отпускании
    void draw();
    void requestSave();   // scheduleSave через колбэк, не чаще кулдауна

    DisplayDevice& _displayDevice;
    EncoderInput&  _encoderInput;

    State    _state  = State::HOME;
    uint8_t  _cursor = 0;

    IncubMode _mode    = IncubMode::AUTO;
    int16_t   _manTemp = 375;   // 37.5 °C * 10
    uint8_t   _manHum  = 55;
    uint8_t   _turnH   = 1;
    uint8_t   _cooling = 1;

    float   _curTemp = 0;
    uint8_t _curHum  = 0;
    bool    _dirty   = true;

    // Кнопка: детектирование фронтов, клик и долгое нажатие
    bool     _wasDown   = false;
    bool     _longFired = true;
    uint32_t _downMs    = 0;

    // Колбэки наружу
    void (*_turnNowCb)()       = nullptr;
    void (*_onSavedCb)()       = nullptr;
    uint8_t (*_dayProvider)()  = nullptr;
    void   (*_daySetter)(uint8_t) = nullptr;

    // Кулдаун сохранения: правки значения сыплются быстро, писать часто нельзя
    uint32_t _lastSaveRequestMs = 0;
    static constexpr uint32_t SAVE_COOLDOWN_MS = 5000;
};
