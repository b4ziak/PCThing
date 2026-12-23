// Pasek obrazu skladany w pamieci i wysylany gotowy, dzieki temu nic nie miga, a krawedzie sa gladkie.
#pragma once
#include <LovyanGFX.hpp>
#include "Ikony.h"
struct Obszar { int x, y, w, h; };
enum class Czcionka : uint8_t { TYTUL, NAGLOWEK, TEKST, MALA };
enum class Rowno : uint8_t { LEWO, SRODEK, PRAWO };
static const int PASEK_PIKSELE = 9840;      // 19 680 bajtow; okladka 200 px potrzebuje 19 504, rezerwowane raz przy starcie

uint32_t mieszajKolory(uint32_t a, uint32_t b, float t);
uint32_t tonTla(uint32_t kolorOkladki);        // ozywiony kolor na gore tla: ta sama barwa, ale bialy tekst jest na nim czytelny
bool rysowanieStart();                          // czcionki i pamiec paska
uint8_t *buforRoboczy(size_t &n);                // pamiec paska do pozyczenia miedzy rysowaniem paskow, tylko watek ekranu
int szerokoscTekstu(Czcionka c, const char *t);

class Plotno {
public:
  Plotno(int x, int y, int w, int h);           // wspolrzedne na ekranie
  void wyslij(lgfx::LovyanGFX &ekran);
  void tlo(uint32_t gora, uint32_t dol);        // gradient przez cala wysokosc ekranu, z rozproszeniem
  void ramka(int x, int y, int w, int h, int r, uint32_t kolor);
  void kolo(int x, int y, int r, uint32_t kolor);
  void ikona(const Ikona &i, int sx, int sy, uint32_t kolor);     // sx, sy: srodek
  void tekst(Czcionka c, const char *t, int x, int linia, uint32_t kolor, Rowno r = Rowno::LEWO, int maks = 0);  // maks: uciecie z "…"
  void tekstPrzesuwany(Czcionka c, const char *t, int x, int linia, int szer, int przesuniecie, uint32_t kolor);
  uint32_t kolorTla(int y) const;
private:
  bool widac(int x, int y, int w, int h) const { return x < px + pw && x + w > px && y < py + ph && y + h > py; }
  int px, py, pw, ph;
  uint32_t tg = 0, td = 0;
};
