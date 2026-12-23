#include "WidokiOdtwarzania.h"
#include <math.h>
#include <string.h>
#include "AppConfig.h"

void KontekstWidoku::wyslij(CommandType t, int w, const char *id, const char *id2) { SpotifyCommand k{}; k.typ = t; k.wartosc = w; KOPIUJ(k.id, id); KOPIUJ(k.id2, id2); sp.send(k); }
int KontekstWidoku::przesun(const char *t, Czcionka c, int szer) const {
  int w = szerokoscTekstu(c, t); if (w <= szer) return 0;
  uint32_t droga = w + 48, okres = 2000 + droga * 1000 / 36, d = (teraz - utworOd) % okres;     // 2 s postoju, potem 36 px/s
  return d < 2000 ? 0 : (d - 2000) * 36 / 1000;
}

// ---------- czesc wspolna: ekran z piecioma przyciskami i paskiem postepu ----------
struct Przycisk { int x, y, r; };
enum { P_SERCE, P_PREV, P_PLAY, P_NEXT, P_PETLA };
struct Napis { Obszar pole; int linia; Czcionka czcionka; };       // linia: podstawa liter liczona od gory pola
// Spokojny widok: te same tresci w kilku ukladach. Kazdy element w kolejnym ukladzie stoi zupelnie gdzie indziej.
struct Cichy { int ox, oy, x, tytul, godzina, pasek, px, psz; };   // okladka, lewa krawedz tekstow, linie tekstu, srodek paska, lewy koniec i dlugosc z czasami
struct Uklad {
  Przycisk p[5]; bool duze;                  // duze ikony na przyciskach
  Napis tytul, wykonawca;
  bool okladka;
  const Cichy *ciche; int ileCichych, cichySzer;
  PoleGlosnosci glosnosc;
};
static const Cichy CICHE_OKL[] = {{264, 108, 16, 190, 292, 40, 16, 448}, {16, 12, 232, 124, 50, 268, 16, 448}};
static const Cichy CICHE_PRZ[] = {{0, 0, 160, 236, 196, 298, 160, 300}, {0, 0, 16, 72, 32, 134, 16, 300}, {0, 0, 124, 150, 266, 88, 124, 300}, {0, 0, 40, 264, 98, 204, 40, 300}};
static const Uklad U_OKLADKA = {{{52, 252, 24}, {146, 252, 26}, {240, 252, 32}, {334, 252, 26}, {428, 252, 24}}, false,
  {{232, 74, 236, 40}, 29, Czcionka::TYTUL}, {{232, 114, 236, 28}, 19, Czcionka::TEKST}, true, CICHE_OKL, 2, 232,
  {{224, 156, 130, 48}, 246, 180, {0, 218, 480, 68}, 252, true}};
static const Uklad U_PRZYCISKI = {{{150, 238, 38}, {100, 134, 46}, {240, 134, 58}, {380, 134, 46}, {330, 238, 38}}, true,
  {{16, 4, 204, 27}, 20, Czcionka::TEKST}, {{16, 31, 204, 23}, 15, Czcionka::MALA}, false, CICHE_PRZ, 4, 300,
  {{192, 212, 96, 60}, 214, 240, {0, 60, 480, 222}, 172, false}};

static Obszar polePrzycisku(const Przycisk &p) { int r = p.r + 2; return {p.x - r, p.y - r, 2 * r + 1, 2 * r + 1}; }
static Napis cichyTytul(const Uklad &u, int nr) { auto &c = u.ciche[nr]; return {{c.x, c.tytul - 29, u.cichySzer, 40}, 29, Czcionka::TYTUL}; }
static Napis cichyWykonawca(const Uklad &u, int nr) { auto &c = u.ciche[nr]; return {{c.x, c.tytul + 11, u.cichySzer, 28}, 19, Czcionka::TEKST}; }

