// To, czego interfejs potrzebuje od plytki. W tescie na komputerze jest wersja udawana.
#pragma once
#include <time.h>
#include "AppTypes.h"
enum class StanWifi : uint8_t { LACZENIE, POLACZONE, BRAK, KONFIGURACJA };
enum class StanSetup : uint8_t { ZAMKNIETY, OTWARTY, ZAPISANO };

class Platforma {
public:
  virtual ~Platforma() = default;
  virtual void podswietlenie(int procent) = 0;                          // 0 gasi tylko swiatlo
  virtual void panelSpij() = 0;                                         // po zgaszeniu swiatla: czysci i wylacza panel, zeby obraz nie zostawial sladu
  virtual void panelBudz() = 0;                                         // przed rysowaniem; obraz widac dopiero po podswietlenie()
  virtual void zapiszUstawienia(const Ustawienia &u) = 0;
  virtual void zapiszAlbumy(const AlbumSummary *a, int ile) = 0;
  virtual uint32_t sekundy() = 0;                                       // czas od 1970 albo 0, gdy nieznany
  virtual StanWifi wifi() = 0;
  virtual const char *wifiHaslo() = 0;                                  // haslo sieci konfiguracji plytki, losowane za kazdym razem
  virtual void wifiKonfiguruj() = 0;
  virtual void wifiAnuluj() = 0;
  virtual void wifiPonow() = 0;
  virtual void setupOtworz() = 0;                                       // strona do wklejenia tokena Spotify
  virtual void setupZamknij() = 0;
  virtual StanSetup setupStan() = 0;
  virtual const char *setupKod() = 0;
  virtual Miejsce miejsce() = 0;
  virtual const char *setupAdres() = 0;                                 // numer IP plytki
};
