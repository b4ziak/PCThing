// Galka EC11: z liczby zboczy i stanu stykow robi zabki, procenty i nacisniecia. Bez pinow i bez Arduino, dlatego testuje sie na komputerze.
#pragma once
#include <stdint.h>
#include <stdlib.h>

// Licznik impulsow dodaje i odejmuje zbocza obu stykow, wiec drganie jednego styku samo sie znosi (+1 -1).
// Tu: zabek dopiero po wiekszosci zboczy, reszta kasowana w spoczynku. Zabek ma 4 zbocza (spoczynek zawsze przy rozwartych stykach)
// albo 2 (co drugi spoczynek przy obu zwartych); program rozpoznaje to sam.
class EnkoderLogika {
public:
  static const uint32_t SPOCZYNEK_MS = 100, WOLNO_MS = 120, SZYBKO_MS = 60;      // odstep zabkow: od WOLNO 2%, od SZYBKO 4%, krotszy 6%
  static const int PROCENT = 2;
  int zboczy = 4;                                // na zabek; zapamietane ustawia ustawZboczy
  void ustawZboczy(int z) { zboczy = z == 2 ? 2 : 4; wynik = z == 2 ? 8 : 0; }
  uint32_t zabkow = 0, ruchow = 0;               // do logu
  // d: zmiana licznika od ostatniego razu; a, b: true, gdy styk rozwarty. Zwraca procenty ze znakiem.
  int krok(uint32_t ms, int d, bool a, bool b) {
    uint32_t przerwa = ms - odczytOd; odczytOd = ms;
    if (!d) { if (rusza && ms - ruchOd >= SPOCZYNEK_MS) spoczynek(a, b); return 0; }
    ruchOd = ms; rusza = true; ruchow += abs(d); suma += d; netto += d;
    int prog = zboczy == 4 ? 3 : 2, n = 0;
    while (suma >= prog) { suma -= zboczy; n++; } while (suma <= -prog) { suma += zboczy; n--; }
    if (!n) return 0;
    int ile = abs(n), kier = n > 0 ? 1 : -1; uint32_t co = (ms - zabekOd) / ile; if (ile > 1 && przerwa / (ile - 1) < co) co = przerwa / (ile - 1);      // petla mogla stac: kilka zabkow naraz
    if (!byl || kier != ostKier) co = ile > 1 ? co : WOLNO_MS;                       // zmiana kierunku: znowu dokladnie
    byl = true; ostKier = kier; zabekOd = ms; zabkow += ile; return n * PROCENT * (co >= WOLNO_MS ? 1 : co >= SZYBKO_MS ? 2 : 3);
  }
private:
  void spoczynek(bool a, bool b) {
    rusza = false; int n = abs(netto);
    if (a && b) { suma = netto = 0; if (n && n % 4 == 0 && wynik && !--wynik && zboczy == 2) zboczy = 4; }
    else if (!a && !b) { netto = 0; if (zboczy == 2) { suma = 0; wynik = 8; } else if (n && ++wynik >= 3) { zboczy = 2; suma = 0; wynik = 8; } }
  }
  int suma = 0, netto = 0, wynik = 0, ostKier = 0; bool rusza = false, byl = false; uint32_t ruchOd = 0, zabekOd = 0, odczytOd = 0;
};

class PrzyciskLogika {
public:
  enum Zdarzenie : uint8_t { NIC, NACISK, KROTKO, DLUGO };      // DLUGO: puszczony po dlugim trzymaniu, na razie nic nie robi
  static const uint32_t DRGANIA_MS = 25, DLUGO_MS = 700;
  uint32_t nacisniec = 0;
  Zdarzenie krok(uint32_t ms, bool zwarty) {
    if (zwarty != surowy) { surowy = zwarty; odZmiany = ms; }
    if (ms - odZmiany < DRGANIA_MS || surowy == stan) return NIC;
    stan = surowy; if (!gotowy) { gotowy = !stan; return NIC; }                     // zwarty od startu: czekam na puszczenie
    if (stan) { odNacisku = ms; nacisniec++; return NACISK; }
    return ms - odNacisku < DLUGO_MS ? KROTKO : DLUGO;
  }
private:
  bool surowy = true, stan = true, gotowy = false; uint32_t odZmiany = 0, odNacisku = 0;
};
