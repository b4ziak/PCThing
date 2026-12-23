// Wspolne typy danych. Bez zaleznosci od Arduino, zeby dzialaly tez w tescie na komputerze.
#pragma once
#include <stdint.h>
#include <string.h>

struct AlbumSummary {
  char id[24];
  char tytul[64];
  char wykonawca[48];
  char okladka[84];        // adres okladki okolo 300x300; w danych testowych numer wzoru
  char okladkaMala[84];    // to samo okolo 64x64
  uint32_t grany;          // kiedy ostatnio sluchany (sekundy od 1970)
};
struct TrackSummary { char id[24]; char tytul[64]; uint32_t dlugoscMs; };
enum class TypUrzadzenia : uint8_t { KOMPUTER, TELEFON, GLOSNIK };
struct DeviceInfo { char id[44]; char nazwa[48]; TypUrzadzenia typ; bool aktywne; };
enum class Powtarzanie : uint8_t { WYLACZONE, ALBUM, UTWOR };

struct PlayerState {
  bool jestUtwor, gra, podcast;        // podcast: takze reklama, czyli wszystko, co nie jest utworem
  char utworId[24], tytul[96], wykonawca[80];
  AlbumSummary album;
  uint32_t postepMs, dlugoscMs;
  Powtarzanie powtarzanie;
  bool polubiony;
  bool wolnoPrev, wolnoNext, wolnoPowtarzac, wolnoPolubic;   // czego Spotify teraz nie blokuje
  uint32_t urzadzenie;                 // skrot id urzadzenia, na ktorym gra; 0: nie ma zadnego
  int8_t glosnosc; bool wolnoGlosnosc; // procent tego urzadzenia, -1: nieznany
  uint8_t odmowyGlosnosci;             // rosnie, gdy urzadzenie odrzucilo zmiane glosnosci
};

enum class Blad : uint8_t { BRAK, ZA_DUZO_ZAPYTAN, SPOTIFY_CHWILOWY, BRAK_WIFI, TOKEN, BRAK_URZADZENIA, BRAK_PREMIUM, BRAK_TOKENA };
inline bool bladDrobny(Blad b) { return b == Blad::ZA_DUZO_ZAPYTAN || b == Blad::SPOTIFY_CHWILOWY; }

enum class CommandType : uint8_t {
  TOGGLE_PLAY_PAUSE, NEXT_TRACK, PREV_TRACK, SEEK_ZERO,
  SET_REPEAT,            // wartosc: Powtarzanie
  SET_LIKED,             // wartosc: 0 lub 1
  PLAY_ALBUM,            // id: album
  PLAY_ALBUM_TRACK,      // id: album, id2: utwor
  FETCH_RECENT,          // ostatnio sluchane albumy
  FETCH_ALBUM_TRACKS,    // id: album
  FETCH_DEVICES,
  TRANSFER_DEVICE,       // id: urzadzenie
  SET_VOLUME,            // wartosc: 0..100, posrednia: w trakcie krecenia, wolno ja pominac
  RETRY
};
struct SpotifyCommand { CommandType typ; int wartosc; char id[44]; char id2[24]; bool posrednia; };

struct Pogoda { uint8_t kod; int8_t temp; uint8_t chmury, wiatr; };     // kod pogody WMO, stopnie C, zachmurzenie %, wiatr km/h
struct Miejsce { char nazwa[40]; float szer, dl; };                    // dla pogody oraz wschodu i zachodu slonca
struct Ustawienia {
  uint8_t jasnosc, widok;            // jasnosc 10..100, widok: numer id z tabeli WIDOKI
  uint8_t wygaszacz = 1, ruch = 1;   // z ekranu "Ustawienia" (TabelaUstawien.cpp), wartosci domyslne
  uint8_t galkaOdwr = 0;             // kierunek galki odwrocony
  uint8_t galkaZboczy = 4;           // zboczy na zabek, 4 albo 2: program rozpoznaje sam, nie ma tego na ekranie
};
static const int ILE_ALBUMOW = 6;

inline void kopiuj(char *cel, size_t n, const char *z) { strncpy(cel, z ? z : "", n - 1); cel[n - 1] = 0; }
#define KOPIUJ(cel, z) kopiuj(cel, sizeof(cel), z)
