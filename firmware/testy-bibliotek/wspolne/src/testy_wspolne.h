// Te same testy dla obu bibliotek. Dolaczac po definicji: Ekran, Duszek, tft, BIBLIOTEKA i funkcji posrednich.
#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>
#include <WiFiManager.h>
#include <NetworkClientSecure.h>
#include <esp_heap_caps.h>
#include <esp_wifi.h>
#include <driver/gpio.h>
#include <rom/tjpgd.h>
#include "dane_testowe.h"

extern const uint8_t pakietCaStart[] asm("_binary_x509_crt_bundle_start");
extern const uint8_t pakietCaKoniec[] asm("_binary_x509_crt_bundle_end");

static const int PIN_BL = 16;
static const uint16_t CZARNY = 0x0000, BIALY = 0xFFFF, SZARY = 0xB596, TLO = 0x18E3, CIEMNY = 0x4A49, ZIELONY = 0x1DCA;
static const char *TYTUL = "Zażółć gęślą jaźń";
static const char *WYKONAWCA = "Świętosława Żółkiewska";
static bool jestKalibracja = false;

// ---------- pomiary ----------
template <class F> void zmierz(const char *nazwa, int n, F f) {
  uint32_t mi = UINT32_MAX, ma = 0; uint64_t suma = 0;
  for (int i = 0; i < n; i++) {
    uint32_t t = micros(); f(i); ekranKoniec(); t = micros() - t;
    mi = min(mi, t); ma = max(ma, t); suma += t;
  }
  Serial.printf("CZAS;%s;%d;%s;n=%d;min=%lu;sr=%lu;max=%lu;us\n", BIBLIOTEKA, SPI_FREQUENCY / 1000000, nazwa, n,
                (unsigned long)mi, (unsigned long)(suma / n), (unsigned long)ma);
}
static uint32_t wolna() { return heap_caps_get_free_size(MALLOC_CAP_8BIT); }
static void pamiec(const char *kiedy) {
  Serial.printf("PAMIEC;%s;%d;%s;wolna=%lu;blok=%lu\n", BIBLIOTEKA, SPI_FREQUENCY / 1000000, kiedy,
                (unsigned long)wolna(), (unsigned long)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));
}
// Najwieksze chwilowe zuzycie pamieci podczas f()
template <class F> void szczyt(const char *nazwa, F f) {
  uint32_t przed = wolna();
  heap_caps_monitor_local_minimum_free_size_start();
  f();
  uint32_t dol = heap_caps_get_minimum_free_size(MALLOC_CAP_8BIT);
  heap_caps_monitor_local_minimum_free_size_stop();
  Serial.printf("SZCZYT;%s;%d;%s;zuzycie=%ld;minimum_wolnej=%lu\n", BIBLIOTEKA, SPI_FREQUENCY / 1000000, nazwa,
                (long)przed - (long)dol, (unsigned long)dol);
}

// ---------- rysowanie ----------
static uint16_t gradient(int y) {   // ciemny zielony -> czern
  int k = 319 - y; return ((k * 6 / 319) << 11) | ((k * 28 / 319) << 5) | (k * 10 / 319);
}
static void tloGradient() { tft.startWrite(); for (int y = 0; y < 320; y++) tft.drawFastHLine(0, y, 480, gradient(y)); tft.endWrite(); }

