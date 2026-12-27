#pragma once
#include <Arduino.h>

// Wi-Fi + NTP. Даёт текущее время (Unix, секунды UTC) и признак синхронизации.
class TimeSync {
public:
    void begin();
    void tick();                 // вызывать из loop() — держит Wi-Fi и reconnect

    uint32_t now() const { return _epoch; }
    bool     isSynced() const { return _synced; }

private:
    void connect();

    bool     _wifiStarted   = false;
    bool     _synced        = false;
    uint32_t _lastReconnect = 0;
    uint32_t _lastPoll      = 0;

    // кэш времени: NTP раздаёт его раз в минуту, между опросами доматываем millis()
    uint32_t _epoch       = 0;   // Unix-время на момент _epochMs
    uint32_t _epochMs     = 0;   // millis(), когда _epoch был зафиксирован

    static const char *WIFI_SSID;
    static const char *WIFI_PASS;
    static const char *NTP_1;
    static const char *NTP_2;
};
