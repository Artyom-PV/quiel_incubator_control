#include <Arduino.h>
#include "display/DisplayDevice.h"
#include "encoder/EncoderInput.h"
#include "menu/Menu.h"

DisplayDevice display(0x27, 16, 2, 21, 22);
EncoderInput encoder;
Menu menu(display, encoder);

void setup()
{
  Serial.begin(115200);

  encoder.begin(32, 33, 25);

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
  float targetHum  = (menu.mode() == IncubMode::AUTO) ? dayProfile.humidity : menu.manualHum();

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
