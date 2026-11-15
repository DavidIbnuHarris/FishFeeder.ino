#pragma once
#include <Arduino.h>
#include <RTClib.h>

void waktuMulai();
void waktuSinkron();
DateTime waktuSekarang();
int menitHariIni();                       // 0..1439
String jamStr(int jam, int menit);        // "07:05"
String formatWaktu(const DateTime &t);    // "20/10/2026 07:05"