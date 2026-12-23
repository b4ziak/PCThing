#pragma GCC optimize("O2")      // domyslne -Os rysuje ulewe za wolno
#include <LovyanGFX.hpp>
#include <stdio.h>
#include <time.h>
#include "EkranZegara.h"
uint8_t *buforRoboczy(size_t &n);          // z Rysowanie.h, ktorego nie da sie tu dolaczyc: ma inny typ Czcionka
namespace { 
#include "ScenaZegara.h"
}
static const char *DNI[] = {"niedziela", "poniedziałek", "wtorek", "środa", "czwartek", "piątek", "sobota"};
static const char *MIESIACE[] = {"stycznia", "lutego", "marca", "kwietnia", "maja", "czerwca", "lipca", "sierpnia", "września", "października", "listopada", "grudnia"};

// Znak stopnia, ktorego nie ma w czcionce zegara: cienki pierscien 8x8.
static uint8_t stopienDane[32]; static const Znak STOPIEN_znaki[] = {{0xB0, 8, 8, 1, -17, 10, 0}}; static const Czcionka STOPIEN = {stopienDane, STOPIEN_znaki, 1};
static void dodajStopien() {
  for (int i = 0; i < 64; i++) { float r = hypotf(i % 8 - 3.5f, i / 8 - 3.5f); int a = (int)(ogranicz(1.25f - fabsf(r - 2.6f), 0, 1) * 15); if (i & 1) stopienDane[i / 2] |= a; else stopienDane[i / 2] = a << 4; }
  const Napis &d = napisy[ileNapisow - 1]; int x = d.x + d.szer; dodajNapis(&STOPIEN, d.y, d.moc, "\u00B0"); napisy[ileNapisow - 1].x = x;
}
static uint32_t poczatek = 0, ostatnia = 0; static int przeglad = 0, przegladOd = 0, przegladDo = 0, reszta = WYS; static float lunaTeraz = 0, czasPrzegladu = 0;
static const uint32_t KLATKA_MS = 60;

// Ciag R2: kolejne miejsca sa daleko od siebie i rowno pokrywaja ekran. Skok to zawsze co najmniej 1/4 wolnego miejsca.
static void przesunNapisy(uint32_t minuta, bool przesuwaj) {
  int x0 = SZER, x1 = 0, y0 = WYS, y1 = 0;
  for (int i = 0; i < ileNapisow; i++) { const Napis &n = napisy[i]; if (n.x < x0) x0 = n.x; if (n.x + n.szer > x1) x1 = n.x + n.szer; if (n.gora < y0) y0 = n.gora; if (n.dol > y1) y1 = n.dol; }
  const int BRZEG = 6; int wx = SZER - 2 * BRZEG - (x1 - x0), wy = WYS - 2 * BRZEG - (y1 - y0); if (wx < 0) wx = 0; if (wy < 0) wy = 0;
  int dx = 0, dy = 10;      // bez przesuwania: srodek ekranu, zawsze na tej samej linii
  if (przesuwaj) { dx = BRZEG - x0 + (int)((uint64_t)(uint32_t)(minuta * 3242174889u) * (wx + 1) >> 32); dy = BRZEG - y0 + (int)((uint64_t)(uint32_t)(minuta * 2447445414u) * (wy + 1) >> 32); }
  for (int i = 0; i < ileNapisow; i++) { Napis &n = napisy[i]; n.x += dx; n.y += dy; n.gora += dy; n.dol += dy; }
  polX0 = x0 + dx - 8; polX1 = x1 + dx + 8; polY0 = y0 + dy - 4; polY1 = y1 + dy + 4;
}

