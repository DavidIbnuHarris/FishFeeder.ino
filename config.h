// Direktori: config.h
#pragma once
#include <Arduino.h>

// ---------- Pin ----------
const int PIN_SERVO = 15;
const int PIN_TRIG  = 5;
const int PIN_ECHO  = 18;
const int PIN_SDA   = 21;
const int PIN_SCL   = 22;

// ---------- Servo 180 derajat (SG90) ----------
// Kalibrasi sesuai posisi katup di alat:
const int POSISI_TUTUP = 0;            // sudut saat katup menutup
const int POSISI_BUKA  = 90;           // sudut saat katup membuka (coba 60-120)
const int SERVO_WAKTU_GERAK_MS = 500;  // waktu tunggu servo sampai posisi

// ---------- Jadwal & stok ----------
const int MAKS_JADWAL = 6;
const int TOLERANSI_MENIT = 30;
const float STOK_RENDAH_PERSEN = 20.0;

// ---------- Waktu & timing ----------
const long GMT_OFFSET_SEC = 7 * 3600;           // WIB (Perbaikan penulisan perkalian)
const unsigned long BOT_MTBS = 2000;
const unsigned long CEK_STOK_MS = 60000;
const unsigned long JEDA_BACA_SENSOR_MS = 4000; // tunggu pakan "tenang" sebelum baca sensor