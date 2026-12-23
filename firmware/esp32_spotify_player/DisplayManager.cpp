#include "DisplayManager.h"
#include <math.h>
#include <stdio.h>
#include "EkranZegara.h"
#include "TabelaUstawien.h"


static const Obszar MALY_ZEGAR = {410, 14, 64, 28};      // prawy gorny rog, na kazdym ekranie tak samo
// ---------- uklad list ----------
static const Obszar WSTECZ = {0, 0, 64, 48};
static Obszar poleAlbumu(int i) { return {10 + (i % 2) * 234, 48 + (i / 2) * 80, 226, 76}; }
static const int WIERSZE = 5, NA_STRONIE = 6, WIERSZE_UST = 4;
static Obszar poleWiersza(int i, int w) { return {10, 50 + i * 47, w, 45}; }
static const Obszar STRZ_GORA = {420, 50, 56, 114}, STRZ_DOL = {420, 170, 56, 114}, GRAJ_ALBUM = {356, 0, 54, 48};
static const Obszar ZEBATKA = {350, 0, 52, 47};      // mala szara ikona, pole dotyku wieksze
static const Obszar SUWAK = {40, 120, 400, 40}, WYGAS = {20, 214, 210, 52}, MIEJSCE = {250, 214, 210, 52};

static const uint32_t OBROT_PRZERWA_MS = 300;      // tyle bez ruchu galki konczy jedno krecenie

