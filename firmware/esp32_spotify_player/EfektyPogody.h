// Efekty pogody w zegarze: chmury, mgla, deszcz, snieg i lagodna luna burzy. Dolaczane tylko przez ScenaZegara.h.
// Wszystko jest funkcja czasu, wiec kazdy kawalek obrazu mozna narysowac od nowa w dowolnej chwili i zawsze pasuje do reszty.
#pragma once
struct Efekt { float zachm, mgla, dl, predk, moc; int ile; bool snieg, burza; };
static Efekt ef{};
static int polX0 = 0, polY0 = 0, polX1 = 0, polY1 = 0;      // gdzie teraz stoja napisy
static float czasEf = 0, wiatrEf = 0;
static float czasWiersza[WYS], lunaWiersza[WYS];      // z ktorej chwili sa chmury, mgla i luna w danym wierszu
static Kolor kChmur, kMgly;

static Efekt efektDla(const Pogoda *p) {
  Efekt e{}; if (!p) return e;
  int k = p->kod; auto opad = [&](int ile, float dl, float predk, float moc) { e.ile = ile; e.dl = dl; e.predk = predk; e.moc = moc; };
  if (k <= 3) { e.zachm = p->chmury / 100.0f; float min = k == 3 ? 0.8f : k == 2 ? 0.35f : 0, max = k == 0 ? 0.1f : k == 1 ? 0.3f : k == 2 ? 0.6f : 1; e.zachm = ogranicz(e.zachm, min, max); return e; }
  e.zachm = 0.85f;
  if (k == 45 || k == 48) { e.zachm = 0.5f; e.mgla = 1; }
  else if (k >= 51 && k <= 57) opad(k == 51 || k == 56 ? 14 : k == 53 ? 19 : 24, 6, 70, 0.36f);
  else if (k == 61 || k == 66 || k == 80) opad(20, 10, 105, 0.38f);
  else if (k == 63 || k == 81) opad(32, 12, 120, 0.40f);
  else if (k == 65 || k == 67 || k == 82) opad(42, 15, 140, 0.42f);
  else if ((k >= 71 && k <= 77) || k == 85 || k == 86) { opad(k == 71 || k == 77 || k == 85 ? 22 : k == 73 ? 34 : 46, 0, 17, 0.58f); e.snieg = true; }
  else if (k >= 95) { opad(38, 13, 130, 0.40f); e.zachm = 1; e.burza = true; }
  return e;
}
static float losowa(uint32_t a, uint32_t b) { uint32_t h = a * 2654435761u ^ (b + 1) * 2246822519u; h ^= h >> 15; h *= 3266489917u; h ^= h >> 13; return (h & 0xFFFFFF) / 16777216.0f; }

// Przygotowuje kolory nieba do zachmurzenia. Wolane z ustawScene.
static Kolor wyszarz(Kolor k, float ile, float jasn) { float s = k.r * 0.3f + k.g * 0.59f + k.b * 0.11f; k = mieszaj(k, {s, s, s * 1.06f}, ile); return {k.r * jasn, k.g * jasn, k.b * jasn}; }
struct Chmura { float sk, v, dl, cy, faza; };
static Chmura ch[9]; static int ileChmur = 0;          // liczone raz na scene, bo wiersze chmur sa rysowane tysiace razy na sekunde
static void zachmurz(const Niebo &n) {
  ileChmur = ef.zachm < 0.12f ? 0 : 2 + (int)(ef.zachm * 7);
  for (int i = 0; i < ileChmur; i++) { Chmura &c = ch[i]; c.sk = 0.8f + 0.7f * losowa(i, 50); c.v = (0.35f + 0.3f * losowa(i, 51)) * (1 + wiatrEf); c.dl = SZER + 340 * c.sk; c.cy = 16 + 92 * losowa(i, 52); c.faza = losowa(i, 53) * c.dl + i * c.dl / ileChmur; }
  float z = ef.zachm; przejrzystosc = ogranicz(1.15f - 1.2f * z, 0, 1);
  float d = ogranicz((n.wysokosc + 8) / 16, 0, 1);                                    // 0: noc, 1: dzien
  kChmur = mieszaj(Kolor{128, 140, 176}, mieszaj(Kolor{236, 240, 246}, Kolor{170, 178, 190}, z), d);
  kMgly = mieszaj(Kolor{170, 180, 206}, Kolor{222, 226, 232}, d);
  kGora = wyszarz(kGora, z * 0.65f, 1 - 0.12f * z); kDol = wyszarz(kDol, z * 0.65f, 1 - 0.18f * z);
}