template <class G> void napis(G &g, const uint8_t *cz, const char *t, int x, int y, uint16_t fg, uint16_t bg, bool tlo) {
  g.loadFont(cz); kolorTekstu(g, fg, bg, tlo); g.setTextDatum(TL_DATUM); g.drawString(t, x, y); g.unloadFont();
}
template <class G> void ikona(G &g, int nr, int x, int y, uint16_t k) {
  if (nr == 0) {                                 // polubienie: serce
    g.fillCircle(x - 5, y - 4, 6, k); g.fillCircle(x + 5, y - 4, 6, k); g.fillTriangle(x - 11, y - 1, x + 11, y - 1, x, y + 12, k);
  }
  if (nr == 4) {                                 // zapetlanie: petla z dwiema strzalkami
    for (int i = 0; i < 2; i++) g.drawRoundRect(x - 12 + i, y - 7 + i, 25 - 2 * i, 15 - 2 * i, 6 - i, k);
    g.fillTriangle(x + 1, y - 12, x + 1, y, x + 8, y - 6, k); g.fillTriangle(x - 1, y + 1, x - 1, y + 13, x - 8, y + 7, k);
  }
  if (nr == 1) { g.fillTriangle(x + 8, y - 10, x + 8, y + 10, x - 6, y, k); g.fillRect(x - 10, y - 10, 4, 21, k); }
  if (nr == 2) { g.fillRect(x - 9, y - 11, 6, 23, k); g.fillRect(x + 3, y - 11, 6, 23, k); }
  if (nr == 3) { g.fillTriangle(x - 8, y - 10, x - 8, y + 10, x + 6, y, k); g.fillRect(x + 6, y - 10, 4, 21, k); }
}
static void przyciski() {
  for (int i = 0; i < 5; i++) {
    int x = 64 + i * 88, r = i == 2 ? 32 : 24; uint16_t k = i == 2 ? BIALY : CIEMNY;
    kolko(tft, x, 246, r, k, TLO); ikona(tft, i, x, 246, i == 2 ? CZARNY : BIALY);
  }
}
static void przyciskiDuszek(uint16_t tlo) {      // kazdy przycisk skladany w pamieci 66x66
  Duszek s(&tft); s.setColorDepth(16); if (!s.createSprite(66, 66)) { Serial.println("BLAD;duszek 66x66"); return; }
  for (int i = 0; i < 5; i++) {
    int x = 64 + i * 88, r = i == 2 ? 32 : 24; uint16_t k = i == 2 ? BIALY : CIEMNY;
    for (int y = 0; y < 66; y++) s.drawFastHLine(0, y, 66, tlo ? tlo : gradient(213 + y));
    kolko(s, 33, 33, r, k, tlo ? tlo : gradient(246)); ikona(s, i, 33, 33, i == 2 ? CZARNY : BIALY);
    s.pushSprite(x - 33, 213);
  }
  s.deleteSprite();
}
static void pasek(int sek, int dlug, uint16_t tlo) {
  int w = 448 * sek / dlug;
  tft.fillRect(16, 288, w, 5, ZIELONY); tft.fillRect(16 + w, 288, 448 - w, 5, CIEMNY);
  char b[8]; snprintf(b, sizeof b, "%d:%02d", sek / 60, sek % 60);
  napis(tft, CZCIONKA_MALA, b, 16, 297, SZARY, tlo, true);
}
static void odtwarzanie() {
  tft.fillScreen(TLO);
  tft.fillRect(16, 8, 200, 200, CIEMNY);         // miejsce na okladke
  napis(tft, CZCIONKA_DUZA, TYTUL, 232, 60, BIALY, TLO, true);
  napis(tft, CZCIONKA_MALA, WYKONAWCA, 232, 104, SZARY, TLO, true);
  przyciski(); pasek(95, 214, TLO);
  napis(tft, CZCIONKA_MALA, "3:34", 428, 297, SZARY, TLO, true);
}

