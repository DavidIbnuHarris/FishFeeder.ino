// Direktori: pengaturan.cpp
#include "pengaturan.h"
#include <Preferences.h>

Pengaturan cfg;
static Preferences prefs;

void pengaturanMuat() {
  prefs.begin("fishfeeder", true); // Mode read-only saat memuat

  cfg.jumlahJadwal = prefs.getInt("jmlJadwal", 2);
  for (int i = 0; i < MAKS_JADWAL; i++) {
    String keyJam = "jam_" + String(i);
    String keyMenit = "mnt_" + String(i);
    cfg.jam[i] = prefs.getChar(keyJam.c_str(), (i == 0) ? 7 : 17);
    cfg.menit[i] = prefs.getChar(keyMenit.c_str(), 0);
  }

  cfg.durasiBuka = prefs.getULong("durasiBuka", 500); // Default 500 ms
  cfg.modeStok = (ModeStok)prefs.getUChar("modeStok", MODE_SENSOR);
  cfg.jarakPenuh = prefs.getFloat("jarakPenuh", 5.0);
  cfg.jarakKosong = prefs.getFloat("jarakKosong", 25.0);
  cfg.kapasitasGram = prefs.getFloat("kapasitas", 1000.0);
  cfg.lajuGramPerDetik = prefs.getFloat("lajuGram", 10.0);
  cfg.stokGram = prefs.getFloat("stokGram", 1000.0);

  // Muat ownerChat & daftarUser dari NVS
  cfg.ownerChat = prefs.getString("ownerChat", "");
  cfg.daftarUser = prefs.getString("daftarUser", "");

  prefs.end();
}

void pengaturanSimpan() {
  prefs.begin("fishfeeder", false); // Mode read-write

  prefs.putInt("jmlJadwal", cfg.jumlahJadwal);
  for (int i = 0; i < MAKS_JADWAL; i++) {
    String keyJam = "jam_" + String(i);
    String keyMenit = "mnt_" + String(i);
    prefs.putChar(keyJam.c_str(), cfg.jam[i]);
    prefs.putChar(keyMenit.c_str(), cfg.menit[i]);
  }

  prefs.putULong("durasiBuka", cfg.durasiBuka);
  prefs.putUChar("modeStok", (uint8_t)cfg.modeStok);
  prefs.putFloat("jarakPenuh", cfg.jarakPenuh);
  prefs.putFloat("jarakKosong", cfg.jarakKosong);
  prefs.putFloat("kapasitas", cfg.kapasitasGram);
  prefs.putFloat("lajuGram", cfg.lajuGramPerDetik);
  prefs.putFloat("stokGram", cfg.stokGram);
  prefs.putString("ownerChat", cfg.ownerChat);
  prefs.putString("daftarUser", cfg.daftarUser);

  prefs.end();
}

bool isOwnerUtama(const String& chatId) {
  return (cfg.ownerChat.length() > 0 && chatId == cfg.ownerChat);
}

bool isUserTerdaftar(const String& chatId) {
  if (isOwnerUtama(chatId)) return true;
  if (cfg.daftarUser.length() == 0) return false;

  String pencarian = "," + cfg.daftarUser + ",";
  return pencarian.indexOf("," + chatId + ",") != -1;
}

bool tambahUserTelegram(String chatId) {
  chatId.trim();
  if (chatId.length() == 0 || isUserTerdaftar(chatId)) return false;

  if (cfg.daftarUser.length() > 0) {
    cfg.daftarUser += ",";
  }
  cfg.daftarUser += chatId;

  pengaturanSimpan();
  return true;
}

bool hapusUserTelegram(String chatId) {
  chatId.trim();
  if (isOwnerUtama(chatId) || !isUserTerdaftar(chatId)) return false;

  String temp = "," + cfg.daftarUser + ",";
  temp.replace("," + chatId + ",", ",");

  if (temp.startsWith(",")) temp.remove(0, 1);
  if (temp.endsWith(",")) temp.remove(temp.length() - 1);

  cfg.daftarUser = temp;
  pengaturanSimpan();
  return true;
}

String getDaftarUserTelegram() {
  String teks = "👑 *Owner Utama:* `" + cfg.ownerChat + "`\n";
  teks += "👥 *User Terdaftar:* ";
  if (cfg.daftarUser.length() == 0) {
    teks += "_Belum ada user tambahan_";
  } else {
    teks += "`" + cfg.daftarUser + "`";
  }
  return teks;
}