static bool pozycz() { size_t n; uint8_t *p = buforRoboczy(n); rob = n >= sizeof(Robocze) ? (Robocze *)p : nullptr; return rob; }
static void wiersze(lgfx::LovyanGFX &g, int od, int d) {
  uint16_t *w = rob->wiersz; g.startWrite();
  for (int y = od; y < d; y++) { czasWiersza[y] = czasPrzegladu; lunaWiersza[y] = lunaTeraz; rysujWiersz(y, 0, SZER, w); g.pushImage(0, y, SZER, 1, (const lgfx::rgb565_t *)w); }
  g.endWrite();
}
void rysujZegar(lgfx::LovyanGFX &g, uint32_t ms, uint32_t sekundy, const Miejsce &m, const Pogoda *p, bool test, bool calosc, bool przesuwaj) {
  if (!pozycz()) return;
  if (!poczatek) poczatek = ms | 1;
  wyczyscNapisy(); ef = efektDla(sekundy ? p : nullptr); wiatrEf = p ? ogranicz(p->wiatr / 40.0f, 0, 1) : 0;
  czasEf = czasPrzegladu = (ms - poczatek) / 1000.0f + 60; lunaTeraz = luna(czasEf); ustawKrople(); ostatnia = ms;
  if (sekundy) {
    time_t t = sekundy; struct tm lok, utc; localtime_r(&t, &lok); gmtime_r(&t, &utc);
    char godz[16], data[48];
    snprintf(godz, sizeof godz, "%d:%02d", lok.tm_hour, lok.tm_min);
    int n = snprintf(data, sizeof data, "%s, %d %s", DNI[lok.tm_wday], lok.tm_mday, MIESIACE[lok.tm_mon]);
    if (p) snprintf(data + n, sizeof data - n, "   %d", p->temp);
    ustawScene(policzNiebo(utc.tm_yday + 1, utc.tm_hour + utc.tm_min / 60.0f, m.szer, m.dl));
    dodajNapis(&DUZA, 176, 1.0f, godz); dodajNapis(&MALA, 215, 0.9f, data); if (p) dodajStopien();
    if (test) dodajNapis(&MALA, 244, 0.6f, "TEST");
  } else {
    ustawScene(Niebo{-14, false, 0.5f}); dodajNapis(&MALA, 170, 0.9f, "Czekam na godzinę z internetu…");
  }
  przesunNapisy((sekundy ? sekundy : ms / 1000) / 60, przesuwaj);
  przegladOd = ef.mgla > 0 && ef.zachm < 0.12f ? GORA_MGLY : 0; przegladDo = ef.mgla > 0 ? WYS : ef.zachm >= 0.12f ? DOL_CHMUR : 0; przeglad = przegladOd;
  if (calosc) { wiersze(g, 0, WYS); reszta = WYS; } else reszta = 0;
}
// Rysuje tylko to, co sie rusza. Kazda kropla to maly prostokat ze starym i nowym miejscem naraz, wiec nic nie miga.
// Chmury i mgla plyna tak wolno, ze wystarczy odnawiac po kilka wierszy na klatke.
static void prostokat(lgfx::LovyanGFX &g, int x0, int y0, int x1, int y1) {
  uint16_t *b = rob->b; if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (x1 > SZER) x1 = SZER; if (y1 > WYS) y1 = WYS; int s = x1 - x0; if (s <= 0 || y1 <= y0) return;
  int maks = 1024 / s; for (int y = y0; y < y1;) { int n = y1 - y; if (n > maks) n = maks; for (int i = 0; i < n; i++) rysujWiersz(y + i, x0, x1, b + i * s); g.pushImage(x0, y, s, n, (const lgfx::rgb565_t *)b); y += n; }
}
bool animujZegar(lgfx::LovyanGFX &g, uint32_t ms) {
  if (reszta < WYS) {                     // nowa minuta albo pogoda: caly obraz z gory na dol, krople na chwile stoja
    if (!pozycz()) return false;
    int d = reszta + 32; if (d > WYS) d = WYS; wiersze(g, reszta, d); reszta = d; przeglad = przegladOd; ostatnia = ms; return true;
  }
  if ((!ef.ile && !przegladDo) || ms - ostatnia < KLATKA_MS || !pozycz()) return false;
  ostatnia = ms; czasEf = (ms - poczatek) / 1000.0f + 60; static Kropla stare[50]; memcpy(stare, kr, sizeof kr); ustawKrople();
  g.startWrite();
  float px = ef.snieg ? 5 : 3 + (ef.dl / 2 + 1) * (0.10f + 0.08f * wiatrEf), py = ef.snieg ? 3.6f : ef.dl / 2 + 2;
  for (int i = 0; i < ef.ile; i++) {
    Kropla a = stare[i], b = kr[i]; auto pr = [&](float xa, float ya, float xb, float yb) { prostokat(g, (int)floorf(fminf(xa, xb) - px), (int)floorf(fminf(ya, yb) - py), (int)ceilf(fmaxf(xa, xb) + px) + 1, (int)ceilf(fmaxf(ya, yb) + py) + 1); };
    if (fabsf(a.x - b.x) > 14 || fabsf(a.y - b.y) > 24) { pr(a.x, a.y, a.x, a.y); pr(b.x, b.y, b.x, b.y); } else pr(a.x, a.y, b.x, b.y);
  }
  g.endWrite();
  if (przegladDo) {
    if (przeglad == przegladOd) { czasPrzegladu = czasEf; lunaTeraz = luna(czasEf); }
    int ile = ef.burza && lunaTeraz + luna(czasEf) > 0 ? 16 : 8, d = przeglad + ile; if (d > przegladDo) d = przegladDo;
    if (ef.mgla > 0 && ef.zachm >= 0.12f && d > DOL_CHMUR && d < GORA_MGLY) d = GORA_MGLY;
    if (!(ef.mgla > 0 && przeglad >= DOL_CHMUR && przeglad < GORA_MGLY)) wiersze(g, przeglad, d);
    przeglad = d >= przegladDo ? przegladOd : d;
  }
  return true;
}
#ifdef LGFX_LINUX_FB
void gdzieNapisy(int &a, int &b, int &c, int &d) { a = polX0 + 8; b = polY0 + 4; c = polX1 - 8; d = polY1 - 4; }
void sprawdzCalosc(lgfx::LovyanGFX &g) { if (!pozycz()) return; uint16_t *w = rob->wiersz; for (int y = 0; y < WYS; y++) { rysujWiersz(y, 0, SZER, w); g.pushImage(0, y, SZER, 1, (const lgfx::rgb565_t *)w); } }      // test: caly obraz bez zmiany chwili
#endif