// ---------- JPEG: dekoder z ROM ukladu ESP32, ten sam dla obu bibliotek ----------
struct Zrodlo { size_t poz; int x, y; bool rysuj; uint16_t buf[256]; };
static UINT jpgCzytaj(JDEC *d, BYTE *b, UINT n) {
  auto z = (Zrodlo *)d->device; n = min((size_t)n, sizeof(OKLADKA_JPG) - z->poz);
  if (b) memcpy(b, OKLADKA_JPG + z->poz, n); z->poz += n; return n;
}
static UINT jpgBlok(JDEC *d, void *bmp, JRECT *r) {     // 300 -> 200, najblizszy piksel
  auto z = (Zrodlo *)d->device; auto p = (uint8_t *)bmp; int sw = r->right - r->left + 1;
  int x0 = (r->left * 2 + 2) / 3, x1 = (r->right * 2) / 3, y0 = (r->top * 2 + 2) / 3, y1 = (r->bottom * 2) / 3;
  uint16_t *o = z->buf;
  for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
    uint8_t *q = p + ((y * 3 / 2 - r->top) * sw + (x * 3 / 2 - r->left)) * 3;
    *o++ = ((q[0] & 0xF8) << 8) | ((q[1] & 0xFC) << 3) | (q[2] >> 3);
  }
  if (z->rysuj && x1 >= x0 && y1 >= y0) tft.pushImage(z->x + x0, z->y + y0, x1 - x0 + 1, y1 - y0 + 1, z->buf);
  return 1;
}
static bool jpgWspolny(int x, int y, bool rysuj) {
  auto z = (Zrodlo *)malloc(sizeof(Zrodlo)); void *pula = malloc(3900); JDEC d; bool ok = false;
  if (z && pula) {
    z->poz = 0; z->x = x; z->y = y; z->rysuj = rysuj;
    JRESULT w = jd_prepare(&d, jpgCzytaj, pula, 3900, z);
    if (w == JDR_OK) { tft.startWrite(); w = jd_decomp(&d, jpgBlok, 0); tft.endWrite(); }
    ok = w == JDR_OK; if (!ok) Serial.printf("BLAD;jpeg %d\n", (int)w);
  }
  free(pula); free(z); return ok;
}

