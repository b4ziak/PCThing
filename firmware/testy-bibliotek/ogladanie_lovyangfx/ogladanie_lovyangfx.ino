// LovyanGFX: kalibracja, trafianie, kolory, tekst i przyciski do obejrzenia. Budowanie: narzedzia/test.sh
// Kazdy ekran czeka na dotkniecie. Przycisk BOOT powtarza kalibracje.
#include <algorithm>
#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include <dane_testowe.h>
#define BIBLIOTEKA "LovyanGFX"

struct Punkt { int x, y; };   // przed pierwsza funkcja, bo Arduino wstawia tam deklaracje

class Ekran : public lgfx::LGFX_Device {
  lgfx::Panel_ILI9488 panel;
  lgfx::Bus_SPI szyna;
  lgfx::Touch_XPT2046 dotyk;
public:
  Ekran() {
    { auto c = szyna.config();
      c.spi_host = VSPI_HOST; c.spi_mode = 0;
      c.freq_write = SPI_FREQUENCY; c.freq_read = 16000000;
      c.spi_3wire = false; c.use_lock = true; c.dma_channel = SPI_DMA_CH_AUTO;
      c.pin_sclk = 18; c.pin_mosi = 23; c.pin_miso = 19; c.pin_dc = 2;
      szyna.config(c); panel.setBus(&szyna); }
    { auto c = panel.config();
      c.pin_cs = 15; c.pin_rst = 4; c.pin_busy = -1;
      c.panel_width = 320; c.panel_height = 480;
      c.readable = false;      // SDO ekranu nie jest podlaczone
      c.invert = true; /* panel IPS: bez tego kolory sa jak na negatywie */ c.rgb_order = false; c.dlen_16bit = false; c.bus_shared = true;
      panel.config(c); }
    { auto c = dotyk.config();
      c.spi_host = VSPI_HOST; c.freq = SPI_TOUCH_FREQUENCY; c.bus_shared = true;
      c.pin_sclk = 18; c.pin_mosi = 23; c.pin_miso = 19; c.pin_cs = 21; c.pin_int = -1;
      dotyk.config(c); panel.setTouch(&dotyk); }
    setPanel(&panel);
  }
};
using Duszek = LGFX_Sprite;
Ekran tft;

void ekranStart() { tft.init(); tft.setRotation(1); tft.setSwapBytes(true); }
void ekranKoniec() { tft.waitDMA(); }
template <class G> void kolorTekstu(G &g, uint16_t fg, uint16_t bg, bool tlo) { if (tlo) g.setTextColor(fg, bg); else g.setTextColor(fg); }
// Gladkie ksztalty mieszaja krawedz z tym, co odczytaja z ekranu. Tu odczytu nie ma,
// wiec bezposrednio na ekranie krawedz miesza sie z czernia; w duszku jest poprawna.
template <class G> void kolko(G &g, int x, int y, int r, uint16_t k, uint16_t) { g.fillSmoothCircle(x, y, r, k); }
template <class G> void zaokr(G &g, int x, int y, int w, int h, int r, uint16_t k, uint16_t) { g.fillSmoothRoundRect(x, y, w, h, r, k); }
bool jpgWlasny(int x, int y, float s) { return tft.drawJpg(OKLADKA_JPG, sizeof(OKLADKA_JPG), x, y, 200, 200, 0, 0, s, s); }

// Przelicza kalibracje zapisana przez TFT_eSPI (rotacja 1) na 4 narozniki w rotacji 0.
void dotykKalibracja(uint16_t *d) {
  uint16_t p[8];
  for (int i = 0; i < 4; i++) {
    float X0 = (i & 2) ? 319 : 0, Y0 = (i & 1) ? 479 : 0;
    float sx = Y0, sy = 319 - X0;
    if (d[4] & 2) sx = 480 - sx;
    if (d[4] & 4) sy = 320 - sy;
    uint16_t a = d[0] + sx * d[1] / 480, b = d[2] + sy * d[3] / 320;
    p[i * 2] = (d[4] & 1) ? b : a;
    p[i * 2 + 1] = (d[4] & 1) ? a : b;
  }
  tft.setTouchCalibrate(p);
}
bool dotyk(uint16_t &x, uint16_t &y) { return tft.getTouch(&x, &y); }

#include <testy_wspolne.h>
#include "ikona_petli.h"

