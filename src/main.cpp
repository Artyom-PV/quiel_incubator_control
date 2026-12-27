#include <Arduino.h>
#include "display/DisplayDevice.h"
#include "encoder/EncoderInput.h"
#include "storage/Storage.h"
#include "storage/StoredState.h"
#include "menu/Menu.h"
#include "incubationProfile/IncubationState.h"
#include "system/TimeSync.h"      // ваш NTP-класс: begin(), tick(), now(), isSynced()


DisplayDevice display(0x27, 16, 2, 21, 22);
EncoderInput encoder;
Menu menu(display, encoder);

Storage         storage;
StoredState     state;      // настройки + startEpoch (дата закладки)
IncubationState incubation;
TimeSync        timeKeeper;

// ---------- Колбэки дня: источник истины — IncubationState ----------
uint8_t dayProvider() { return incubation.day(); }
void daySetter(uint8_t d)
{
  incubation.setDay(d, timeKeeper.now(), timeKeeper.isSynced());
}

void setup()
{
  Serial.begin(115200);

  encoder.begin(32, 33, 25);

  menu.setDayProvider(dayProvider);
  menu.setDaySetter(daySetter);
  menu.onSaved([]()
               { storage.scheduleSave(state); });
  menu.loadFrom(state.mode, state.manTemp, state.manHum, state.turnH, state.cooling);

  menu.onTurnNow([]() { /* дёрнуть реле поворота */ });
  menu.begin();
}

void loop()
{
  menu.poll();

  // TODO: реальные показания с датчиков (DHT и т.п.)
  float currentTemp = 22.0f;
  float currentHumidity = 50.0f;
  menu.setCurrent(currentTemp, currentHumidity);

  DayProfile dayProfile = IncubationProfile::get(menu.day());

  // Целевые параметры: в Авто — по таблице, в ручном — из меню
  float targetTemp = (menu.mode() == IncubMode::AUTO) ? dayProfile.temp : menu.manualTemp();
  float targetHum = (menu.mode() == IncubMode::AUTO) ? dayProfile.humidity : menu.manualHum();

  // Автоповорот: только в Авто и если день разрешает
  static uint32_t lastTurn = 0;
  if (menu.mode() == IncubMode::AUTO && dayProfile.autoTurn &&
      millis() - lastTurn > menu.turnIntervalH() * 3600000UL)
  {
    lastTurn = millis();
    // TODO: включить мотор поворота (не delay! — флаг + millis в loop)
  }

  // TODO: heater.setTarget(targetT) — через ваш Heater/DeviceMode
  // TODO: управление увлажнителем по targetHum
}
