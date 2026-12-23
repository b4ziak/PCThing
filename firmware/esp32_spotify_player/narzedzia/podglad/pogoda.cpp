// Podglad efektow pogody na komputerze i sprawdzenie, ze animacja nie zostawia sladow. Uzycie: pogoda <katalog>
#include <LovyanGFX.hpp>
#include <chrono>
#include "EkranZegara.h"
#include "Rysowanie.h"
void setup() {} void loop() {}
static LGFX_Sprite a, b;
static void zapisz(LGFX_Sprite &s, const std::string &n) { FILE *f = fopen(n.c_str(), "wb"); fprintf(f, "P6 480 320 255\n"); for (int y = 0; y < 320; y++) for (int x = 0; x < 480; x++) { auto q = s.readPixelRGB(x, y); fputc(q.r, f); fputc(q.g, f); fputc(q.b, f); } fclose(f); }
int main(int, char **v) {
  rysowanieStart(); setenv("TZ", "CET-1CEST,M3.5.0,M10.5.0/3", 1); tzset(); for (auto s : {&a, &b}) { s->setColorDepth(16); s->createSprite(480, 320); s->setSwapBytes(true); }
  struct { const char *n; Pogoda p; } T[] = {{"00_bezchmurnie", {0, 3, 0, 5}}, {"02_czesciowe_chmury", {2, 7, 45, 12}}, {"03_pochmurno", {3, 4, 100, 10}}, {"45_mgla", {45, 1, 60, 2}}, {"53_mzawka", {53, 6, 90, 6}}, {"61_slaby_deszcz", {61, 8, 95, 10}}, {"65_ulewa", {65, 9, 100, 25}}, {"73_snieg", {73, -2, 100, 8}}, {"95_burza", {95, 17, 100, 20}}};
  Miejsce m{"", 52, 19}; int zle = 0; uint32_t DZIEN = 1789984800, NOC = 1789984800 + 11 * 3600;      // 21.09.2026 12:00 i 23:00
  for (int nc = 0; nc < 2; nc++) for (auto &t : T) {
    uint32_t s = nc ? NOC : DZIEN, ms = 100000; rysujZegar(a, ms, s, m, &t.p); double naj = 0; int kl = 0; bool l = false; uint32_t kon = ms + 60000;
    for (; ms < kon; ms += 20) { auto p = std::chrono::steady_clock::now(); if (animujZegar(a, ms)) { kl++; double d = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - p).count(); if (d > naj) naj = d; } }
    rysujZegar(a, ms, s + 60, m, &t.p, false, false); for (uint32_t k = ms + 6000; ms < k; ms += 20) animujZegar(a, ms);      // zmiana minuty po kawalku
    zapisz(a, std::string(v[1]) + (nc ? "/noc_" : "/dzien_") + t.n + ".ppm");
    // Slady: obraz po minucie animacji porownany z calkiem nowym. Chmury moga sie roznic o ulamek piksela.
    b.fillScreen(0); extern void sprawdzCalosc(lgfx::LovyanGFX &g); sprawdzCalosc(b); int r = 0; for (int y = 0; y < 320; y++) for (int x = 0; x < 480; x++) r += a.readPixel(x, y) != b.readPixel(x, y);
    bool dobrze = r == 0; zle += !dobrze; printf("%s %s %s: klatek %d, najdluzsza %.2f ms, innych pikseli %d\n", dobrze ? "OK  " : "ZLE ", nc ? "noc  " : "dzien", t.n, kl, naj, r); (void)l;
  }
  printf("POGODA zle %d\n", zle); return zle;
}