static uint16_t stara[5]; static bool jestStara = false;   // kalibracja z 04_kwadraty: tylko odczyt, do porownania
static const Punkt ROGI[4] = {{40, 40}, {440, 40}, {40, 280}, {440, 280}};
static const Punkt CELE[5] = {{80, 60}, {400, 60}, {240, 160}, {80, 260}, {400, 260}};

static void srodek(const char *t, int y, const uint8_t *cz = CZCIONKA_DUZA) {
  tft.loadFont(cz); int w = tft.textWidth(t); tft.unloadFont(); napis(tft, cz, t, 240 - w / 2, y, BIALY, CZARNY, true);
}
static void czekajPuszczenie() { lgfx::touch_point_t p; uint32_t t = millis(); while (millis() - t < 200) { if (tft.getTouchRaw(&p)) t = millis(); delay(5); } }
static bool boot() { if (digitalRead(0)) return false; Serial.println("BOOT;kalibracja od nowa"); Preferences p; p.begin("testy", false); p.putBool("kalibruj", true); p.end(); delay(300); ESP.restart(); return true; }
// Mediana 15 probek zebranych, gdy palec juz lezy; krotsze dotkniecia sa pomijane.
static Punkt surowy() {
  czekajPuszczenie(); lgfx::touch_point_t p;
  for (;;) {
    boot(); if (!tft.getTouchRaw(&p)) { delay(5); continue; }
    delay(40); int x[15], y[15], n = 0;
    while (n < 15 && tft.getTouchRaw(&p)) { x[n] = p.x; y[n++] = p.y; delay(4); }
    if (n < 15) continue;
    std::sort(x, x + 15); std::sort(y, y + 15);
    Serial.printf("SUROWE;x=%d..%d..%d;y=%d..%d..%d\n", x[0], x[7], x[14], y[0], y[7], y[14]);
    return {x[7], y[7]};
  }
}
static void dalej() { Serial.println("czekam na dotkniecie"); surowy(); czekajPuszczenie(); }
static void krzyzyk(Punkt c, const char *t) {
  tft.fillScreen(CZARNY); srodek(t, c.y == 160 ? 200 : 145, CZCIONKA_MALA);
  tft.drawFastHLine(c.x - 15, c.y, 31, BIALY); tft.drawFastVLine(c.x, c.y - 15, 31, BIALY);
}
// Rozwiazuje a*rx + b*ry + c = cel metoda najmniejszych kwadratow (4 punkty).
static bool dopasuj(const Punkt *r, const float *cel, float *w) {
  double m[3][4] = {};
  for (int i = 0; i < 4; i++) { double v[4] = {(double)r[i].x, (double)r[i].y, 1, cel[i]}; for (int a = 0; a < 3; a++) for (int b = 0; b < 4; b++) m[a][b] += v[a] * v[b]; }
  for (int k = 0; k < 3; k++) {
    int g = k; for (int i = k; i < 3; i++) if (fabs(m[i][k]) > fabs(m[g][k])) g = i;
    if (fabs(m[g][k]) < 1e-6) return false;
    for (int j = 0; j < 4; j++) std::swap(m[k][j], m[g][j]);
    for (int i = 0; i < 3; i++) if (i != k) { double f = m[i][k] / m[k][k]; for (int j = 0; j < 4; j++) m[i][j] -= f * m[k][j]; }
  }
  for (int i = 0; i < 3; i++) w[i] = m[i][3] / m[i][i];
  return true;
}
static Punkt naEkran(Punkt r) { lgfx::touch_point_t p; p.x = r.x; p.y = r.y; tft.convertRawXY(&p, 1); return {p.x, p.y}; }
static Punkt staryWzor(Punkt r) {      // ten sam wzor co w TFT_eSPI, ale na liczbach ze znakiem
  int a = (stara[4] & 1) ? r.y : r.x, b = (stara[4] & 1) ? r.x : r.y;
  int x = (a - stara[0]) * 480 / stara[1], y = (b - stara[2]) * 320 / stara[3];
  return {(stara[4] & 2) ? 480 - x : x, (stara[4] & 4) ? 320 - y : y};
}
static void kalibruj() {
  for (;;) {
    Punkt r[4]; float X[4], Y[4], w[6];
    for (int i = 0; i < 4; i++) {
      krzyzyk(ROGI[i], (String("Kalibracja ") + (i + 1) + "/4: przytrzymaj środek krzyżyka").c_str());
      r[i] = surowy(); X[i] = 319 - ROGI[i].y; Y[i] = ROGI[i].x;       // panel liczy w rotacji 0
      Serial.printf("KALIBRACJA;cel=%d,%d;surowe=%d,%d\n", ROGI[i].x, ROGI[i].y, r[i].x, r[i].y);
    }
    if (dopasuj(r, X, w) && dopasuj(r, Y, w + 3)) {
      static_cast<lgfx::Panel_Device *>(tft.getPanel())->setCalibrateAffine(w); float maks = 0;
      for (int i = 0; i < 4; i++) { Punkt p = naEkran(r[i]); maks = max(maks, hypotf(p.x - ROGI[i].x, p.y - ROGI[i].y)); }
      Serial.printf("KALIBRACJA;niezgodnosc punktow=%.1f px\n", maks);
      if (maks < 15) { Preferences p; p.begin("testy", false); p.putBytes("dotyk6", w, sizeof w); p.putBool("kalibruj", false); p.end(); return; }
    }
    tft.fillScreen(CZARNY); srodek("Punkty się nie zgadzają, jeszcze raz", 145); delay(2000);
  }
}
static void trafianieNowe() {
  float suma = 0, sumaS = 0, maks = 0;
  for (int i = 0; i < 5; i++) {
    krzyzyk(CELE[i], (String("Traf w krzyżyk ") + (i + 1) + "/5").c_str());
    Punkt r = surowy(), p = naEkran(r); float e = hypotf(p.x - CELE[i].x, p.y - CELE[i].y); suma += e; maks = max(maks, e);
    Serial.printf("TRAFIENIE;cel=%d,%d;surowe=%d,%d;nowa=%d,%d;blad=%.1f px", CELE[i].x, CELE[i].y, r.x, r.y, p.x, p.y, e);
    if (jestStara) { Punkt s = staryWzor(r); float f = hypotf(s.x - CELE[i].x, s.y - CELE[i].y); sumaS += f; Serial.printf(";stara=%d,%d;blad=%.1f px", s.x, s.y, f); }
    Serial.println();
  }
  Serial.printf("TRAFIENIE;sredni=%.1f px;najwiekszy=%.1f px;stara kalibracja sredni=%.1f px\n", suma / 5, maks, sumaS / 5);
  tft.fillScreen(CZARNY); srodek((String("Średni błąd: ") + String(suma / 5, 1) + " px").c_str(), 90);
  srodek((String("Największy: ") + String(maks, 1) + " px").c_str(), 135); srodek("Dotknij, żeby przejść dalej", 220, CZCIONKA_MALA); dalej();
}
static void probki(const char *lit) {
  tft.fillScreen(CZARNY); static const uint16_t K[5] = {0xF800, 0x07E0, 0x001F, BIALY, CZARNY};
  static const char *N[5] = {"czerwony", "zielony", "niebieski", "biały", "czarny"};
  for (int i = 0; i < 5; i++) { tft.fillRect(12 + i * 92, 70, 86, 110, K[i]); tft.drawRect(12 + i * 92, 70, 86, 110, 0x7BEF); napis(tft, CZCIONKA_MALA, N[i], 14 + i * 92, 188, BIALY, CZARNY, true); }
  srodek(lit, 18); srodek("Czy podpisy zgadzają się z kolorami? Dotknij: dalej", 260, CZCIONKA_MALA);
}
static void ekranKolory() { probki("Kolory po poprawce"); dalej(); }
static void ekranTekst() {
  auto szyna = tft.getPanel()->getBus();
  for (int i = 0; i < 2; i++) {
    int y0 = i * 110; szyna->setClock(i ? 27000000 : 40000000);
    tft.startWrite(); for (int y = y0; y < y0 + 110; y++) tft.drawFastHLine(0, y, 480, gradient(y)); tft.endWrite();
    napisGradient(CZCIONKA_MALA, i ? "27 MHz" : "40 MHz", 16, y0 + 8, 90, 26, ZIELONY);
    napisGradient(CZCIONKA_DUZA, TYTUL, 16, y0 + 34, 260, 38, BIALY); napisGradient(CZCIONKA_MALA, WYKONAWCA, 16, y0 + 74, 260, 26, SZARY);
    tft.waitDMA();
  }
  szyna->setClock(40000000);
  tft.startWrite(); for (int y = 220; y < 320; y++) tft.drawFastHLine(0, y, 480, gradient(y)); tft.endWrite();
  napisGradient(CZCIONKA_MALA, "Stary sposób, z błędem (40 MHz)", 16, 226, 330, 26, ZIELONY);
  napis(tft, CZCIONKA_DUZA, TYTUL, 16, 254, BIALY, 0, false);
  napisGradient(CZCIONKA_MALA, "Dotknij: dalej", 340, 290, 130, 26, SZARY);
}
void setup() {
  ledcAttach(PIN_BL, 5000, 8); ledcWrite(PIN_BL, 256); pinMode(0, INPUT_PULLUP);
  Serial.begin(115200); ekranStart(); Serial.println("START;ogladanie LovyanGFX");
  Preferences p; if (p.begin("ekran", true)) { jestStara = p.getBytesLength("dotyk") == sizeof stara && p.getBytes("dotyk", stara, sizeof stara) == sizeof stara && stara[1] && stara[3]; p.end(); }
  if (jestStara) Serial.printf("STARA;%u,%u,%u,%u,%u\n", stara[0], stara[1], stara[2], stara[3], stara[4]);
  float w[6]; bool jest = false;
  if (p.begin("testy", true)) { jest = !p.getBool("kalibruj", false) && p.getBytesLength("dotyk6") == sizeof w && p.getBytes("dotyk6", w, sizeof w) == sizeof w; p.end(); }
  Serial.printf("KALIBRACJA;wczytana=%d\n", jest);
  if (jest) static_cast<lgfx::Panel_Device *>(tft.getPanel())->setCalibrateAffine(w);
  else { kalibruj(); trafianieNowe(); ekranKolory(); }
}

