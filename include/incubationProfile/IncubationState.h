#pragma once
#include <Arduino.h>
#include "storage/Storage.h"
#include "IncubationProfile.h"
/**
 * Storage — startEpoch лежит в общем JSON рядом с настройками режима и уставками. 
 * Пишется через отложенный scheduleSave() (не чаще раза в 5 с), чтобы не изнашивать флеш.
 * Menu — не хранит день сам, а получает его через колбэки dayProvider/daySetter. 
 * Пункт «День» в меню меняет день через daySetter() → IncubationState::setDay() → запись на диск. 
 * Один источник истины — объект IncubationState, все остальные только читают.
 * TimeSync (ваш NTP-класс) — поставщик двух вещей: now() (epoch-секунды) и isSynced(). 
 * Ничего больше не знает об инкубации — разделение ролей сохранено.
 * IncubationProfile — получает от IncubationState только номер дня
 *  и отдаёт по нему температуру, влажность, автоповорот и проветривания из таблицы 6.
 * Сценарий после сбоя питания: ESP32 загружается, Storage::begin() читает JSON с startEpoch, 
 * NTP подключается — и день вычисляется тем же выражением, что и до сбоя. Пока NTP не ответил, 
 * день считается по millis() от загрузки (грубо), потом «доскакивает» до правильного. 
 * Вот этот скачок на экране — нормальное поведение, о котором я упоминал раньше.
 */
// Держит «день инкубации» и синхронизирует его с реальными сутками
class IncubationState {
public:
    // timeKeeper — ваш NTP-класс: должен уметь now() -> uint32_t epoch-секунд
    // и isSynced() -> bool
    void begin(Storage& storage, StoredState& st) {
        _st = &st;
        _storage = &storage;
        _bootEpochFallback = 0;
    }

    // Вызывать периодически из loop()
    void tick(uint32_t nowEpoch, bool ntpSynced) {
        if (ntpSynced && _st->startEpoch != 0) return; // день считается от даты закладки

        // Нет NTP / нет даты закладки — считаем по millis (день = 24 ч работы)
        if (_st->startEpoch == 0) {
            if (_bootEpochFallback == 0) _bootEpochFallback = millis();
            uint32_t elapsedMs = millis() - _bootEpochFallback;
            _day = elapsedMs / 86400000UL + 1;
        } else {
            _day = (nowEpoch - _st->startEpoch) / 86400UL + 1;
            if (_day < 1) _day = 1;
            if (_day > IncubationProfile::DAYS) _day = IncubationProfile::DAYS;
        }
    }

    uint8_t day() const { return _day; }

    // Пользователь вручную выставил день (из меню)
    void setDay(uint8_t d, uint32_t nowEpoch, bool ntpSynced) {
        if (d < 1) d = 1;
        if (ntpSynced) {
            // Прокручиваем дату закладки так, чтобы «сегодня» стал днём d
            uint32_t shift = (uint32_t)(d - 1) * 86400UL;
            _st->startEpoch = nowEpoch - shift;
            _storage->scheduleSave(*_st);
        }
        _bootEpochFallback = millis() - (uint32_t)(d - 1) * 86400000UL;
        _day = d;
    }

    void startIncubation(uint32_t nowEpoch, bool ntpSynced) {
        _day = 1;
        if (ntpSynced) {
            _st->startEpoch = nowEpoch;
            _storage->scheduleSave(*_st);
        } else {
            _bootEpochFallback = millis();
        }
    }

private:
    StoredState* _st = nullptr;
    Storage* _storage = nullptr;
    uint8_t  _day = 1;
    uint32_t _bootEpochFallback = 0;
};
