#include <Arduino.h>
#include "display/DisplayDevice.h"
#include "encoder/EncoderInput.h"
#include "lcd/LcdUI.h"
#include "menu/Menu.h"

DisplayDevice display(0x27, 16, 2, 21, 22);
EncoderInput encoder;
LcdUI ui(display, encoder);
Menu menu(display, encoder);

int targetTemp = 30;

void setup()
{
  Serial.begin(115200);

  encoder.begin(32, 33, 25);
  menu.onTurnNow([]() { /* дёрнуть реле поворота */ });
  menu.begin();

  ui.setRange(20, 42);
  ui.setValue(targetTemp);
  ui.onButton([]()
              {
        // сюда потом меню: долгое/короткое нажатие, переключение экранов
        Serial.println("Encoder button pressed"); });
  ui.begin();
}

void loop()
{
  // опрашиваем объект menu, обрабатываем действия энкодера и вывод информации на дисплей
  menu.poll();

  // TODO получаем данные температуры и влажности от датчиков
  float currenTemp = 22, 0f;
  float currentHumidity = 50, 0f;
  // устанавливаем в меню полученные значения
  menu.setCurrent(currenTemp, currentHumidity);

  DayProfile dayProfile = IncubationProfile::get(menu.day());

  // Целевые параметры
  float targetTemp = (menu.mode() == IncubMode::AUTO) ? dayProfile.temp : menu.manualTemp();
  float hum = (menu.maodu() == IncubMode::AUTO) ? dayProfile.humidity : menu.manualHum();

  // Автоповорот: только в Авто и если день разрешает
  static uint32_t lastTurn = 0;
  // в режиме  AUTO и наступил день, когда поворот разрешен и прошло установленое время последнего поворота 
  if (menu.mode() == IncubMode::AUTO && dayProfile.autoTurn() &&
      millis() - lastTurn > menu.turnIntervalH() * 3600000UL)
  {
    lastTurn = millis();
    // TODO
    /* поворот */
  }
  // Нагрев — через ваш существующий Heater/DeviceMode, targetT → heater.setTarget(targetT);
  
  ui.poll();
  targetTemp = ui.value();

  static int lastSent = -1;
  if (targetTemp != lastSent)
  {
    lastSent = targetTemp;
    Serial.printf("Target: %d\n", targetTemp);
    // сюда же — отправку в WebUI/сохранение, если нужно
  }
}
