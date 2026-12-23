#include "DisplayManager.h"
#include <math.h>
#include <stdio.h>
#include "EkranZegara.h"

static const uint32_t TLO = 0x121212, BIALY = 0xFFFFFF, SZARY = 0xB3B3B3, CIEMNY = 0x535353, KARTA = 0x242424, ZIELONY = 0x1ED760, CZARNY = 0x121212, ZOLTY = 0xFFD166;
static const Obszar CALY = {0, 0, 480, 320}, DOLNY = {0, 288, 480, 32};

// ---------- uklad ekranow odtwarzania ----------
struct Przycisk { int x, y, r; };
enum { P_SERCE, P_PREV, P_PLAY, P_NEXT, P_PETLA };
static const Przycisk UKLAD[2][5] = {
  {{52, 252, 24}, {146, 252, 26}, {240, 252, 32}, {334, 252, 26}, {428, 252, 24}},      // z okladka
  {{150, 238, 38}, {100, 134, 46}, {240, 134, 58}, {380, 134, 46}, {330, 238, 38}},     // same przyciski
};
static const int GORNE_X[4] = {246, 294, 342, 390}, GORNE_Y = 28;      // pola dotyku 48 px
static const Obszar MALY_ZEGAR = {410, 14, 64, 28};      // prawy gorny rog, na kazdym ekranie tak samo
static Obszar polePrzycisku(int widok, int i) { auto &p = UKLAD[widok][i]; int r = p.r + 2; return {p.x - r, p.y - r, 2 * r + 1, 2 * r + 1}; }
static bool wObszarze(const Obszar &o, int x, int y) { return x >= o.x && x < o.x + o.w && y >= o.y && y < o.y + o.h; }
static bool przeciecie(const Obszar &a, const Obszar &b) { return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h; }

// Spokojny widok: te same tresci w kilku ukladach. Kazdy element w kolejnym ukladzie stoi zupelnie gdzie indziej.
struct Cichy { int ox, oy, x, tytul, godzina, pasek, px, psz; };      // okladka, lewa krawedz i szerokosc tekstow, linie tekstu, srodek paska, lewy koniec i dlugosc z czasami
static const int CICHY_W = 2, CICHY_P = 4, CICHY_SZER[2] = {232, 300};
static const Cichy CICHE_OKL[CICHY_W] = {{264, 108, 16, 190, 292, 40, 16, 448}, {16, 12, 232, 124, 50, 268, 16, 448}};
static const Cichy CICHE_PRZ[CICHY_P] = {{0, 0, 160, 236, 196, 298, 160, 300}, {0, 0, 16, 72, 32, 134, 16, 300}, {0, 0, 124, 150, 266, 88, 124, 300}, {0, 0, 40, 264, 98, 204, 40, 300}};
static const Cichy &cichyU(int widok, int u) { return widok ? CICHE_PRZ[u % CICHY_P] : CICHE_OKL[u % CICHY_W]; }

// ---------- uklad list ----------
static const Obszar WSTECZ = {0, 0, 64, 48};
static Obszar poleAlbumu(int i) { return {10 + (i % 2) * 234, 48 + (i / 2) * 80, 226, 76}; }
static const int WIERSZE = 5;
static Obszar poleWiersza(int i, int w) { return {10, 50 + i * 47, w, 45}; }
static const Obszar STRZ_GORA = {420, 50, 56, 114}, STRZ_DOL = {420, 170, 56, 114}, GRAJ_ALBUM = {356, 0, 54, 48};
static const Obszar SUWAK = {40, 120, 400, 40}, WYGAS = {20, 214, 210, 52}, MIEJSCE = {250, 214, 210, 52};

static void czas(char *b, size_t n, uint32_t ms) { uint32_t s = ms / 1000; snprintf(b, n, "%lu:%02lu", (unsigned long)(s / 60), (unsigned long)(s % 60)); }

// ---------- przejscia ----------
void DisplayManager::start(uint32_t ms, const Ustawienia &u, const AlbumSummary *a, int ile) {
  teraz = aktywnosc = startMs = utworOd = ms; ust = u;
  if (ust.jasnosc < 10 || ust.jasnosc > 100) ust.jasnosc = 80;
  if (ust.widok > 1) ust.widok = 0;
  nAlb = 0; for (int i = 0; i < ile && i < ILE_ALBUMOW; i++) alb[nAlb++] = a[i];
  gotowe = true; e = pl.wifi() == StanWifi::KONFIGURACJA ? Ekran::WIFI : Ekran::START;
  maluj(CALY); podswietl();
}
void DisplayManager::idz(Ekran n) {
  uspiony = spokoj = cichy = false; dotykOd = jasnyOd = teraz; if (n == Ekran::ZEGAR) zegarOd = teraz;
  budz();
  if (n == Ekran::ODTWARZANIE) { utworOd = teraz; pokSek = -1; }
  if (n == Ekran::START) { startMs = teraz; blad = Blad::BRAK; }
  if (e == Ekran::LOGOWANIE && n != e) pl.setupZamknij();
  if (n == Ekran::ALBUMY) wyslij(CommandType::FETCH_RECENT);
  if (n == Ekran::ALBUMY) scalAlbumy();
  if (n == Ekran::URZADZENIA) wyslij(CommandType::FETCH_DEVICES);
  e = n; if (n != Ekran::ZEGAR) { aktywnosc = teraz; maluj(CALY); }
  else zegar(true);
  sp.zegarWidoczny(e == Ekran::ZEGAR);
  podswietl();
}
void DisplayManager::zegar(bool calosc) { Pogoda p; bool jest = sp.pogoda(p); werPog = sp.wersjaPogody(); zegarMin = minutaZegara(); rysujZegar(ekran, teraz, pl.sekundy(), pl.miejsce(), jest ? &p : nullptr, jest && sp.bladUdawany(), calosc); }
uint32_t DisplayManager::minutaZegara() { uint32_t s = pl.sekundy(); return (s ? s : teraz / 1000) / 60; }
void DisplayManager::budz() { if (spi && !zgas && !uspiony) { spi = false; pl.panelBudz(); } }
void DisplayManager::podswietl() {
  if (zgas || uspiony) { pl.podswietlenie(0); if (!spi) { spi = true; pl.panelSpij(); } return; }
  budz(); pl.podswietlenie(e == Ekran::ZEGAR ? (ust.jasnosc < JASNOSC_ZEGARA ? ust.jasnosc : JASNOSC_ZEGARA) : ust.jasnosc);
}
void DisplayManager::wyslij(CommandType t, int w, const char *id, const char *id2) { SpotifyCommand k{}; k.typ = t; k.wartosc = w; KOPIUJ(k.id, id); KOPIUJ(k.id2, id2); sp.send(k); }