template <const Uklad &U> static Obszar okladka(const KontekstWidoku &k) { if (k.cichy) return {U.ciche[k.uklad].ox, U.ciche[k.uklad].oy, 200, 200}; return {16, 16, 200, 200}; }
template <const Uklad &U> static Obszar godzina(const KontekstWidoku &k) { auto &c = U.ciche[k.uklad]; return {c.x, c.godzina - 28, 120, 38}; }
// Tlo z okladki: ozywiony kolor u gory, ciemny odcien tego samego na dole. moc < 1 przygasza calosc razem z napisami.
static void tloOkladki(KontekstWidoku &k, Plotno &p, float moc) { uint32_t g = mieszajKolory(0, tonTla(k.sp.kolorOkladki(k.sp.stan().album.okladka)), moc); p.tlo(g, mieszajKolory(0, g, 0.25f)); }
template <const Uklad &U> static void rysuj(KontekstWidoku &k, Plotno &p) {
  const uint32_t BIALY = k.spokoj ? 0x969696 : ::BIALY, SZARY = k.spokoj ? 0x707070 : ::SZARY, CIEMNY = k.spokoj ? 0x404040 : ::CIEMNY, ZIELONY = k.spokoj ? 0x158F42 : ::ZIELONY;
  const PlayerState &s = k.sp.stan(); const bool d = U.duze;
  if (U.okladka && s.jestUtwor) tloOkladki(k, p, k.spokoj ? 0.5f : 1); else p.tlo(TLO, TLO);
  if (U.okladka) p.ramka(16, 16, 200, 200, 0, KARTA);
  const Napis &a = U.tytul, &b = U.wykonawca;
  p.tekstPrzesuwany(a.czcionka, s.jestUtwor ? s.tytul : "Nic nie gra", a.pole.x, a.pole.y + a.linia, a.pole.w, k.przT, BIALY);
  p.tekstPrzesuwany(b.czcionka, s.jestUtwor ? s.wykonawca : "Wybierz album", b.pole.x, b.pole.y + b.linia, b.pole.w, k.przW, SZARY);

  bool wolno[5] = {s.wolnoPolubic, s.wolnoPrev, s.jestUtwor, s.wolnoNext, s.wolnoPowtarzac};
  if (!k.schowane && !k.suwak) for (int i = 0; i < 5; i++) {
    const Przycisk &g = U.p[i]; uint32_t kol = wolno[i] ? BIALY : CIEMNY;
    p.kolo(g.x, g.y, g.r, i == P_PLAY ? kol : mieszajKolory(p.kolorTla(g.y), BIALY, wolno[i] ? 0.13f : 0.05f));
    if (i == P_PLAY) p.ikona(s.gra ? (d ? IK_PAUZA_D : IK_PAUZA_M) : (d ? IK_PLAY_D : IK_PLAY_M), g.x, g.y, CZARNY);
    if (i == P_PREV) p.ikona(d ? IK_PREV_D : IK_PREV_M, g.x, g.y, kol);
    if (i == P_NEXT) p.ikona(d ? IK_NEXT_D : IK_NEXT_M, g.x, g.y, kol);
    if (i == P_SERCE) p.ikona(s.polubiony ? (d ? IK_SERCE_PELNE_D : IK_SERCE_PELNE_M) : (d ? IK_SERCE_D : IK_SERCE_M), g.x, g.y + 1, !wolno[i] ? CIEMNY : s.polubiony ? ZIELONY : SZARY);
    if (i == P_PETLA) {
      const Ikona *ik[3][2] = {{&IK_PETLA_WYL_M, &IK_PETLA_WYL_D}, {&IK_PETLA_ALBUM_M, &IK_PETLA_ALBUM_D}, {&IK_PETLA_UTWOR_M, &IK_PETLA_UTWOR_D}};
      int y = g.y + (d ? 4 : 2);     // petla na srodku, kropka pod nia
      p.ikona(*ik[(int)s.powtarzanie][d], g.x, y, !wolno[i] ? CIEMNY : s.powtarzanie == Powtarzanie::WYLACZONE ? SZARY : ZIELONY);
      if (s.powtarzanie == Powtarzanie::UTWOR) p.ikona(d ? IK_PETLA_JEDEN_D : IK_PETLA_JEDEN_M, g.x, y, CZARNY);
    }
  }
  k.pokSek = s.postepMs / 1000; char t[16];
  czas(t, sizeof t, s.jestUtwor ? s.postepMs : 0); p.tekst(Czcionka::MALA, t, 16, 309, SZARY);
  czas(t, sizeof t, s.jestUtwor ? s.dlugoscMs : 0); p.tekst(Czcionka::MALA, t, 464, 309, SZARY, Rowno::PRAWO);
  int x0 = 70, sz = 340, f = s.dlugoscMs ? (int)((uint64_t)sz * s.postepMs / s.dlugoscMs) : 0; if (f > sz) f = sz;
  p.ramka(x0, 301, sz, 5, 2, 0x4D4D4D); if (f >= 5) p.ramka(x0, 301, f, 5, 2, ZIELONY);
}
template <const Uklad &U> static void rysujCichy(KontekstWidoku &k, Plotno &p) {
  const PlayerState &s = k.sp.stan(); auto &c = U.ciche[k.uklad]; const uint32_t J = 0x969696, S = 0x707070;
  if (U.okladka && s.jestUtwor) { tloOkladki(k, p, 0.5f); p.ramka(c.ox, c.oy, 200, 200, 0, KARTA); } else p.tlo(TLO, TLO);
  p.tekstPrzesuwany(Czcionka::TYTUL, s.jestUtwor ? s.tytul : "Nic nie gra", c.x, c.tytul, U.cichySzer, k.przT, J); p.tekstPrzesuwany(Czcionka::TEKST, s.wykonawca, c.x, c.tytul + 30, U.cichySzer, k.przW, S);
  char t[16]; time_t g = k.pl.sekundy(); if (g) { struct tm l; localtime_r(&g, &l); snprintf(t, sizeof t, "%02d:%02d", l.tm_hour, l.tm_min); p.tekst(Czcionka::TYTUL, t, c.x, c.godzina, J); }
  if (!s.jestUtwor) return;
  k.pokSek = s.postepMs / 1000; czas(t, sizeof t, s.postepMs); p.tekst(Czcionka::MALA, t, c.px, c.pasek + 5, S); czas(t, sizeof t, s.dlugoscMs); p.tekst(Czcionka::MALA, t, c.px + c.psz, c.pasek + 5, S, Rowno::PRAWO);
  int x0 = c.px + 54, sz = c.psz - 108, f = s.dlugoscMs ? (int)((uint64_t)sz * s.postepMs / s.dlugoscMs) : 0; if (f > sz) f = sz;
  p.ramka(x0, c.pasek - 2, sz, 5, 2, 0x383838); if (f >= 5) p.ramka(x0, c.pasek - 2, f, 5, 2, 0x158F42);
}
template <const Uklad &U> static void odswiez(KontekstWidoku &k, const PlayerState &b) {
  const PlayerState &s = k.sp.stan();
  if (!k.cichy && !k.schowane && !k.suwak) {
    if (s.gra != b.gra) k.maluj(polePrzycisku(U.p[P_PLAY]));
    if (s.polubiony != b.polubiony || s.wolnoPolubic != b.wolnoPolubic) k.maluj(polePrzycisku(U.p[P_SERCE]));
    if (s.powtarzanie != b.powtarzanie || s.wolnoPowtarzac != b.wolnoPowtarzac) k.maluj(polePrzycisku(U.p[P_PETLA]));
    if (s.wolnoPrev != b.wolnoPrev) k.maluj(polePrzycisku(U.p[P_PREV]));
    if (s.wolnoNext != b.wolnoNext) k.maluj(polePrzycisku(U.p[P_NEXT]));
  }
  if ((int)(s.postepMs / 1000) != k.pokSek && (k.cichy || !k.pasekZajety)) { if (k.cichy) { auto &c = U.ciche[k.uklad]; k.maluj({c.px, c.pasek - 12, c.psz, 26}); } else k.maluj(DOLNY); }
  if (k.teraz - k.przesunMs < 40) return;
  k.przesunMs = k.teraz; Napis t = k.cichy ? cichyTytul(U, k.uklad) : U.tytul, w = k.cichy ? cichyWykonawca(U, k.uklad) : U.wykonawca;
  int a = k.przesun(s.tytul, t.czcionka, t.pole.w), c = k.przesun(s.wykonawca, w.czcionka, w.pole.w);
  if (a != k.przT) { k.przT = a; k.maluj(t.pole); }
  if (c != k.przW) { k.przW = c; k.maluj(w.pole); }
}
template <const Uklad &U> static void dotyk(KontekstWidoku &k, int x, int y) {
  int naj = -1; float od = 1e9f;                  // najblizszy przycisk, z zapasem 14 px na niedokladny dotyk
  for (int i = 0; i < 5; i++) { auto &p = U.p[i]; float d = hypotf(x - p.x, y - p.y) - p.r; if (d < 14 && d < od) { od = d; naj = i; } }
  const PlayerState &s = k.sp.stan(); if (!s.jestUtwor) return;
  if (naj == P_PLAY) k.wyslij(CommandType::TOGGLE_PLAY_PAUSE);
  if (naj == P_NEXT && s.wolnoNext) k.wyslij(CommandType::NEXT_TRACK);
  if (naj == P_PREV && s.wolnoPrev) k.wyslij(s.postepMs > PREV_OD_POCZATKU_MS ? CommandType::SEEK_ZERO : CommandType::PREV_TRACK);
  if (naj == P_SERCE && s.wolnoPolubic) k.wyslij(CommandType::SET_LIKED, !s.polubiony);
  if (naj == P_PETLA && s.wolnoPowtarzac) k.wyslij(CommandType::SET_REPEAT, ((int)s.powtarzanie + 1) % 3);
}

