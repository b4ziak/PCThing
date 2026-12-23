// Ikona glosnosci na ekranie odtwarzania i suwak, ktory po dotknieciu zastepuje rzad przyciskow.
// Gdzie co stoi, mowi wpis ekranu (PoleGlosnosci). Zmienianiem glosnosci zajmuje sie klasa Glosnosc, taka sama dla enkodera.
#pragma once
#include "WidokiOdtwarzania.h"

class SuwakGlosnosci {
public:
  static const uint32_t ZAMKNIJ_PO_MS = 4000, NAPIS_MS = 3500, NAPIS_GALKI_CO_MS = 7000;      // NAPIS_GALKI: krecenie bez przerwy nie trzyma napisu na ekranie
  explicit SuwakGlosnosci(KontekstWidoku &k) : k(k) {}
  void rysuj(Plotno &p, const PoleGlosnosci &g) const;             // ikona albo suwak
  void rysujNapis(Plotno &p) const;                                // na dole, gdy urzadzenie nie pozwala
  bool dotkniecie(const PoleGlosnosci &g, int x, int y);           // true: dotyk zuzyty, nic innego nie moze zareagowac
  void ruch(int x) { if (przeciaga) doMiejsca(x); }
  void puszczenie() { palec = przeciaga = false; dotykOd = k.teraz; }
  void zGalki(const PoleGlosnosci *g, int procent);                // g nullptr: na tym ekranie zamiast suwaka maly pasek na dole
  void tick(const PoleGlosnosci *g);
  void schowaj() { k.suwak = palec = przeciaga = false; napis = nullptr; pasek = false; }      // przy zmianie ekranu, bez rysowania
  bool jestNapis() const { return napis || pasek; }
private:
  void doMiejsca(int x); void zamknij(const PoleGlosnosci &g); void pokazNapis(const char *t);
  KontekstWidoku &k; bool palec = false, przeciaga = false, pasek = false, pokWidoczna = false, galkaNapis = false; uint32_t dotykOd = 0, napisOd = 0, odmowy = 0, galkaNapisOd = 0; const char *napis = nullptr;
  int pokPoziom = -2; Glosnosc::Stan pokStan = Glosnosc::Stan::DZIALA;
};
