#include "storage/Storage.h"
#include <LittleFS.h>
#include <ArduinoJson.h>

static const char* kPath = "/incubator.json";
/*
При загрузке нужно получить последние сохраненные данные
открываем файл, получаем  JsonDocument doc, из него получаем необходимые данные и сохраняем в StoredState
*/
bool Storage::begin(StoredState& out) {
    if (!LittleFS.begin()) {
        LittleFS.format(); // первая загрузка: файловая система пустая
    }
    File f = LittleFS.open(kPath, "r");
    if (!f) return false;

    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, f);
    f.close();
    if (err) return false;

    out.mode       = (IncubMode)doc["mode"].as<uint8_t>();
    out.manTemp    = doc["manTemp"]   | out.manTemp;
    out.manHum     = doc["manHum"]    | out.manHum;
    out.turnH      = doc["turnH"]     | out.turnH;
    out.cooling    = doc["cooling"]   | out.cooling;
    out.tempCorr   = doc["tempCorr"]  | out.tempCorr;
    out.startEpoch = doc["startEpoch"]| out.startEpoch;
    return true;
}
// сохранение в параметрах получаем StoredState и сохраняем в переменную объекта и поднимем флаг что были изменения
void Storage::scheduleSave(const StoredState& s) {
    _staged = s;
    _dirty = true;
}

// в loop опрашиваем и если прошло установленное время то сохраняем 
void Storage::tick() {
    if (_dirty && millis() - _lastSaveMs > SAVE_PERIOD_MS) {
        doSave();
    }
}

void Storage::doSave() {
    _dirty = false;
    _lastSaveMs = millis();

    JsonDocument doc;
    doc["mode"]       = (uint8_t)_staged.mode;
    doc["manTemp"]    = _staged.manTemp;
    doc["manHum"]     = _staged.manHum;
    doc["turnH"]      = _staged.turnH;
    doc["cooling"]    = _staged.cooling;
    doc["tempCorr"]   = _staged.tempCorr;
    doc["startEpoch"] = _staged.startEpoch;

    File f = LittleFS.open(kPath, "w");
    if (!f) return;
    serializeJson(doc, f);
    f.close();
}