// ---------- rysunki do menu ----------
static const uint32_t M_SZARY = 0x6A6A6A, M_JASNY = 0xD0D0D0, M_KOLO = 0x4A4A4A;
static void miniPasek(Plotno &p, int x, int y) { p.ramka(x + 8, y + 58, 83, 3, 1, M_KOLO); p.ramka(x + 8, y + 58, 34, 3, 1, ZIELONY); }
static void miniOkladka(Plotno &p, int x, int y) {
  p.ramka(x + 6, y + 6, 34, 34, 0, 0x2E6B57); p.kolo(x + 28, y + 17, 4, 0xF2C14E); p.ramka(x + 6, y + 30, 34, 10, 0, 0x1C4538);
  p.ramka(x + 47, y + 16, 42, 4, 1, M_JASNY); p.ramka(x + 47, y + 25, 28, 3, 1, M_SZARY);
  for (int i = 0; i < 5; i++) p.kolo(x + 11 + i * 19, y + 49, i == 2 ? 5 : 4, i == 2 ? M_JASNY : M_KOLO);
  miniPasek(p, x, y);
}
static void miniPrzyciski(Plotno &p, int x, int y) {
  p.ramka(x + 6, y + 5, 30, 3, 1, M_JASNY);
  p.kolo(x + 21, y + 26, 8, M_KOLO); p.kolo(x + 49, y + 26, 11, M_JASNY); p.kolo(x + 77, y + 26, 8, M_KOLO);
  p.kolo(x + 33, y + 46, 6, M_KOLO); p.kolo(x + 65, y + 46, 6, M_KOLO);
  miniPasek(p, x, y);
}

