#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <ESP32Encoder.h>

LiquidCrystal_I2C lcd(0x27, 16, 2); // или 0x3F — если пустой экран, просканируйте шину
ESP32Encoder encoder;

const int PIN_CLK = 32;
const int PIN_DT  = 33;
const int PIN_SW  = 25;
const int SDA_PIN = 21;
const int SCL_PIN = 22;

int targetTemp = 30;

void setup() {
  Serial.begin(115200);

  lcd.init(SDA_PIN, SCL_PIN); // фишка iakop-форка: можно задать свои SDA/SCL
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Inkubator v1");

  // В новых версиях enum стал enum class — члены в нижнем регистре
  ESP32Encoder::useInternalWeakPullResistors = puType::up;
  encoder.attachHalfQuad(PIN_CLK, PIN_DT);
  encoder.setCount(0);
  encoder.setFilter(1023); // аппаратный антидребезг — важно для дешёвых KY-040

  pinMode(PIN_SW, INPUT_PULLUP);
}

void loop() {
  int32_t count = encoder.getCount();
  targetTemp = constrain(30 + count, 20, 42);

  static int lastShown = -999;
  if (targetTemp != lastShown) {
    lastShown = targetTemp;
    char buf[17];
    snprintf(buf, sizeof(buf), "Target: %d C      ", targetTemp);
    lcd.setCursor(0, 1);
    lcd.print(buf);
  }

  if (digitalRead(PIN_SW) == LOW) {
    // нажатие кнопки энкодера — например, вход в меню
  }
}
