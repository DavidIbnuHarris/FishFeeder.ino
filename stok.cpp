// Direktori: stok.cpp
#include "stok.h"
#include "config.h"
#include "telegram.h"
#include "pakan.h"

static bool alertRendah = false;
static unsigned long cekTerakhir = 0;

// Cache pembacaan sensor agar /stok dan /status selalu sinkron & bebas lonjakan
static float jarakStabilCm = -1.0f;
static unsigned long waktuBacaTerakhir = 0;
static unsigned long waktuServoSelesai = 0;
static bool statusServoSebelumnya = false;

void stokMulai() {
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
}

// ---------- Sensor ----------
// Mengambil median dari 9 sampel untuk membuang pantulan liar dinding botol 330ml
static float bacaJarakMentahCm() {
  float hasil[9];
  int ok = 0;
  for (int i = 0; i < 9; i++) {
    digitalWrite(PIN_TRIG, LOW);  delayMicroseconds(2);
    digitalWrite(PIN_TRIG, HIGH); delayMicroseconds(10);
    digitalWrite(PIN_TRIG, LOW);
    long d = pulseIn(PIN_ECHO, HIGH, 25000); // Timeout 25ms (~4 meter)
    if (d > 0) {
      float cm = d * 0.0343f / 2.0f;
      // Filter batas fisik masuk akal untuk wadah (1.5 cm s/d 100 cm)
      if (cm >= 1.5f && cm <= 100.0f) {
        hasil[ok++] = cm;
      }
    }
    delayMicroseconds(5000); // Jeda antar ping 5ms (cukup agar gema botol 330ml reda)
  }
  if (ok == 0) return -1.0f;

  // Urutkan untuk mengambil nilai median (tengah)
  for (int i = 1; i < ok; i++) {
    float k = hasil[i];
    int j = i - 1;
    while (j >= 0 && hasil[j] > k) {
      hasil[j + 1] = hasil[j];
      j--;
    }
    hasil[j + 1] = k;
  }
  return hasil[ok / 2];
}

// Pembacaan terfilter dengan Cooldown Servo, EMA, dan Deadband 0.35 cm
static float ambilJarakTerfilter(bool paksaBacaBaru = false) {
  unsigned long sekarang = millis();

  // 1. Jika sedang kalibrasi (/penuh atau /kosong), baca langsung tanpa filter lama
  if (paksaBacaBaru) {
    float mentah = bacaJarakMentahCm();
    if (mentah > 0) {
      jarakStabilCm = mentah;
      waktuBacaTerakhir = sekarang;
    }
    return jarakStabilCm;
  }

  // 2. Kunci pembacaan selama servo bergerak + 2.5 detik setelah servo menutup
  if (pakanKatupTerbuka() || (sekarang - waktuServoSelesai < 2500)) {
    return jarakStabilCm;
  }

  // 3. Gunakan cache jika pembacaan terakhir kurang dari 1.5 detik lalu
  if (jarakStabilCm > 0 && (sekarang - waktuBacaTerakhir < 1500)) {
    return jarakStabilCm;
  }

  float mentah = bacaJarakMentahCm();
  waktuBacaTerakhir = sekarang;

  if (mentah < 0) return jarakStabilCm; // Pertahankan nilai terakhir jika sesekali gagal baca

  if (jarakStabilCm < 0) {
    jarakStabilCm = mentah;
    return jarakStabilCm;
  }

  // 4. EMA (Exponential Moving Average) untuk meredam riak dinding botol Aqua 330ml
  float kandidat = (0.30f * mentah) + (0.70f * jarakStabilCm);

  // 5. Deadband 0.35 cm: abaikan perubahan kecil akibat getaran/pantulan miring
  if (fabs(kandidat - jarakStabilCm) >= 0.35f) {
    jarakStabilCm = kandidat;
  }

  return jarakStabilCm;
}

static float persenDariJarak(float jarak) {
  float rentang = cfg.jarakKosong - cfg.jarakPenuh;
  if (rentang < 1.0f) rentang = 1.0f;
  return constrain(((cfg.jarakKosong - jarak) / rentang) * 100.0f, 0.0f, 100.0f);
}

// ---------- Stok ----------
float stokPersen() {
  if (cfg.modeStok == MODE_HITUNG) {
    if (cfg.kapasitasGram <= 0) return -1.0f;
    return constrain((cfg.stokGram / cfg.kapasitasGram) * 100.0f, 0.0f, 100.0f);
  }
  float j = ambilJarakTerfilter(false);
  if (j < 0) return -1.0f;
  return persenDariJarak(j);
}

unsigned long stokJedaBaca() {
  return cfg.modeStok == MODE_SENSOR ? JEDA_BACA_SENSOR_MS : 0;
}

void stokCatatPemberian(unsigned long durasiMs) {
  cfg.stokGram -= (durasiMs / 1000.0f) * cfg.lajuGramPerDetik;
  if (cfg.stokGram < 0) cfg.stokGram = 0;
  pengaturanSimpan();
}

static String barPersen(float p) {
  int isi = (int)(p / 10.0f + 0.5f);
  String s = "";
  for (int i = 0; i < 10; i++) s += (i < isi) ? "▓" : "░";
  return s;
}

String stokRingkas() {
  float p = stokPersen();
  if (p < 0) return "🥣 Sisa pakan: sensor tidak terbaca";
  int gram = (int)(p / 100.0f * cfg.kapasitasGram + 0.5f);
  return "🥣 Sisa pakan: " + String((int)(p + 0.5f)) + "% (" + String(gram) + " g)";
}

