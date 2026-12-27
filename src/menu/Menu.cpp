#include "menu/Menu.h"
#include <cstdio>

void Menu::begin()
{
    _displayDevice.begin();
    _dirty = true;
}

void Menu::poll()
{
    // --- вращение энкодера ---
    int delta = _encoderInput.readDelta();

    // --- кнопка: фронты, клик и долгое нажатие ---
    bool down = _encoderInput.buttonDown();

    // фронт нажатия: фиксируем время начала
    if (down && !_wasDown)
    {
        _downMs = millis();
        _longFired = false;
    }

    // долгое нажатие: зажата дольше 800 мс, срабатывает один раз
    if (down && !_longFired && millis() - _downMs > 800)
    {
        _longFired = true;
        handleLong();
    }

    // срез: отпущена без долгого нажатия — это короткий клик
    if (!down && _wasDown && !_longFired)
    {
        handleClick();
    }

    // память о состоянии кнопки — один раз, в конце обработки
    _wasDown = down;

    // один щелчок энкодера = 2 полу-шага PCNT (attachHalfQuad)
    if (delta != 0)
    {
        applyDelta(delta / 2);
    }

    // перерисовка только при изменениях
    if (_dirty)
    {
        draw();
    }
}

void Menu::handleClick()
{
    switch (_state)
    {
    case State::HOME:
        _state = State::NAV;
        break;

    case State::NAV:
        if (_cursor == 6) // «Rotate now» — действие, не правка
        {
            if (_turnNowCb) _turnNowCb();
            _state = State::HOME;
        }
        else if (_cursor == 7) // «Exit»
        {
            _state = State::HOME;
        }
        else
        {
            _state = State::EDIT;
        }
        break;

    case State::EDIT: // сохранить и вернуться к списку
        _state = State::NAV;
        requestSave();
        break;
    }
    _dirty = true;
}

void Menu::handleLong()
{
    switch (_state)
    {
    case State::HOME: _state = State::NAV;  break;
    case State::NAV:  _state = State::HOME; break;
    case State::EDIT: _state = State::NAV;  break; // отмена правки (сохранение не вызывается)
    }
    _dirty = true;
}

void Menu::requestSave()
{
    // кулдаун: частые правки не должны бомбить флеш;
    // Storage::tick() всё равно ждёт своего периода, а тут режем частоту вызовов
    if (_onSavedCb && millis() - _lastSaveRequestMs > SAVE_COOLDOWN_MS)
    {
        _lastSaveRequestMs = millis();
        _onSavedCb();
    }
}

void Menu::applyDelta(int delta)
{
    _dirty = true;

    switch (_state)
    {
    case State::HOME:
        return; // на главном вращение ничего не меняет

    case State::NAV:
        // работает и для +1, и для -1 без ветвления
        _cursor = (_cursor + delta + ITEM_COUNT) % ITEM_COUNT;
        return;

    case State::EDIT:
    {
        int dir = (delta > 0) ? 1 : -1;
        switch (_cursor)
        {
        case 0: // режим
            _mode = (_mode == IncubMode::AUTO) ? IncubMode::MANUAL_ON : IncubMode::AUTO;
            break;
        case 1: // день 1..19 — через IncubationState
            if (_daySetter) _daySetter(constrain(day() + dir, 1, IncubationProfile::DAYS));
            break;
        case 2: // температура 35.0..39.5, шаг 0.1 (хранится x10)
            _manTemp = constrain(_manTemp + dir, 350, 395);
            break;
        case 3: // влажность 30..90
            _manHum = constrain(_manHum + dir, 30, 90);
            break;
        case 4: // интервал поворота 1..6 ч
            _turnH = constrain(_turnH + dir, 1, 6);
            break;
        case 5: // проветриваний в день 0..4
            _cooling = constrain(_cooling + dir, 0, 4);
            break;
        }
        return;
    }
    }
}

void Menu::draw()
{
    _dirty = false;
    char l0[17], l1[17];

    switch (_state)
    {
    case State::HOME:
    {
        const uint8_t day = this->day(); // из IncubationState через колбэк
        const char *m = (_mode == IncubMode::AUTO) ? "Auto" : "Manual";
        snprintf(l0, sizeof(l0), "Day %02u  %s", day, m);

        const DayProfile &p = IncubationProfile::get(day);
        float t = (_mode == IncubMode::AUTO) ? p.temp : _manTemp / 10.0f;
        uint8_t h = (_mode == IncubMode::AUTO) ? p.humidity : _manHum;
        snprintf(l1, sizeof(l1), "set %4.1fC  %3u%%", t, h);
        break;
    }

    case State::NAV:
    {
        static const char *names[ITEM_COUNT] = {
            "Mode", "Day", "Temperature", "Humidity",
            "Rotate t/h", "Airing", "Rotate", "Exit"};
        snprintf(l0, sizeof(l0), ">%s", names[_cursor]);
        snprintf(l1, sizeof(l1), "press => set");
        break;
    }

    case State::EDIT:
        switch (_cursor)
        {
        case 0:
            snprintf(l0, sizeof(l0), "*Mode");
            snprintf(l1, sizeof(l1), (_mode == IncubMode::AUTO) ? "Auto" : "Manual");
            break;
        case 1:
            snprintf(l0, sizeof(l0), "*Day");
            snprintf(l1, sizeof(l1), "%u", day());
            break;
        case 2:
            snprintf(l0, sizeof(l0), "*Temperature");
            snprintf(l1, sizeof(l1), "%d.%d C", _manTemp / 10, _manTemp % 10);
            break;
        case 3:
            snprintf(l0, sizeof(l0), "*Humidity");
            snprintf(l1, sizeof(l1), "%u %%", _manHum);
            break;
        case 4:
            snprintf(l0, sizeof(l0), "*Rotate t/h");
            snprintf(l1, sizeof(l1), "each %u hour(s)", _turnH);
            break;
        case 5:
            snprintf(l0, sizeof(l0), "*Airing");
            snprintf(l1, sizeof(l1), "%u x 5 min/day", _cooling);
            break;
        default:
            l0[0] = l1[0] = 0;
            break;
        }
        break;
    }

    _displayDevice.printLine(0, l0);
    _displayDevice.printLine(1, l1);
}