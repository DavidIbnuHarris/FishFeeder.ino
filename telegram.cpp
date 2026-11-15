// Direktori: telegram.cpp
#include "telegram.h"
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>
#include "secrets.h"
#include "config.h"
#include "pengaturan.h"
#include "waktu.h"
#include "jaringan.h"
#include "pakan.h"
#include "stok.h"
#include "jadwal.h"

static WiFiClientSecure klien;
static UniversalTelegramBot bot(BOT_TOKEN, klien);
static unsigned long botTerakhir = 0;
static bool perintahTerdaftar = false;

// Notifikasi /makan tertunda sampai katup selesai menutup (non-blocking)
static bool notifPakanTertunda = false;
static String chatNotifPakan = "";

static bool adalahOwner(const String &chat) {
  return isOwnerUtama(chat);
}

static const char KEYBOARD_MENU[] =
  "[[\"🍽 Beri Pakan\",\"📊 Stok\"],[\"⏰ Jadwal\",\"⚖️ Porsi\"],[\"📋 Status\",\"🔄 Isi Ulang\"]]";

static const char DAFTAR_PERINTAH[] =
  "[{\"command\":\"makan\",\"description\":\"Beri pakan sekarang\"},"
  "{\"command\":\"stok\",\"description\":\"Sisa pakan dan rinciannya\"},"
  "{\"command\":\"jadwal\",\"description\":\"Lihat dan atur jadwal\"},"
  "{\"command\":\"porsi\",\"description\":\"Atur durasi pakan (misal: /porsi 0.2)\"},"
  "{\"command\":\"isi\",\"description\":\"Reset stok setelah isi wadah\"},"
  "{\"command\":\"mode\",\"description\":\"Mode stok: hitung atau sensor\"},"
  "{\"command\":\"status\",\"description\":\"Status hari ini\"},"
  "{\"command\":\"listuser\",\"description\":\"Lihat daftar user (Owner)\"},"
  "{\"command\":\"adduser\",\"description\":\"Tambah user baru (Owner)\"},"
  "{\"command\":\"deluser\",\"description\":\"Hapus user (Owner)\"},"
  "{\"command\":\"start\",\"description\":\"Tampilkan menu\"}]";

void tgMulai() {
  klien.setInsecure();
  klien.setHandshakeTimeout(5);
}

void tgKirimPemilik(const String &pesan) {
  if (cfg.ownerChat.length() == 0 || !jaringanTerhubung()) return;
  bot.sendMessage(cfg.ownerChat, pesan, "");
}

void tgKirimPemilikTombol(const String &pesan, const String &keyboard) {
  if (cfg.ownerChat.length() == 0 || !jaringanTerhubung()) return;
  bot.sendMessageWithInlineKeyboard(cfg.ownerChat, pesan, "", keyboard);
}

static void balas(const String &chat, const String &teks) {
  bot.sendMessage(chat, teks, "");
}

// ---------- Tampilan ----------
// Direktori: telegram.cpp (ganti fungsi kirimJadwal dan handler /tambah + hapus:)
static void kirimJadwal(const String &chat, const String &prefix = "") {
  if (cfg.jumlahJadwal == 0) {
    balas(chat, (prefix.length() > 0 ? prefix + "\n\n" : "") + "⏰ Belum ada jadwal.\nKetik /tambah 07:30");
    return;
  }
  String teks = (prefix.length() > 0 ? prefix + "\n\n" : "") + "⏰ Jadwal makan:\n";
  String kb = "[";
  for (int i = 0; i < cfg.jumlahJadwal; i++) {
    String w = jamStr(cfg.jam[i], cfg.menit[i]);
    teks += String(i + 1) + ". " + w + "\n";
    if (i % 3 == 0) { if (i > 0) kb += "],"; kb += "["; } else kb += ",";
    kb += "{\"text\":\"❌ " + w + "\",\"callback_data\":\"hapus:" + String(i) + "\"}";
  }
  kb += "],[{\"text\":\"➕ Tambah jadwal\",\"callback_data\":\"/tambah\"}]]";
  teks += "\nTekan tombol untuk menghapus jam.";
  bot.sendMessageWithInlineKeyboard(chat, teks, "", kb);
}

