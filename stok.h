#pragma once
#include <Arduino.h>
#include "pengaturan.h"

void stokMulai();
void stokUpdate();                              // cek stok rendah berkala
void stokCatatPemberian(unsigned long durasiMs);
unsigned long stokJedaBaca();
float stokPersen();                             // -1 jika tidak terbaca
String stokRingkas();                           // "🥣 Sisa pakan: 72% (360 g)"
String stokDetail();                            // untuk /stok
void stokIsiUlang();
String stokKalibrasi(bool penuh);               // mode sensor
String stokSetMode(ModeStok mode);
String stokSetKapasitas(float gram);
String stokSetLaju(float gramPerDetik);