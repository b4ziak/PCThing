// Zrodlo danych o muzyce. Teraz udaje je FakeSpotify, pozniej zastapi je prawdziwy SpotifyClient.
// Zadna funkcja nie moze blokowac: polecenia tylko trafiaja do kolejki, a wynik widac pozniej w stanie.
#pragma once
#include "AppTypes.h"
namespace lgfx { inline namespace v1 { class LovyanGFX; } }

class SpotifySource {
public:
  virtual ~SpotifySource() = default;
  virtual void tick(uint32_t ms) = 0;
  virtual void send(const SpotifyCommand &k) = 0;
  virtual const PlayerState &stan() const = 0;
  virtual Blad blad() const = 0;
  virtual bool bladUdawany() const { return false; }                     // true: na ekranie pojawi sie napis TEST
  virtual int ostatnieAlbumy(AlbumSummary *cel, int maks) = 0;          // ostatnio odtwarzane wedlug Spotify
  virtual bool utworyGotowe(const char *albumId) const = 0;
  virtual int ileUtworow() const = 0;
  virtual bool utwor(int nr, TrackSummary &cel) const = 0;
  virtual bool urzadzeniaGotowe() const = 0;
  virtual int urzadzenia(DeviceInfo *cel, int maks) const = 0;
  virtual void rysujOkladke(lgfx::LovyanGFX &g, int x, int y, int bok, const char *okladka) = 0;
  virtual uint32_t kolorOkladki(const char *okladka) = 0;               // glowny kolor 0xRRGGBB
  virtual bool okladkaGotowa(const char *) { return true; }                // duza okladka jest w pamieci i mozna ja od razu narysowac
  virtual uint32_t wersjaOkladek() const { return 0; }                    // rosnie, gdy doszla nowa okladka
  virtual uint32_t wersjaAlbumow() const { return 0; }                    // rosnie, gdy doszla lista ostatnich albumow
  virtual void zegarWidoczny(bool) {}                                      // pogoda jest pobierana tylko wtedy
  virtual bool pogoda(Pogoda &) const { return false; }
  virtual uint32_t wersjaPogody() const { return 0; }                     // rosnie, gdy pogoda sie zmienila albo przestala byc aktualna
  virtual const char *kodBledu() const { return ""; }                     // maly napis z kodem; pusty: domyslny
  virtual uint32_t ciszaSekund() const { return 0; }                      // ile jeszcze potrwa przerwa po 429
};
