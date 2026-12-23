// Wszystkie ekrany i zasady przechodzenia miedzy nimi. Opis: notatka "Ekrany i interfejs".
// Nie zna plytki ani sieci, dlatego ten sam kod dziala w tescie na komputerze (narzedzia/podglad).
#pragma once
#include "AppConfig.h"
#include "FakeSpotify.h"
#include "Platforma.h"
#include "Rysowanie.h"

enum class Ekran : uint8_t { START, ODTWARZANIE, ALBUMY, UTWORY, URZADZENIA, JASNOSC, ZEGAR, BLAD, WIFI, TEST, LOGOWANIE };
enum class Gest : uint8_t { DOTKNIECIE, RUCH, PUSZCZENIE };

class DisplayManager {
public:
  DisplayManager(lgfx::LovyanGFX &e, SpotifySource &s, Platforma &p) : ekran(e), sp(s), pl(p) {}
  void start(uint32_t ms, const Ustawienia &u, const AlbumSummary *a, int ile);
  void tick(uint32_t ms);
  void gest(Gest g, int x, int y);
  void odswiez() { maluj({0, 0, 480, 320}); }
  Ekran aktualny() const { return e; }
  bool zgaszony() const { return zgas || uspiony; }
  bool spokojny() const { return spokoj; }
  int cichyUklad() const { return cichy ? uklad : -1; }        // -1: zwykly widok
  int ileAlbumow() const { return nAlb; }
  const AlbumSummary &album(int i) const { return alb[i]; }
#if TRYB_TESTOWY
  FakeSpotify *test = nullptr;
  uint32_t czasDoZegara = ZEGAR_PO_MS, czasDoZgaszenia = ZGAS_PO_MS, czasDoSpokoju = SPOKOJ_PO_MS, czasDoCichego = CICHY_PO_MS, czasRuchu = CICHY_RUCH_MS;
  void testZegar() { poprzedni = Ekran::ODTWARZANIE; idz(Ekran::ZEGAR); }
  void testEkran() { idz(Ekran::TEST); }
  void testAkcja(int nr);
#endif
private:
  void idz(Ekran n);
  void maluj(Obszar o);
  void okladki(Obszar o);
  void tresc(Plotno &p);
  void rysOdtwarzanie(Plotno &p); void rysAlbumy(Plotno &p); void rysUtwory(Plotno &p); void rysUrzadzenia(Plotno &p);
  void rysJasnosc(Plotno &p); void rysBlad(Plotno &p); void rysWifi(Plotno &p); void rysLogowanie(Plotno &p); void rysTest(Plotno &p);
  void naglowek(Plotno &p, const char *t, int maks);
  void malyZegar(Plotno &p);
  void guzik(Plotno &p, Obszar o, const char *t, bool glowny);
  void dotkniecie(int x, int y);
  void dotOdtwarzanie(int x, int y);
  void suwak(int x);
  void wyslij(CommandType t, int w = 0, const char *id = "", const char *id2 = "");
  void tickOdtwarzanie();
  void sprawdzBledy(); void sprawdzZegar(); void zegar(bool calosc);
  void podswietl(); void budz(); void malujBezOkladki(); uint32_t minutaZegara(); void rysCichy(Plotno &p); void nastepnyUklad();
  Obszar poleOkladki() const, polePaska() const, poleGodziny() const; bool duzyTytul() const { return cichy || !ust.widok; }
  void scalAlbumy(); void dodajAlbum(AlbumSummary a, bool swiezy); 
  Obszar poleTytulu() const, poleWykonawcy() const;
  int przesun(const char *t, Czcionka c, int szer) const;

  lgfx::LovyanGFX &ekran; SpotifySource &sp; Platforma &pl;
  Ustawienia ust{80, 0};
  Ekran e = Ekran::START, poprzedni = Ekran::ODTWARZANIE;
  uint32_t teraz = 0, aktywnosc = 0, startMs = 0, utworOd = 0, zegarMin = ~0u, zegarOd = 0, minuta = 0, przesunMs = 0;
  bool spi = false, spokoj = false, cichy = false; int uklad = 0; uint32_t dotykOd = 0, jasnyOd = 0, ukladOd = 0;      // cichy: bez przyciskow, uklad co jakis czas inny
  //      // spi: panel wylaczony. spokoj: przygaszone stale elementy odtwarzania
  bool uspiony = false;                               // zegar sam zgasil ekran: budzi dotyk albo muzyka. zgas: zgaszony recznie, budzi tylko dotyk
  bool zgas = false, ignoruj = false, naSuwaku = false, jasnoscZmieniona = false, bylaGra = false, gotowe = false;
  PlayerState pok{};
  uint32_t werOkl = 0, werAlb = 0, ciszaMin = 0, werPog = 0; bool setupPogody = false; char ostAlbum[24] = "";
  int pokSek = -1, przT = 0, przW = 0;
  AlbumSummary alb[ILE_ALBUMOW]; int nAlb = 0;
  AlbumSummary wybrany{}; int strona = 0;
  Blad blad = Blad::BRAK; bool bladTest = false;      // bladTest: udawany, z napisem TEST
  Obszar guziki[2]{}; 
};
