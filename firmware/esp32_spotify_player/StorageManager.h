// Ustawienia w pamieci NVS. Sieci Wi-Fi nie dotyka: te przechowuje samo ESP32.
#pragma once
#include "AppTypes.h"
class StorageManager {
public:
  void wczytaj(Ustawienia &u);
  void zapisz(const Ustawienia &u);
  int wczytajAlbumy(AlbumSummary *a, int maks);
  void zapiszAlbumy(const AlbumSummary *a, int ile);
  // Spotify. Refresh token jest sekretem: nie wypisywac i nie pokazywac.
  bool wczytajToken(char *t, size_t n); bool zapiszToken(const char *t);
  void wczytajClientId(char *t, size_t n); bool zapiszClientId(const char *t);
  uint32_t wczytajBlokade(); void zapiszBlokade(uint32_t doKiedy);
  void wczytajMiejsce(Miejsce &m); bool zapiszMiejsce(const Miejsce &m);
  bool wczytajDotyk(float w[6]);        // wlasna kalibracja, a gdy jej nie ma, ta z programu testowego (tylko odczyt)
  void zapiszDotyk(const float w[6]);
};
