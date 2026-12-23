// Wszystkie ekrany i zasady przechodzenia miedzy nimi. Opis: notatka "Ekrany i interfejs".
// Nie zna plytki ani sieci, dlatego ten sam kod dziala w tescie na komputerze (narzedzia/podglad).
#pragma once
#include "AppConfig.h"
#include "EnkoderLogika.h"
#include "FakeSpotify.h"
#include "Platforma.h"
#include "Rysowanie.h"
#include "SuwakGlosnosci.h"
#include "WidokiOdtwarzania.h"

enum class Ekran : uint8_t { START, ODTWARZANIE, ALBUMY, UTWORY, URZADZENIA, JASNOSC, ZEGAR, BLAD, WIFI, TEST, LOGOWANIE, WIDOKI, USTAWIENIA };
enum class Gest : uint8_t { DOTKNIECIE, RUCH, PUSZCZENIE };

class DisplayManager : private KontekstWidoku {
public:
  DisplayManager(lgfx::LovyanGFX &e, SpotifySource &s, Platforma &p) : KontekstWidoku(s, p), ekran(e) {}
  void start(uint32_t ms, const Ustawienia &u, const AlbumSummary *a, int ile);
  void tick(uint32_t ms);
  void gest(Gest g, int x, int y);
  void odswiez() { maluj({0, 0, 480, 320}); }
  Ekran aktualny() const { return e; }
  bool zgaszony() const { return zgas || uspiony; }
  bool spokojny() const { return spokoj; }
  const Ustawienia &ustawienia() const { return ust; }
  int idWidoku() const { return wid->id; }
  bool bezPrzyciskow() const { return cichy || schowane; }
  int cichyUklad() const { return cichy ? uklad : -1; }        // -1: zwykly widok
  Glosnosc &glosnosc() { return glos; }                         // dla enkodera: glosnosc().zmien(kroki)
  void galkaObrot(int procent);                                 // ze znakiem, przed odwroceniem kierunku
  void galkaNacisk(); void galkaKrotko(); void galkaRodzaj(int zboczy);
  uint32_t galkaWybudzen() const { return wybudzen; }
  bool suwakGlosnosci() const { return suwak; }
  int ileAlbumow() const { return nAlb; }
  const AlbumSummary &album(int i) const { return alb[i]; }
#if TRYB_TESTOWY
  FakeSpotify *test = nullptr;
  uint32_t czasDoZegara = ZEGAR_PO_MS, czasDoZgaszenia = ZGAS_PO_MS, czasDoSpokoju = SPOKOJ_PO_MS, czasDoCichego = CICHY_PO_MS, czasRuchu = CICHY_RUCH_MS, czasMenu = MENU_PO_MS;
  void testZegar() { poprzedni = Ekran::ODTWARZANIE; idz(Ekran::ZEGAR); }
  void testEkran() { idz(Ekran::TEST); }
  void testAkcja(int nr);
#endif
private:
  void idz(Ekran n);
  void maluj(Obszar o) override;
  void okladki(Obszar o);
  void tresc(Plotno &p);
  void gorneIkony(Plotno &p); void rysWidoki(Plotno &p); void rysAlbumy(Plotno &p); void rysUtwory(Plotno &p); void rysUrzadzenia(Plotno &p);
  void rysJasnosc(Plotno &p); void rysBlad(Plotno &p); void rysWifi(Plotno &p); void rysLogowanie(Plotno &p); void rysTest(Plotno &p);
  void naglowek(Plotno &p, const char *t, int maks);
  void malyZegar(Plotno &p);
  void guzik(Plotno &p, Obszar o, const char *t, bool glowny);
  void dotkniecie(int x, int y);
  void dotOdtwarzanie(int x, int y);
  struct SuwakJasnosci : GlownySuwak {
    DisplayManager &d; explicit SuwakJasnosci(DisplayManager &d) : GlownySuwak(10, 100, 2, 1000), d(d) {}
    int daj() const override { return d.ust.jasnosc; }
    bool ustaw(int v) override { d.ustawJasnosc(v); return true; }
    void zatwierdz() override { d.pl.zapiszUstawienia(d.ust); }      // dopiero po ostatnim ruchu, zeby nie zuzywac pamieci flash
  };
  void ustawJasnosc(int j); GlownySuwak *glownySuwak();     // nullptr: na tym ekranie galka i jej przycisk nic nie robia
  bool obudzGalka(); void utnijObrot();
  int stronMenu() const; Obszar poleWidoku(int i) const; void wybierzWidok(const Widok &w); void sprawdzMenu();
  int stronUstawien() const; Obszar poleUstawienia(int i) const; void rysUstawienia(Plotno &p);
  void strzalki(Plotno &p, bool gora, bool dol, int od, int kon, int n);
  void tickOdtwarzanie();
  void sprawdzBledy(); void sprawdzZegar(); void zegar(bool calosc);
  void podswietl(); void budz(); void malujBezOkladki(); uint32_t minutaZegara(); void nastepnyUklad(); uint32_t ruchCichego() const;
  void scalAlbumy(); void dodajAlbum(AlbumSummary a, bool swiezy); 

  lgfx::LovyanGFX &ekran; const Widok *wid = &widokNr(0); int stronaMenu = 0, stronaUst = 0;
  Ustawienia ust{80, 0};
  Ekran e = Ekran::START, poprzedni = Ekran::ODTWARZANIE;
  uint32_t aktywnosc = 0, startMs = 0, zegarMin = ~0u, zegarOd = 0, minuta = 0;
  bool spi = false;                                   // panel wylaczony
  uint32_t dotykOd = 0, jasnyOd = 0, ukladOd = 0;     // ostatni dotyk, od kiedy pelne kolory, od kiedy ten uklad spokojnego widoku
  bool uspiony = false;                               // zegar sam zgasil ekran: budzi dotyk albo muzyka. zgas: zgaszony recznie, budzi tylko dotyk
  bool zgas = false, ignoruj = false, naSuwaku = false, bylaGra = false, gotowe = false;
  PlayerState pok{};
  uint32_t werOkl = 0, werAlb = 0, ciszaMin = 0, werPog = 0; bool setupPogody = false; char ostAlbum[24] = "";
  AlbumSummary alb[ILE_ALBUMOW]; int nAlb = 0;
  AlbumSummary wybrany{}; int strona = 0;
  Blad blad = Blad::BRAK; bool bladTest = false;      // bladTest: udawany, z napisem TEST
  Obszar guziki[2]{}; SuwakGlosnosci sg{*this}; SuwakJasnosci sj{*this};
  uint32_t wybudzen = 0, obrotOd = 0; bool obrotUciety = false, naciskBudzi = false;      // obrotUciety: ten sam ruch, ktory obudzil ekran albo trwal przy zmianie ekranu, nic wiecej nie robi
};
