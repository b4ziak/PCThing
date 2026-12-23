// Galka EC11 podlaczona do pinow. Zbocza liczy sprzetowy licznik impulsow (PCNT), wiec rysowanie ekranu niczego nie gubi.
#pragma once
#include "DisplayManager.h"
#include "EnkoderLogika.h"
class Enkoder {
public:
  bool start();
  void tick(uint32_t ms, DisplayManager &d);
  EnkoderLogika galka; PrzyciskLogika przycisk;
#if TEST_SERWER
  void udawaj(int zabki, int zbocza, int coMs, bool drgania, int trzymaj);      // zwiera piny od srodka, jak prawdziwa galka; trzymaj: przycisk na tyle ms
#endif
private:
  int ostatni = 0; bool jest = false; uint32_t logOd = 0;
};
