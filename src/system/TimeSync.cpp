#include "system/TimeSync.h"
#include <WiFi.h>
#include <time.h>
#include "secret.h"


const char *TimeSync::NTP_1     = "ru.pool.ntp.org";
const char *TimeSync::NTP_2     = "pool.ntp.org";

static const uint32_t RECONNECT_MS = 30000; // попытка переподключения раз в 30 с
static const uint32_t POLL_MS      = 60000; // сверка с NTP раз в минуту

void TimeSync::begin()
{
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASS);
    _wifiStarted = true;

    // Часовой пояс: UTC (таймзона нам не нужна — день считается в UTC)
    configTime(0, 0, NTP_1, NTP_2);

    Serial.println("TimeSync: WiFi connecting...");
}

void TimeSync::connect()
{
    if (WiFi.status() == WL_CONNECTED) return;
    if (millis() - _lastReconnect < RECONNECT_MS) return;
    _lastReconnect = millis();
    Serial.println("TimeSync: WiFi reconnecting...");
    WiFi.disconnect();
    WiFi.begin(WIFI_SSID, WIFI_PASS);
}

void TimeSync::tick()
{
    connect();

    // Опрос NTP не чаще раза в минуту — экономим радиотракт и сеть
    if (millis() - _lastPoll < POLL_MS) return;
    _lastPoll = millis();

    if (WiFi.status() != WL_CONNECTED) return;

    struct tm ti;
    if (!getLocalTime(&ti, 50)) {          // 50 мс таймаут — не подвешиваем loop()
        _synced = false;
        return;
    }

    _epoch   = (uint32_t)mktime(&ti);      // mktime здесь даёт UTC, т.к. TZ = UTC
    _epochMs = millis();
    _synced  = true;
}
