#include "menu/Menu.h"
#include <cstdio>

void Menu::begin()
{
    _displayDevice.begin();
    _dirty = true;
}

void Menu::poll()
{
    // cчитываем поворот энкодера
    int delta = _encoderInput.readDelta();
    // состояние кнопки: нажата или нет
    bool down = _encoderInput.buttonDown();
    // кнопка нажата и не была нажата ранее
    if (down && !_wasDown)
    {
        // начало отчета как долго нажата кнопка
        _downMs = millis();
        // флаг долгого нажатия опущен
        _longFired = false;
        Serial.println("Poll: кнопка нажата");
    }

    // кнопка нажата и кнопка не было долго нажата и прошло время 800 мс долгого нажатия
    if (down && !_longFired && millis() - _downMs > 800)
    {
        // флаг долгого нажатия поднят (защита от повторного долгого нажатия)
        _longFired = true;

        Serial.println("Poll: кнопка долгое нажатие");
        // обрабатываем длиное нажатие
        handleLong();
    }

    // кнопка отпущена и была нажата ранее и не было длиного нажатия
    if (!down && _wasDown && !_longFired)
    {
        /* короткий клик
         изначально состояние было HOME, при первом клике меняем на состояние NAV
         второй клик состояние NAV, если курсор на позиции 6, вызываем колбэк функции и переходим в состояние HOME,
                                    если курсор на позиции 7 переходим в состояние HOME,
                                    в остальных случаях переходим в состояние EDIT
         следующий клик если находимся в состоянии  EDIT, переходим в состояние NAV
         и сообщаем что были изменения
        */

        Serial.println("Poll: кнопка короткое нажатие");

        switch (_state)
        {
        case State::HOME:
            _state = State::NAV;

            Serial.println("Poll: Статус HOME -> NAV");
            break;
        case State::NAV:
            Serial.println("Poll: текущее состояние NAV");
            Serial.printf("Poll: Позиция курсора -  %d -> ", _cursor);
            if (_cursor == 6)
            {
                Serial.printf("%d \n", _cursor);
                if (_turnNowCb)
                    _turnNowCb();
                _state = State::HOME;
                Serial.println("Poll: Статус NAV -> HOME");
            }
            else if (_cursor == 7)
            {
                Serial.printf("%d \n", _cursor);
                _state = State::HOME;
                Serial.println("Poll: Статус NAV -> HOME");
            }
            else
            {
                Serial.printf("%d \n", _cursor);
                _state = State::EDIT;
                Serial.println("Poll: Статус NAV -> EDIT");
            }
            break;
        case State::EDIT:
            _state = State::NAV;
            Serial.println("Poll: Статус EDIT -> NAV");
            break; // сохранить и выйти из правки
        }
        _dirty = true;
    }

    // флаг того что кнопка была нажата, ставим уровень кнопка нажата (true)
    _wasDown = down;

    // при повороте энкодера работаем с экранами
    if (delta != 0)
    {
        applyDelta(delta);
    }

    // если были изменения, перерисовываем экран
    if (_dirty)
    {
        draw();
    }
}

void Menu::handleLong()
{
    switch (_state)
    {
    case State::HOME:
        _state = State::NAV;
        Serial.println("Долгое нажатие - состояние HOME -> NAV");
        break;
    case State::NAV:
        _state = State::HOME;
        Serial.println("Долгое нажатие - состояние NAV -> HOME");
        break;
    case State::EDIT:
        _state = State::NAV;
        Serial.println("Долгое нажатие - состояние EDIT -> NAV");
        break; // отмена правки (значение не сохранено в applyDelta)
    }
    _dirty = true;
}

void Menu::applyDelta(int delta)
{
    Serial.printf("Был поворот %d\n", delta);
    _dirty = true;
    // по состоянию вывполняем следующие действия
    switch (_state)
    {
    case State::HOME:
        return; // на главном вращение не меняет ничего
    case State::NAV:
        // поворот вправо перемещаем курсор на одну позицию (если выходим за пределы ITEM_COUNT, возвращаемся на нулевую позицию)
        if (delta > 0)
            _cursor = (_cursor + 1) % ITEM_COUNT;
        else
            _cursor = (_cursor + ITEM_COUNT - 1) % ITEM_COUNT;
        Serial.printf("Переход на позицию %d\n", _cursor);
        return;
    case State::EDIT:
        switch (_cursor)
        {
        case 0:
            // меняем режим
            _mode = (_mode == IncubMode::AUTO) ? IncubMode::MANUAL_ON : IncubMode::AUTO;
            break;
        case 1:
            //  меняем день от 1 до DAYS /19
            _day = constrain(_day + (delta > 0 ? 1 : -1), 1, IncubationProfile::DAYS);
            break;
        case 2:
            // меняем температуру от 35 до 39,5
            _manTemp = constrain(_manTemp + (delta > 0 ? 1 : -1), 350, 395);
            break;
        case 3:
            // меняем влажность от 30 до 90
            _manHum = constrain(_manHum + (delta > 0 ? 1 : -1), 30, 90);
            break;
        case 4:
            // поворот выбираем через какое количество часов от 1 до 6
            _turnH = constrain(_turnH + (delta > 0 ? 1 : -1), 1, 6);
            break;
        case 5:
            // охлаждение от 0 до 4 минут
            _cooling = constrain(_cooling + (delta > 0 ? 1 : -1), 0, 4);
            break;
        }
        return;
    }
}

void Menu::draw()
{
    // изменения были прочитаны
    _dirty = false;
    // создаем два массива для дисплея первый для первого ряда, второй для второго ряда
    char l0[17], l1[17];

    /* в зависимости от состояния выводи разные экраны
     */
    switch (_state)
    {
    case State::HOME:
    {
        const char *m = (_mode == IncubMode::AUTO) ? "Auto" : "Manual";
        snprintf(l0, sizeof(l0), "Day %02u  %s", _day, m);
        // получение температуры, если находимся в режиме AUTO, берем значения температуры по дню инкубации из таблицы,
        // иначе берем значение температуры из меню
        float t = (_mode == IncubMode::AUTO) ? IncubationProfile::get(_day).temp : _manTemp / 10.0f;
        uint8_t h = (_mode == IncubMode::AUTO) ? IncubationProfile::get(_day).humidity : _manHum;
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
    {
        switch (_cursor)
        {
        case 0:
            snprintf(l0, sizeof(l0), "*Mode");
            snprintf(l1, sizeof(l1), (_mode == IncubMode::AUTO) ? "Auto" : "Manual");
            break;
        case 1:
            snprintf(l0, sizeof(l0), "*Day");
            snprintf(l1, sizeof(l1), "%u", _day);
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
    }
    _displayDevice.printLine(0, l0);
    _displayDevice.printLine(1, l1);
}