// ---------- ostatnie albumy ----------
void DisplayManager::dodajAlbum(AlbumSummary a, bool swiezy) {
  if (!a.id[0]) return;
  if (swiezy) { uint32_t m = pl.sekundy(); if (!m) for (int i = 0; i < nAlb; i++) if (alb[i].grany >= m) m = alb[i].grany + 1; a.grany = m; }
  int i = 0; while (i < nAlb && strcmp(alb[i].id, a.id)) i++;
  if (i < nAlb) { if (a.grany <= alb[i].grany) return; for (; i + 1 < nAlb; i++) alb[i] = alb[i + 1]; nAlb--; }
  int m = 0; while (m < nAlb && alb[m].grany >= a.grany) m++;
  if (m >= ILE_ALBUMOW) return;
  if (nAlb < ILE_ALBUMOW) nAlb++;
  for (int j = nAlb - 1; j > m; j--) alb[j] = alb[j - 1];
  alb[m] = a;
}
void DisplayManager::scalAlbumy() {
  char przed[ILE_ALBUMOW][24] = {}; int n = nAlb; for (int i = 0; i < nAlb; i++) KOPIUJ(przed[i], alb[i].id);
  static AlbumSummary z[ILE_ALBUMOW]; int ile = sp.ostatnieAlbumy(z, ILE_ALBUMOW); for (int i = 0; i < ile; i++) dodajAlbum(z[i], false);
  const PlayerState &s = sp.stan(); if (s.jestUtwor && !s.podcast && s.gra) dodajAlbum(s.album, true);
  bool zmiana = n != nAlb; for (int i = 0; i < nAlb && !zmiana; i++) zmiana = strcmp(przed[i], alb[i].id);
  if (zmiana) pl.zapiszAlbumy(alb, nAlb);      // pamiec flash tylko przy zmianie listy
}

