#include "OkladkaJpg.h"
#include <lgfx/utility/lgfx_tjpgd.h>
#include <stdlib.h>
#include <string.h>
#ifdef ARDUINO
#include <esp_heap_caps.h>
#endif
static void pisz32(uint8_t *cel, uint32_t od, uint8_t c) { volatile uint32_t *w = (volatile uint32_t *)cel + (od >> 2); int b = (od & 3) * 8; uint32_t v = b ? *w : 0; *w = (v & ~(255u << b)) | (uint32_t)c << b; }
static uint8_t czyt32(const uint8_t *z, uint32_t od) { return ((const volatile uint32_t *)z)[od >> 2] >> (od & 3) * 8; }
bool obrazRezerwuj(Obraz &o, uint32_t n, bool duzy) {
  obrazZwolnij(o); uint32_t c = (n + 3) & ~3u;
#ifdef ARDUINO
  if (duzy) {
    uint32_t i = heap_caps_get_largest_free_block(MALLOC_CAP_EXEC) & ~3u; if (i > c) i = c;
    if (i >= 4096) o.a = (uint8_t *)heap_caps_malloc(i, MALLOC_CAP_EXEC);
    o.na = o.a ? i : 0;
    if (o.na < c && heap_caps_get_free_size(MALLOC_CAP_8BIT) < c - o.na + 8000) { obrazZwolnij(o); return false; }     // nie zabieraj pamieci polaczeniu; bez okladki da sie zyc
  }
#else
  if (duzy && c > 12000) { o.a = (uint8_t *)malloc(12000); o.na = 12000; }       // na komputerze zawsze dwa kawalki, zeby to tez bylo sprawdzane
#endif
  if (o.na < c && !(o.b = (uint8_t *)malloc(c - o.na))) { obrazZwolnij(o); return false; }
  o.n = n; return true;
}
void obrazZwolnij(Obraz &o) { free(o.a); free(o.b); o = {}; }
void obrazZapisz(Obraz &o, uint32_t od, const char *d, uint32_t k) { for (uint32_t i = 0; i < k; i++, od++) if (od < o.na) pisz32(o.a, od, d[i]); else pisz32(o.b, od - o.na, d[i]); }
void obrazCzytaj(uint8_t *cel, const Obraz &o, uint32_t od, uint32_t k) { for (uint32_t i = 0; i < k; i++, od++) cel[i] = od < o.na ? czyt32(o.a, od) : czyt32(o.b, od - o.na); }
struct Sesja {
  const Obraz *o; uint32_t p = 0;
  lgfx::LovyanGFX *g = nullptr; int x = 0, y = 0, bok = 0, szer = 0, wys = 0;
  uint16_t *suma = nullptr; int suW = 0, wierszCel = 0;                 // suma: [wiersz][x*3], wagi *64
  uint32_t kosz[13][5] = {};           // 12 barw i szarosci: suma r, g, b, wag, liczba pikseli
};
static uint32_t czytaj(void *sesja, uint8_t *b, uint32_t k) { Sesja *s = (Sesja *)sesja; if (k > s->o->n - s->p) k = s->o->n - s->p; if (b) obrazCzytaj(b, *s->o, s->p, k); s->p += k; return k; }

