#include "SuwakGlosnosci.h"

static const int MINUS_X = 36, PLUS_X = 444, KOLO_R = 24, BAR_X = 88, BAR_W = 252, LICZBA_X = 390;
static Obszar srodek(const PoleGlosnosci &g) { return {64, g.y - 18, 354, 36}; }      // tylko to zmienia sie przy przesuwaniu
static Obszar rysunekIkony(const PoleGlosnosci &g) { return {g.ix - 16, g.iy - 16, 88, 32}; }

void SuwakGlosnosci::rysuj(Plotno &p, const PoleGlosnosci &g) const {
  const int v = k.glos.poziom(); const bool dziala = k.glos.stan() == Glosnosc::Stan::DZIALA; char t[8];
  if (v < 0) KOPIUJ(t, "–"); else snprintf(t, sizeof t, "%d%%", v);
  const Ikona &ik = v == 0 ? IK_GLOS_0 : v > 50 ? IK_GLOS_2 : IK_GLOS_1;
  if (!k.suwak || g.ikonaZostaje) {
    uint32_t kol = !dziala ? CIEMNY : k.spokoj ? 0x707070 : SZARY;
    p.ikona(ik, g.ix, g.iy, kol); p.tekst(Czcionka::TEKST, t, g.ix + 22, g.iy + 6, kol);
  }
  if (!k.suwak) return;
  if (!g.ikonaZostaje) p.ikona(ik, 240, g.y - 52, SZARY);
  for (int x : {MINUS_X, PLUS_X}) {
    p.kolo(x, g.y, KOLO_R, mieszajKolory(p.kolorTla(g.y), BIALY, 0.13f)); p.ramka(x - 9, g.y - 1, 19, 3, 1, BIALY);
    if (x == PLUS_X) p.ramka(x - 1, g.y - 9, 3, 19, 1, BIALY);
  }
  int f = (v < 0 ? 0 : v) * BAR_W / 100;
  p.ramka(BAR_X, g.y - 4, BAR_W, 8, 4, 0x4D4D4D); if (f > 8) p.ramka(BAR_X, g.y - 4, f, 8, 4, ZIELONY);
  p.kolo(BAR_X + f, g.y, 13, BIALY); p.tekst(Czcionka::NAGLOWEK, t, LICZBA_X, g.y + 8, BIALY, Rowno::SRODEK);
}
void SuwakGlosnosci::rysujNapis(Plotno &p) const { p.ramka(0, 288, 480, 32, 0, 0x333333); p.tekst(Czcionka::TEKST, napis, 240, 310, BIALY, Rowno::SRODEK, 460); }
void SuwakGlosnosci::pokazNapis(const char *t) { napis = t; napisOd = k.teraz; k.pasekZajety = true; k.maluj(DOLNY); }
void SuwakGlosnosci::zamknij(const PoleGlosnosci &g) { k.suwak = palec = przeciaga = false; k.maluj(g.rzad); }
void SuwakGlosnosci::doMiejsca(int x) { k.glos.ustaw((x - BAR_X) * 100 / BAR_W); }

bool SuwakGlosnosci::dotkniecie(const PoleGlosnosci &g, int x, int y) {
  if (!k.suwak) {
    if (!wObszarze(g.ikona, x, y)) return false;
    if (k.glos.stan() == Glosnosc::Stan::DZIALA) { k.suwak = palec = true; dotykOd = k.teraz; k.maluj(g.rzad); } else pokazNapis(k.glos.powod());
    return true;
  }
  if (abs(y - g.y) > 34) { zamknij(g); return true; }
  palec = true; dotykOd = k.teraz;
  if (x < MINUS_X + KOLO_R + 8) k.glos.zmien(-1);
  else if (x > PLUS_X - KOLO_R - 4) k.glos.zmien(1);
  else if (x < BAR_X + BAR_W + 16) { przeciaga = true; doMiejsca(x); }
  return true;
}
void SuwakGlosnosci::tick(const PoleGlosnosci *g) {
  if (napis && k.teraz - napisOd >= NAPIS_MS) { napis = nullptr; k.pasekZajety = false; k.maluj(DOLNY); }
  if (!g) return;
  if (k.glos.odmowy() != odmowy) { odmowy = k.glos.odmowy(); if (!k.schowane && !k.cichy) pokazNapis(k.glos.powod()); if (k.suwak) zamknij(*g); }
  if (k.suwak && k.glos.stan() != Glosnosc::Stan::DZIALA) { if (k.glos.stan() != Glosnosc::Stan::PRZERWA) pokazNapis(k.glos.powod()); zamknij(*g); }      // o przerwie mowi juz pasek bledu
  if (k.suwak && !palec && k.teraz - dotykOd >= ZAMKNIJ_PO_MS) zamknij(*g);
  int v = k.glos.poziom(); auto s = k.glos.stan(); if (v == pokPoziom && s == pokStan) return;
  pokPoziom = v; pokStan = s; if (k.schowane || k.cichy) return;
  if (!k.suwak || g->ikonaZostaje) k.maluj(rysunekIkony(*g));
  if (k.suwak) { k.maluj(srodek(*g)); if (!g->ikonaZostaje) k.maluj({224, g->y - 68, 32, 32}); }
}