// ---------- petla ----------
void DisplayManager::tick(uint32_t ms) {
  teraz = ms; sp.tick(ms); const PlayerState &s = sp.stan();
  uint32_t m = pl.sekundy() / 60; if (m != minuta && e != Ekran::ZEGAR && !zgas) { minuta = m; maluj(cichy ? poleGodziny() : MALY_ZEGAR); }
  if (e == Ekran::START) {
    StanWifi w = pl.wifi();
    if (w == StanWifi::KONFIGURACJA) idz(Ekran::WIFI); else if (w != StanWifi::LACZENIE && ms - startMs > 1200) idz(Ekran::ODTWARZANIE);
    return;
  }
  if (e == Ekran::WIFI) { if (pl.wifi() != StanWifi::KONFIGURACJA) idz(Ekran::START); return; }
  if (pl.wifi() == StanWifi::KONFIGURACJA) { zgas = false; idz(Ekran::WIFI); return; }

  if (e == Ekran::LOGOWANIE) {                          // bez zegara: ktos wlasnie szuka tokena przy komputerze
    aktywnosc = ms; StanSetup u = pl.setupStan();
    if (u == StanSetup::ZAPISANO) { idz(Ekran::ODTWARZANIE); return; }
    if (u == StanSetup::ZAMKNIETY) { idz(blad == Blad::BRAK ? Ekran::ODTWARZANIE : Ekran::BLAD); return; }
  }
  if (sp.wersjaOkladek() != werOkl) { werOkl = sp.wersjaOkladek(); if (!zgas && e == Ekran::ODTWARZANIE && ust.widok == 0) maluj(CALY); else if (!zgas && e == Ekran::ALBUMY) okladki(CALY); }
  if (sp.wersjaAlbumow() != werAlb) { werAlb = sp.wersjaAlbumow(); scalAlbumy(); if (!zgas && e == Ekran::ALBUMY) maluj(CALY); }
  if (s.gra) aktywnosc = ms;
  if (s.gra && !bylaGra && e == Ekran::ZEGAR) { poprzedni = Ekran::ODTWARZANIE; idz(Ekran::ODTWARZANIE); }   // muzyka puszczona z telefonu
  bylaGra = s.gra;
  if (s.gra && !s.podcast && s.album.id[0] && strcmp(ostAlbum, s.album.id)) { KOPIUJ(ostAlbum, s.album.id); scalAlbumy(); if (e == Ekran::ALBUMY) maluj(CALY); }

  sprawdzBledy(); sprawdzZegar();
  switch (e) {
    case Ekran::ODTWARZANIE: tickOdtwarzanie(); break;
    case Ekran::UTWORY: { static bool byly = true; bool g = sp.utworyGotowe(wybrany.id); if (g && !byly) maluj(CALY); byly = g; break; }
    case Ekran::URZADZENIA: { static bool byly = true; bool g = sp.urzadzeniaGotowe(); if (g && !byly) maluj(CALY); byly = g; break; }
    default: break;
  }
}
void DisplayManager::sprawdzBledy() {
  StanWifi w = pl.wifi();
  Blad n = w == StanWifi::BRAK ? Blad::BRAK_WIFI : sp.blad();
  bool t = n != Blad::BRAK && w != StanWifi::BRAK && sp.bladUdawany();
  uint32_t cm = sp.ciszaSekund() / 60; if (cm != ciszaMin) { ciszaMin = cm; if (n == blad && bladDrobny(n) && e != Ekran::ZEGAR && !zgas) maluj(DOLNY); }
  if (n == blad && t == bladTest) return;
  Blad stary = blad; blad = n; bladTest = t;
  Ekran &cel = e == Ekran::ZEGAR ? poprzedni : e;       // w zegarze blad czeka na wybudzenie
  bool pelny = n != Blad::BRAK && !bladDrobny(n);
  if (pelny) { if (e == Ekran::ZEGAR) cel = Ekran::BLAD; else idz(Ekran::BLAD); }
  else if (cel == Ekran::BLAD) { if (e == Ekran::ZEGAR) cel = Ekran::ODTWARZANIE; else idz(Ekran::ODTWARZANIE); }
  else if (e != Ekran::ZEGAR && (bladDrobny(n) || bladDrobny(stary))) maluj(DOLNY);
}
void DisplayManager::sprawdzZegar() {
#if TRYB_TESTOWY
  uint32_t limit = czasDoZegara, limitZgas = czasDoZgaszenia;
#else
  uint32_t limit = ZEGAR_PO_MS, limitZgas = ZGAS_PO_MS;
#endif
  if (e == Ekran::ZEGAR) {
    if (zgas || uspiony) return;
    if (teraz - zegarOd >= limitZgas) { uspiony = true; sp.zegarWidoczny(false); podswietl(); return; }      // bez rysowania i bez pogody, az ktos obudzi
    if (sp.wersjaPogody() != werPog || minutaZegara() != zegarMin) zegar(false); else animujZegar(ekran, teraz);
    return;
  }
  if (!zgas && !sp.stan().gra && teraz - aktywnosc >= limit) { poprzedni = e; idz(Ekran::ZEGAR); }
}
Obszar DisplayManager::poleTytulu() const { if (cichy) { auto &c = cichyU(ust.widok, uklad); return {c.x, c.tytul - 29, CICHY_SZER[ust.widok], 40}; } return ust.widok == 0 ? Obszar{232, 74, 236, 40} : Obszar{16, 4, 204, 27}; }
Obszar DisplayManager::poleWykonawcy() const { if (cichy) { auto &c = cichyU(ust.widok, uklad); return {c.x, c.tytul + 11, CICHY_SZER[ust.widok], 28}; } return ust.widok == 0 ? Obszar{232, 114, 236, 28} : Obszar{16, 31, 204, 23}; }
Obszar DisplayManager::poleOkladki() const { if (cichy) { auto &c = cichyU(0, uklad); return {c.ox, c.oy, 200, 200}; } return {16, 16, 200, 200}; }
Obszar DisplayManager::polePaska() const { if (cichy) { auto &c = cichyU(ust.widok, uklad); return {c.px, c.pasek - 12, c.psz, 26}; } return DOLNY; }
Obszar DisplayManager::poleGodziny() const { auto &c = cichyU(ust.widok, uklad); return {c.x, c.godzina - 28, 120, 38}; }
void DisplayManager::nastepnyUklad() { uklad = (uklad + 1) % (ust.widok ? CICHY_P : CICHY_W); ukladOd = teraz; }
int DisplayManager::przesun(const char *t, Czcionka c, int szer) const {
  int w = szerokoscTekstu(c, t); if (w <= szer) return 0;
  uint32_t droga = w + 48, okres = 2000 + droga * 1000 / 36, d = (teraz - utworOd) % okres;     // 2 s postoju, potem 36 px/s
  return d < 2000 ? 0 : (d - 2000) * 36 / 1000;
}
void DisplayManager::tickOdtwarzanie() {
  if (zgas) return;
  const PlayerState &s = sp.stan(); int w = ust.widok;
  if (strcmp(s.utworId, pok.utworId) || strcmp(s.album.okladka, pok.album.okladka) || s.podcast != pok.podcast || s.jestUtwor != pok.jestUtwor) {
    bool inny = strcmp(s.utworId, pok.utworId); utworOd = teraz;
    if (!cichy) { jasnyOd = teraz; spokoj = false; } else if (inny) nastepnyUklad();
    maluj(CALY); return;
  }
#if TRYB_TESTOWY
  uint32_t limit = czasDoSpokoju, limitC = czasDoCichego, ruch = czasRuchu;
#else
  uint32_t limit = SPOKOJ_PO_MS, limitC = CICHY_PO_MS, ruch = CICHY_RUCH_MS;
#endif
  if (cichy) {      // okladki nie ma w pamieci: uklad zmieni sie dopiero z nastepnym utworem
    if (teraz - ukladOd >= ruch && (w || sp.okladkaGotowa(s.album.okladka))) { nastepnyUklad(); maluj(CALY); return; }
  } else if (s.gra && s.jestUtwor && teraz - dotykOd >= limitC) { cichy = true; spokoj = false; uklad = 0; ukladOd = teraz; maluj(CALY); return; }
  else if (!spokoj && teraz - jasnyOd >= limit) { spokoj = true; malujBezOkladki(); }
  PlayerState p = pok; pok = s;
  if (!cichy) {
  if (s.gra != p.gra) maluj(polePrzycisku(w, P_PLAY));
  if (s.polubiony != p.polubiony || s.wolnoPolubic != p.wolnoPolubic) maluj(polePrzycisku(w, P_SERCE));
  if (s.powtarzanie != p.powtarzanie || s.wolnoPowtarzac != p.wolnoPowtarzac) maluj(polePrzycisku(w, P_PETLA));
  if (s.wolnoPrev != p.wolnoPrev) maluj(polePrzycisku(w, P_PREV));
  if (s.wolnoNext != p.wolnoNext) maluj(polePrzycisku(w, P_NEXT));
  }
  if ((int)(s.postepMs / 1000) != pokSek && (cichy || !bladDrobny(blad))) maluj(polePaska());
  if (teraz - przesunMs >= 40) {
    przesunMs = teraz; Obszar a = poleTytulu(), b = poleWykonawcy();
    int t = przesun(s.tytul, duzyTytul() ? Czcionka::TYTUL : Czcionka::TEKST, a.w), y = przesun(s.wykonawca, duzyTytul() ? Czcionka::TEKST : Czcionka::MALA, b.w);
    if (t != przT) { przT = t; maluj(a); }
    if (y != przW) { przW = y; maluj(b); }
  }
}

