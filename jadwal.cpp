// Direktori: jadwal.cpp
#include "jadwal.h"
#include "config.h"
#include "pengaturan.h"
#include "waktu.h"
#include "pakan.h"
#include "telegram.h"

static bool sudahSlot[MAKS_JADWAL];
static bool pengingatSlot[MAKS_JADWAL];
static int hariTerakhir = -1;

// Penampung notifikasi agar tidak mem-blocking servo saat katup terbuka
static String pesanJadwalTertunda = "";

void jadwalReset(bool tandaiLewat) {
  int m = menitHariIni();
  for (int i = 0; i < MAKS_JADWAL; i++) {
    bool lewat = tandaiLewat && i < cfg.jumlahJadwal && (m > cfg.jam[i] * 60 + cfg.menit[i]);
    sudahSlot[i] = lewat;
    pengingatSlot[i] = lewat;
  }
}

void jadwalMulai() {
  hariTerakhir = waktuSekarang().day();
  jadwalReset(false);
}

void jadwalTandaiAktif() {
  int m = menitHariIni();
  int aktif = -1;
  for (int i = 0; i < cfg.jumlahJadwal; i++) {
    if (m >= cfg.jam[i] * 60 + cfg.menit[i]) aktif = i;
  }
  if (aktif >= 0) sudahSlot[aktif] = true;
}

bool jadwalSlotSudah(int i) {
  return (i >= 0 && i < MAKS_JADWAL) ? sudahSlot[i] : false;
}

static void urutkan() {
  for (int i = 0; i < cfg.jumlahJadwal - 1; i++) {
    for (int j = 0; j < cfg.jumlahJadwal - 1 - i; j++) {
      if (cfg.jam[j] * 60 + cfg.menit[j] > cfg.jam[j + 1] * 60 + cfg.menit[j + 1]) {
        int8_t a = cfg.jam[j];   cfg.jam[j] = cfg.jam[j + 1];     cfg.jam[j + 1] = a;
        int8_t b = cfg.menit[j]; cfg.menit[j] = cfg.menit[j + 1]; cfg.menit[j + 1] = b;
      }
    }
  }
}

String jadwalTambah(int jam, int menit) {
  if (cfg.jumlahJadwal >= MAKS_JADWAL) {
    return "Jadwal penuh (maks " + String(MAKS_JADWAL) + "). Hapus salah satu dulu.";
  }
  for (int i = 0; i < cfg.jumlahJadwal; i++) {
    if (cfg.jam[i] == jam && cfg.menit[i] == menit) return "Jam itu sudah ada di jadwal.";
  }
  cfg.jam[cfg.jumlahJadwal] = jam;
  cfg.menit[cfg.jumlahJadwal] = menit;
  cfg.jumlahJadwal++;
  urutkan();
  jadwalReset(true);
  pengaturanSimpan();
  return "✅ Jadwal " + jamStr(jam, menit) + " ditambahkan.";
}

String jadwalHapus(int idx) {
  if (idx < 0 || idx >= cfg.jumlahJadwal) return "Jadwal tidak ditemukan. Buka /jadwal lagi.";
  for (int i = idx; i < cfg.jumlahJadwal - 1; i++) {
    cfg.jam[i] = cfg.jam[i + 1];
    cfg.menit[i] = cfg.menit[i + 1];
  }
  cfg.jumlahJadwal--;
  jadwalReset(true);
  pengaturanSimpan();
  return "🗑 Jadwal dihapus.";
}

void jadwalUpdate() {
  // 1. Kirim notifikasi yang tertunda HANYA SETELAH katup selesai menutup
  if (pesanJadwalTertunda.length() > 0 && !pakanKatupTerbuka()) {
    String msg = pesanJadwalTertunda;
    pesanJadwalTertunda = "";
    tgKirimPemilik(msg);
  }

  DateTime now = waktuSekarang();
  if (now.day() != hariTerakhir) {
    hariTerakhir = now.day();
    jadwalReset(false);
  }

  int m = now.hour() * 60 + now.minute();
  for (int i = 0; i < cfg.jumlahJadwal; i++) {
    if (sudahSlot[i]) continue;
    int j = cfg.jam[i] * 60 + cfg.menit[i];
    
    if (m >= j && m < j + TOLERANSI_MENIT) {
      String label = jamStr(cfg.jam[i], cfg.menit[i]);
      if (pakanBeri("Jadwal " + label)) {
        sudahSlot[i] = true;
        pengingatSlot[i] = true;
        float detik = cfg.durasiBuka / 1000.0f;
        // Simpan ke antrean, JANGAN panggil tgKirimPemilik() di sini!
        pesanJadwalTertunda = "⏰ Pakan otomatis terjadwal (" + label + ") selesai (" + String(detik, 2) + " detik).";
      }
    } else if (m >= j + TOLERANSI_MENIT && !pengingatSlot[i]) {
      // Aman dipanggil langsung karena katup tidak sedang dibuka oleh slot ini
      if (!pakanKatupTerbuka()) {
        tgKirimPemilikTombol(
          "⚠️ Jadwal " + jamStr(cfg.jam[i], cfg.menit[i]) + " terlewat, belum diberi makan!",
          "[[{\"text\":\"🍽 Beri sekarang\",\"callback_data\":\"/makan\"}]]");
        pengingatSlot[i] = true;
      }
    }
  }
}