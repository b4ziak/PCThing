// Wiersze ekranu "Ustawienia". Nowe ustawienie: pole w struct Ustawienia (AppTypes.h, razem z wartoscia domyslna) i wpis w tabeli USTAWIENIA.
// Ekran i zapis w pamieci plytki korzystaja z tej samej tabeli.
#pragma once
#include "AppConfig.h"
#include "AppTypes.h"
enum class RodzajUstawienia : uint8_t { PRZELACZNIK };        // wartosc 0 albo 1
struct WierszUstawien {
  const char *klucz;                      // nazwa w pamieci plytki, najwyzej 13 znakow: nigdy nie zmieniac
  const char *tytul;
  const char *opisWl, *opisWyl;           // krotki opis, gdy wlaczone i gdy wylaczone
  RodzajUstawienia rodzaj;
  uint8_t (*daj)(const Ustawienia &u);
  void (*ustaw)(Ustawienia &u, uint8_t v);
};
int ileUstawien();
const WierszUstawien &ustawienieNr(int i);
#if ZRODLO_TESTOWE || TEST_SERWER
extern int testUstawienia;                // ile zmyslonych wierszy dolozyc
#endif
