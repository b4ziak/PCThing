// DANE ZMYSLONE, tylko do czasu podlaczenia prawdziwego Spotify.
#pragma once
#include "SpotifySource.h"

class FakeSpotify : public SpotifySource {
public:
  FakeSpotify();
  void tick(uint32_t ms) override;
  void send(const SpotifyCommand &k) override;
  const PlayerState &stan() const override { return s; }
  Blad blad() const override { return b; }
  bool bladUdawany() const override { return true; }
  int ostatnieAlbumy(AlbumSummary *cel, int maks) override;
  bool utworyGotowe(const char *albumId) const override;
  int ileUtworow() const override;
  bool utwor(int nr, TrackSummary &cel) const override;
  bool urzadzeniaGotowe() const override { return teraz >= urzadzeniaOd; }
  int urzadzenia(DeviceInfo *cel, int maks) const override;
  void rysujOkladke(lgfx::LovyanGFX &g, int x, int y, int bok, const char *okladka) override;
  uint32_t kolorOkladki(const char *okladka) override;

  // TYLKO TEST
  void testBlad(Blad n) { b = n; bladOd = teraz; if (n == Blad::BRAK_URZADZENIA) { aktywne = -1; s.gra = false; } }
  static const int ILE_POGOD = 10; int nrPogody = 0; static const char *nazwaPogody(int i);
  bool pogoda(Pogoda &p) const override;
  uint32_t wersjaPogody() const override { return nrPogody; }
  void testPodcast();
  void testGrajZa(uint32_t ms) { grajOd = teraz + ms; }
  void testBezUtworu() { PlayerState n{}; n.urzadzenie = s.urzadzenie; n.glosnosc = s.glosnosc; n.wolnoGlosnosc = s.wolnoGlosnosc; s = n; }
  void testGlosnosc(int urz, int procent, bool wolno) { s.urzadzenie = urz; s.glosnosc = procent; s.wolnoGlosnosc = wolno; }
  void testOdmowa() { s.wolnoGlosnosc = false; s.odmowyGlosnosci++; }
  int ileGlosnosci = 0, ostatniaGlosnosc = -1;
  void testGraj(bool g) { s.gra = g; ostatni = teraz; }
private:
  void ustaw(int album, int utwor);
  PlayerState s{};
  Blad b = Blad::BRAK;
  int album = 0, nr = 0, listaAlbum = -1, aktywne = 0;
  uint32_t teraz = 0, ostatni = 0, bladOd = 0, listaOd = 0, urzadzeniaOd = 0, ponowOd = 0, grajOd = 0;
  uint32_t polubione = 0b101;
};
