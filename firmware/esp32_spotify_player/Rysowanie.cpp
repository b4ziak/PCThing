#include "Rysowanie.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "Zasoby.h"

static uint16_t *bufor = nullptr;               // RGB565, bajty zamienione (tak trzyma je LGFX_Sprite)
static LGFX_Sprite pasek;
static lgfx::VLWfont czcionki[4];
static lgfx::PointerWrapper dane[4];

static inline uint16_t zamien(uint16_t v) { return (v >> 8) | (v << 8); }
static inline int R(uint32_t c) { return (c >> 16) & 255; }
static inline int G(uint32_t c) { return (c >> 8) & 255; }
static inline int B(uint32_t c) { return c & 255; }
uint32_t mieszajKolory(uint32_t a, uint32_t b, float t) {
  return ((uint32_t)(R(a) + (R(b) - R(a)) * t) << 16) | ((uint32_t)(G(a) + (G(b) - G(a)) * t) << 8) | (uint32_t)(B(a) + (B(b) - B(a)) * t);
}
uint32_t tonTla(uint32_t k) {
  float c[3] = {R(k) / 255.0f, G(k) / 255.0f, B(k) / 255.0f}, M = fmaxf(c[0], fmaxf(c[1], c[2])), m = fminf(c[0], fminf(c[1], c[2]));
  float s = M > 0 ? (M - m) / M : 0, barwny = fminf(1, fmaxf(0, (s - 0.05f) / 0.17f));      // 0: czarno-biala, 1: kolorowa; plynnie, bez skoku
  float ns = fminf(0.88f, fmaxf(s, fminf(0.55f, s * 2.5f)) * 1.1f), szary = 0.3f + 0.25f * M, v = szary + (0.62f - szary) * barwny;
  for (float &x : c) x = v * (1 - (M > m ? (M - x) / (M - m) : 0) * ns);
  float jasn = 0.2126f * powf(c[0], 2.2f) + 0.7152f * powf(c[1], 2.2f) + 0.0722f * powf(c[2], 2.2f), w = jasn > 0.13f ? powf(0.13f / jasn, 1 / 2.2f) : 1;
  return (uint32_t)(c[0] * w * 255) << 16 | (uint32_t)(c[1] * w * 255) << 8 | (uint32_t)(c[2] * w * 255);
}
bool rysowanieStart() {
  if (bufor) return true;
  bufor = (uint16_t *)malloc(PASEK_PIKSELE * 2); if (!bufor) return false;
  const uint8_t *z[4] = {CZ_TYTUL, CZ_NAGLOWEK, CZ_TEKST, CZ_MALA};
  const uint32_t n[4] = {sizeof CZ_TYTUL, sizeof CZ_NAGLOWEK, sizeof CZ_TEKST, sizeof CZ_MALA};
  for (int i = 0; i < 4; i++) { dane[i].set(z[i], n[i]); if (!czcionki[i].loadFont(&dane[i])) return false; }
  pasek.setBuffer(bufor, 480, 40, 16);
  return true;
}
uint8_t *buforRoboczy(size_t &n) { n = bufor ? PASEK_PIKSELE * 2 : 0; return (uint8_t *)bufor; }
int szerokoscTekstu(Czcionka c, const char *t) { pasek.setFont(&czcionki[(int)c]); return pasek.textWidth(t); }

Plotno::Plotno(int x, int y, int w, int h) : px(x), py(y), pw(w), ph(h) { pasek.setBuffer(bufor, w, h, 16); pasek.clearClipRect(); }
void Plotno::wyslij(lgfx::LovyanGFX &e) { pasek.pushSprite(&e, px, py); }

