// Direktori: pakan.cpp
#include "pakan.h"
#include "config.h"
#include "pengaturan.h"
#include "waktu.h"
#include "stok.h"
#include <ESP32Servo.h>

static Servo servoPakan;

enum StatePakan : uint8_t {
  PAKAN_IDLE = 0,
  PAKAN_MEMBUKA,
  PAKAN_MENUTUP_DETACH
};

static StatePakan stateSekarang = PAKAN_IDLE;
static unsigned long waktuMulaiServo = 0;
static String waktuTerakhir = "-";
static String sumberTerakhir = "-";

void pakanMulai() {
  servoPakan.attach(PIN_SERVO);
  servoPakan.write(POSISI_TUTUP);
  delay(300);
  servoPakan.detach();
}

bool pakanBeri(const String &sumber) {
  if (stateSekarang != PAKAN_IDLE) return false;

  servoPakan.attach(PIN_SERVO);
  servoPakan.write(POSISI_BUKA);
  waktuMulaiServo = millis();
  stateSekarang = PAKAN_MEMBUKA;

  sumberTerakhir = sumber;
  waktuTerakhir = formatWaktu(waktuSekarang());

  // Gunakan fungsi resmi dari stok.h agar sinkron di kedua mode (Hitung & Sensor)
  stokCatatPemberian(cfg.durasiBuka);

  return true;
}

void pakanUpdate() {
  if (stateSekarang == PAKAN_IDLE) return;

  unsigned long sekarang = millis();

  if (stateSekarang == PAKAN_MEMBUKA) {
    if (sekarang - waktuMulaiServo >= cfg.durasiBuka) {
      servoPakan.write(POSISI_TUTUP);
      waktuMulaiServo = sekarang;
      stateSekarang = PAKAN_MENUTUP_DETACH;
    }
  } 
  else if (stateSekarang == PAKAN_MENUTUP_DETACH) {
    if (sekarang - waktuMulaiServo >= 250) {
      servoPakan.detach();
      stateSekarang = PAKAN_IDLE;
    }
  }
}

bool pakanKatupTerbuka() {
  return stateSekarang != PAKAN_IDLE;
}

String pakanWaktuTerakhir() {
  return waktuTerakhir;
}

String pakanSumberTerakhir() {
  return sumberTerakhir;
}