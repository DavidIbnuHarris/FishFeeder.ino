#pragma once
#include <Arduino.h>

void jadwalMulai();
void jadwalUpdate();
void jadwalTandaiAktif();                // dipanggil saat ada pemberian pakan
void jadwalReset(bool tandaiLewat);
bool jadwalSlotSudah(int i);
String jadwalTambah(int jam, int menit); // mengembalikan pesan hasil
String jadwalHapus(int idx);