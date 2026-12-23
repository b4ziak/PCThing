// JEDYNE miejsce, ktore wysyla cokolwiek do Spotify. Pilnuje limitu na minute i ciszy po 429.
#pragma once
#include <functional>
#include <stddef.h>
#include <stdint.h>
#include <string>

// To, czego klient potrzebuje od plytki. W tescie na komputerze: zwykle gniazda i przyspieszony czas.
class Srodowisko {
public:
  virtual ~Srodowisko() = default;
  virtual uint32_t ms() = 0;
  virtual void czekaj(uint32_t ms) = 0;
  virtual uint32_t sekundy() = 0;                                   // czas od 1970 albo 0
  virtual bool polacz(const char *host) = 0;                        // szyfrowane, z kontrola certyfikatu
  virtual bool otwarte() = 0;
  virtual int pisz(const char *d, size_t n) = 0;
  virtual int czytaj(char *d, size_t n, uint32_t limitMs) = 0;      // 0: koniec polaczenia, -1: za dlugo
  virtual void zamknij() = 0;
  virtual void log(const char *t) = 0;
  virtual bool wczytajToken(char *t, size_t n) = 0;
  virtual bool zapiszToken(const char *t) = 0;
  virtual void wczytajClientId(char *t, size_t n) = 0;
  virtual void wczytajMiejsce(float &szer, float &dl) = 0;
  virtual uint32_t wczytajBlokade() = 0;                            // do kiedy cisza po 429 (sekundy od 1970), przezywa restart
  virtual void zapiszBlokade(uint32_t doKiedy) = 0;
};

enum : int { S_SIEC = -1, S_STOP = -2, S_LIMIT = -3, S_JSON = -4 };      // zamiast kodu HTTP
static const int LIMIT_NA_MINUTE = 30, LIMIT_ODPYTYWANIA = 24, LIMIT_OKLADEK = 20, LIMIT_POGODY = 4;   // reszta do 30 jest zarezerwowana na dotkniecia

struct Zapytanie {
  const char *nazwa, *metoda, *host; std::string sciezka, cialo; const char *typ = nullptr; const char *token = nullptr;
  bool uzytkownik = false, powtarzalne = true, okladka = false, pogoda = false;
};
class HttpKlient {
public:
  using Odbior = std::function<void(const char *, size_t)>;
  explicit HttpKlient(Srodowisko &s) : sr(s) {}
  void start();
  int wyslij(const Zapytanie &z, Odbior odbior, int *dlugosc = nullptr);        // kod HTTP albo S_*
  bool zatrzymany(); uint32_t stopSekund();
  int naMinute() { return oApi.ile(sr.ms()); }
  uint32_t razem() const { return licznik; }
  void rozlacz(); void log(const char *t) { sr.log(t); }
private:
  struct Okno { uint32_t t[LIMIT_NA_MINUTE] = {}; int n = 0; int ile(uint32_t ms); void dodaj(uint32_t ms); } oApi, oOkl, oPog;
  int odbierz(const Zapytanie &z, Odbior &odbior, int *dlugosc);
  int bajt(); bool linia(char *l, size_t n); void stop(int32_t sek);
  Srodowisko &sr; char hostTeraz[48] = ""; bool zamknijPo = false;
  char b[1024]; int nb = 0, pb = 0; uint32_t start0 = 0; bool cokolwiek = false;
  uint32_t stopOd = 0, stopNa = 0, blokada = 0, blokadaOd = 0, licznik = 0;
};
