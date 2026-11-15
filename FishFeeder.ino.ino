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

  // 2. Proses sensor & jadwal tetap berjalan
  jadwalUpdate();
  stokUpdate();
  jaringanUpdate();

  // 3. Telegram hanya polling pesan baru saat katup tertutup agar tidak blocking
  if (!pakanKatupTerbuka() && jaringanTerhubung()) {
    tgUpdate();
  }
}