// Suwak, ktory jest glowna rzecza na ekranie: zakres, krok, odczyt, zmiana i zatwierdzenie po ostatnim ruchu. Ten sam dla palca i dla galki.
// Zasada: gdy na ekranie jest taki suwak, galka zmienia wlasnie jego, a wszedzie indziej glosnosc. Pasek postepu utworu nim nie jest.
// Nowy ekran z suwakiem podaje go w Widok::suwak albo w DisplayManager::glownySuwak(); o galce nie musi nic wiedziec.
#pragma once
#include <stdint.h>

class GlownySuwak {
public:
  const int min, max, krok; const uint32_t zatwierdzPoMs;      // krok: na jeden wolny zabek galki, przy szybkim kreceniu 2 albo 3 razy tyle
  GlownySuwak(int min, int max, int krok, uint32_t poMs) : min(min), max(max), krok(krok), zatwierdzPoMs(poMs) {}
  virtual int daj() const = 0;
  virtual bool ustaw(int v) = 0;                 // v jest juz w zakresie; false: teraz nie wolno
  virtual void zatwierdz() {}                    // np. zapis w pamieci plytki
  virtual void poObrocie(bool) {}                // galka: pokaz suwak albo, przy false, powod
  void obrot(uint32_t ms, int kroki) { int v = daj(); bool ok = v >= 0 && ustawZ(v + kroki * krok); if (ok && (czeka || daj() != v)) { czeka = true; od = ms; } poObrocie(ok); }
  bool zDotyku(int x, int x0, int w) { int v = daj(); bool ok = ustawZ(min + (x - x0) * (max - min) / w); if (daj() != v) palcem = true; return ok; }
  void dokoncz() { if (czeka) teraz(); }         // przed zmiana ekranu na inny
  void puszczony() { if (palcem) teraz(); palcem = false; }
  void tick(uint32_t ms) { if (czeka && !palcem && ms - od >= zatwierdzPoMs) teraz(); }
private:
  bool ustawZ(int v) { return ustaw(v < min ? min : v > max ? max : v); }
  void teraz() { czeka = false; zatwierdz(); }
  bool czeka = false, palcem = false; uint32_t od = 0;
};
