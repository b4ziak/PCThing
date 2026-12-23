// Rysowanie krajobrazu: niebo, slonce lub ksiezyc, gwiazdy, wzgorza i napisy.
// Obraz powstaje wiersz po wierszu, wiec nie miga i nie potrzebuje duzo pamieci.
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>
#include "czcionki.h"

const int SZER = 480;
const int WYS = 320;
const float RAD = 0.01745329f;

struct Kolor { float r, g, b; };

static Kolor hex(uint32_t c) {
  return { (float)((c >> 16) & 255), (float)((c >> 8) & 255), (float)(c & 255) };
}
static Kolor mieszaj(Kolor a, Kolor b, float t) {
  return { a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t };
}
static float ogranicz(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

// ---------- slonce na niebie ----------

struct Niebo {
  float wysokosc;  // wysokosc slonca nad horyzontem w stopniach
  bool dzien;
  float postep;    // 0..1: od wschodu do zachodu albo od zachodu do wschodu
};

// dzienRoku: 1..366, godzinaUTC: 0..24
static Niebo policzNiebo(int dzienRoku, float godzinaUTC, float szerokosc, float dlugosc) {
  float dekl = -23.44f * cosf(2 * (float)M_PI * (dzienRoku + 10) / 365.0f) * RAD;
  float b = 2 * (float)M_PI * (dzienRoku - 81) / 364.0f;
  float rownanie = 9.87f * sinf(2 * b) - 7.53f * cosf(b) - 1.5f * sinf(b);  // minuty
  float sl = fmodf(godzinaUTC + dlugosc / 15 + rownanie / 60 + 24, 24);     // czas sloneczny
  float fi = szerokosc * RAD;
  float ss = sinf(fi) * sinf(dekl), cc = cosf(fi) * cosf(dekl);
  float pol = acosf(ogranicz((sinf(-0.833f * RAD) - ss) / cc, -0.999f, 0.999f)) / RAD / 15;

  Niebo n;
  n.wysokosc = asinf(ss + cc * cosf((sl - 12) * 15 * RAD)) / RAD;
  n.dzien = fabsf(sl - 12) < pol;
  if (n.dzien) n.postep = (sl - (12 - pol)) / (2 * pol);
  else n.postep = fmodf(sl - (12 + pol) + 24, 24) / (24 - 2 * pol);
  return n;
}

// ---------- kolory zalezne od pory dnia ----------

struct Paleta { float wys; uint32_t gora, dol, wzgorza, tarcza; };
static const Paleta PALETY[] = {
  { -14, 0x060A18, 0x1C2B4D, 0x04060D, 0xD9DEEA },  // noc
  {  -6, 0x111B3F, 0x7C4F74, 0x0A0B1C, 0xE3DEE2 },  // zmierzch
  {   0, 0x24366B, 0xE5835A, 0x17142B, 0xFFD9A0 },  // wschod i zachod
  {   6, 0x255A8C, 0xEDAE7C, 0x1A2438, 0xFFE3AE },  // zlota godzina
  {  14, 0x1C5F9C, 0x8CC0DB, 0x12303F, 0xFFF0C4 },  // dzien
};

// ---------- scena ----------

struct Napis { const Czcionka *cz; int y; float moc; char tekst[48]; int x; };

static Kolor kGora, kDol, kTarcza, kWzg[3];
static float tarczaX, tarczaY, gwiazdy;
static bool ksiezyc;
static float szczyt[3][SZER];
static Napis napisy[4];
static int ileNapisow = 0;
const float R_TARCZY = 20;
const float R_POSWIATY = 95;

static const Znak *znajdz(const Czcionka *cz, uint16_t kod) {
  for (int i = 0; i < cz->ile; i++) if (cz->znaki[i].kod == kod) return &cz->znaki[i];
  return nullptr;
}
// Odczyt kolejnej litery UTF-8 (polskie znaki maja 2 bajty, wielokropek 3).
static uint16_t litera(const char *&p) {
  uint8_t c = *p++;
  if (c < 0x80) return c;
  if ((c & 0xE0) == 0xC0) return ((c & 0x1F) << 6) | (*p++ & 0x3F);
  uint16_t k = (c & 0x0F) << 12;
  k |= (*p++ & 0x3F) << 6;
  k |= (*p++ & 0x3F);
  return k;
}

static void wyczyscNapisy() { ileNapisow = 0; }
// y to linia, na ktorej stoja litery. Napis jest wysrodkowany.
static void dodajNapis(const Czcionka *cz, int y, float moc, const char *tekst) {
  if (ileNapisow >= 4) return;
  Napis &n = napisy[ileNapisow++];
  n.cz = cz; n.y = y; n.moc = moc;
  strncpy(n.tekst, tekst, sizeof(n.tekst) - 1);
  n.tekst[sizeof(n.tekst) - 1] = 0;
  int s = 0;
  for (const char *p = n.tekst; *p;) { const Znak *z = znajdz(cz, litera(p)); if (z) s += z->krok; }
  n.x = (SZER - s) / 2;
}

static void ustawScene(const Niebo &n) {
  const int N = sizeof(PALETY) / sizeof(PALETY[0]);
  float w = ogranicz(n.wysokosc, PALETY[0].wys, PALETY[N - 1].wys);
  int i = 0;
  while (i < N - 2 && w > PALETY[i + 1].wys) i++;
  const Paleta &a = PALETY[i], &b = PALETY[i + 1];
  float t = (w - a.wys) / (b.wys - a.wys);
  kGora = mieszaj(hex(a.gora), hex(b.gora), t);
  kDol = mieszaj(hex(a.dol), hex(b.dol), t);
  kTarcza = mieszaj(hex(a.tarcza), hex(b.tarcza), t);
  Kolor wz = mieszaj(hex(a.wzgorza), hex(b.wzgorza), t);
  kWzg[0] = mieszaj(kDol, wz, 0.42f);
  kWzg[1] = mieszaj(kDol, wz, 0.70f);
  kWzg[2] = mieszaj(kDol, wz, 0.95f);

  gwiazdy = ogranicz((-4 - n.wysokosc) / 8, 0, 1);
  ksiezyc = !n.dzien;

  // Tarcza okraza godzine lukiem, zeby nigdy nie zaslaniac cyfr.
  float c = cosf((float)M_PI * n.postep), s = sinf((float)M_PI * n.postep);
  tarczaX = 240 - 214 * (c < 0 ? -1 : 1) * sqrtf(fabsf(c));
  tarczaY = 274 - 238 * sqrtf(s > 0 ? s : 0);

  static const int16_t drzewa[][2] = { {38,20},{52,28},{64,17},{338,18},{352,26},{366,34},{381,23},{394,15} };
  for (int x = 0; x < SZER; x++) {
    szczyt[0][x] = 246 - 9 * sinf(x * 0.013f + 0.6f) - 5 * sinf(x * 0.031f + 2.0f);
    szczyt[1][x] = 270 - 10 * sinf(x * 0.017f + 3.9f) - 4 * sinf(x * 0.043f);
    float y = 296 - 9 * sinf(x * 0.011f + 1.2f) - 3 * sinf(x * 0.037f + 0.7f);
    float szczytDrzew = y;
    for (auto &d : drzewa) {
      float odl = fabsf((float)(x - d[0]));
      float h = y + 3 - d[1] + odl * 3.4f;
      if (h < szczytDrzew) szczytDrzew = h;
    }
    szczyt[2][x] = szczytDrzew;
  }
}

static void naloz(Kolor &k, const Kolor &c, float a) { k = mieszaj(k, c, a); }

// Liczy jeden wiersz obrazu w formacie RGB565.
static void rysujWiersz(int y, uint16_t *wy) {
  static Kolor w[SZER];

  float t = ogranicz(y / 262.0f, 0, 1);
  Kolor niebo = mieszaj(kGora, kDol, t * t);
  for (int x = 0; x < SZER; x++) w[x] = niebo;

  if (gwiazdy > 0) {
    uint32_t los = 20261222;
    for (int i = 0; i < 120; i++) {
      los = los * 1664525u + 1013904223u; int gx = (los >> 8) % SZER;
      los = los * 1664525u + 1013904223u; int gy = (los >> 8) % 235;
      los = los * 1664525u + 1013904223u; float j = 0.25f + ((los >> 8) % 100) / 140.0f;
      if (gx > 50 && gx < 430 && gy > 76 && gy < 226) continue;  // nie pod napisami
      if (gy == y) naloz(w[gx], hex(0xFFFFFF), j * gwiazdy);
      if (j > 0.8f) {  // jasniejsze gwiazdy maja delikatna otoczke
        if (gy == y) { if (gx) naloz(w[gx - 1], hex(0xFFFFFF), 0.3f * gwiazdy); if (gx < SZER - 1) naloz(w[gx + 1], hex(0xFFFFFF), 0.3f * gwiazdy); }
        if (gy == y - 1 || gy == y + 1) naloz(w[gx], hex(0xFFFFFF), 0.3f * gwiazdy);
      }
    }
  }

  float dy = y - tarczaY;
  if (fabsf(dy) < R_POSWIATY) {
    int x0 = (int)(tarczaX - R_POSWIATY), x1 = (int)(tarczaX + R_POSWIATY);
    if (x0 < 0) x0 = 0;
    if (x1 > SZER - 1) x1 = SZER - 1;
    for (int x = x0; x <= x1; x++) {
      float dx = x - tarczaX, r = sqrtf(dx * dx + dy * dy);
      if (r >= R_POSWIATY) continue;
      float g = 1 - r / R_POSWIATY;
      naloz(w[x], kTarcza, g * g * (ksiezyc ? 0.22f : 0.42f));
      float a = ogranicz(R_TARCZY - r + 0.5f, 0, 1);
      if (ksiezyc && a > 0) {  // sierp: wycinamy przesuniete kolo
        float ex = dx - 9, ey = dy + 6;
        a *= ogranicz(sqrtf(ex * ex + ey * ey) - 17.5f, 0, 1);
      }
      if (a > 0) naloz(w[x], kTarcza, a);
    }
  }

  if (y > 215) {
    for (int l = 0; l < 3; l++)
      for (int x = 0; x < SZER; x++) {
        float a = ogranicz(y - szczyt[l][x] + 0.5f, 0, 1);
        if (a > 0) naloz(w[x], kWzg[l], a);
      }
  }

  const Kolor bialy = hex(0xFFF8EE);
  for (int i = 0; i < ileNapisow; i++) {
    const Napis &n = napisy[i];
    int px = n.x;
    for (const char *p = n.tekst; *p;) {
      const Znak *z = znajdz(n.cz, litera(p));
      if (!z) continue;
      int wiersz = y - (n.y + z->dy);
      if (wiersz >= 0 && wiersz < z->h) {
        uint32_t k = (uint32_t)wiersz * z->w;
        for (int j = 0; j < z->w; j++, k++) {
          uint8_t bajt = n.cz->dane[z->start + (k >> 1)];
          uint8_t a = (k & 1) ? (bajt & 15) : (bajt >> 4);
          int x = px + z->dx + j;
          if (a && x >= 0 && x < SZER) naloz(w[x], bialy, a / 15.0f * n.moc);
        }
      }
      px += z->krok;
    }
  }

  // Rozproszenie (dithering) ukrywa schodki w przejsciach kolorow.
  static const uint8_t B[4][4] = { {0,8,2,10},{12,4,14,6},{3,11,1,9},{15,7,13,5} };
  for (int x = 0; x < SZER; x++) {
    float d = (B[y & 3][x & 3] + 0.5f) / 16;
    int r = (int)(w[x].r * 31 / 255 + d), g = (int)(w[x].g * 63 / 255 + d), b = (int)(w[x].b * 31 / 255 + d);
    if (r > 31) r = 31;
    if (g > 63) g = 63;
    if (b > 31) b = 31;
    wy[x] = (r << 11) | (g << 5) | b;
  }
}