// ---------- testy ----------
static void testRysowanie() {
  zmierz("wypelnienie ekranu", 10, [](int i) { tft.fillScreen(i & 1 ? TLO : ZIELONY); });
  zmierz("gradient linia po linii", 10, [](int) { tloGradient(); });
  zmierz("ekran odtwarzania bez okladki", 10, [](int) { odtwarzanie(); });
  zmierz("5 przyciskow bezposrednio", 10, [](int) { przyciski(); });
  zmierz("5 przyciskow przez duszka", 10, [](int) { przyciskiDuszek(TLO); });
  zmierz("pasek postepu z czasem", 30, [](int i) { pasek(60 + i, 214, TLO); });
  zmierz("sam pasek postepu", 30, [](int i) { tft.fillRect(16, 288, 100 + i, 5, ZIELONY); tft.fillRect(116 + i, 288, 348 - i, 5, CIEMNY); });
  Duszek s(&tft); s.setColorDepth(16);
  if (s.createSprite(320, 60)) { s.fillSprite(ZIELONY); zmierz("wyslanie duszka 320x60", 20, [&](int) { s.pushSprite(0, 0); }); s.deleteSprite(); }
  else Serial.println("BLAD;duszek 320x60");
}
static void testTekst() {
  tft.fillScreen(TLO);
  zmierz("zaladowanie czcionki 28", 10, [](int) { tft.loadFont(CZCIONKA_DUZA); tft.unloadFont(); });
  uint32_t a = wolna(); tft.loadFont(CZCIONKA_DUZA); Serial.printf("CZCIONKA;%s;pamiec=%ld\n", BIBLIOTEKA, (long)a - (long)wolna());
  tft.setTextDatum(TL_DATUM);
  Serial.printf("TEKST;%s;szerokosc=%d;wysokosc=%d\n", BIBLIOTEKA, (int)tft.textWidth(TYTUL), (int)tft.fontHeight());
  // Czas "czyszczenie + napis" to czas, w ktorym oko moze zobaczyc puste miejsce, czyli miganie.
  zmierz("tekst: czyszczenie i napis", 20, [](int) { tft.fillRect(100, 100, 260, 36, TLO); kolorTekstu(tft, BIALY, TLO, false); tft.drawString(TYTUL, 100, 100); });
  zmierz("tekst: napis z tlem", 20, [](int) { kolorTekstu(tft, BIALY, TLO, true); tft.drawString(TYTUL, 100, 100); });
  tft.unloadFont();
  Duszek s(&tft); s.setColorDepth(16);
  if (!s.createSprite(260, 36)) { Serial.println("BLAD;duszek 260x36"); return; }
  s.loadFont(CZCIONKA_DUZA); s.setTextDatum(TL_DATUM);
  auto skladaj = [&] { for (int y = 0; y < 36; y++) s.drawFastHLine(0, y, 260, gradient(100 + y)); kolorTekstu(s, BIALY, CZARNY, false); s.drawString(TYTUL, 0, 0); };
  zmierz("tekst na gradiencie: skladanie w duszku", 20, [&](int) { skladaj(); });
  zmierz("tekst na gradiencie: wyslanie duszka", 20, [&](int) { s.pushSprite(100, 100); });
  s.unloadFont(); s.deleteSprite();
}
static void testJpeg() {
  tft.fillScreen(TLO); bool ok = true;
  Serial.printf("JPEG;rozmiar=%u\n", (unsigned)sizeof(OKLADKA_JPG));
  zmierz("jpeg wspolny: samo dekodowanie", 5, [&](int) { ok &= jpgWspolny(16, 8, false); });
  zmierz("jpeg wspolny: na ekran 200x200", 5, [&](int) { ok &= jpgWspolny(16, 8, true); });
  szczyt("jpeg wspolny", [] { jpgWspolny(16, 8, true); });
  if (jpgWlasny(240, 8, 2.0f / 3)) {
    zmierz("jpeg wlasny biblioteki: na ekran 200x200", 5, [&](int) { ok &= jpgWlasny(240, 8, 2.0f / 3); });
    zmierz("jpeg wlasny biblioteki: 150x150 (1/2)", 5, [&](int) { ok &= jpgWlasny(240, 8, .5f); });
    jpgWlasny(240, 8, 2.0f / 3);
    szczyt("jpeg wlasny biblioteki", [] { jpgWlasny(240, 8, 2.0f / 3); });
  }
  Serial.printf("JPEG;poprawnie=%d;stos_wolny=%u\n", ok, (unsigned)uxTaskGetStackHighWaterMark(nullptr));
  delay(2500);
}
static void testPodswietlenie() {
  tft.fillScreen(TLO);
  for (int p : {10, 20, 50, 100}) {
    ledcWrite(PIN_BL, p == 100 ? 256 : 256 * p / 100); delay(20);
    napis(tft, CZCIONKA_DUZA, (String("Jasność ") + p + "%   ").c_str(), 140, 140, BIALY, TLO, true);
    gpio_input_enable((gpio_num_t)PIN_BL);       // odczyt wlasnego wyjscia: ile czasu pin jest w stanie 1
    uint32_t wys = 0, n = 0, t = micros();
    while (micros() - t < 200000) { wys += gpio_get_level((gpio_num_t)PIN_BL); n++; }
    Serial.printf("PWM;%s;zadane=%d%%;zmierzone=%.1f%%;probek=%lu\n", BIBLIOTEKA, p, 100.0 * wys / n, (unsigned long)n);
    delay(1500);
  }
}
static void testDotyk() {
  uint16_t x, y; int trafien = 0;
  zmierz("odczyt dotyku bez palca", 50, [&](int) { trafien += dotyk(x, y); });
  Serial.printf("DOTYK;%s;falszywe=%d/50;kalibracja=%d\n", BIBLIOTEKA, trafien, jestKalibracja);
}
static void testSiec() {
  WiFi.persistent(true); WiFi.mode(WIFI_STA); pamiec("wifi wlaczone");
  wifi_config_t k = {}; esp_wifi_get_config(WIFI_IF_STA, &k); bool zapisane = k.sta.ssid[0]; memset(&k, 0, sizeof k);
  Serial.printf("SIEC;zapisana=%d\n", zapisane);
  if (zapisane) { WiFi.begin(); for (int i = 0; i < 80 && WiFi.status() != WL_CONNECTED; i++) delay(250); }
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("SIEC;portal=Spotify-test;czekam 5 minut");
    tft.fillScreen(TLO);
    napis(tft, CZCIONKA_DUZA, "Połącz telefon z siecią", 40, 90, BIALY, TLO, true);
    napis(tft, CZCIONKA_DUZA, "Spotify-test", 40, 130, ZIELONY, TLO, true);
    napis(tft, CZCIONKA_MALA, "i wybierz na nim swoje Wi-Fi (5 minut)", 40, 176, SZARY, TLO, true);
    WiFiManager wm; wm.setDebugOutput(false); wm.setConfigPortalTimeout(300);
    if (!wm.startConfigPortal("Spotify-test")) { Serial.println("SIEC;brak polaczenia, pomijam"); return; }
  }
  delay(500); Serial.printf("SIEC;polaczono;rssi=%d\n", WiFi.RSSI()); pamiec("po polaczeniu z wifi");
  for (int i = 0; i < 3; i++) {
    NetworkClientSecure c; c.setCACertBundle(pakietCaStart, pakietCaKoniec - pakietCaStart); bool ok = false; uint32_t t = millis();
    szczyt("laczenie TLS", [&] { ok = c.connect("api.spotify.com", 443); });
    Serial.printf("TLS;ok=%d;ms=%lu\n", ok, (unsigned long)(millis() - t));
    if (!ok) { char b[100]; c.lastError(b, sizeof b); Serial.printf("TLS;blad=%s\n", b); continue; }
    pamiec("TLS otwarte");
    tft.fillScreen(TLO);
    szczyt("TLS otwarte + jpeg wspolny", [] { jpgWspolny(16, 8, true); });
    if (jpgWlasny(240, 8, 2.0f / 3)) szczyt("TLS otwarte + jpeg wlasny", [] { jpgWlasny(240, 8, 2.0f / 3); });
    zmierz("jpeg wspolny przy otwartym TLS", 3, [](int) { jpgWspolny(16, 8, true); });
    int maks = 0; for (int h = 8; h <= 320; h += 4) { Duszek s(&tft); s.setColorDepth(16); if (!s.createSprite(480, h)) break; maks = h; s.deleteSprite(); }
    Serial.printf("DUSZEK;%s;najwiekszy przy TLS=480x%d\n", BIBLIOTEKA, maks);
    Serial.printf("TLS;nadal polaczone=%d\n", c.connected());
    c.stop();
  }
  pamiec("TLS zamkniete");
}

