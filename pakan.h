// Direktori: pakan.h
#pragma once
#include <Arduino.h>

void pakanMulai();
bool pakanBeri(const String &sumber);
void pakanUpdate();
bool pakanKatupTerbuka();
String pakanWaktuTerakhir();
String pakanSumberTerakhir();