// ---------- malowanie ----------
void DisplayManager::maluj(Obszar o) {
  if (!gotowe || e == Ekran::ZEGAR || spi) return;      // przy wylaczonym panelu nic; po wybudzeniu i tak rysuje sie calosc
  if (o.w == 480 && o.h == 320) { pok = sp.stan(); przT = przW = 0; if (e == Ekran::ODTWARZANIE) utworOd = teraz; }
  int rz = PASEK_PIKSELE / o.w;
  for (int y = o.y; y < o.y + o.h; y += rz) { int h = o.y + o.h - y < rz ? o.y + o.h - y : rz; Plotno p(o.x, y, o.w, h); tresc(p); p.wyslij(ekran); }
  okladki(o);
}
void DisplayManager::malujBezOkladki() { if (ust.widok) maluj(CALY); else { maluj({216, 0, 264, 216}); maluj({0, 216, 480, 104}); } }      // okladka nie mruga
void DisplayManager::okladki(Obszar o) {
  if (spi) return;
  if (e == Ekran::ODTWARZANIE && ust.widok == 0 && sp.stan().jestUtwor && przeciecie(o, poleOkladki())) sp.rysujOkladke(ekran, poleOkladki().x, poleOkladki().y, 200, sp.stan().album.okladka);
  if (e == Ekran::WIFI && przeciecie(o, {316, 62, 148, 148})) { char k[80]; snprintf(k, sizeof k, "WIFI:T:WPA;S:%s;P:%s;;", SIEC_KONFIGURACJI, pl.wifiHaslo()); ekran.fillRect(316, 62, 148, 148, 0xFFFFFFu); ekran.qrcode(k, 324, 70, 132, 3); }
  if (e == Ekran::ALBUMY) for (int i = 0; i < nAlb; i++) { Obszar a = poleAlbumu(i); if (przeciecie(o, a)) sp.rysujOkladke(ekran, a.x + 5, a.y + 5, 66, alb[i].okladkaMala); }
}
void DisplayManager::tresc(Plotno &p) {
  if (e != Ekran::ODTWARZANIE) p.tlo(TLO, TLO);
  switch (e) {
    case Ekran::START: p.ikona(IK_WIFI, 240, 120, ZIELONY); p.tekst(Czcionka::NAGLOWEK, "Łączę z Wi-Fi…", 240, 190, BIALY, Rowno::SRODEK); break;
    case Ekran::ODTWARZANIE: if (cichy) rysCichy(p); else rysOdtwarzanie(p); break;
    case Ekran::ALBUMY: rysAlbumy(p); break;
    case Ekran::UTWORY: rysUtwory(p); break;
    case Ekran::URZADZENIA: rysUrzadzenia(p); break;
    case Ekran::JASNOSC: rysJasnosc(p); break;
    case Ekran::BLAD: rysBlad(p); break;
    case Ekran::WIFI: rysWifi(p); break;
    case Ekran::LOGOWANIE: rysLogowanie(p); break;
    case Ekran::TEST: rysTest(p); break;
    default: break;
  }
  if (!cichy) malyZegar(p);
  if (bladDrobny(blad) && e != Ekran::BLAD) {
    p.ramka(0, 288, 480, 32, 0, 0x7A4B00);
    const char *k = sp.kodBledu(); char b[96];
    if (blad == Blad::SPOTIFY_CHWILOWY) snprintf(b, sizeof b, "Spotify chwilowo nie odpowiada, ponawiam (%s)", k[0] ? k : "5xx");
    else if (ciszaMin) snprintf(b, sizeof b, "Za dużo zapytań, ponowię za %lu min (429)", (unsigned long)ciszaMin + 1);
    else snprintf(b, sizeof b, "Za dużo zapytań, za chwilę ponowię (%s)", k[0] ? k : "429");
    p.tekst(Czcionka::TEKST, b, bladTest ? 272 : 240, 310, BIALY, Rowno::SRODEK, bladTest ? 400 : 460);
    if (bladTest) { p.ramka(6, 292, 56, 24, 4, ZOLTY); p.tekst(Czcionka::TEKST, "TEST", 34, 310, CZARNY, Rowno::SRODEK); }
  }
}
void DisplayManager::malyZegar(Plotno &p) {
  time_t t = pl.sekundy(); if (!t) return;          // bez godziny z internetu lepiej nic niz zla godzina
  struct tm l; localtime_r(&t, &l); char b[12]; snprintf(b, sizeof b, "%02d:%02d", l.tm_hour, l.tm_min);
  p.tekst(Czcionka::TEKST, b, 468, 34, spokoj ? 0x808080 : 0xE6E6E6, Rowno::PRAWO);
}
void DisplayManager::rysOdtwarzanie(Plotno &p) {
  const uint32_t BIALY = spokoj ? 0x969696 : ::BIALY, SZARY = spokoj ? 0x707070 : ::SZARY, CIEMNY = spokoj ? 0x404040 : ::CIEMNY, ZIELONY = spokoj ? 0x158F42 : ::ZIELONY;
  const PlayerState &s = sp.stan(); int w = ust.widok;
  if (w == 0 && s.jestUtwor) p.tlo(mieszajKolory(0x000000, sp.kolorOkladki(s.album.okladka), 0.5f), 0x060606); else p.tlo(TLO, TLO);
  const Ikona *g[4] = {&IK_ALBUMY, &IK_URZADZENIA, &IK_SLONCE, w ? &IK_WIDOK_OKLADKA : &IK_WIDOK_PRZYCISKI};
  for (int i = 0; i < 4; i++) p.ikona(*g[i], GORNE_X[i], GORNE_Y, BIALY);
  if (w == 0) p.ramka(16, 16, 200, 200, 0, KARTA);
  Obszar a = poleTytulu(), b = poleWykonawcy();
  const char *tyt = s.jestUtwor ? s.tytul : "Nic nie gra", *wyk = s.jestUtwor ? s.wykonawca : "Wybierz album";
  p.tekstPrzesuwany(w ? Czcionka::TEKST : Czcionka::TYTUL, tyt, a.x, a.y + (w ? 20 : 29), a.w, przT, BIALY);
  p.tekstPrzesuwany(w ? Czcionka::MALA : Czcionka::TEKST, wyk, b.x, b.y + (w ? 15 : 19), b.w, przW, SZARY);

  bool wolno[5] = {s.wolnoPolubic, s.wolnoPrev, s.jestUtwor, s.wolnoNext, s.wolnoPowtarzac};
  for (int i = 0; i < 5; i++) {
    const Przycisk &k = UKLAD[w][i]; uint32_t kol = wolno[i] ? BIALY : CIEMNY;
    p.kolo(k.x, k.y, k.r, i == P_PLAY ? kol : mieszajKolory(p.kolorTla(k.y), BIALY, wolno[i] ? 0.13f : 0.05f));
    if (i == P_PLAY) p.ikona(s.gra ? (w ? IK_PAUZA_D : IK_PAUZA_M) : (w ? IK_PLAY_D : IK_PLAY_M), k.x, k.y, CZARNY);
    if (i == P_PREV) p.ikona(w ? IK_PREV_D : IK_PREV_M, k.x, k.y, kol);
    if (i == P_NEXT) p.ikona(w ? IK_NEXT_D : IK_NEXT_M, k.x, k.y, kol);
    if (i == P_SERCE) p.ikona(s.polubiony ? (w ? IK_SERCE_PELNE_D : IK_SERCE_PELNE_M) : (w ? IK_SERCE_D : IK_SERCE_M), k.x, k.y + 1, !wolno[i] ? CIEMNY : s.polubiony ? ZIELONY : SZARY);
    if (i == P_PETLA) {
      const Ikona *ik[3][2] = {{&IK_PETLA_WYL_M, &IK_PETLA_WYL_D}, {&IK_PETLA_ALBUM_M, &IK_PETLA_ALBUM_D}, {&IK_PETLA_UTWOR_M, &IK_PETLA_UTWOR_D}};
      int y = k.y + (w ? 4 : 2);     // petla na srodku, kropka pod nia
      p.ikona(*ik[(int)s.powtarzanie][w], k.x, y, !wolno[i] ? CIEMNY : s.powtarzanie == Powtarzanie::WYLACZONE ? SZARY : ZIELONY);
      if (s.powtarzanie == Powtarzanie::UTWOR) p.ikona(w ? IK_PETLA_JEDEN_D : IK_PETLA_JEDEN_M, k.x, y, CZARNY);
    }
  }
  pokSek = s.postepMs / 1000; char t[16];
  czas(t, sizeof t, s.jestUtwor ? s.postepMs : 0); p.tekst(Czcionka::MALA, t, 16, 309, SZARY);
  czas(t, sizeof t, s.jestUtwor ? s.dlugoscMs : 0); p.tekst(Czcionka::MALA, t, 464, 309, SZARY, Rowno::PRAWO);
  int x0 = 70, sz = 340, f = s.dlugoscMs ? (int)((uint64_t)sz * s.postepMs / s.dlugoscMs) : 0; if (f > sz) f = sz;
  p.ramka(x0, 301, sz, 5, 2, 0x4D4D4D); if (f >= 5) p.ramka(x0, 301, f, 5, 2, ZIELONY);
}
void DisplayManager::rysCichy(Plotno &p) {
  const PlayerState &s = sp.stan(); auto &c = cichyU(ust.widok, uklad); const uint32_t J = 0x969696, S = 0x707070;
  if (!ust.widok) { p.tlo(mieszajKolory(0x000000, sp.kolorOkladki(s.album.okladka), 0.28f), 0x060606); p.ramka(c.ox, c.oy, 200, 200, 0, KARTA); } else p.tlo(TLO, TLO);
  Obszar a = poleTytulu(), b = poleWykonawcy();
  p.tekstPrzesuwany(Czcionka::TYTUL, s.tytul, a.x, c.tytul, a.w, przT, J); p.tekstPrzesuwany(Czcionka::TEKST, s.wykonawca, b.x, c.tytul + 30, b.w, przW, S);
  char t[16]; time_t g = pl.sekundy(); if (g) { struct tm l; localtime_r(&g, &l); snprintf(t, sizeof t, "%02d:%02d", l.tm_hour, l.tm_min); p.tekst(Czcionka::TYTUL, t, c.x, c.godzina, J); }
  pokSek = s.postepMs / 1000; czas(t, sizeof t, s.postepMs); p.tekst(Czcionka::MALA, t, c.px, c.pasek + 5, S); czas(t, sizeof t, s.dlugoscMs); p.tekst(Czcionka::MALA, t, c.px + c.psz, c.pasek + 5, S, Rowno::PRAWO);
  int x0 = c.px + 54, sz = c.psz - 108, f = s.dlugoscMs ? (int)((uint64_t)sz * s.postepMs / s.dlugoscMs) : 0; if (f > sz) f = sz;
  p.ramka(x0, c.pasek - 2, sz, 5, 2, 0x383838); if (f >= 5) p.ramka(x0, c.pasek - 2, f, 5, 2, 0x158F42);
}
void DisplayManager::naglowek(Plotno &p, const char *t, int maks) { p.ikona(IK_WSTECZ, 28, 24, BIALY); p.tekst(Czcionka::NAGLOWEK, t, 60, 32, BIALY, Rowno::LEWO, maks); }
void DisplayManager::rysAlbumy(Plotno &p) {
  naglowek(p, "Ostatnie albumy", 340);
  if (!nAlb) p.tekst(Czcionka::TEKST, "Włącz muzykę, a albumy pojawią się tutaj", 240, 170, SZARY, Rowno::SRODEK);
  for (int i = 0; i < nAlb; i++) {
    Obszar o = poleAlbumu(i); bool ten = !strcmp(alb[i].id, sp.stan().album.id) && !sp.stan().podcast;
    p.ramka(o.x, o.y, o.w, o.h, 6, KARTA); p.ramka(o.x + 5, o.y + 5, 66, 66, 0, 0x333333);
    p.tekst(Czcionka::TEKST, alb[i].tytul, o.x + 80, o.y + 34, ten ? ZIELONY : BIALY, Rowno::LEWO, o.w - 88);
    p.tekst(Czcionka::MALA, alb[i].wykonawca, o.x + 80, o.y + 56, SZARY, Rowno::LEWO, o.w - 88);
  }
}
void DisplayManager::rysUtwory(Plotno &p) {
  naglowek(p, wybrany.tytul, 290);
  p.kolo(382, 25, 20, ZIELONY); p.ikona(IK_PLAY_S, 382, 25, CZARNY);
  if (!sp.utworyGotowe(wybrany.id)) { p.tekst(Czcionka::TEKST, "Wczytuję utwory…", 215, 170, SZARY, Rowno::SRODEK); return; }
  int n = sp.ileUtworow(); TrackSummary t;
  if (!n) { p.tekst(Czcionka::TEKST, "Nie udało się wczytać utworów", 240, 170, SZARY, Rowno::SRODEK); return; }
  for (int i = 0; i < WIERSZE; i++) {
    int nr = strona * WIERSZE + i; if (!sp.utwor(nr, t)) break;
    Obszar o = poleWiersza(i, 402); bool ten = !strcmp(t.id, sp.stan().utworId); char b[16];
    p.ramka(o.x, o.y, o.w, o.h, 6, KARTA);
    snprintf(b, sizeof b, "%d", nr + 1); p.tekst(Czcionka::MALA, b, o.x + 22, o.y + 28, ten ? ZIELONY : SZARY, Rowno::SRODEK);
    p.tekst(Czcionka::TEKST, t.tytul, o.x + 44, o.y + 29, ten ? ZIELONY : BIALY, Rowno::LEWO, 296);
    czas(b, sizeof b, t.dlugoscMs); p.tekst(Czcionka::MALA, b, o.x + o.w - 10, o.y + 28, SZARY, Rowno::PRAWO);
  }
  bool gora = strona > 0, dol = (strona + 1) * WIERSZE < n;
  for (int i = 0; i < 2; i++) { const Obszar &o = i ? STRZ_DOL : STRZ_GORA; bool ok = i ? dol : gora; p.ramka(o.x, o.y, o.w, o.h, 6, ok ? KARTA : 0x181818); p.ikona(i ? IK_DOL : IK_GORA, o.x + o.w / 2, o.y + o.h / 2, ok ? BIALY : CIEMNY); }
  char b[40]; int kon = (strona + 1) * WIERSZE; snprintf(b, sizeof b, "%d–%d z %d", strona * WIERSZE + 1, kon < n ? kon : n, n); p.tekst(Czcionka::MALA, b, 211, 307, SZARY, Rowno::SRODEK);
}
void DisplayManager::rysUrzadzenia(Plotno &p) {
  naglowek(p, "Gdzie ma grać muzyka", 340);
  if (!sp.urzadzeniaGotowe()) { p.tekst(Czcionka::TEKST, "Szukam urządzeń…", 240, 170, SZARY, Rowno::SRODEK); return; }
  DeviceInfo d[WIERSZE]; int n = sp.urzadzenia(d, WIERSZE);
  if (!n) p.tekst(Czcionka::TEKST, "Brak urządzeń. Otwórz Spotify na telefonie lub komputerze.", 240, 170, SZARY, Rowno::SRODEK, 460);
  for (int i = 0; i < n; i++) {
    Obszar o = poleWiersza(i, 460); uint32_t k = d[i].aktywne ? ZIELONY : BIALY;
    p.ramka(o.x, o.y, o.w, o.h, 6, KARTA);
    p.ikona(d[i].typ == TypUrzadzenia::TELEFON ? IK_TELEFON : d[i].typ == TypUrzadzenia::GLOSNIK ? IK_GLOSNIK : IK_KOMPUTER, o.x + 28, o.y + 22, k);
    p.tekst(Czcionka::TEKST, d[i].nazwa, o.x + 60, o.y + 29, k, Rowno::LEWO, 280);
    if (d[i].aktywne) p.tekst(Czcionka::MALA, "wybrane", o.x + o.w - 14, o.y + 28, ZIELONY, Rowno::PRAWO);
  }
}
void DisplayManager::rysJasnosc(Plotno &p) {
  naglowek(p, "Jasność", 340);
  int f = (ust.jasnosc - 10) * SUWAK.w / 90; char b[8]; snprintf(b, sizeof b, "%d%%", ust.jasnosc);
  p.tekst(Czcionka::TYTUL, b, 240, 98, BIALY, Rowno::SRODEK);
  p.ramka(SUWAK.x, 136, SUWAK.w, 8, 4, 0x4D4D4D); p.ramka(SUWAK.x, 136, f < 9 ? 9 : f, 8, 4, ZIELONY); p.kolo(SUWAK.x + f, 140, 15, BIALY);
  p.ramka(WYGAS.x, WYGAS.y, WYGAS.w, WYGAS.h, 26, KARTA); p.ikona(IK_ZASILANIE, WYGAS.x + 34, WYGAS.y + 26, BIALY); p.tekst(Czcionka::TEKST, "Wygaś ekran", WYGAS.x + 62, WYGAS.y + 32, BIALY);
  p.ramka(MIEJSCE.x, MIEJSCE.y, MIEJSCE.w, MIEJSCE.h, 26, KARTA); p.tekst(Czcionka::TEKST, "Miejsce pogody", MIEJSCE.x + MIEJSCE.w / 2, MIEJSCE.y + 32, BIALY, Rowno::SRODEK);
  p.tekst(Czcionka::MALA, "Dotknięcie wybudza ekran. Pogoda: Open-Meteo.com", 240, 292, SZARY, Rowno::SRODEK);
}
void DisplayManager::guzik(Plotno &p, Obszar o, const char *t, bool glowny) { p.ramka(o.x, o.y, o.w, o.h, o.h / 2, glowny ? ZIELONY : KARTA); p.tekst(Czcionka::TEKST, t, o.x + o.w / 2, o.y + o.h / 2 + 6, glowny ? CZARNY : BIALY, Rowno::SRODEK); }
void DisplayManager::rysBlad(Plotno &p) {
  const char *t = "", *o1 = "", *o2 = "", *kod = "", *g1 = nullptr, *g2 = "Spróbuj ponownie";
  switch (blad) {
    case Blad::BRAK_WIFI: t = "Brak Wi-Fi"; o1 = "Nie mogę połączyć się z siecią."; o2 = "Sprawdź router albo wybierz inną sieć."; kod = "WIFI_OFFLINE"; g1 = "Zmień sieć"; break;
    case Blad::TOKEN: t = "Logowanie wygasło"; o1 = "Spotify wymaga odnowienia dostępu co 6 miesięcy."; o2 = "Wklej nowy token na stronie konfiguracji."; kod = "invalid_grant"; g1 = "Wpisz token"; break;
    case Blad::BRAK_TOKENA: t = "Połącz ze Spotify"; o1 = "Płytka nie ma jeszcze dostępu do Twojego konta."; o2 = "Wklej token na stronie konfiguracji."; kod = "brak tokena"; g1 = "Wpisz token"; break;
    case Blad::BRAK_URZADZENIA: t = "Nie ma gdzie grać"; o1 = "Żadne urządzenie nie jest aktywne."; o2 = "Otwórz Spotify na telefonie lub komputerze."; kod = "404 NO_ACTIVE_DEVICE"; g1 = "Wybierz urządzenie"; break;
    case Blad::BRAK_PREMIUM: t = "Potrzebne Premium"; o1 = "Spotify pozwala sterować muzyką tylko z Premium."; o2 = "Sprawdź, czy subskrypcja jest aktywna."; kod = "403 PREMIUM_REQUIRED"; break;
    default: break;
  }
  if (bladTest) { p.ramka(12, 12, 160, 30, 4, ZOLTY); p.tekst(Czcionka::TEKST, "TEST: udawany", 92, 33, CZARNY, Rowno::SRODEK); }
  p.ikona(IK_UWAGA, 240, 48, ZOLTY); p.tekst(Czcionka::TYTUL, t, 240, 116, BIALY, Rowno::SRODEK);
  p.tekst(Czcionka::TEKST, o1, 240, 152, SZARY, Rowno::SRODEK, 460); p.tekst(Czcionka::TEKST, o2, 240, 178, SZARY, Rowno::SRODEK, 460);
  if (blad != Blad::BRAK_WIFI && sp.kodBledu()[0]) kod = sp.kodBledu();
  guziki[0] = g1 ? Obszar{28, 210, 204, 52} : Obszar{0, 0, 0, 0}; guziki[1] = g1 ? Obszar{248, 210, 204, 52} : Obszar{128, 210, 224, 52};
  if (g1) guzik(p, guziki[0], g1, true);
  guzik(p, guziki[1], g2, !g1); if (!bladDrobny(blad)) p.tekst(Czcionka::MALA, kod, 240, 296, 0x7F7F7F, Rowno::SRODEK);
}
void DisplayManager::rysWifi(Plotno &p) {
  p.tekst(Czcionka::NAGLOWEK, "Ustaw Wi-Fi telefonem", 240, 36, BIALY, Rowno::SRODEK);
  p.tekst(Czcionka::TEKST, "1. Zeskanuj kod aparatem", 16, 80, BIALY); p.tekst(Czcionka::TEKST, "albo połącz się z siecią:", 36, 104, SZARY);
  p.tekst(Czcionka::TEKST, SIEC_KONFIGURACJI, 36, 128, ZIELONY); p.tekst(Czcionka::TEKST, "hasło:", 36, 152, SZARY); p.tekst(Czcionka::TEKST, pl.wifiHaslo(), 92, 152, ZIELONY);
  p.tekst(Czcionka::TEKST, "2. Na stronie wybierz swoją sieć", 16, 188, BIALY); p.tekst(Czcionka::TEKST, "i wpisz do niej hasło", 36, 212, SZARY);
  p.tekst(Czcionka::MALA, "Strona się nie otwiera? Wpisz w przeglądarce 192.168.4.1", 240, 244, SZARY, Rowno::SRODEK);
  guziki[0] = {150, 258, 180, 48}; guzik(p, guziki[0], "Anuluj", false);
}