static void testyStart() {
  uint32_t w0 = wolna(), b0 = heap_caps_get_largest_free_block(MALLOC_CAP_8BIT);
  ledcAttach(PIN_BL, 5000, 8); ledcWrite(PIN_BL, 256);
  Serial.begin(115200); delay(1500);
  Serial.printf("\nSTART;%s;spi=%d MHz\n", BIBLIOTEKA, SPI_FREQUENCY / 1000000);
  Serial.printf("PAMIEC;%s;%d;start;wolna=%lu;blok=%lu\n", BIBLIOTEKA, SPI_FREQUENCY / 1000000, (unsigned long)w0, (unsigned long)b0);
  ekranStart(); pamiec("po uruchomieniu ekranu");
  Preferences p; uint16_t d[5];
  if (p.begin("ekran", true)) { jestKalibracja = p.getBytesLength("dotyk") == sizeof d && p.getBytes("dotyk", d, sizeof d) == sizeof d; p.end(); }
  if (jestKalibracja) dotykKalibracja(d);
#ifdef TYLKO_RYSOWANIE
  testRysowanie(); Serial.println("KONIEC"); return;
#endif
  testRysowanie(); testTekst(); testJpeg(); testPodswietlenie(); testDotyk(); testSiec();
  pamiec("koniec"); Serial.println("KONIEC");
}