static void kirimPilihanPorsi(const String &chat) {
  float detik = cfg.durasiBuka / 1000.0f;
  float g = detik * cfg.lajuGramPerDetik;
  String teks = "⚖️ Porsi aktif: katup terbuka *" + String(detik, 2) +
                " detik* (" + String(cfg.durasiBuka) + " ms ≈ " + String(g, 1) + " g).\n\n"
                "Pilih preset atau ketik bebas dalam detik (min 0.1 dtk), contoh:\n`/porsi 0.2` atau `/porsi 1.5`";
  String kb = "[[{\"text\":\"0.2 dtk\",\"callback_data\":\"porsi:200\"},"
              "{\"text\":\"0.5 dtk\",\"callback_data\":\"porsi:500\"},"
              "{\"text\":\"1.0 dtk\",\"callback_data\":\"porsi:1000\"},"
              "{\"text\":\"2.0 dtk\",\"callback_data\":\"porsi:2000\"}]]";
  bot.sendMessageWithInlineKeyboard(chat, teks, "Markdown", kb);
}

static void kirimPilihanMode(const String &chat) {
  String teks = String("📡 Mode stok sekarang: ") +
                (cfg.modeStok == MODE_HITUNG ? "HITUNG" : "SENSOR") +
                "\nHitung = perkiraan dari jumlah pemberian." +
                "\nSensor = dibaca dari HC-SR04.";
  String kb = "[[{\"text\":\"🧮 Hitung\",\"callback_data\":\"mode:hitung\"},"
              "{\"text\":\"📡 Sensor\",\"callback_data\":\"mode:sensor\"}]]";
  bot.sendMessageWithInlineKeyboard(chat, teks, "", kb);
}

static void kirimKonfirmasiIsi(const String &chat) {
  String kb = "[[{\"text\":\"✅ Ya, sudah penuh\",\"callback_data\":\"isi:ya\"},"
              "{\"text\":\"Batal\",\"callback_data\":\"isi:batal\"}]]";
  bot.sendMessageWithInlineKeyboard(chat, "🔄 Wadah pakan sudah diisi sampai penuh?", "", kb);
}

static String teksStatus() {
  int m = menitHariIni();
  float detik = cfg.durasiBuka / 1000.0f;
  String s = "📋 Status Feeder\n";
  s += "Waktu: " + formatWaktu(waktuSekarang()) + "\n";
  s += "Katup: " + String(pakanKatupTerbuka() ? "Terbuka" : "Tertutup") + "\n";
  s += "Pakan terakhir: " + pakanWaktuTerakhir() + " (" + pakanSumberTerakhir() + ")\n";
  s += "Porsi aktif: " + String(detik, 2) + " detik (" + String(cfg.durasiBuka) + " ms)\n\n";
  s += "Jadwal hari ini:\n";
  for (int i = 0; i < cfg.jumlahJadwal; i++) {
    s += jamStr(cfg.jam[i], cfg.menit[i]) + "  ";
    if (jadwalSlotSudah(i))                                s += "✅ sudah\n";
    else if (m < cfg.jam[i] * 60 + cfg.menit[i])           s += "⏳ belum waktunya\n";
    else                                                   s += "⚠️ belum diberi makan\n";
  }
  s += "\n" + stokRingkas();
  return s;
}

static String teksMenu() {
  return "🐟 Auto Feeder\n"
         "/makan - beri pakan sekarang\n"
         "/stok - sisa pakan\n"
         "/jadwal - atur jam makan\n"
         "/porsi 0.2 - atur durasi buka (detik)\n"
         "/status - status hari ini\n"
         "/isi - reset stok setelah isi wadah\n"
         "/mode - hitung atau sensor\n"
         "/kapasitas 500 - kapasitas wadah (gram)\n"
         "/laju 5 - gram per detik\n"
         "/penuh dan /kosong - kalibrasi sensor\n\n"
         "👑 Menu Owner:\n"
         "/listuser - lihat daftar user\n"
         "/adduser [id] - tambah user\n"
         "/deluser [id] - hapus user";
}

// ---------- Handler ----------
static String normalisasi(String t) {
  t.trim();
  int at = t.indexOf('@');
  if (t.startsWith("/") && at > 0) t = t.substring(0, at);
  if (!t.startsWith("/") && t.indexOf(':') < 0) {
    if (t.indexOf("Beri Pakan") >= 0) return "/makan";
    if (t.indexOf("Stok") >= 0)       return "/stok";
    if (t.indexOf("Jadwal") >= 0)     return "/jadwal";
    if (t.indexOf("Porsi") >= 0)      return "/porsi";
    if (t.indexOf("Status") >= 0)     return "/status";
    if (t.indexOf("Isi Ulang") >= 0)  return "/isi";
  }
  return t;
}