// ---------- TABELA EKRANOW ----------
#define PRZYCISKOWY(U) rysuj<U>, odswiez<U>, dotyk<U>
static const Widok WIDOKI[] = {
  {0, "Okładka", miniOkladka, PRZYCISKOWY(U_OKLADKA), okladka<U_OKLADKA>, U_OKLADKA.ileCichych, rysujCichy<U_OKLADKA>, godzina<U_OKLADKA>, &U_OKLADKA.glosnosc, nullptr, nullptr, nullptr},
  {1, "Przyciski", miniPrzyciski, PRZYCISKOWY(U_PRZYCISKI), nullptr, U_PRZYCISKI.ileCichych, rysujCichy<U_PRZYCISKI>, godzina<U_PRZYCISKI>, &U_PRZYCISKI.glosnosc, nullptr, nullptr, nullptr},
};
static const int ILE = sizeof WIDOKI / sizeof *WIDOKI;

#if ZRODLO_TESTOWE || TEST_SERWER      // zmyslone ekrany do sprawdzenia menu, kazdy trzyma 2 KB, gdy jest wybrany
int testWidoki = 0, testPamiec = 0; static void *pamiecTestu = nullptr;
static void testStart() { pamiecTestu = malloc(2048); testPamiec += pamiecTestu != nullptr; }
static void testKoniec() { testPamiec -= pamiecTestu != nullptr; free(pamiecTestu); pamiecTestu = nullptr; }
int testSuwak = 50, testZatwierdzen = 0;
static struct TestSuwak : GlownySuwak { TestSuwak() : GlownySuwak(0, 60, 5, 500) {} int daj() const override { return testSuwak; } bool ustaw(int v) override { testSuwak = v; return true; } void zatwierdz() override { testZatwierdzen++; } } suwakTestowy;
#define ZMYSLONY(ID, T, ...) {ID, T, miniPrzyciski, PRZYCISKOWY(U_PRZYCISKI), nullptr, U_PRZYCISKI.ileCichych, rysujCichy<U_PRZYCISKI>, godzina<U_PRZYCISKI>, &U_PRZYCISKI.glosnosc, testStart, testKoniec, __VA_ARGS__}
static const Widok ZMYSLONE[] = {ZMYSLONY(200, "TEST 1", nullptr), ZMYSLONY(201, "TEST 2", nullptr), ZMYSLONY(202, "TEST 3", nullptr), ZMYSLONY(203, "TEST 4", nullptr), ZMYSLONY(204, "TEST bardzo długi tytuł", nullptr), ZMYSLONY(205, "TEST 6", nullptr), ZMYSLONY(206, "TEST 7", &suwakTestowy)};
int ileWidokow() { return ILE + testWidoki; }
const Widok &widokNr(int i) { return i < ILE ? WIDOKI[i] : ZMYSLONE[i - ILE]; }
#else
int ileWidokow() { return ILE; }
const Widok &widokNr(int i) { return WIDOKI[i]; }
#endif
int nrWidoku(uint8_t id) { for (int i = 0; i < ileWidokow(); i++) if (widokNr(i).id == id) return i; return 0; }
