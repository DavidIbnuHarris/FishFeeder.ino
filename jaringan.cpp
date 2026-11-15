// Direktori: jaringan.cpp
#include "jaringan.h"
#include "secrets.h"
#include <Arduino.h>
#include <WiFi.h>

static unsigned long terakhirCoba = 0;
static int wifiAktif = 1; // Penanda sedang mencoba WiFi 1 atau 2

void eksekusiKoneksi() {
  WiFi.disconnect();
  if (wifiAktif == 1) {
    Serial.println("Mencoba WiFi 1: " + String(WIFI_SSID_1));
    WiFi.begin(WIFI_SSID_1, WIFI_PASSWORD_1);
  } else {
    Serial.println("Mencoba WiFi 2: " + String(WIFI_SSID_2));
    WiFi.begin(WIFI_SSID_2, WIFI_PASSWORD_2);
  }
}

void jaringanMulai() {
  Serial.println("Menghubungkan ke WiFi...");
  WiFi.mode(WIFI_STA);
  
  wifiAktif = 1;
  eksekusiKoneksi();
  
  unsigned long mulai = millis();
  // Coba WiFi 1 selama 15 detik
  while (WiFi.status() != WL_CONNECTED && millis() - mulai < 15000) {
    delay(500);
    Serial.print(".");
  }
  
  // Jika WiFi 1 tidak merespons, langsung coba WiFi 2
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("\nWiFi 1 gagal. Mengalihkan ke WiFi 2...");
    wifiAktif = 2;
    eksekusiKoneksi();
    mulai = millis();
    // Coba WiFi 2 selama 15 detik
    while (WiFi.status() != WL_CONNECTED && millis() - mulai < 15000) {
      delay(500);
      Serial.print(".");
    }
  }
  
  Serial.println(WiFi.status() == WL_CONNECTED ? "\nWiFi Terhubung." : "\nKedua WiFi gagal, akan dicoba bergantian di latar belakang.");
}

void jaringanUpdate() {
  if (WiFi.status() == WL_CONNECTED) return;
  
  if (millis() - terakhirCoba > 10000) {
    // Logika Toggle: Tukar target jaringan jika terputus
    wifiAktif = (wifiAktif == 1) ? 2 : 1;
    Serial.println("\nKoneksi terputus. Mencoba ulang ke WiFi " + String(wifiAktif) + "...");
    eksekusiKoneksi();
    terakhirCoba = millis();
  }
}

bool jaringanTerhubung() { return WiFi.status() == WL_CONNECTED; }