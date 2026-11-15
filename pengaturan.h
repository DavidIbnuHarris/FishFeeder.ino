// Direktori: pengaturan.h
#pragma once
#include <Arduino.h>
#include "config.h"

enum ModeStok : uint8_t { MODE_HITUNG = 0, MODE_SENSOR = 1 };

// Semua pengaturan ada di sini. Fitur baru = tambah field + 1 baris simpan/muat.
struct Pengaturan {
  int jumlahJadwal;
  int8_t jam[MAKS_JADWAL];
  int8_t menit[MAKS_JADWAL];
  unsigned long durasiBuka;    // ms katup terbuka (default 500)
  ModeStok modeStok;
  float jarakPenuh;            // cm, untuk mode sensor
  float jarakKosong;           // cm, untuk mode sensor
  float kapasitasGram;         // kapasitas wadah
  float lajuGramPerDetik;      // pakan keluar per detik katup terbuka
  float stokGram;              // perkiraan stok (mode hitung)
  String ownerChat;            // ID Owner Utama
  String daftarUser;           // ID User tambahan dipisah koma (disimpan di NVS)
};

extern Pengaturan cfg;

void pengaturanMuat();
void pengaturanSimpan();

// Fungsi Manajemen Multi-User Telegram
bool isUserTerdaftar(const String& chatId);
bool isOwnerUtama(const String& chatId);
bool tambahUserTelegram(String chatId);
bool hapusUserTelegram(String chatId);
String getDaftarUserTelegram();