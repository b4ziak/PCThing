#include "TabelaUstawien.h"
#define POLE(p) [](const Ustawienia &u) -> uint8_t { return u.p; }, [](Ustawienia &u, uint8_t v) { u.p = v; }
static const WierszUstawien USTAWIENIA[] = {
  {"wygaszacz", "Wygaszacz (zegar)", "Zegar po 2 minutach bez muzyki", "Zegar się nie pojawia", RodzajUstawienia::PRZELACZNIK, POLE(wygaszacz)},
  {"ruch", "Przesuwanie elementów", "Chroni ekran przed śladami obrazu", "Wyłączone: mogą zostawać ślady", RodzajUstawienia::PRZELACZNIK, POLE(ruch)},
  {"galka_odwr", "Kierunek gałki", "Odwrócony: w lewo głośniej", "Zwykły: w prawo głośniej", RodzajUstawienia::PRZELACZNIK, POLE(galkaOdwr)},
};
static const int ILE = sizeof USTAWIENIA / sizeof *USTAWIENIA;
#if ZRODLO_TESTOWE || TEST_SERWER
int testUstawienia = 0; static uint8_t testWartosc = 0;
static const WierszUstawien ZMYSLONE = {"zmyslone", "TEST zmyślone ustawienie", "TEST: włączone", "TEST: wyłączone", RodzajUstawienia::PRZELACZNIK, [](const Ustawienia &) { return testWartosc; }, [](Ustawienia &, uint8_t v) { testWartosc = v; }};
int ileUstawien() { return ILE + testUstawienia; }
const WierszUstawien &ustawienieNr(int i) { return i < ILE ? USTAWIENIA[i] : ZMYSLONE; }
#else
int ileUstawien() { return ILE; }
const WierszUstawien &ustawienieNr(int i) { return USTAWIENIA[i]; }
#endif