void DisplayManager::rysLogowanie(Plotno &p) {
  p.tekst(Czcionka::NAGLOWEK, setupPogody ? "Miejsce pogody" : "Połącz ze Spotify", 240, 36, BIALY, Rowno::SRODEK);
  p.tekst(Czcionka::TEKST, "1. Na komputerze w tej samej sieci otwórz:", 24, 78, BIALY);
  char b[64]; snprintf(b, sizeof b, "http://%s.local/setup", NAZWA_W_SIECI); p.tekst(Czcionka::TEKST, b, 44, 104, ZIELONY);
  p.tekst(Czcionka::MALA, "albo", 44, 128, SZARY); snprintf(b, sizeof b, "http://%s/setup", pl.setupAdres()); p.tekst(Czcionka::TEKST, b, 84, 128, ZIELONY);
  p.tekst(Czcionka::TEKST, "2. Wpisz na stronie ten kod:", 24, 168, BIALY); p.tekst(Czcionka::TYTUL, pl.setupKod(), 290, 171, ZIELONY);
  p.tekst(Czcionka::TEKST, setupPogody ? "3. Wyszukaj miejscowość i kliknij Zapisz" : "3. Wklej token i kliknij Zapisz", 24, 206, BIALY);
  p.tekst(Czcionka::MALA, "Strona działa tylko, gdy widać ten ekran, najwyżej 10 minut.", 240, 238, SZARY, Rowno::SRODEK);
  guziki[0] = {150, 254, 180, 48}; guzik(p, guziki[0], "Anuluj", false);
}

