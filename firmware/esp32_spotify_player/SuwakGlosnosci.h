// Ikona glosnosci na ekranie odtwarzania i suwak, ktory po dotknieciu zastepuje rzad przyciskow.
// Gdzie co stoi, mowi wpis ekranu (PoleGlosnosci). Zmienianiem glosnosci zajmuje sie klasa Glosnosc, taka sama dla enkodera.
#pragma once
#include "WidokiOdtwarzania.h"

class SuwakGlosnosci {
public:
  static const uint32_t ZAMKNIJ_PO_MS = 4000, NAPIS_MS = 3500;
  explicit SuwakGlosnosci(KontekstWidoku &k) : k(k) {}
  void rysuj(Plotno &p, const PoleGlosnosci &g) const;             // ikona albo suwak
  void rysujNapis(Plotno &p) const;                                // na dole, gdy urzadzenie nie pozwala
  bool dotkniecie(const PoleGlosnosci &g, int x, int y);           // true: dotyk zuzyty, nic innego nie moze zareagowac
  void ruch(int x) { if (przeciaga) doMiejsca(x); }
  void puszczenie() { palec = przeciaga = false; dotykOd = k.teraz; }
  void tick(const PoleGlosnosci *g);
  void schowaj() { k.suwak = palec = przeciaga = false; napis = nullptr; }      // przy zmianie ekranu, bez rysowania
  bool jestNapis() const { return napis; }
private:
  void doMiejsca(int x); void zamknij(const PoleGlosnosci &g); void pokazNapis(const char *t);
  KontekstWidoku &k; bool palec = false, przeciaga = false; uint32_t dotykOd = 0, napisOd = 0, odmowy = 0; const char *napis = nullptr;
  int pokPoziom = -2; Glosnosc::Stan pokStan = Glosnosc::Stan::DZIALA;
};
