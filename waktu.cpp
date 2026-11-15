// Direktori: waktu.cpp
#include "waktu.h"
#include "config.h"
#include <Wire.h>
#include <time.h>

static RTC_DS1307 rtc;

void waktuMulai() {
  Wire.begin(PIN_SDA, PIN_SCL);
  if (!rtc.begin()) {
    Serial.println("RTC Tidak Terdeteksi! Cek SDA (21) dan SCL (22).");
  } else if (!rtc.isrunning() || rtc.now().hour() > 23) {
    // FAILSAFE: Menyetel ulang RTC jika tegangan drop membuatnya membaca jam rongsokan
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }
}

void waktuSinkron() {
  configTime(GMT_OFFSET_SEC, 0, "pool.ntp.org", "time.nist.gov");
  struct tm t;
  if (getLocalTime(&t, 8000)) {
    rtc.adjust(DateTime(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday,
                        t.tm_hour, t.tm_min, t.tm_sec));
    Serial.println("RTC disinkronkan dari NTP (WIB).");
  } else {
    Serial.println("NTP gagal, memakai waktu RTC.");
  }
}

DateTime waktuSekarang() { 
  DateTime now = rtc.now();
  // Filter penangkal angka mustahil yang memicu bug 'Jadwal Terlewat'
  if (now.hour() > 23) {
    return DateTime(2026, 1, 1, 0, 0, 0); 
  }
  return now;
}

int menitHariIni() {
  DateTime n = waktuSekarang();
  return n.hour() * 60 + n.minute();
}

String jamStr(int jam, int menit) {
  char buf[6];
  snprintf(buf, sizeof(buf), "%02d:%02d", jam, menit);
  return String(buf);
}

String formatWaktu(const DateTime &t) {
  char buf[24];
  snprintf(buf, sizeof(buf), "%02d/%02d/%04d %02d:%02d",
           t.day(), t.month(), t.year(), t.hour(), t.minute());
  return String(buf);
}