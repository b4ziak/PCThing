// Polaczenie TLS dla HttpKlient na plytce. Certyfikat serwera jest zawsze sprawdzany.
#pragma once
#include <NetworkClientSecure.h>
#include <WiFi.h>
#include "AppConfig.h"
#include "HttpKlient.h"
#include "StorageManager.h"
extern const uint8_t pakietCaStart[] asm("_binary_x509_crt_bundle_start");
extern const uint8_t pakietCaKoniec[] asm("_binary_x509_crt_bundle_end");

class SiecSpotify : public Srodowisko {
public:
  explicit SiecSpotify(StorageManager &p) : pam(p) {}
  uint32_t ms() override { return millis(); }
  void czekaj(uint32_t t) override { delay(t); }
  uint32_t sekundy() override { time_t t = time(nullptr); return t > 1700000000 ? (uint32_t)t : 0; }
#if TEST_SERWER
  // TYLKO TEST: to komputer laczy sie z plytka i odpowiada zamiast Spotify. Do Spotify nic nie idzie.
  bool polacz(const char *) override { static NetworkServer s(9000); static bool raz = false; if (!raz) { s.begin(); raz = true; } uint32_t t = millis(); while (millis() - t < 8000) { k = s.accept(); if (k) { for (int i = 0; i < 3; i++) if (!tls[i]) { tls[i] = malloc(i < 2 ? 17000 : 14000); if (!tls[i]) Serial.println("TEST;ZABRAKLO PAMIECI NA TLS"); } return true; } delay(10); } return false; }
  bool wczytajToken(char *t, size_t n) override { if (!pam.wczytajToken(t, n)) snprintf(t, n, "udawany-refresh-0"); return true; }
#else
  bool polacz(const char *host) override {
    k.setCACertBundle(pakietCaStart, pakietCaKoniec - pakietCaStart); k.setHandshakeTimeout(10);
    if (k.connect(host, 443, 8000)) return true;
    char b[80] = ""; k.lastError(b, sizeof b); Serial.printf("SPOTIFY;brak polaczenia;%s;wolne=%u\n", b, heap_caps_get_free_size(MALLOC_CAP_8BIT)); return false;
  }
  bool wczytajToken(char *t, size_t n) override { return pam.wczytajToken(t, n); }
#endif
  bool otwarte() override { return k.connected(); }
  int pisz(const char *d, size_t n) override { return k.write((const uint8_t *)d, n); }
  int czytaj(char *d, size_t n, uint32_t limit) override {
    uint32_t t = millis();
    for (;;) { int a = k.available(); if (a > 0) return k.read((uint8_t *)d, (size_t)a < n ? a : n); if (!k.connected()) return 0; if (millis() - t > limit) return -1; delay(2); }
  }
  void zamknij() override {
    k.stop();
#if TEST_SERWER
    for (auto &t : tls) { free(t); t = nullptr; }
#endif
  }
  void log(const char *t) override { Serial.println(t); }
  bool zapiszToken(const char *t) override { return pam.zapiszToken(t); }
  void wczytajClientId(char *t, size_t n) override { pam.wczytajClientId(t, n); }
  void wczytajMiejsce(float &s, float &d) override { Miejsce m; pam.wczytajMiejsce(m); s = m.szer; d = m.dl; }
  uint32_t wczytajBlokade() override { return pam.wczytajBlokade(); }
  void zapiszBlokade(uint32_t v) override { pam.zapiszBlokade(v); }
private:
  StorageManager &pam;
#if TEST_SERWER
  NetworkClient k; void *tls[3] = {};      // zajmuje tyle pamieci, ile prawdziwe szyfrowane polaczenie
#else
  NetworkClientSecure k;
#endif
};