// Panel ma 6 bitow na kolor. RGB565 obcinalo ciemne czesci okladki do krokow po 8 i robil sie z tego pionowy grzebien,
// dlatego wiersz idzie jako RGB888, z rozproszeniem do 6 bitow.
// Kazdy piksel zrodla dzieli sie miedzy piksele celu wedlug pola (bok/szer <= 1, wiec najwyzej 2x2).
static void wiersz(Sesja *s) {
  static const uint8_t M[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
  uint8_t w[240 * 3]; uint16_t *z = s->suma; const uint8_t *m = M[(s->y + s->wierszCel) & 3]; uint32_t pole = (uint32_t)(((uint64_t)s->szer * s->wys * 64) / ((uint32_t)s->bok * s->bok)); if (!pole) pole = 1;
  for (int x = 0; x < s->bok; x++) { for (int i = 0; i < 3; i++) { uint32_t k = ((uint32_t)z[x * 3 + i] * 63 * 16 / pole + m[x & 3] * 255 + 127) / (255 * 16); if (k > 63) k = 63; w[x * 3 + 2 - i] = k << 2 | k >> 4; } }
  s->g->pushImage(s->x, s->y + s->wierszCel, s->bok, 1, (const lgfx::rgb888_t *)w);
  memmove(z, z + s->bok * 3, (s->suW - 1) * s->bok * 3 * 2); memset(z + (s->suW - 1) * s->bok * 3, 0, s->bok * 3 * 2); s->wierszCel++;
}
static uint32_t blok(void *sesja, void *bmp, JRECT *o) {
  Sesja *s = (Sesja *)sesja; const uint8_t *q = (const uint8_t *)bmp; int bok = s->bok, sz = s->szer, wy = s->wys;
  for (int sy = o->top; sy <= (int)o->bottom; sy++) {
    int a = sy * bok, y0 = a / wy, y1 = (a + bok - 1) / wy, wa = y1 > y0 ? y1 * wy - a : bok;         // czesc wiersza trafiajaca do y0
    for (int sx = o->left; sx <= (int)o->right; sx++, q += 3) {
      int c = sx * bok, x0 = c / sz, x1 = (c + bok - 1) / sz, wb = x1 > x0 ? x1 * sz - c : bok;
      for (int j = 0; j < 2; j++) { int wj = j ? bok - wa : wa; if (!wj) continue; int yy = (j ? y1 : y0) - s->wierszCel; if (yy < 0 || yy >= s->suW) continue;
        for (int i = 0; i < 2; i++) { int wi = i ? bok - wb : wb; if (!wi) continue; uint16_t *z = s->suma + (yy * bok + (i ? x1 : x0)) * 3; uint32_t w = (uint32_t)wj * wi * 64 / ((uint32_t)bok * bok); z[0] += q[0] * w; z[1] += q[1] * w; z[2] += q[2] * w; } }
    }
  }
  if ((int)o->right >= sz - 1) { int gotowe = ((int)o->bottom + 1) * bok / wy; while (s->wierszCel < gotowe) wiersz(s); }
  return 1;
}
static uint32_t kolor(void *sesja, void *bmp, JRECT *o) {
  Sesja *s = (Sesja *)sesja; const uint8_t *q = (const uint8_t *)bmp; int n = (o->right - o->left + 1) * (o->bottom - o->top + 1);
  for (int i = 0; i < n; i++, q += 3) {
    int r = q[0], g = q[1], b = q[2], M = r > g ? r : g, m = r < g ? r : g; if (b > M) M = b; if (b < m) m = b;
    int d = M - m, k = 12, w = 1;
    if (d > 30) { int h = M == r ? 60 * (g - b) / d : M == g ? 120 + 60 * (b - r) / d : 240 + 60 * (r - g) / d; k = ((h + 375) % 360) / 30; w = 1 + d / 32; }
    uint32_t *z = s->kosz[k]; z[0] += r * w; z[1] += g * w; z[2] += b * w; z[3] += w; z[4]++;
  }
  return 1;
}
static const int PULA = 3900;       // tyle samo co w LovyanGFX
bool rysujJpg(lgfx::LovyanGFX &g, int x, int y, int bok, const Obraz &o, uint8_t *robocze, size_t ile) {
  Sesja s; s.o = &o; s.g = &g; s.x = x; s.y = y; s.bok = bok; void *pula = robocze;
  lgfxJdec j; bool ok = lgfx_jd_prepare(&j, czytaj, pula, PULA, &s) == JDR_OK && j.width && j.height;
  int skala = 0; if (ok) while (skala < 3 && (j.width >> (skala + 1)) >= bok && (j.height >> (skala + 1)) >= bok) skala++;
  if (ok) { s.szer = j.width >> skala; s.wys = j.height >> skala; if (s.szer < bok || s.wys < bok) { s.bok = bok = s.szer < s.wys ? s.szer : s.wys; } ok = bok > 0 && bok <= 240; }
  if (ok) { s.suW = (j.msy * 8 >> skala) * bok / s.wys + 3; size_t t = s.suW * bok * 3 * 2; s.suma = (uint16_t *)(robocze + PULA + 4); ok = PULA + 4 + t <= ile; if (ok) memset(s.suma, 0, t); }
  if (ok) { g.startWrite(); ok = lgfx_jd_decomp(&j, blok, skala) == JDR_OK; g.endWrite(); }
  return ok;
}
uint32_t kolorJpg(const Obraz &o) {
  Sesja s; s.o = &o; void *pula = malloc(PULA); if (!pula) return 0; lgfxJdec j; bool ok = lgfx_jd_prepare(&j, czytaj, pula, PULA, &s) == JDR_OK && lgfx_jd_decomp(&j, kolor, 3) == JDR_OK; free(pula);
  // Barwa, ktorej jest najwiecej. Czern i szarosc wygrywaja dopiero, gdy zadna barwa nie zajmuje 8% okladki.
  uint32_t *z = s.kosz[0], n = 0; for (auto &k : s.kosz) { n += k[4]; if (&k != &s.kosz[12] && k[4] > z[4]) z = k; }
  if (z[4] * 100 < n * 8) z = s.kosz[12];
  if (!ok || !z[3]) return 0;
  uint32_t r = z[0] / z[3], g = z[1] / z[3], b = z[2] / z[3];
  return (r << 16 | g << 8 | b) | 0x010101;
}