uint32_t Plotno::kolorTla(int y) const { return mieszajKolory(tg, td, y < 0 ? 0 : y > 319 ? 1 : y / 319.0f); }
void Plotno::tlo(uint32_t gora, uint32_t dol) {
  tg = gora; td = dol;
  if (gora == dol) { pasek.fillScreen(gora); return; }
  static const uint8_t M[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
  for (int y = 0; y < ph; y++) {
    float t = (py + y) / 319.0f, r = R(gora) + (R(dol) - R(gora)) * t, g = G(gora) + (G(dol) - G(gora)) * t, b = B(gora) + (B(dol) - B(gora)) * t;
    uint16_t w[4];
    for (int i = 0; i < 4; i++) {
      float d = (M[(py + y) & 3][i] + 0.5f) / 16; int rr = r * 31 / 255 + d, gg = g * 63 / 255 + d, bb = b * 31 / 255 + d;
      w[i] = zamien(((rr > 31 ? 31 : rr) << 11) | ((gg > 63 ? 63 : gg) << 5) | (bb > 31 ? 31 : bb));
    }
    uint16_t *o = bufor + y * pw; for (int x = 0; x < pw; x++) o[x] = w[(px + x) & 3];
  }
}
void Plotno::ramka(int x, int y, int w, int h, int r, uint32_t k) {
  if (w <= 0 || h <= 0 || !widac(x, y, w, h)) return;
  if (r) pasek.fillSmoothRoundRect(x - px, y - py, w, h, r, k); else pasek.fillRect(x - px, y - py, w, h, k);
}
void Plotno::kolo(int x, int y, int r, uint32_t k) { if (widac(x - r, y - r, 2 * r + 1, 2 * r + 1)) pasek.fillSmoothCircle(x - px, y - py, r, k); }
void Plotno::ikona(const Ikona &i, int sx, int sy, uint32_t k) {
  int x0 = sx - i.w / 2, y0 = sy - i.h / 2; if (!widac(x0, y0, i.w, i.h)) return;
  for (int y = 0; y < i.h; y++) {
    int wy = y0 + y - py; if (wy < 0 || wy >= ph) continue;
    for (int x = 0; x < i.w; x++) {
      int wx = x0 + x - px, a = i.maska[y * i.w + x]; if (!a || wx < 0 || wx >= pw) continue;
      uint16_t &p = bufor[wy * pw + wx]; uint16_t v = zamien(p);
      int r = (v >> 11) * 255 / 31, g = ((v >> 5) & 63) * 255 / 63, b = (v & 31) * 255 / 31;
      r += (R(k) - r) * a / 255; g += (G(k) - g) * a / 255; b += (B(k) - b) * a / 255;
      p = zamien(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
    }
  }
}
void Plotno::tekst(Czcionka c, const char *t, int x, int linia, uint32_t k, Rowno r, int maks) {
  if (!widac(0, linia - 34, 480, 46)) return;
  pasek.setFont(&czcionki[(int)c]); pasek.setTextColor(k);
  char b[128]; strncpy(b, t, sizeof b - 4); b[sizeof b - 4] = 0;
  if (maks && pasek.textWidth(b) > maks) {
    size_t n = strlen(b);
    do { do n--; while (n && ((uint8_t)b[n] & 0xC0) == 0x80); while (n && b[n - 1] == ' ') n--; strcpy(b + n, "…"); } while (n && pasek.textWidth(b) > maks);
  }
  pasek.setTextDatum(r == Rowno::LEWO ? textdatum_t::baseline_left : r == Rowno::SRODEK ? textdatum_t::baseline_center : textdatum_t::baseline_right);
  pasek.drawString(b, x - px, linia - py);
}
void Plotno::tekstPrzesuwany(Czcionka c, const char *t, int x, int linia, int szer, int prz, uint32_t k) {
  if (!widac(x, linia - 34, szer, 46)) return;
  pasek.setFont(&czcionki[(int)c]); pasek.setTextColor(k); pasek.setTextDatum(textdatum_t::baseline_left);
  int w = pasek.textWidth(t); pasek.setClipRect(x - px, 0, szer, ph);
  pasek.drawString(t, x - px - prz, linia - py);
  if (w > szer) pasek.drawString(t, x - px - prz + w + 48, linia - py);      // druga kopia: tekst plynie w kolko
  pasek.clearClipRect();
}