// ---------- przejscia ----------
void DisplayManager::start(uint32_t ms, const Ustawienia &u, const AlbumSummary *a, int ile) {
  teraz = aktywnosc = startMs = utworOd = ms; ust = u;
  if (ust.jasnosc < 10 || ust.jasnosc > 100) ust.jasnosc = 80;
  wid = &widokNr(nrWidoku(ust.widok)); ust.widok = wid->id; if (wid->start) wid->start();
  nAlb = 0; for (int i = 0; i < ile && i < ILE_ALBUMOW; i++) alb[nAlb++] = a[i];
  gotowe = true; e = pl.wifi() == StanWifi::KONFIGURACJA ? Ekran::WIFI : Ekran::START;
  maluj(CALY); podswietl();
}
void DisplayManager::idz(Ekran n) {
  sg.schowaj(); utnijObrot(); uspiony = spokoj = cichy = schowane = false; dotykOd = jasnyOd = teraz; if (n == Ekran::ZEGAR) zegarOd = teraz;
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
void DisplayManager::zegar(bool calosc) { Pogoda p; bool jest = sp.pogoda(p); werPog = sp.wersjaPogody(); zegarMin = minutaZegara(); rysujZegar(ekran, teraz, pl.sekundy(), pl.miejsce(), jest ? &p : nullptr, jest && sp.bladUdawany(), calosc, ust.ruch); }
uint32_t DisplayManager::minutaZegara() { uint32_t s = pl.sekundy(); return (s ? s : teraz / 1000) / 60; }
void DisplayManager::budz() { if (spi && !zgas && !uspiony) { spi = false; pl.panelBudz(); } }
void DisplayManager::podswietl() {
  if (zgas || uspiony) { pl.podswietlenie(0); if (!spi) { spi = true; pl.panelSpij(); } return; }
  budz(); pl.podswietlenie(e == Ekran::ZEGAR ? (ust.jasnosc < JASNOSC_ZEGARA ? ust.jasnosc : JASNOSC_ZEGARA) : ust.jasnosc);
}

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
  teraz = ms; sj.tick(ms); if (wid->suwak) wid->suwak->tick(ms);
  sp.tick(ms); glos.tick(ms); const PlayerState &s = sp.stan();
  uint32_t m = pl.sekundy() / 60; if (m != minuta && e != Ekran::ZEGAR && !zgas) { minuta = m; maluj(cichy ? wid->godzinaCicha(*this) : MALY_ZEGAR); }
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
  if (sp.wersjaOkladek() != werOkl) { werOkl = sp.wersjaOkladek(); if (!zgas && e == Ekran::ODTWARZANIE && wid->okladka) maluj(CALY); else if (!zgas && e == Ekran::ALBUMY) okladki(CALY); }
  if (sp.wersjaAlbumow() != werAlb) { werAlb = sp.wersjaAlbumow(); scalAlbumy(); if (!zgas && e == Ekran::ALBUMY) maluj(CALY); }
  if (s.gra) aktywnosc = ms;
  if (s.gra && !bylaGra && e == Ekran::ZEGAR) { poprzedni = Ekran::ODTWARZANIE; idz(Ekran::ODTWARZANIE); }   // muzyka puszczona z telefonu
  bylaGra = s.gra;
  if (s.gra && !s.podcast && s.album.id[0] && strcmp(ostAlbum, s.album.id)) { KOPIUJ(ostAlbum, s.album.id); scalAlbumy(); if (e == Ekran::ALBUMY) maluj(CALY); }

  sprawdzBledy(); pasekZajety = bladDrobny(blad) || sg.jestNapis(); sprawdzZegar(); sprawdzMenu();
  if (!zgas && !uspiony) sg.tick(e == Ekran::ODTWARZANIE ? wid->glosnosc : nullptr);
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
  if (zgas || sp.stan().gra || teraz - aktywnosc < (ust.wygaszacz ? limit : limitZgas)) return;
  poprzedni = e == Ekran::WIDOKI || e == Ekran::USTAWIENIA ? Ekran::ODTWARZANIE : e;
  if (ust.wygaszacz) { idz(Ekran::ZEGAR); return; }
  e = Ekran::ZEGAR; uspiony = true; spokoj = cichy = schowane = false; podswietl();      // bez wygaszacza: od razu stan "zegar zgasl", samego zegara nikt nie zobaczy
}
void DisplayManager::sprawdzMenu() {      // zostawione menu samo wraca do odtwarzania, zeby nie stalo w miejscu
#if TRYB_TESTOWY
  uint32_t limit = czasMenu;
#else
  uint32_t limit = MENU_PO_MS;
#endif
  bool lista = e == Ekran::ALBUMY || e == Ekran::UTWORY || e == Ekran::URZADZENIA || e == Ekran::JASNOSC;      // bez wygaszacza nic innego by ich nie zaslonilo
  if (!(e == Ekran::WIDOKI || e == Ekran::USTAWIENIA || (lista && !ust.wygaszacz)) || teraz - dotykOd < limit) return;
  uint32_t a = aktywnosc; idz(Ekran::ODTWARZANIE); aktywnosc = a;      // zegar liczy dalej od ostatniego dotyku albo muzyki
}
uint32_t DisplayManager::ruchCichego() const {
#if TRYB_TESTOWY
  return czasRuchu;
#else
  return CICHY_RUCH_MS;
#endif
}
void DisplayManager::nastepnyUklad() { uklad = (uklad + 1) % wid->ileCichych; ukladOd = teraz; }
void DisplayManager::tickOdtwarzanie() {
  if (zgas) return;
  const PlayerState &s = sp.stan();
  if (strcmp(s.utworId, pok.utworId) || strcmp(s.album.okladka, pok.album.okladka) || s.podcast != pok.podcast || s.jestUtwor != pok.jestUtwor) {
    bool inny = strcmp(s.utworId, pok.utworId); utworOd = teraz;
    if (cichy) { if (inny) nastepnyUklad(); } else if (!schowane) { jasnyOd = teraz; spokoj = false; }
    maluj(CALY); return;
  }
#if TRYB_TESTOWY
  uint32_t limit = czasDoSpokoju, limitC = czasDoCichego;
#else
  uint32_t limit = SPOKOJ_PO_MS, limitC = CICHY_PO_MS;
#endif
  if (cichy) {      // okladki nie ma w pamieci: uklad zmieni sie dopiero z nastepnym utworem
    if (teraz - ukladOd >= ruchCichego() && (!wid->okladka || sp.okladkaGotowa(s.album.okladka))) { nastepnyUklad(); maluj(CALY); return; }
  } else if (suwak) {}      // ktos wlasnie ustawia glosnosc
  else if (!schowane && ((s.gra && s.jestUtwor) || !ust.wygaszacz) && teraz - dotykOd >= limitC) {
    if (!ust.ruch) { schowane = spokoj = true; malujBezOkladki(); return; }      // nic nie zmienia miejsca, znikaja tylko przyciski
    cichy = true; spokoj = false; uklad = 0; ukladOd = teraz; maluj(CALY); return; }
  else if (!spokoj && teraz - jasnyOd >= limit) { spokoj = true; malujBezOkladki(); }
  PlayerState bylo = pok; pok = s; wid->odswiez(*this, bylo);
}

