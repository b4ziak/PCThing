// Krajobraz zegara przeniesiony z tft-screen-testy/programy/03_zegar/scena.h.
// Zmiana: obraz jest przyciemniony i ma mniejszy kontrast (funkcja przygas), napisy zostaja jasne.
// Dolaczac tylko w EkranZegara.cpp.
// Obraz powstaje wiersz po wierszu, wiec nie miga i nie potrzebuje duzo pamieci.
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>
#include "CzcionkiZegara.h"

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

struct Napis { const Czcionka *cz; int y; float moc; char tekst[48]; int x, szer, gora, dol; const Znak *zn[48]; };

static Kolor kGora, kDol, kTarcza, kWzg[3];
static float tarczaX, tarczaY, gwiazdy;
static bool ksiezyc;
static float szczyt[3][SZER];
static Napis napisy[4];
static int ileNapisow = 0;
struct Gwiazda { int16_t x, y; float j; };
static Gwiazda gw[120]; static int ileGwiazd = 0; static uint8_t wierszGwiazd[WYS / 8 + 1];      // bit: w tym wierszu jest gwiazda
static float przejrzystosc = 1;      // 0: chmury calkiem zaslaniaja slonce, ksiezyc i gwiazdy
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
  int s = 0, i = 0; n.gora = 999; n.dol = 0;
  for (const char *p = n.tekst; *p;) { const Znak *z = znajdz(cz, litera(p)); if (!z) continue; n.zn[i++] = z; s += z->krok; if (y + z->dy < n.gora) n.gora = y + z->dy; if (y + z->dy + z->h > n.dol) n.dol = y + z->dy + z->h; }
  n.zn[i] = nullptr; n.szer = s;
  n.x = (SZER - s) / 2;
}