// Direktori: telegram.cpp
static void tanganiPesan(int jumlah) {
  for (int i = 0; i < jumlah; i++) {
    String chat = String(bot.messages[i].chat_id);
    String text = normalisasi(bot.messages[i].text);

    // Belum ada pemilik: hanya /start yang diterima
    if (cfg.ownerChat.length() == 0) {
      if (text == "/start") {
        cfg.ownerChat = chat;
        pengaturanSimpan();
        balas(chat, "👑 Anda terdaftar sebagai Owner Utama.\nChat ID: " + chat);
        bot.sendMessageWithReplyKeyboard(chat, teksMenu(), "", KEYBOARD_MENU, true);
      }
      continue;
    }

    // Validasi akses (Owner + User NVS)
    if (!adalahOwner(chat) && !isUserTerdaftar(chat)) {
      balas(chat, "⛔ Akses ditolak. Chat ID Anda (" + chat + ") belum didaftarkan oleh Owner.");
      continue;
    }

    // Eksekusi pakan manual (non-blocking, keluar loop agar servo langsung bergerak)
    if (text == "/makan") {
      if (pakanBeri("Telegram")) {
        notifPakanTertunda = true;
        chatNotifPakan = chat;
        break; 
      } else {
        balas(chat, "⏳ Katup masih bekerja, coba sebentar lagi.");
      }
    }
    else if (text == "/stok")   balas(chat, stokDetail());
    else if (text == "/status") balas(chat, teksStatus());

    // --- jadwal (1x SSL handshake untuk konfirmasi + update daftar) ---
    else if (text == "/jadwal") kirimJadwal(chat);
    else if (text == "/tambah") balas(chat, "Ketik jamnya, contoh:\n/tambah 12:30");
    else if (text.startsWith("/tambah ")) {
      String arg = text.substring(8);
      arg.trim();
      int h, mnt;
      if (sscanf(arg.c_str(), "%d:%d", &h, &mnt) == 2 && h >= 0 && h <= 23 && mnt >= 0 && mnt <= 59) {
        String hasil = jadwalTambah(h, mnt);
        kirimJadwal(chat, hasil);
      } else {
        balas(chat, "Format: /tambah 12:30 (24 jam)");
      }
    }
    else if (text.startsWith("hapus:")) {
      String hasil = jadwalHapus(text.substring(6).toInt());
      kirimJadwal(chat, hasil);
    }

    // --- porsi dinamis (mendukung 0.1 detik s/d 15 detik) ---
    else if (text == "/porsi") kirimPilihanPorsi(chat);
    else if (text.startsWith("/porsi ") || text.startsWith("porsi:")) {
      String valStr = text.startsWith("porsi:") ? text.substring(6) : text.substring(7);
      valStr.trim();
      valStr.replace(",", "."); // Antisipasi jika user mengetik 0,2 dengan koma

      long ms = text.startsWith("porsi:") ? valStr.toInt()
                                          : (long)round(valStr.toFloat() * 1000.0f);
      if (ms < 100L) {
        balas(chat, "⚠️ Durasi minimal adalah 0.1 detik (100 ms).");
      } else {
        cfg.durasiBuka = constrain(ms, 100L, 15000L);
        pengaturanSimpan();
        float detik = cfg.durasiBuka / 1000.0f;
        float g = detik * cfg.lajuGramPerDetik;
        balas(chat, "✅ Porsi diperbarui: katup terbuka " + String(detik, 2) +
                    " detik (" + String(cfg.durasiBuka) + " ms ≈ " + String(g, 1) + " g).");
      }
    }

    // --- stok ---
    else if (text == "/mode") kirimPilihanMode(chat);
    else if (text.startsWith("/mode ") || text.startsWith("mode:")) {
      String arg = text.startsWith("mode:") ? text.substring(5) : text.substring(6);
      arg.trim();
      arg.toLowerCase();
      if (arg == "hitung")      balas(chat, stokSetMode(MODE_HITUNG));
      else if (arg == "sensor") balas(chat, stokSetMode(MODE_SENSOR));
      else balas(chat, "Pilih: /mode hitung atau /mode sensor");
    }
    else if (text == "/isi") kirimKonfirmasiIsi(chat);
    else if (text == "isi:ya") {
      stokIsiUlang();
      if (cfg.modeStok == MODE_SENSOR) {
        balas(chat, "ℹ️ Mode sensor membaca langsung dari jarak, jadi stok terbaca otomatis setelah wadah diisi.\n" + stokRingkas());
      } else {
        balas(chat, "✅ Stok direset ke penuh.\n" + stokRingkas());
      }
    }
    else if (text == "isi:batal") balas(chat, "Dibatalkan.");
    else if (text == "/kapasitas") balas(chat, "Contoh: /kapasitas 500 (gram)");
    else if (text.startsWith("/kapasitas ")) balas(chat, stokSetKapasitas(text.substring(11).toFloat()));
    else if (text == "/laju") balas(chat, "Contoh: /laju 5 (gram per detik)");
    else if (text.startsWith("/laju ")) balas(chat, stokSetLaju(text.substring(6).toFloat()));
    else if (text == "/penuh")  balas(chat, stokKalibrasi(true));
    else if (text == "/kosong") balas(chat, stokKalibrasi(false));

    // --- Manajemen User Dinamis (Khusus Owner) ---
    else if (text.startsWith("/adduser")) {
      if (!adalahOwner(chat)) {
        balas(chat, "⚠️ Hanya Owner Utama yang dapat menambah user.");
      } else {
        String targetId = text.length() > 9 ? text.substring(9) : "";
        targetId.trim();
        if (targetId.length() == 0) balas(chat, "Format: `/adduser 123456789`");
        else if (tambahUserTelegram(targetId))
          bot.sendMessage(chat, "✅ User ID `" + targetId + "` berhasil disimpan permanen ke NVS.", "Markdown");
        else balas(chat, "⚠️ Gagal: ID tidak valid atau sudah terdaftar.");
      }
    }
    else if (text.startsWith("/deluser")) {
      if (!adalahOwner(chat)) {
        balas(chat, "⚠️ Hanya Owner Utama yang dapat menghapus user.");
      } else {
        String targetId = text.length() > 9 ? text.substring(9) : "";
        targetId.trim();
        if (targetId.length() == 0) balas(chat, "Format: `/deluser 123456789`");
        else if (hapusUserTelegram(targetId))
          bot.sendMessage(chat, "🗑️ User ID `" + targetId + "` telah dihapus.", "Markdown");
        else balas(chat, "⚠️ Gagal: ID tidak ditemukan atau merupakan Owner Utama.");
      }
    }
    else if (text == "/listuser") {
      if (!adalahOwner(chat)) {
        balas(chat, "⚠️ Hanya Owner Utama yang dapat melihat daftar user.");
      } else {
        bot.sendMessage(chat, "📋 *Daftar Akses Bot:*\n" + getDaftarUserTelegram(), "Markdown");
      }
    }

    else if (text == "/start" || text == "/help" || text == "/menu") {
      bot.sendMessageWithReplyKeyboard(chat, teksMenu(), "", KEYBOARD_MENU, true);
    }
    else balas(chat, "Perintah tidak dikenal. Ketik /menu.");
  }
}
void tgUpdate() {
  // Laporan /makan dikirim tepat setelah katup menutup (karena tgUpdate hanya jalan saat !pakanKatupTerbuka())
  if (notifPakanTertunda) {
    notifPakanTertunda = false;
    float detik = cfg.durasiBuka / 1000.0f;
    bot.sendMessage(chatNotifPakan,
      "✅ Pakan manual selesai (" + String(detik, 2) + " detik / " + String(cfg.durasiBuka) + " ms).", "");
  }

  if (!perintahTerdaftar) {
    bot.setMyCommands(DAFTAR_PERINTAH);
    perintahTerdaftar = true;
  }
  if (millis() - botTerakhir > BOT_MTBS) {
    int jumlah = bot.getUpdates(bot.last_message_received + 1);
    while (jumlah) {
      tanganiPesan(jumlah);
      if (pakanKatupTerbuka()) break; // Segera hentikan polling jika /makan baru saja dipicu
      jumlah = bot.getUpdates(bot.last_message_received + 1);
    }
    botTerakhir = millis();
  }
}