// ---------- menu ekranow ----------
int DisplayManager::stronMenu() const { return (ileWidokow() + NA_STRONIE - 1) / NA_STRONIE; }
Obszar DisplayManager::poleWidoku(int i) const { if (stronMenu() < 2) return poleAlbumu(i); return {10 + (i % 2) * 204, 48 + (i / 2) * 80, 198, 76}; }      // ze strzalkami kafelki sa wezsze
void DisplayManager::rysWidoki(Plotno &p) {
  naglowek(p, "Wybierz ekran", 280);
  int zx = ZEBATKA.x + ZEBATKA.w / 2, zy = ZEBATKA.y + ZEBATKA.h / 2; for (int i = 0; i < 8; i++) p.kolo(zx + (int)lroundf(9 * cosf(i * 0.7854f)), zy + (int)lroundf(9 * sinf(i * 0.7854f)), 2, 0x6A6A6A);
  p.kolo(zx, zy, 8, 0x6A6A6A); p.kolo(zx, zy, 3, TLO);
  int n = ileWidokow(), od = stronaMenu * NA_STRONIE;
  for (int i = 0; i < NA_STRONIE && od + i < n; i++) {
    const Widok &w = widokNr(od + i); Obszar o = poleWidoku(i); bool ten = &w == wid;
    if (ten) { p.ramka(o.x, o.y, o.w, o.h, 6, ZIELONY); p.ramka(o.x + 2, o.y + 2, o.w - 4, o.h - 4, 4, KARTA); } else p.ramka(o.x, o.y, o.w, o.h, 6, KARTA);
    p.ramka(o.x + 5, o.y + 5, MINI_W, MINI_H, 0, TLO); w.miniatura(p, o.x + 5, o.y + 5);
    p.tekst(Czcionka::TEKST, w.tytul, o.x + 114, o.y + 44, ten ? ZIELONY : BIALY, Rowno::LEWO, o.w - 120);
  }
  if (stronMenu() > 1) strzalki(p, stronaMenu > 0, stronaMenu + 1 < stronMenu(), od + 1, od + NA_STRONIE < n ? od + NA_STRONIE : n, n);
}
// ---------- ustawienia ----------
int DisplayManager::stronUstawien() const { return (ileUstawien() + WIERSZE_UST - 1) / WIERSZE_UST; }
Obszar DisplayManager::poleUstawienia(int i) const { return {10, 50 + i * 60, stronUstawien() > 1 ? 402 : 460, 56}; }
void DisplayManager::rysUstawienia(Plotno &p) {
  naglowek(p, "Ustawienia", 340);
  int n = ileUstawien(), od = stronaUst * WIERSZE_UST;
  for (int i = 0; i < WIERSZE_UST && od + i < n; i++) {
    const WierszUstawien &w = ustawienieNr(od + i); Obszar o = poleUstawienia(i); bool wl = w.daj(ust); int x = o.x + o.w - 64, y = o.y + 15;
    p.ramka(o.x, o.y, o.w, o.h, 6, KARTA);
    p.tekst(Czcionka::TEKST, w.tytul, o.x + 14, o.y + 24, BIALY, Rowno::LEWO, o.w - 92); p.tekst(Czcionka::MALA, wl ? w.opisWl : w.opisWyl, o.x + 14, o.y + 45, SZARY, Rowno::LEWO, o.w - 92);
    p.ramka(x, y, 48, 26, 13, wl ? ZIELONY : CIEMNY); p.kolo(wl ? x + 35 : x + 12, y + 13, 9, BIALY);
  }
  if (stronUstawien() > 1) strzalki(p, stronaUst > 0, stronaUst + 1 < stronUstawien(), od + 1, od + WIERSZE_UST < n ? od + WIERSZE_UST : n, n);
}
void DisplayManager::wybierzWidok(const Widok &w) {
  if (&w != wid) { if (wid->suwak) wid->suwak->dokoncz(); if (wid->koniec) wid->koniec(); wid = &w; if (wid->start) wid->start(); }
  ust.widok = w.id; pl.zapiszUstawienia(ust); idz(Ekran::ODTWARZANIE);
}
void DisplayManager::strzalki(Plotno &p, bool gora, bool dol, int od, int kon, int n) {
  for (int i = 0; i < 2; i++) { const Obszar &o = i ? STRZ_DOL : STRZ_GORA; bool ok = i ? dol : gora; p.ramka(o.x, o.y, o.w, o.h, 6, ok ? KARTA : 0x181818); p.ikona(i ? IK_DOL : IK_GORA, o.x + o.w / 2, o.y + o.h / 2, ok ? BIALY : CIEMNY); }
  char b[40]; snprintf(b, sizeof b, "%d–%d z %d", od, kon, n); p.tekst(Czcionka::MALA, b, 211, 307, SZARY, Rowno::SRODEK);
}

