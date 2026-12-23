// Prawdziwe zrodlo danych. krok() dziala w osobnym watku (Core 0) i jako jedyny pyta Spotify, po jednej rzeczy naraz.
// Pozostale funkcje wola ekran (Core 1): tylko czytaja kopie stanu i zostawiaja polecenia.
#pragma once
#include <atomic>
#include <mutex>
#include "AppConfig.h"
#include "OkladkaJpg.h"
#include "SpotifyClient.h"
#include "SpotifySource.h"

class SpotifyWorker final : public SpotifySource {
public:
  explicit SpotifyWorker(Srodowisko &s) : sr(s), http(s), auth(s, http), api(http, auth) {}
  void start();
  uint32_t krok();                               // zwraca, ile ms odpoczac
  void ustawSiec(bool jest) { siec = jest; }
  void noweMiejsce() { nowyPunkt = true; }
  void nowyToken() { nowyTok = true; }           // token w pamieci zostal zmieniony
  int naMinute() const { return minuta; } uint32_t razem() const { return http.razem(); }

  void tick(uint32_t ms) override;
  void send(const SpotifyCommand &k) override;
  const PlayerState &stan() const override { return ui; }
  Blad blad() const override { return bl; }
  bool bladUdawany() const override { return TEST_SERWER; }
  const char *kodBledu() const override { return kodUi; }
  uint32_t ciszaSekund() const override { return cisza; }
  int ostatnieAlbumy(AlbumSummary *cel, int maks) override;
  bool utworyGotowe(const char *albumId) const override;
  int ileUtworow() const override;
  bool utwor(int nr, TrackSummary &cel) const override;
  bool urzadzeniaGotowe() const override { return urzGotowe; }
  int urzadzenia(DeviceInfo *cel, int maks) const override;
  bool okladkaGotowa(const char *u) override { std::lock_guard<std::mutex> z(mo); return !u[0] || (!strcmp(duza.url, u) && duza.dane.jest()); }
  void rysujOkladke(lgfx::LovyanGFX &g, int x, int y, int bok, const char *okladka) override;
  uint32_t kolorOkladki(const char *okladka) override;
  uint32_t wersjaOkladek() const override { return werOkl; }
  uint32_t wersjaAlbumow() const override { return werAlb; }
  void zegarWidoczny(bool t) override { zegar = t; }
  bool pogoda(Pogoda &p) const override {
#if TEST_PROBA
    static const Pogoda T[] = {{0, 3, 0, 5}, {2, 7, 45, 12}, {3, 4, 100, 10}, {45, 1, 60, 2}, {53, 6, 90, 6}, {61, 8, 95, 10}, {65, 9, 100, 25}, {73, -2, 100, 8}, {95, 17, 100, 20}}; int n = probaPogody; if (n >= 0 && n < 9) { p = T[n]; return true; }
#endif
    std::lock_guard<std::mutex> z(m); p = pog; return pogJest; }
  uint32_t wersjaPogody() const override { return werPog; }

#if TEST_PROBA
  std::atomic<int> probaPogody{-1};
  std::atomic<bool> probaSerce{false};           // jedno pytanie o polubienie pierwszego utworu z wczytanej listy
#endif
  static const int MAKS_UTWOROW = 100;
private:
  // Na kazdy rodzaj polecenia jest jedno miejsce, wiec szybkie stukanie nie tworzy kolejki.
  enum Grupa : uint8_t { G_GRA, G_SKOK, G_PETLA, G_SERCE, G_ALBUM, G_PRZENIES, G_GLOSNOSC, G_URZADZENIA, G_UTWORY, G_OSTATNIE, ILE_GRUP };
  struct Miejsce { bool jest; uint8_t proby; uint32_t nr, od; SpotifyCommand k; };
  struct Okladka { char url[84] = ""; Obraz dane; uint32_t kolor = 0, uzyta = 0; bool chce = false; uint8_t proby = 0; };

  uint32_t krokWlasciwy();
  bool sprawdzPogode(uint32_t t);
  void wykonaj(Grupa g, Miejsce m); int wyslijPolecenie(Grupa g, const SpotifyCommand &k); void poPoleceniu(Grupa g, Miejsce &m, int s);
  void odpytaj(); bool zgodne(const PlayerState &n) const; void pobierzOkladke(Okladka &o);
  void ustawBlad(Blad b, const char *kod = ""); void sukces(); bool porazka(int s); void wyczyscPolecenia(); void opublikuj(const PlayerState &n);
  bool glosnoscMoze(uint32_t t); void glosnoscWroc(); void poGlosnosci(Miejsce &m, int s);
  uint32_t postepTeraz() const { uint32_t p = wsp.postepMs + (wsp.gra ? sr.ms() - wspCzas : 0); return wsp.dlugoscMs && p > wsp.dlugoscMs ? wsp.dlugoscMs : p; }

  Srodowisko &sr; HttpKlient http; AuthManager auth; SpotifyClient api;
  std::atomic<bool> siec{false}, nowyTok{false}, ponow{false}, zegar{false}, nowyPunkt{false}, urzGotowe{false}; std::atomic<int> minuta{0}; std::atomic<uint32_t> werOkl{0}, werAlb{0}, werPog{0}, cisza{0}; std::atomic<Blad> bl{Blad::BRAK};

  mutable std::mutex m;                          // chroni wszystko ponizej az do okladek
  PlayerState wsp{}; uint32_t wspCzas = 0, wer = 0, licznikKomend = 0; Miejsce miejsca[ILE_GRUP] = {}; int wTrakcie = -1;
  char kod[28] = ""; char utwAlbum[24] = ""; bool utwGotowe = false; int utwIle = 0; TrackSummary utw[MAKS_UTWOROW]; DeviceInfo urz[5]; int urzIle = 0; AlbumSummary ost[ILE_ALBUMOW]; int ostIle = 0;
  Pogoda pog{}; bool pogJest = false;
  int glosPrawdziwa = -1, glosWyslana = -1, glosWTrakcie = -1; uint32_t glosOd = 0, glosZakaz = 0, glosZakazOd = 0; bool glosCzeka = false;      // glosCzeka: krotko po zmianie, starsze odczyty sa pomijane
  mutable std::mutex mo; Okladka duza, male[ILE_ALBUMOW]; uint32_t licznikUzyc = 0;

  // tylko watek ekranu
  PlayerState ui{}; uint32_t uiCzas = 0, uiPostep = 0, uiWer = ~0u; char kodUi[28] = "";
  // tylko watek sieci
  bool odrzucony = false, ostPobrane = false, jestZap = false; int bledy = 0; uint32_t wstrzOd = 0, wstrzNa = 0, nastepny = 0, ostOd = 0, oklOd = 0; char sprawdzony[24] = "";
  uint32_t ostKom[ILE_GRUP] = {};               // odstep miedzy poleceniami jednego rodzaju: szybkie stukanie wysyla tylko ostatni wybor
  uint32_t pogOd = 0, pogProba = 0, pogCo = 0;      // kiedy udalo sie pobrac pogode, kiedy ostatnia proba i za ile nastepna
  bool odpytano = true;                          // czy od ostatniej zmiany glosnosci bylo odpytanie
  int kontrole = 0; Grupa oczG = ILE_GRUP; SpotifyCommand oczK{}, zap{}; char staryUtwor[24] = "";
};