// ---------- po testach: ekrany do obejrzenia i test trafiania ----------
// Napis na gradiencie skladany w duszku: litery mieszaja sie z prawdziwym tlem, bez odczytu z ekranu.
static void napisGradient(const uint8_t *cz, const char *t, int x, int y, int w, int h, uint16_t fg) {
  Duszek s(&tft); s.setColorDepth(16); if (!s.createSprite(w, h)) { Serial.println("BLAD;duszek napisu"); return; }
  for (int i = 0; i < h; i++) s.drawFastHLine(0, i, w, gradient(y + i));
  napis(s, cz, t, 0, 0, fg, CZARNY, false); s.pushSprite(x, y); s.deleteSprite();
}
static void podpis(bool grad) {
  char b[40]; snprintf(b, sizeof b, "%s %d MHz", BIBLIOTEKA, SPI_FREQUENCY / 1000000);
  if (grad) napisGradient(CZCIONKA_MALA, b, 232, 14, 230, 26, ZIELONY); else napis(tft, CZCIONKA_MALA, b, 232, 14, ZIELONY, TLO, true);
}
static void widok(int nr) {
  if (nr == 0) {
    tloGradient(); jpgWspolny(16, 8, true); przyciskiDuszek(0); podpis(true);
    napisGradient(CZCIONKA_DUZA, TYTUL, 232, 60, 240, 38, BIALY); napisGradient(CZCIONKA_MALA, WYKONAWCA, 232, 104, 240, 26, SZARY);
    pasek(95, 214, gradient(305));
  } else {
    tft.fillScreen(TLO); podpis(false);
    for (int x = 0; x < 200; x += 2) tft.drawFastVLine(16 + x, 40, 80, BIALY);
    for (int y = 0; y < 80; y += 2) tft.drawFastHLine(232, 40 + y, 232, BIALY);
    for (int x = 0; x < 448; x++) { tft.drawFastVLine(16 + x, 130, 25, tft.color565(x * 255 / 447, 0, 0)); tft.drawFastVLine(16 + x, 155, 25, tft.color565(0, x * 255 / 447, 0)); tft.drawFastVLine(16 + x, 180, 25, tft.color565(0, 0, x * 255 / 447)); }
    przyciskiDuszek(TLO); napis(tft, CZCIONKA_MALA, "Dotknij ekranu: test trafiania", 16, 290, SZARY, TLO, true);
  }
}
static bool czekajDotyk(uint16_t &x, uint16_t &y, uint32_t ms) { uint32_t t = millis(); while (millis() - t < ms) { if (dotyk(x, y)) return true; delay(5); } return false; }
static void puszczony() { uint16_t x, y; uint32_t t = millis(); while (millis() - t < 150) { if (dotyk(x, y)) t = millis(); delay(5); } }
static void trafianie() {
  static const int P[5][2] = {{40, 40}, {440, 40}, {240, 160}, {40, 280}, {440, 280}}; float suma = 0; uint16_t x, y;
  for (auto &c : P) {
    tft.fillScreen(CZARNY); tft.drawFastHLine(c[0] - 14, c[1], 29, BIALY); tft.drawFastVLine(c[0], c[1] - 14, 29, BIALY);
    puszczony(); if (!czekajDotyk(x, y, 20000)) return;
    delay(40); uint32_t t = micros(); bool ok = dotyk(x, y); t = micros() - t;
    float e = hypotf((int16_t)x - c[0], (int16_t)y - c[1]);   // poza ekranem biblioteka oddaje liczby ujemne
    suma += e;
    Serial.printf("TRAFIENIE;%s;cel=%d,%d;odczyt=%d,%d;blad=%.1f px;odczyt_us=%lu;ok=%d\n", BIBLIOTEKA, c[0], c[1], (int16_t)x, (int16_t)y, e, (unsigned long)t, ok);
  }
  Serial.printf("TRAFIENIE;%s;sredni blad=%.1f px\n", BIBLIOTEKA, suma / 5);
  tft.fillScreen(TLO); napis(tft, CZCIONKA_DUZA, (String("Średni błąd: ") + String(suma / 5, 1) + " px").c_str(), 100, 140, BIALY, TLO, true);
  puszczony(); delay(4000);
}
static void testyPetla() {
  static int nr = 0; uint16_t x, y; widok(nr); nr ^= 1;
  if (czekajDotyk(x, y, 10000)) { puszczony(); trafianie(); }
}
