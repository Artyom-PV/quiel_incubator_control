#include "incubationProfile/IncubationProfile.h"

// День: T, влажность, автоповорот, проветриваний/день (Таблица 6)
const DayProfile IncubationProfile::table[IncubationProfile::DAYS] = {
    {37.8, 60, true,  0}, // 1
    {37.7, 55, true,  0},
    {37.6, 55, true,  0},
    {37.6, 55, true,  0},
    {37.6, 55, true,  0},
    {37.6, 55, true,  0},
    {37.6, 55, true,  0},
    {37.6, 55, true,  1}, // 8 — начинаются проветривания
    {37.6, 55, true,  1},
    {37.5, 50, true,  1},
    {37.5, 50, true,  1},
    {37.5, 50, true,  1},
    {37.5, 50, true,  2}, // 13 — по 2 раза
    {37.5, 50, true,  2},
    {37.4, 50, true,  2},
    {37.4, 65, false, 0}, // 16 — выводной: поворот выкл
    {37.3, 80, false, 0},
    {37.2, 80, false, 0},
    {37.2, 65, false, 0}, // 19
};
