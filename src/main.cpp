#include <Arduino.h>
#include "display/DisplayDevice.h"
#include "encoder/EncoderInput.h"
#include "lcd/LcdUI.h"

DisplayDevice display(0x27, 16, 2, 21, 22);
EncoderInput   encoder;
LcdUI          ui(display, encoder);

int targetTemp = 30;

void setup() {
    Serial.begin(115200);

    encoder.begin(32, 33, 25);

    ui.setRange(20, 42);
    ui.setValue(targetTemp);
    ui.onButton([]() {
        // сюда потом меню: долгое/короткое нажатие, переключение экранов
        Serial.println("Encoder button pressed");
    });
    ui.begin();
}

void loop() {
    ui.poll();
    targetTemp = ui.value();

    static int lastSent = -1;          
    if (targetTemp != lastSent) {
        lastSent = targetTemp;
        Serial.printf("Target: %d\n", targetTemp);
        // сюда же — отправку в WebUI/сохранение, если нужно
    }
}