// ---------- malowanie ----------
void DisplayManager::maluj(Obszar o) {
  if (!gotowe || e == Ekran::ZEGAR || spi) return;      // przy wylaczonym panelu nic; po wybudzeniu i tak rysuje sie calosc
  if (o.w == 480 && o.h == 320) { pok = sp.stan(); przT = przW = 0; if (e == Ekran::ODTWARZANIE) utworOd = teraz; }
  int rz = PASEK_PIKSELE / o.w;
  for (int y = o.y; y < o.y + o.h; y += rz) { int h = o.y + o.h - y < rz ? o.y + o.h - y : rz; Plotno p(o.x, y, o.w, h); tresc(p); p.wyslij(ekran); }
  okladki(o);
}
void DisplayManager::malujBezOkladki() {      // okladka nie mruga
  if (!wid->okladka) { maluj({0, 0, 480, 160}); maluj({0, 160, 480, 160}); return; }      // dwie czesci, bo maluj(CALY) cofa przewijany tytul
  Obszar o = wid->okladka(*this); int px = o.x + o.w, py = o.y + o.h;
  if (o.y > 0) maluj({0, 0, 480, o.y});
  if (o.x > 0) maluj({0, o.y, o.x, o.h});
  if (px < 480) maluj({px, o.y, 480 - px, o.h});
  if (py < 320) maluj({0, py, 480, 320 - py});
}
void DisplayManager::okladki(Obszar o) {
  if (spi) return;
  if (e == Ekran::ODTWARZANIE && wid->okladka && sp.stan().jestUtwor) { Obszar w = wid->okladka(*this); if (przeciecie(o, w)) sp.rysujOkladke(ekran, w.x, w.y, w.w, sp.stan().album.okladka); }
  if (e == Ekran::WIFI && przeciecie(o, {316, 62, 148, 148})) { char k[80]; snprintf(k, sizeof k, "WIFI:T:WPA;S:%s;P:%s;;", SIEC_KONFIGURACJI, pl.wifiHaslo()); ekran.fillRect(316, 62, 148, 148, 0xFFFFFFu); ekran.qrcode(k, 324, 70, 132, 3); }
  if (e == Ekran::ALBUMY) for (int i = 0; i < nAlb; i++) { Obszar a = poleAlbumu(i); if (przeciecie(o, a)) sp.rysujOkladke(ekran, a.x + 5, a.y + 5, 66, alb[i].okladkaMala); }
}
void DisplayManager::tresc(Plotno &p) {
  if (e != Ekran::ODTWARZANIE) p.tlo(TLO, TLO);
  switch (e) {
    case Ekran::START: p.ikona(IK_WIFI, 240, 120, ZIELONY); p.tekst(Czcionka::NAGLOWEK, "Łączę z Wi-Fi…", 240, 190, BIALY, Rowno::SRODEK); break;
    case Ekran::ODTWARZANIE: if (cichy) wid->rysujCichy(*this, p); else { wid->rysuj(*this, p); if (!schowane) { gorneIkony(p); if (wid->glosnosc) sg.rysuj(p, *wid->glosnosc); } } break;
    case Ekran::ALBUMY: rysAlbumy(p); break;
    case Ekran::UTWORY: rysUtwory(p); break;
    case Ekran::URZADZENIA: rysUrzadzenia(p); break;
    case Ekran::JASNOSC: rysJasnosc(p); break;
    case Ekran::BLAD: rysBlad(p); break;
    case Ekran::WIFI: rysWifi(p); break;
    case Ekran::LOGOWANIE: rysLogowanie(p); break;
    case Ekran::WIDOKI: rysWidoki(p); break;
    case Ekran::USTAWIENIA: rysUstawienia(p); break;
    case Ekran::TEST: rysTest(p); break;
    default: break;
  }
  if (!cichy) malyZegar(p);
  if (sg.jestNapis() && !bladDrobny(blad)) sg.rysujNapis(p);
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
void DisplayManager::gorneIkony(Plotno &p) {
  uint32_t kol = spokoj ? 0x969696 : BIALY; const Ikona *g[3] = {&IK_ALBUMY, &IK_URZADZENIA, &IK_SLONCE};
  for (int i = 0; i < 3; i++) p.ikona(*g[i], GORNE_X[i], GORNE_Y, kol);
  for (int i = 0; i < 4; i++) p.ramka(GORNE_X[3] - 11 + (i % 2) * 13, GORNE_Y - 11 + (i / 2) * 13, 10, 10, 2, kol);      // cztery kafelki: menu ekranow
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
  int kon = (strona + 1) * WIERSZE; strzalki(p, strona > 0, kon < n, strona * WIERSZE + 1, kon < n ? kon : n, n);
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
  if (g == Gest::PUSZCZENIE) { ignoruj = false; sg.puszczenie(); sj.puszczony(); naSuwaku = false; return; }
  if (ignoruj) return;
  if (g == Gest::RUCH) { if (naSuwaku) sj.zDotyku(x, SUWAK.x, SUWAK.w); else sg.ruch(x); return; }
  if (zgas || e == Ekran::ZEGAR) {          // pierwsze dotkniecie tylko budzi
    ignoruj = true; zgas = false;
    if (e == Ekran::ZEGAR) idz(poprzedni); else { budz(); jasnyOd = teraz; spokoj = cichy = schowane = false; maluj(CALY); podswietl(); }
    return;
  }
  if (schowane) { ignoruj = true; schowane = spokoj = false; malujBezOkladki(); return; }
  if (cichy) { ignoruj = true; cichy = spokoj = false; maluj(CALY); return; }      // przyciskow nie widac, wiec dotyk tylko je przywraca
  bool byl = spokoj; spokoj = false; dotkniecie(x, y);
  if (byl && e == Ekran::ODTWARZANIE) malujBezOkladki();
}
// ---------- galka ----------
GlownySuwak *DisplayManager::glownySuwak() {      // ten na wierzchu; ekran bez wlasnego suwaka: glosnosc
  sg.pole = e == Ekran::ODTWARZANIE ? wid->glosnosc : nullptr;
  switch (e) {
    case Ekran::START: case Ekran::BLAD: case Ekran::WIFI: case Ekran::LOGOWANIE: return nullptr;
    case Ekran::JASNOSC: return &sj;
    case Ekran::ODTWARZANIE: return suwak || !wid->suwak ? &sg : wid->suwak;
    default: return &sg;
  }
}
void DisplayManager::utnijObrot() { if (obrotOd && teraz - obrotOd < OBROT_PRZERWA_MS) obrotUciety = true; }
bool DisplayManager::obudzGalka() {      // true: ekran spal, wiec ten ruch tylko budzi
  aktywnosc = dotykOd = jasnyOd = teraz;
  if (zgas || e == Ekran::ZEGAR) {
    wybudzen++; zgas = false; if (e == Ekran::ZEGAR) idz(poprzedni); else { budz(); spokoj = cichy = schowane = false; maluj(CALY); podswietl(); }
    return true;
  }
  if (cichy) { cichy = spokoj = false; maluj(CALY); } else if (schowane || spokoj) { schowane = spokoj = false; if (e == Ekran::ODTWARZANIE) malujBezOkladki(); }
  return false;
}
void DisplayManager::galkaObrot(int procent) {
  if (obrotUciety && teraz - obrotOd < OBROT_PRZERWA_MS) { obrotOd = teraz; if (!zgas && e != Ekran::ZEGAR) aktywnosc = dotykOd = jasnyOd = teraz; return; }
  obrotOd = teraz; obrotUciety = obudzGalka(); GlownySuwak *s = glownySuwak(); if (obrotUciety || !s) return;
  s->obrot(teraz, (ust.galkaOdwr ? -procent : procent) / EnkoderLogika::PROCENT);
}
void DisplayManager::galkaNacisk() { naciskBudzi = obudzGalka(); }
void DisplayManager::galkaKrotko() { if (!naciskBudzi && glownySuwak() && sp.stan().jestUtwor) wyslij(CommandType::TOGGLE_PLAY_PAUSE); }
void DisplayManager::galkaRodzaj(int z) { ust.galkaZboczy = z; pl.zapiszUstawienia(ust); }

void DisplayManager::ustawJasnosc(int j) {
  if (j == ust.jasnosc) return;
  ust.jasnosc = j; podswietl(); maluj({20, 66, 440, 92});
}

void DisplayManager::dotkniecie(int x, int y) {
  if (e != Ekran::ODTWARZANIE && e != Ekran::BLAD && e != Ekran::WIFI && e != Ekran::LOGOWANIE && e != Ekran::START && wObszarze(WSTECZ, x, y)) { idz(e == Ekran::UTWORY ? Ekran::ALBUMY : e == Ekran::USTAWIENIA ? Ekran::WIDOKI : blad != Blad::BRAK && !bladDrobny(blad) ? Ekran::BLAD : Ekran::ODTWARZANIE); return; }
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
    case Ekran::USTAWIENIA:
      if (stronUstawien() > 1 && wObszarze(STRZ_GORA, x, y)) { if (stronaUst > 0) { stronaUst--; maluj(CALY); } return; }
      if (stronUstawien() > 1 && wObszarze(STRZ_DOL, x, y)) { if (stronaUst + 1 < stronUstawien()) { stronaUst++; maluj(CALY); } return; }
      for (int i = 0; i < WIERSZE_UST; i++) if (stronaUst * WIERSZE_UST + i < ileUstawien() && wObszarze(poleUstawienia(i), x, y)) { auto &w = ustawienieNr(stronaUst * WIERSZE_UST + i); w.ustaw(ust, !w.daj(ust)); pl.zapiszUstawienia(ust); maluj(poleUstawienia(i)); return; }
      break;
    case Ekran::WIDOKI:
      if (wObszarze(ZEBATKA, x, y)) { stronaUst = 0; idz(Ekran::USTAWIENIA); return; }
      if (stronMenu() > 1 && wObszarze(STRZ_GORA, x, y)) { if (stronaMenu > 0) { stronaMenu--; maluj(CALY); } return; }
      if (stronMenu() > 1 && wObszarze(STRZ_DOL, x, y)) { if (stronaMenu + 1 < stronMenu()) { stronaMenu++; maluj(CALY); } return; }
      for (int i = 0; i < NA_STRONIE; i++) if (stronaMenu * NA_STRONIE + i < ileWidokow() && wObszarze(poleWidoku(i), x, y)) { wybierzWidok(widokNr(stronaMenu * NA_STRONIE + i)); return; }
      break;
    case Ekran::URZADZENIA: {
      if (!sp.urzadzeniaGotowe()) return;
      DeviceInfo d[WIERSZE]; int n = sp.urzadzenia(d, WIERSZE);
      for (int i = 0; i < n; i++) if (wObszarze(poleWiersza(i, 460), x, y)) { wyslij(CommandType::TRANSFER_DEVICE, 0, d[i].id); idz(Ekran::ODTWARZANIE); return; }
      break;
    }
    case Ekran::JASNOSC:
      if (wObszarze({0, 104, 480, 76}, x, y)) { naSuwaku = true; sj.zDotyku(x, SUWAK.x, SUWAK.w); }
      else if (wObszarze(MIEJSCE, x, y)) { if (pl.wifi() == StanWifi::POLACZONE) { setupPogody = true; pl.setupOtworz(); idz(Ekran::LOGOWANIE); } }
      else if (wObszarze(WYGAS, x, y)) { zgas = ignoruj = true; utnijObrot(); e = Ekran::ODTWARZANIE; podswietl(); }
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
  if (wid->glosnosc && sg.dotkniecie(*wid->glosnosc, x, y)) return;
  if (y < 58) for (int i = 0; i < 4; i++) if (abs(x - GORNE_X[i]) <= 24) {
    if (i == 0) idz(Ekran::ALBUMY);
    else if (i == 1) idz(Ekran::URZADZENIA);
    else if (i == 2) idz(Ekran::JASNOSC);
    else { stronaMenu = nrWidoku(wid->id) / NA_STRONIE; idz(Ekran::WIDOKI); }
    return;
  }
  wid->dotyk(*this, x, y);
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
