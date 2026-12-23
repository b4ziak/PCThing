// Zapytania do Spotify Web API i odczyt odpowiedzi. Nie decyduje, kiedy pytac: to robi SpotifyWorker.
#pragma once
#include "AppTypes.h"
#include "AuthManager.h"
#include "JsonStrumien.h"
class SpotifyClient {
public:
  SpotifyClient(HttpKlient &h, AuthManager &a) : http(h), auth(a) {}
  // Kazda funkcja zwraca kod HTTP albo S_*. Po 401 raz odswieza token i raz powtarza.
  int stan(PlayerState &s);                                              // 204: nic nie gra
  int urzadzenia(DeviceInfo *d, int maks, int &ile);
  int ostatnie(AlbumSummary *a, int maks, int &ile);
  int utwory(const char *album, TrackSummary *t, int maks, int od, int &ile, int &razem);
  int polubiony(const char *utwor, bool &tak);
  int polecenie(const char *nazwa, const char *metoda, const std::string &sciezka, const std::string &cialo = "", bool powtarzalne = true);
  int okladka(const char *url, bool duza, struct Obraz &o);
  char powod[64] = "";                                                   // reason albo message z ostatniego bledu
private:
  int api(Zapytanie &z, JsonStrumien::Odbiorca f);
  HttpKlient &http; AuthManager &auth; char b[256];
};