// ---------- zapetlanie: 0 wylaczone, 1 album lub playlista, 2 jeden utwor ----------
static int petla = 0;
static void nalozMaske(Duszek &s, const uint8_t *m, int x0, int y0, uint32_t rgb) {   // miesza z tym, co juz jest w duszku
  for (int y = 0; y < PETLA_H; y++) for (int x = 0; x < PETLA_W; x++) {
    int a = m[y * PETLA_W + x]; if (!a) continue;
    auto t = s.readPixelRGB(x0 + x, y0 + y);
    s.drawPixel(x0 + x, y0 + y, s.color888((((rgb >> 16) & 255) * a + t.R8() * (255 - a)) / 255, (((rgb >> 8) & 255) * a + t.G8() * (255 - a)) / 255, ((rgb & 255) * a + t.B8() * (255 - a)) / 255));
  }
}
static void przyciskPetli(uint16_t tlo) {      // tlo 0: gradient
  Duszek s(&tft); s.setColorDepth(16); if (!s.createSprite(66, 66)) { Serial.println("BLAD;duszek petli"); return; }
  for (int y = 0; y < 66; y++) s.drawFastHLine(0, y, 66, tlo ? tlo : gradient(213 + y));
  kolko(s, 33, 33, 24, CIEMNY, 0);
  static const uint8_t *const M[3] = {PETLA_WYL, PETLA_ALBUM, PETLA_UTWOR};
  nalozMaske(s, M[petla], 17, 17, petla ? 0x1ED760 : 0xB3B3B3);       // srodek petli (12,12) na srodku przycisku
  if (petla == 2) nalozMaske(s, PETLA_JEDYNKA, 17, 17, 0x121212);
  s.pushSprite(416 - 33, 213); s.deleteSprite();
}
static void ekranPrzyciski() {
  static const char *N[3] = {"wyłączone", "album lub playlista", "jeden utwór"};
  Serial.println("EKRAN;przyciski"); widok(1);
  for (;;) {
    przyciskPetli(TLO); tft.fillRect(0, 288, 480, 32, TLO);
    napis(tft, CZCIONKA_MALA, (String("Zapętlanie: ") + N[petla] + ". Dotknij obok: dalej").c_str(), 16, 290, SZARY, TLO, true);
    Serial.printf("PETLA;%d\n", petla);
    Punkt p = naEkran(surowy()); czekajPuszczenie();
    if (hypotf(p.x - 416, p.y - 246) > 40) return;
    petla = (petla + 1) % 3;
  }
}
void loop() {
  ekranPrzyciski();
  Serial.println("EKRAN;tekst"); ekranTekst(); dalej();
  Serial.println("EKRAN;odtwarzanie"); widok(0); przyciskPetli(0); dalej();
}