// ---------- dotyk ----------
void DisplayManager::gest(Gest g, int x, int y) {
  x = x < 0 ? 0 : x > 479 ? 479 : x; y = y < 0 ? 0 : y > 319 ? 319 : y;
  aktywnosc = dotykOd = jasnyOd = teraz;
  if (g == Gest::PUSZCZENIE) { ignoruj = false; if (naSuwaku && jasnoscZmieniona) pl.zapiszUstawienia(ust); naSuwaku = jasnoscZmieniona = false; return; }
  if (ignoruj) return;
  if (g == Gest::RUCH) { if (naSuwaku) suwak(x); return; }
  if (zgas || e == Ekran::ZEGAR) {          // pierwsze dotkniecie tylko budzi
    ignoruj = true; zgas = false;
    if (e == Ekran::ZEGAR) idz(poprzedni); else { budz(); jasnyOd = teraz; spokoj = cichy = false; maluj(CALY); podswietl(); }
    return;
  }
  if (cichy) { ignoruj = true; cichy = spokoj = false; maluj(CALY); return; }      // przyciskow nie widac, wiec dotyk tylko je przywraca
  bool byl = spokoj; spokoj = false; dotkniecie(x, y);
  if (byl && e == Ekran::ODTWARZANIE) malujBezOkladki();
}
void DisplayManager::suwak(int x) {
  int j = 10 + (x - SUWAK.x) * 90 / SUWAK.w; j = j < 10 ? 10 : j > 100 ? 100 : j;
  if (j == ust.jasnosc) return;
  ust.jasnosc = j; jasnoscZmieniona = true; podswietl(); maluj({20, 66, 440, 92});
}
void DisplayManager::dotkniecie(int x, int y) {
  if (e != Ekran::ODTWARZANIE && e != Ekran::BLAD && e != Ekran::WIFI && e != Ekran::LOGOWANIE && e != Ekran::START && wObszarze(WSTECZ, x, y)) { idz(e == Ekran::UTWORY ? Ekran::ALBUMY : blad != Blad::BRAK && !bladDrobny(blad) ? Ekran::BLAD : Ekran::ODTWARZANIE); return; }
  switch (e) {
    case Ekran::ODTWARZANIE: dotOdtwarzanie(x, y); break;
    case Ekran::ALBUMY:
      for (int i = 0; i < nAlb; i++) if (wObszarze(poleAlbumu(i), x, y)) { wybrany = alb[i]; strona = 0; wyslij(CommandType::FETCH_ALBUM_TRACKS, 0, wybrany.id); idz(Ekran::UTWORY); return; }
      break;
    case Ekran::UTWORY: {
      if (wObszarze(GRAJ_ALBUM, x, y)) { wyslij(CommandType::PLAY_ALBUM, 0, wybrany.id); idz(Ekran::ODTWARZANIE); return; }
      if (!sp.utworyGotowe(wybrany.id)) return;
      if (wObszarze(STRZ_GORA, x, y) && strona > 0) { strona--; maluj(CALY); return; }
      if (wObszarze(STRZ_DOL, x, y) && (strona + 1) * WIERSZE < sp.ileUtworow()) { strona++; maluj(CALY); return; }
      TrackSummary t;
      for (int i = 0; i < WIERSZE; i++) if (wObszarze(poleWiersza(i, 402), x, y) && sp.utwor(strona * WIERSZE + i, t)) { wyslij(CommandType::PLAY_ALBUM_TRACK, 0, wybrany.id, t.id); idz(Ekran::ODTWARZANIE); return; }
      break;
    }
    case Ekran::URZADZENIA: {
      if (!sp.urzadzeniaGotowe()) return;
      DeviceInfo d[WIERSZE]; int n = sp.urzadzenia(d, WIERSZE);
      for (int i = 0; i < n; i++) if (wObszarze(poleWiersza(i, 460), x, y)) { wyslij(CommandType::TRANSFER_DEVICE, 0, d[i].id); idz(Ekran::ODTWARZANIE); return; }
      break;
    }
    case Ekran::JASNOSC:
      if (wObszarze({0, 104, 480, 76}, x, y)) { naSuwaku = true; suwak(x); }
      else if (wObszarze(MIEJSCE, x, y)) { if (pl.wifi() == StanWifi::POLACZONE) { setupPogody = true; pl.setupOtworz(); idz(Ekran::LOGOWANIE); } }
      else if (wObszarze(WYGAS, x, y)) { zgas = ignoruj = true; e = Ekran::ODTWARZANIE; podswietl(); }
      break;
    case Ekran::BLAD:
      if (wObszarze(guziki[0], x, y)) { if (blad == Blad::BRAK_WIFI) { pl.wifiKonfiguruj(); if (sp.blad() == Blad::BRAK_WIFI) wyslij(CommandType::RETRY); } else if (blad == Blad::TOKEN || blad == Blad::BRAK_TOKENA) { setupPogody = false; pl.setupOtworz(); idz(Ekran::LOGOWANIE); } else idz(Ekran::URZADZENIA); }
      else if (wObszarze(guziki[1], x, y)) { wyslij(CommandType::RETRY); if (blad == Blad::BRAK_WIFI) { pl.wifiPonow(); idz(Ekran::START); } }
      break;
    case Ekran::WIFI: if (wObszarze(guziki[0], x, y)) pl.wifiAnuluj(); break;
    case Ekran::LOGOWANIE: if (wObszarze(guziki[0], x, y)) idz(setupPogody ? Ekran::JASNOSC : blad == Blad::BRAK ? Ekran::ODTWARZANIE : Ekran::BLAD); break;
#if TRYB_TESTOWY
    case Ekran::TEST: for (int i = 0; i < 12; i++) if (wObszarze({10 + (i % 2) * 234, 50 + (i / 2) * 44, 226, 40}, x, y)) { testAkcja(i); return; } break;
#endif
    default: break;
  }
}
void DisplayManager::dotOdtwarzanie(int x, int y) {
  if (y < 58) for (int i = 0; i < 4; i++) if (abs(x - GORNE_X[i]) <= 24) {
    if (i == 0) idz(Ekran::ALBUMY);
    else if (i == 1) idz(Ekran::URZADZENIA);
    else if (i == 2) idz(Ekran::JASNOSC);
    else { ust.widok ^= 1; pl.zapiszUstawienia(ust); idz(Ekran::ODTWARZANIE); }
    return;
  }
  int naj = -1; float od = 1e9f;                  // najblizszy przycisk, z zapasem 14 px na niedokladny dotyk
  for (int i = 0; i < 5; i++) { auto &p = UKLAD[ust.widok][i]; float d = hypotf(x - p.x, y - p.y) - p.r; if (d < 14 && d < od) { od = d; naj = i; } }
  const PlayerState &s = sp.stan(); if (!s.jestUtwor) return;
  if (naj == P_PLAY) wyslij(CommandType::TOGGLE_PLAY_PAUSE);
  if (naj == P_NEXT && s.wolnoNext) wyslij(CommandType::NEXT_TRACK);
  if (naj == P_PREV && s.wolnoPrev) wyslij(s.postepMs > PREV_OD_POCZATKU_MS ? CommandType::SEEK_ZERO : CommandType::PREV_TRACK);
  if (naj == P_SERCE && s.wolnoPolubic) wyslij(CommandType::SET_LIKED, !s.polubiony);
  if (naj == P_PETLA && s.wolnoPowtarzac) wyslij(CommandType::SET_REPEAT, ((int)s.powtarzanie + 1) % 3);
}