// ---------- chmury ----------
static const int DOL_CHMUR = 168;
struct Klab { float x, y, rx, ry; };
static const Klab KLEBY[] = {{0, 0, 74, 20}, {-52, 9, 60, 14}, {48, 7, 66, 15}};
static void chmury(int y, int xp, int xk, Kolor *w) {
  if (y >= DOL_CHMUR) return;
  float l = lunaWiersza[y] * (1 - y / (float)DOL_CHMUR);
  if (l > 0) for (int x = xp; x < xk; x++) naloz(w[x], Kolor{186, 194, 224}, l);
  if (!ileChmur) return;
  float t = czasWiersza[y]; float *const pusto = rob->pusto; bool jest = false;
  for (int i = 0; i < ileChmur; i++) {
    const float sk = ch[i].sk, cy = ch[i].cy; if (y < cy - 32 * sk || y > cy + 32 * sk) continue;
    float cx = ch[i].faza + ch[i].v * t; cx -= (int)(cx / ch[i].dl) * ch[i].dl; cx -= 170 * sk; if (cx + 116 * sk < xp || cx - 114 * sk > xk) continue;
    for (auto &k : KLEBY) {
      float dy = (y - cy - k.y * sk) / (k.ry * sk * 1.5f), sx = cx + k.x * sk; if (dy <= -1 || dy >= 1 || sx + k.rx * sk < xp || sx - k.rx * sk > xk) continue;
      float pol = k.rx * sk * sqrtf(1 - dy * dy), od = 1 / (k.rx * sk); int a = (int)(sx - pol), b = (int)(sx + pol) + 1; if (a < xp) a = xp; if (b > xk) b = xk;
      if (a < b && !jest) { jest = true; for (int x = xp; x < xk; x++) pusto[x] = 1; }
      for (int x = a; x < b; x++) { float dx = (x - sx) * od, q = 1 - dx * dx - dy * dy; if (q > 0) pusto[x] *= 1 - 0.55f * q * q; }
    }
  }
  if (jest) for (int x = xp; x < xk; x++) if (pusto[x] < 0.999f) naloz(w[x], kChmur, (1 - pusto[x]) * 0.62f);
}
// ---------- mgla ----------
static const int GORA_MGLY = 186;
static void mgla(int y, int xp, int xk, Kolor *w) {
  if (ef.mgla <= 0 || y < GORA_MGLY) return;
  float t = czasWiersza[y], g = ogranicz((y - GORA_MGLY) / 50.0f, 0, 1);
  float p1 = 0.55f + 0.45f * sinf(y * 0.13f), p2 = 0.55f + 0.45f * sinf(y * 0.21f + 2);      // poziome pasma
  float s1 = sinf(xp * 0.011f + t * 0.050f), c1 = cosf(xp * 0.011f + t * 0.050f), s2 = sinf(xp * 0.019f - t * 0.037f + 1), c2 = cosf(xp * 0.019f - t * 0.037f + 1);
  const float ds1 = sinf(0.011f), dc1 = cosf(0.011f), ds2 = sinf(0.019f), dc2 = cosf(0.019f);
  for (int x = xp; x < xk; x++) {
    naloz(w[x], kMgly, ef.mgla * g * (0.26f + 0.13f * p1 * s1 + 0.11f * p2 * s2));
    float a = s1 * dc1 + c1 * ds1; c1 = c1 * dc1 - s1 * ds1; s1 = a; a = s2 * dc2 + c2 * ds2; c2 = c2 * dc2 - s2 * ds2; s2 = a;
  }
}
// ---------- deszcz i snieg ----------
struct Kropla { float x, y; };                         // srodek
static Kropla kropla(int i, float t) {
  float v = ef.predk * (0.8f + 0.4f * losowa(i, 1)), dr = WYS + 30, s = losowa(i, 2) * dr + v * t; uint32_t c = (uint32_t)(s / dr); float y = s - c * dr - 15;
  float x = losowa(i, 100 + c % 997) * (SZER + 40) - 20 + (ef.snieg ? 7 * sinf(t * (0.5f + 0.4f * losowa(i, 3)) + i) + wiatrEf * y * 0.12f : y * (0.10f + 0.08f * wiatrEf));
  return {x, y};
}
static Kropla kr[50];
static void ustawKrople() { for (int i = 0; i < ef.ile; i++) kr[i] = kropla(i, czasEf); }
static void krople(int y, int xp, int xk, Kolor *w) {
  if (!ef.ile) return;
  const Kolor c = ef.snieg ? Kolor{232, 238, 248} : Kolor{178, 198, 226}; float pol = ef.snieg ? 2.6f : ef.dl / 2 + 1;
  for (int i = 0; i < ef.ile; i++) {
    float dy = y - kr[i].y; if (dy < -pol || dy > pol) continue;
    float srx = ef.snieg ? kr[i].x : kr[i].x + dy * (0.10f + 0.08f * wiatrEf);
    if (srx + 4 < xp || srx - 4 > xk) continue;
    for (int x = (int)(srx - 3); x <= (int)(srx + 3); x++) {
      if (x < xp || x >= xk) continue;
      float a; if (ef.snieg) { float r = 0.9f + 0.9f * losowa(i, 4); a = ogranicz(r + 0.6f - sqrtf(dy * dy + (x - srx) * (x - srx)), 0, 1); } else a = ogranicz(1.1f - fabsf(x - srx), 0, 1) * ogranicz(pol - fabsf(dy), 0, 1) * (0.55f + 0.45f * dy / pol);
      if (a <= 0) continue;
      if (x > polX0 && x < polX1 && y > polY0 && y < polY1) a *= 0.45f;                          // za napisami jeszcze slabiej
      naloz(w[x], c, a * ef.moc);
    }
  }
}
// Luna burzy: co ok. 45 s niebo powoli jasnieje i gasnie, bez naglych blyskow.
static float luna(float t) {
  if (!ef.burza) return 0;
  uint32_t c = (uint32_t)(t / 45); float s = t - c * 45.0f - 8 - 24 * losowa(c, 7); if (s < 0 || s > 5) return 0;
  float a = s < 2 ? s / 2 : (5 - s) / 3; return 0.20f * a * a * (3 - 2 * a);
}
