// Ekrany odtwarzania do wyboru w menu. Nowy ekran to jeden wpis w tabeli WIDOKI (WidokiOdtwarzania.cpp).
// Reszta programu zna tylko te tabele i nigdzie nie sprawdza, ktory ekran jest wybrany.
#pragma once
#include <stdio.h>
#include "Glosnosc.h"
#include "GlownySuwak.h"
#include "Platforma.h"
#include "Rysowanie.h"
#include "SpotifySource.h"

static const uint32_t TLO = 0x121212, BIALY = 0xFFFFFF, SZARY = 0xB3B3B3, CIEMNY = 0x535353, KARTA = 0x242424, ZIELONY = 0x1ED760, CZARNY = 0x121212, ZOLTY = 0xFFD166;
static const Obszar CALY = {0, 0, 480, 320}, DOLNY = {0, 288, 480, 32};
inline bool wObszarze(const Obszar &o, int x, int y) { return x >= o.x && x < o.x + o.w && y >= o.y && y < o.y + o.h; }
inline bool przeciecie(const Obszar &a, const Obszar &b) { return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h; }
inline void czas(char *b, size_t n, uint32_t ms) { uint32_t s = ms / 1000; snprintf(b, n, "%lu:%02lu", (unsigned long)(s / 60), (unsigned long)(s % 60)); }

// To, co ekran dostaje do dyspozycji.
struct KontekstWidoku {
  KontekstWidoku(SpotifySource &s, Platforma &p) : sp(s), pl(p), glos(s) {}
  virtual ~KontekstWidoku() = default;
  virtual void maluj(Obszar o) = 0;                    // sklada i wysyla kawalek ekranu, wola przy tym rysuj()
  void wyslij(CommandType t, int w = 0, const char *id = "", const char *id2 = "");
  int przesun(const char *t, Czcionka c, int szer) const;      // o ile pikseli przesunac za dlugi tekst
  SpotifySource &sp; Platforma &pl; Glosnosc glos;
  uint32_t teraz = 0, utworOd = 0, przesunMs = 0;
  bool spokoj = false;        // 2 min bez dotyku: rysowac ciemniej
  bool cichy = false;         // 5 min bez dotyku: bez przyciskow, w ukladzie nr "uklad"
  bool schowane = false;      // to samo przy wylaczonym przesuwaniu: zwykly uklad w szarych kolorach, tylko bez przyciskow
  bool suwak = false;         // w miejscu przyciskow stoi suwak glosnosci: nie rysowac ich
  int uklad = 0;
  bool pasekZajety = false;   // na dole stoi komunikat
  int pokSek = -1, przT = 0, przW = 0;
};

// Gdzie na ekranie jest glosnosc. ikona: pole dotyku; ix, iy: srodek glosnika, procent stoi obok; rzad: co zaslania suwak, y: jego srodek.
struct PoleGlosnosci { Obszar ikona; int ix, iy; Obszar rzad; int y; bool ikonaZostaje; };      // ikonaZostaje: ikona stoi poza rzedem

struct Widok {
  uint8_t id;                 // zapisywany w pamieci plytki: nigdy nie zmieniac ani nie uzywac drugi raz. 0 i 1 to numery sprzed menu
  const char *tytul;          // krotki, do menu
  void (*miniatura)(Plotno &p, int x, int y);                              // rysunek MINI_W x MINI_H do menu
  void (*rysuj)(KontekstWidoku &k, Plotno &p);                             // calosc razem z tlem, przy k.schowane i k.suwak bez przyciskow; gorne ikony i godzine dorysowuje program
  void (*odswiez)(KontekstWidoku &k, const PlayerState &bylo);             // co obieg petli: k.maluj() tylko tego, co sie zmienilo, takze w spokojnym widoku
  void (*dotyk)(KontekstWidoku &k, int x, int y);                          // poza gornymi ikonami
  Obszar (*okladka)(const KontekstWidoku &k);                              // gdzie ma stanac okladka 200 px, nullptr: ekran bez okladki
  int ileCichych;                                                          // ile ukladow ma spokojny widok
  void (*rysujCichy)(KontekstWidoku &k, Plotno &p);
  Obszar (*godzinaCicha)(const KontekstWidoku &k);                         // co odswiezyc przy zmianie minuty
  const PoleGlosnosci *glosnosc;                                           // nullptr: ekran bez glosnosci
  void (*start)(), (*koniec)();                                            // pamiec tylko dla wybranego ekranu; nullptr, gdy niepotrzebne
  GlownySuwak *suwak;                                                      // glowny suwak tego ekranu: galka zmienia wtedy jego. nullptr albo brak wpisu: glosnosc
};
static const int MINI_W = 99, MINI_H = 66;
static const int GORNE_X[4] = {246, 294, 342, 390}, GORNE_Y = 28;          // gorne ikony, pola dotyku 48 px

int ileWidokow();
const Widok &widokNr(int i);                 // kolejnosc jak w menu
int nrWidoku(uint8_t id);                    // nieznany numer: 0, czyli "Okładka"
#if ZRODLO_TESTOWE || TEST_SERWER
extern int testWidoki;                       // ile zmyslonych ekranow dolozyc
extern int testSuwak, testZatwierdzen;       // glowny suwak zmyslonego ekranu 206
extern int testPamiec;                       // ile zmyslonych ekranow trzyma teraz pamiec
#endif