// ---------- TYLKO TEST ----------
#if TRYB_TESTOWY
void DisplayManager::rysTest(Plotno &p) {
  naglowek(p, "TYLKO TEST: wywołaj sytuację", 340);
  const char *N[12] = {"Za dużo zapytań", "Chwilowy błąd Spotify", "Brak Wi-Fi", "Wygasły token", "Brak urządzenia", "Brak Premium", "Podcast", czasDoZegara == ZEGAR_PO_MS ? "Zegar 2 min, gaśnie 30" : "Zegar 10 s, gaśnie 20 s", "Zegar teraz (pauza)", "Zegar, za 8 s muzyka", "Pogoda w zegarze:", test ? FakeSpotify::nazwaPogody(test->nrPogody) : ""};
  for (int i = 0; i < 12; i++) { Obszar o = {10 + (i % 2) * 234, 50 + (i / 2) * 44, 226, 40}; p.ramka(o.x, o.y, o.w, o.h, 6, KARTA); p.tekst(Czcionka::TEKST, N[i], o.x + 12, o.y + 26, ZOLTY, Rowno::LEWO, 206); }
}
void DisplayManager::testAkcja(int i) {
  if (!test) return;
  static const Blad B[6] = {Blad::ZA_DUZO_ZAPYTAN, Blad::SPOTIFY_CHWILOWY, Blad::BRAK_WIFI, Blad::TOKEN, Blad::BRAK_URZADZENIA, Blad::BRAK_PREMIUM};
  if (i == 7) { bool krotko = czasDoZegara == ZEGAR_PO_MS; czasDoZegara = krotko ? 10000 : ZEGAR_PO_MS; czasDoZgaszenia = krotko ? 20000 : ZGAS_PO_MS; idz(Ekran::TEST); return; }
  if (i >= 10) { test->nrPogody = (test->nrPogody + (i == 10 ? FakeSpotify::ILE_POGOD - 1 : 1)) % FakeSpotify::ILE_POGOD; idz(Ekran::TEST); return; }
  idz(Ekran::ODTWARZANIE);
  if (i < 6) test->testBlad(B[i]);
  if (i == 6) test->testPodcast();
  if (i == 8 || i == 9) { test->testGraj(false); bylaGra = false; poprzedni = Ekran::ODTWARZANIE; idz(Ekran::ZEGAR); if (i == 9) test->testGrajZa(8000); }
}
#else
void DisplayManager::rysTest(Plotno &) {}
#endif