static void zachmurz(const Niebo &n);
static void ustawScene(const Niebo &n) {
  if (!ileGwiazd) {
    uint32_t los = 20261222;
    for (int i = 0; i < 120; i++) {
      los = los * 1664525u + 1013904223u; int gx = (los >> 8) % SZER;
      los = los * 1664525u + 1013904223u; int gy = (los >> 8) % 235;
      los = los * 1664525u + 1013904223u; float j = 0.25f + ((los >> 8) % 100) / 140.0f;
      gw[ileGwiazd++] = {(int16_t)gx, (int16_t)gy, j};
      for (int y = gy - 1; y <= gy + 1; y++) if (y >= 0) wierszGwiazd[y >> 3] |= 1 << (y & 7);
    }
  }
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
  zachmurz(n);
  kWzg[0] = mieszaj(kDol, wz, 0.42f);
  kWzg[1] = mieszaj(kDol, wz, 0.70f);
  kWzg[2] = mieszaj(kDol, wz, 0.95f);

  gwiazdy = ogranicz((-4 - n.wysokosc) / 8, 0, 1) * przejrzystosc;
  ksiezyc = !n.dzien;

  // Tarcza idzie lukiem po niebie. Napisy sa zawsze rysowane na niej.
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

// Pamiec na czas liczenia: pozyczona od Rysowanie.cpp, wiec nie wolno w niej nic trzymac miedzy klatkami.
struct Robocze { Kolor w[SZER]; float pusto[SZER]; uint16_t wiersz[SZER], b[1024]; };
static Robocze *rob = nullptr;
static void naloz(Kolor &k, const Kolor &c, float a) { k = mieszaj(k, c, a); }
#include "EfektyPogody.h"

const float JASNOSC_TLA = 0.42f;   // 1 = jak w starym zegarze
const float KONTRAST_TLA = 0.60f;  // 1 = jak w starym zegarze
static void przygas(Kolor *w, int x0, int x1) {
  Kolor s = mieszaj(kGora, kDol, 0.4f);
  for (int x = x0; x < x1; x++) {
    Kolor k = mieszaj(s, w[x], KONTRAST_TLA);
    w[x] = { k.r * JASNOSC_TLA, k.g * JASNOSC_TLA, k.b * JASNOSC_TLA };
  }
}

// Liczy piksele od x0 do x1 (bez x1) jednego wiersza w formacie RGB565. wy[0] to piksel x0.
static void rysujWiersz(int y, int xp, int xk, uint16_t *wy) {
  Kolor *const w = rob->w;

  float t = ogranicz(y / 262.0f, 0, 1);
  Kolor niebo = mieszaj(kGora, kDol, t * t);
  for (int x = xp; x < xk; x++) w[x] = niebo;

  if (gwiazdy > 0 && (wierszGwiazd[y >> 3] >> (y & 7) & 1)) for (int i = 0; i < ileGwiazd; i++) {
    int d = y - gw[i].y; if (d < -1 || d > 1) continue;
    int gx = gw[i].x; float j = gw[i].j;
    auto punkt = [&](int x, float a) { if (x >= xp && x < xk) naloz(w[x], hex(0xFFFFFF), a * gwiazdy); };
    if (!d) punkt(gx, j);
    if (j > 0.8f) { if (!d) { punkt(gx - 1, 0.3f); punkt(gx + 1, 0.3f); } else punkt(gx, 0.3f); }      // jasniejsze maja delikatna otoczke
  }

  float dy = y - tarczaY;
  if (fabsf(dy) < R_POSWIATY) {
    int x0 = (int)(tarczaX - R_POSWIATY), x1 = (int)(tarczaX + R_POSWIATY);
    if (x0 < xp) x0 = xp;
    if (x1 > xk - 1) x1 = xk - 1;
    for (int x = x0; x <= x1; x++) {
      float dx = x - tarczaX, r = sqrtf(dx * dx + dy * dy);
      if (r >= R_POSWIATY) continue;
      float g = 1 - r / R_POSWIATY;
      naloz(w[x], kTarcza, g * g * (ksiezyc ? 0.22f : 0.42f) * (0.35f + 0.65f * przejrzystosc));
      float a = ogranicz(R_TARCZY - r + 0.5f, 0, 1);
      if (ksiezyc && a > 0) {  // sierp: wycinamy przesuniete kolo
        float ex = dx - 9, ey = dy + 6;
        a *= ogranicz(sqrtf(ex * ex + ey * ey) - 17.5f, 0, 1);
      }
      if (a > 0) naloz(w[x], kTarcza, a * przejrzystosc);
    }
  }
  chmury(y, xp, xk, w);

  if (y > 215) {
    for (int l = 0; l < 3; l++)
      for (int x = xp; x < xk; x++) {
        float a = ogranicz(y - szczyt[l][x] + 0.5f, 0, 1);
        if (a > 0) naloz(w[x], kWzg[l], a);
      }
  }

  mgla(y, xp, xk, w);
  przygas(w, xp, xk);
  krople(y, xp, xk, w);
  const Kolor bialy = hex(0xBEC3CA);      // miekka szarosc: mniejszy kontrast zostawia slabszy slad na panelu
  for (int i = 0; i < ileNapisow; i++) {
    const Napis &n = napisy[i];
    if (y < n.gora || y >= n.dol || xk <= n.x - 4 || xp >= n.x + n.szer + 4) continue;
    int px = n.x;
    for (const Znak *const *q = n.zn; *q; q++) {
      const Znak *z = *q;
      if (px + z->dx >= xk) break;
      int wiersz = y - (n.y + z->dy);
      if (wiersz >= 0 && wiersz < z->h) {
        uint32_t k = (uint32_t)wiersz * z->w;
        for (int j = 0; j < z->w; j++, k++) {
          uint8_t bajt = n.cz->dane[z->start + (k >> 1)];
          uint8_t a = (k & 1) ? (bajt & 15) : (bajt >> 4);
          int x = px + z->dx + j;
          if (a && x >= xp && x < xk) naloz(w[x], bialy, a / 15.0f * n.moc);
        }
      }
      px += z->krok;
    }
  }

  // Rozproszenie (dithering) ukrywa schodki w przejsciach kolorow.
  static const uint8_t B[4][4] = { {0,8,2,10},{12,4,14,6},{3,11,1,9},{15,7,13,5} };
  for (int x = xp; x < xk; x++) {
    float d = (B[y & 3][x & 3] + 0.5f) / 16;
    int r = (int)(w[x].r * 31 / 255 + d), g = (int)(w[x].g * 63 / 255 + d), b = (int)(w[x].b * 31 / 255 + d);
    if (r > 31) r = 31;
    if (g > 63) g = 63;
    if (b > 31) b = 31;
    wy[x - xp] = (r << 11) | (g << 5) | b;
  }
}
