// Direktori: FishFeeder.ino
#include "config.h"
#include "pengaturan.h"
#include "waktu.h"
#include "jaringan.h"
#include "pakan.h"
#include "stok.h"
#include "jadwal.h"
#include "telegram.h"

void setup() {
  Serial.begin(115200);
  Serial.print("[BOOT] Reset reason: ");
  Serial.println((int)esp_reset_reason());

  pengaturanMuat();
  pakanMulai();
  stokMulai();
  waktuMulai();
  tgMulai();
  jaringanMulai();

  if (jaringanTerhubung()) {
    waktuSinkron();
    tgKirimPemilik("🔌 Feeder menyala dan terhubung.");
  }

  jadwalMulai();
  Serial.println("Sistem Siap.");
}

void loop() {
  // 1. Prioritas Utama: State machine servo (presisi milidetik)
  pakanUpdate();

  // 2. Pengecekan jadwal tetap berjalan (wajib memakai jadwal.cpp versi non-blocking)
  jadwalUpdate();

  // 3. Sensor, jaringan, dan Telegram ditahan saat katup terbuka agar tidak blocking & mencegah drop tegangan
  if (!pakanKatupTerbuka()) {
    stokUpdate();
    jaringanUpdate();

    if (jaringanTerhubung()) {
      tgUpdate();
    }
  }
}