String stokDetail() {
  float p = stokPersen();
  String s = stokRingkas() + "\n";
  if (p >= 0) s += barPersen(p) + "\n";
  s += "\nMode: ";
  if (cfg.modeStok == MODE_HITUNG) {
    float perPorsi = (cfg.durasiBuka / 1000.0f) * cfg.lajuGramPerDetik;
    s += "Hitung (perkiraan dari jumlah pemberian)";
    s += "\nKapasitas: " + String(cfg.kapasitasGram, 0) + " g";
    s += "\nLaju: " + String(cfg.lajuGramPerDetik, 1) + " g/detik";
    s += "\n1 porsi ≈ " + String(perPorsi, 1) + " g";
  } else {
    float j = ambilJarakTerfilter(false);
    s += "Sensor (HC-SR04)";
    s += "\nJarak stabil: " + (j < 0 ? String("tidak terbaca") : String(j, 1) + " cm");
    s += "\nTitik penuh: " + String(cfg.jarakPenuh, 1) + " cm";
    s += "\nTitik kosong: " + String(cfg.jarakKosong, 1) + " cm";
  }
  return s;
}

void stokIsiUlang() {
  cfg.stokGram = cfg.kapasitasGram;
  alertRendah = false;
  pengaturanSimpan();
  // Segarkan cache sensor jika sedang di mode sensor
  if (cfg.modeStok == MODE_SENSOR) {
    ambilJarakTerfilter(true);
  }
}

String stokKalibrasi(bool penuh) {
  float j = ambilJarakTerfilter(true); // Paksa ambil pembacaan baru saat kalibrasi
  if (j < 0) return "⚠️ Sensor tidak terbaca, kalibrasi gagal.";

  if (penuh && j > cfg.jarakKosong - 2.0f) {
    return "⚠️ Titik penuh (" + String(j, 1) + " cm) harus lebih kecil dari titik kosong (" +
           String(cfg.jarakKosong, 1) + " cm).\nKirim /kosong dulu, lalu /penuh lagi.";
  }
  if (!penuh && j < cfg.jarakPenuh + 2.0f) {
    return "⚠️ Titik kosong (" + String(j, 1) + " cm) harus lebih besar dari titik penuh (" +
           String(cfg.jarakPenuh, 1) + " cm).\nKirim /penuh dulu, lalu /kosong lagi.";
  }
  if (penuh) cfg.jarakPenuh = j; else cfg.jarakKosong = j;
  pengaturanSimpan();
  return String("✅ Titik ") + (penuh ? "PENUH" : "KOSONG") + " tersimpan: " + String(j, 1) +
         " cm\nPenuh: " + String(cfg.jarakPenuh, 1) + " cm | Kosong: " + String(cfg.jarakKosong, 1) + " cm";
}

String stokSetMode(ModeStok mode) {
  cfg.modeStok = mode;
  pengaturanSimpan();
  if (mode == MODE_HITUNG) return "✅ Mode stok: HITUNG (perkiraan dari jumlah pemberian).\nIsi ulang wadah dengan /isi.";
  ambilJarakTerfilter(true);
  return "✅ Mode stok: SENSOR (dibaca dari HC-SR04).\nPastikan sudah kalibrasi: /penuh dan /kosong.";
}

String stokSetKapasitas(float gram) {
  if (gram < 10 || gram > 20000) return "Kapasitas harus 10 - 20000 gram.";
  float rasio = (cfg.kapasitasGram > 0) ? cfg.stokGram / cfg.kapasitasGram : 1.0f;
  cfg.kapasitasGram = gram;
  cfg.stokGram = rasio * gram;
  pengaturanSimpan();
  return "✅ Kapasitas diatur " + String(gram, 0) + " g. Stok sekarang " + String(cfg.stokGram, 0) + " g.";
}

String stokSetLaju(float gramPerDetik) {
  if (gramPerDetik < 0.1 || gramPerDetik > 100) return "Laju harus 0.1 - 100 gram/detik.";
  cfg.lajuGramPerDetik = gramPerDetik;
  pengaturanSimpan();
  return "✅ Laju diatur " + String(gramPerDetik, 1) + " g/detik.\n1 porsi saat ini ≈ " +
         String((cfg.durasiBuka / 1000.0f) * gramPerDetik, 1) + " g.";
}

void stokUpdate() {
  // Deteksi tepat saat servo baru selesai menutup untuk memulai cooldown 2.5 detik
  bool servoAktif = pakanKatupTerbuka();
  if (statusServoSebelumnya && !servoAktif) {
    waktuServoSelesai = millis();
  }
  statusServoSebelumnya = servoAktif;

  // Jangan jalankan pengecekan stok saat servo aktif atau masih dalam masa cooldown
  if (servoAktif || (millis() - waktuServoSelesai < 2500)) return;

  if (millis() - cekTerakhir < CEK_STOK_MS) return;
  cekTerakhir = millis();

  float p = stokPersen();
  if (p < 0) return;

  if (p < STOK_RENDAH_PERSEN && !alertRendah) {
    tgKirimPemilik("⚠️ Pakan hampir habis! " + stokRingkas() + "\nSegera isi ulang.");
    alertRendah = true;
  } else if (p > STOK_RENDAH_PERSEN + 10) {
    alertRendah = false;
  }
}