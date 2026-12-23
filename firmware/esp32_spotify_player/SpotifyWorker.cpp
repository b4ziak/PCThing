#include "SpotifyWorker.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <new>
#include "OkladkaJpg.h"
#include "Rysowanie.h"
static const uint32_t CO_GRA = 5000, CO_PAUZA = 20000, CO_NIC = 30000, KONTROLA_1 = 500, KONTROLA_2 = 1500, STARE_POLECENIE = 5000, OSTATNIE_CO = 60000, ODSTEP_POLECEN = 400;
static const uint32_t POGODA_CO = 20 * 60000, POGODA_PONOW = 5 * 60000, POGODA_WAZNA = 2 * 3600000;
static const uint32_t GLOSNOSC_STARE_MS = 3000, GLOSNOSC_CZEKA_MS = 60000, BRAK_SPRAWDZ_MS = 3000;
static const int GLOSNOSC_POSREDNIE = 18, GLOSNOSC_SWOBODNIE = 22, GLOSNOSC_KONCOWE = 26;      // zapytan w ostatniej minucie: ponizej ilu wolno wyslac glosnosc
static const uint32_t PRZERWY[3] = {1000, 2000, 5000}, PRZERWA_DLUGA = 30000;
typedef std::lock_guard<std::mutex> Zamek;
static bool minelo(uint32_t t, uint32_t kiedy) { return (int32_t)(t - kiedy) >= 0; }
static bool pelny(Blad b) { return b != Blad::BRAK && !bladDrobny(b); }

void SpotifyWorker::start() { http.start(); auth.start(); nastepny = sr.ms(); }

// ---------- watek ekranu ----------
void SpotifyWorker::tick(uint32_t) {
  { Zamek z(m); if (wer != uiWer) { ui = wsp; uiCzas = wspCzas; uiPostep = wsp.postepMs; uiWer = wer; } strcpy(kodUi, kod); }
  if (ui.gra) { ui.postepMs = uiPostep + (sr.ms() - uiCzas); if (ui.dlugoscMs && ui.postepMs > ui.dlugoscMs) ui.postepMs = ui.dlugoscMs; }
}
void SpotifyWorker::send(const SpotifyCommand &k0) {
  if (k0.typ == CommandType::RETRY) { if (pelny(bl)) bl = Blad::BRAK; ponow = true; return; }
  Zamek z(m); SpotifyCommand k = k0; Grupa g; uint32_t t = sr.ms();
  auto teraz = [&] { wsp.postepMs = postepTeraz(); wspCzas = t; };
  switch (k.typ) {
    case CommandType::TOGGLE_PLAY_PAUSE: g = G_GRA; teraz(); wsp.gra = !wsp.gra; k.wartosc = wsp.gra; break;
    case CommandType::NEXT_TRACK: case CommandType::PREV_TRACK: case CommandType::SEEK_ZERO:
      g = G_SKOK; if (miejsca[g].jest || wTrakcie == g) return;           // powtorzone stukniecie: pomijam
      if (k.typ == CommandType::SEEK_ZERO) { wsp.postepMs = 0; wspCzas = t; }
      break;
    case CommandType::SET_REPEAT: g = G_PETLA; teraz(); wsp.powtarzanie = (Powtarzanie)k.wartosc; break;
    case CommandType::SET_LIKED: g = G_SERCE; teraz(); wsp.polubiony = k.wartosc; KOPIUJ(k.id, wsp.utworId); break;
    case CommandType::PLAY_ALBUM: case CommandType::PLAY_ALBUM_TRACK: g = G_ALBUM; break;
    case CommandType::TRANSFER_DEVICE: g = G_PRZENIES; teraz(); miejsca[G_GLOSNOSC].jest = glosCzeka = false; wsp.glosnosc = glosPrawdziwa = glosWyslana = -1; break;      // poziom starego urzadzenia nie pasuje do nowego
    case CommandType::SET_VOLUME:
      g = G_GLOSNOSC; if (!wsp.wolnoGlosnosc || !wsp.urzadzenie || wsp.glosnosc < 0) return;
      teraz(); wsp.glosnosc = ui.glosnosc = k.wartosc; wer++; glosOd = t; glosCzeka = true;
      if (k.wartosc == (wTrakcie == g ? glosWTrakcie : glosWyslana)) { miejsca[g].jest = false; return; }      // to samo juz poszlo
      break;
    case CommandType::FETCH_DEVICES: g = G_URZADZENIA; urzGotowe = false; break;
    case CommandType::FETCH_ALBUM_TRACKS: g = G_UTWORY; if (utwGotowe && utwIle && !strcmp(utwAlbum, k.id)) return; utwGotowe = false; break;
    case CommandType::FETCH_RECENT: g = G_OSTATNIE; break;
    default: return;
  }
  if (g <= G_PRZENIES) { licznikKomend++; wer++; if (g != G_SERCE && bl == Blad::BRAK_URZADZENIA) bl = Blad::BRAK; }
  uint32_t nr = 0; for (auto &x : miejsca) if (x.jest && x.nr > nr) nr = x.nr;
  miejsca[g] = {true, 0, nr + 1, t, k};
}
int SpotifyWorker::ostatnieAlbumy(AlbumSummary *c, int n) { Zamek z(m); int i = 0; for (; i < ostIle && i < n; i++) c[i] = ost[i]; return i; }
bool SpotifyWorker::utworyGotowe(const char *id) const { Zamek z(m); return utwGotowe && !strcmp(utwAlbum, id); }
int SpotifyWorker::ileUtworow() const { Zamek z(m); return utwIle; }
bool SpotifyWorker::utwor(int nr, TrackSummary &c) const { Zamek z(m); if (nr < 0 || nr >= utwIle) return false; c = utw[nr]; return true; }
int SpotifyWorker::urzadzenia(DeviceInfo *c, int n) const { Zamek z(m); int i = 0; for (; i < urzIle && i < n; i++) c[i] = urz[i]; return i; }
void SpotifyWorker::rysujOkladke(lgfx::LovyanGFX &g, int x, int y, int bok, const char *u) {
  if (!u[0]) return;
  Zamek z(mo); Okladka *o = &duza;
  if (bok <= 100) { o = nullptr; for (auto &k : male) if (!strcmp(k.url, u)) o = &k; if (!o) { o = &male[0]; for (auto &k : male) if (k.uzyta < o->uzyta) o = &k; } o->uzyta = ++licznikUzyc; }
  if (strcmp(o->url, u)) { obrazZwolnij(o->dane); o->kolor = 0; o->proby = 0; KOPIUJ(o->url, u); o->chce = true; }
  if (!o->dane.jest()) return;
  int b = bok > 100 ? bok : 64, d = (bok - b) / 2; size_t n; uint8_t *r = buforRoboczy(n); if (!rysujJpg(g, x + d, y + d, b, o->dane, r, n)) sr.log("OKLADKA;blad rysowania");
}
uint32_t SpotifyWorker::kolorOkladki(const char *u) { Zamek z(mo); return !strcmp(duza.url, u) && duza.kolor ? duza.kolor : 0x303030; }

// ---------- watek sieci ----------
void SpotifyWorker::ustawBlad(Blad b, const char *k) {
  if (bladDrobny(b) && pelny(bl)) return;                    // drobny blad nie zaslania pelnego ekranu
  { Zamek z(m); KOPIUJ(kod, k); } bl = b;
}
void SpotifyWorker::sukces() { bledy = 0; wstrzNa = 0; if (bladDrobny(bl)) ustawBlad(Blad::BRAK); }
void SpotifyWorker::wyczyscPolecenia() { Zamek z(m); for (int g = 0; g <= G_PRZENIES; g++) miejsca[g].jest = false; glosnoscWroc(); }
// Zwraca true, gdy polecenie wolno powtorzyc. Po trzech powtorkach przerwa 30 s i po jednej probie.
bool SpotifyWorker::porazka(int s) {
  if (s == S_STOP || s == 429) return false;
  if (s == S_LIMIT) { nastepny = sr.ms() + 2000; return true; }
  char k[28]; if (s == S_SIEC) KOPIUJ(k, "brak odpowiedzi"); else if (s == S_JSON) KOPIUJ(k, "zla odpowiedz"); else snprintf(k, sizeof k, "%d", s);
  ustawBlad(Blad::SPOTIFY_CHWILOWY, k); bledy++; wstrzOd = sr.ms(); wstrzNa = bledy <= 3 ? PRZERWY[bledy - 1] : PRZERWA_DLUGA; nastepny = wstrzOd; http.rozlacz();
  if (bledy > 3) { wyczyscPolecenia(); return false; }
  return true;
}
void SpotifyWorker::opublikuj(const PlayerState &n) {
  Zamek z(m); bool lubi = !strcmp(n.utworId, wsp.utworId) && wsp.polubiony, toSamo = n.urzadzenie == wsp.urzadzenie; int g = wsp.glosnosc; uint8_t odm = wsp.odmowyGlosnosci; uint32_t t = sr.ms();
  wsp = n; wsp.polubiony = lubi; wsp.odmowyGlosnosci = odm; wspCzas = t; wer++;
  glosPrawdziwa = n.glosnosc; glosWyslana = -1;
  if (!toSamo || !n.wolnoGlosnosc || n.glosnosc < 0) { if (miejsca[G_GLOSNOSC].jest && toSamo && !n.wolnoGlosnosc) wsp.odmowyGlosnosci++; miejsca[G_GLOSNOSC].jest = glosCzeka = false; }
  if (glosCzeka && !miejsca[G_GLOSNOSC].jest && t - glosOd >= GLOSNOSC_STARE_MS) glosCzeka = false;
  if (glosCzeka) wsp.glosnosc = g;                                          // ten odczyt moze byc starszy niz zmiana
  if (glosZakaz && n.urzadzenie && glosZakaz != n.urzadzenie) glosZakaz = 0;
  if (glosZakaz) wsp.wolnoGlosnosc = false;
}
// ---------- glosnosc ----------
// Idzie ostatnia: najpierw inne polecenia i odpytywanie. Wartosci posrednie tylko, gdy w limicie jest duzo miejsca.
bool SpotifyWorker::glosnoscMoze(uint32_t t) {
  const Miejsce &x = miejsca[G_GLOSNOSC]; if (!x.jest || minelo(t, nastepny) || t - ostKom[G_GLOSNOSC] < ODSTEP_POLECEN) return false;
  for (auto &y : miejsca) if (y.jest && &y != &x) return false;
  int n = http.naMinute(); return n < (x.k.posrednia ? GLOSNOSC_POSREDNIE : GLOSNOSC_SWOBODNIE) || (!x.k.posrednia && n < GLOSNOSC_KONCOWE && odpytano);
}
void SpotifyWorker::glosnoscWroc() {      // zmiana przepadla: pokaz znowu prawdziwy poziom. Wolac z zablokowanym m
  if (!glosCzeka && !miejsca[G_GLOSNOSC].jest) return;
  miejsca[G_GLOSNOSC].jest = glosCzeka = false; wsp.postepMs = postepTeraz(); wspCzas = sr.ms(); wsp.glosnosc = glosPrawdziwa; wer++;
}
void SpotifyWorker::poGlosnosci(Miejsce &x, int s) {
  uint32_t t = sr.ms();
  if (s >= 200 && s < 300) { sukces(); Zamek z(m); glosPrawdziwa = glosWyslana = x.k.wartosc; glosOd = t; return; }
  if (s == 401) { odrzucony = true; ustawBlad(Blad::TOKEN, auth.kod[0] ? auth.kod : "401"); }
  else if (s == 403 && strcasestr(api.powod, "premium")) ustawBlad(Blad::BRAK_PREMIUM, "403 PREMIUM_REQUIRED");
  else if (s == S_SIEC || s == S_JSON || s == S_LIMIT || s >= 500) {
    bool jeszcze = porazka(s); Zamek z(m);
    if (jeszcze && x.proby < 3) { if (!miejsca[G_GLOSNOSC].jest) { if (s != S_LIMIT) x.proby++; miejsca[G_GLOSNOSC] = x; } } else glosnoscWroc();
    return;
  }
  Zamek z(m); glosnoscWroc(); if (s == 403) { glosZakaz = wsp.urzadzenie; wsp.wolnoGlosnosc = false; wsp.odmowyGlosnosci++; wer++; }
  if (s == 404) brakRaz = true;                                             // to juz pierwszy znak, ze urzadzenia nie ma
  if (s != 429 && s != S_STOP) nastepny = t;                                // sprawdz, jak jest naprawde
}
bool SpotifyWorker::zgodne(const PlayerState &n) const {
  switch (oczG) {
    case G_GRA: return n.gra == (bool)oczK.wartosc;
    case G_SKOK: return oczK.typ == CommandType::SEEK_ZERO ? n.postepMs < 6000 : strcmp(n.utworId, staryUtwor) != 0;
    case G_PETLA: return (int)n.powtarzanie == oczK.wartosc;
    case G_ALBUM: return n.gra && (!strcmp(n.album.id, oczK.id) || (oczK.id2[0] && !strcmp(n.utworId, oczK.id2)));
    default: return true;
  }
}
uint32_t SpotifyWorker::krok() {
  try { return krokWlasciwy(); }
  catch (const std::bad_alloc &) {               // brak pamieci: zamknij polaczenie (zwalnia ok. 50 KB) i sprobuj pozniej zamiast restartu
    sr.log("SPOTIFY;brak pamieci"); { Zamek z(m); wTrakcie = -1; } porazka(S_SIEC); return 100;
  }
}
uint32_t SpotifyWorker::krokWlasciwy() {
  uint32_t t = sr.ms(); minuta = http.naMinute();
  if (!siec) { http.rozlacz(); return 100; }
  if (nowyTok.exchange(false)) { http.rozlacz(); auth.start(); odrzucony = false; bledy = 0; wstrzNa = 0; nastepny = t; sprawdzony[0] = 0; bl = Blad::BRAK; }
  if (sprawdzPogode(t)) return 0;
  if (!auth.jestRefresh()) { wyczyscPolecenia(); ponow = false; if (bl != Blad::BRAK_TOKENA) ustawBlad(Blad::BRAK_TOKENA, "brak tokena"); return 100; }
  if (http.zatrzymany()) { cisza = http.stopSekund(); wyczyscPolecenia(); ponow = false; if (bl != Blad::ZA_DUZO_ZAPYTAN) ustawBlad(Blad::ZA_DUZO_ZAPYTAN, "429"); return 100; }
  if (cisza) { cisza = 0; nastepny = t; if (bl == Blad::ZA_DUZO_ZAPYTAN) ustawBlad(Blad::BRAK); }
  if (ponow.exchange(false)) { odrzucony = false; if (bledy > 3) wstrzNa = 0; nastepny = t; }
  if (odrzucony) { http.rozlacz(); wyczyscPolecenia(); return 100; }      // zwalnia pamiec dla strony konfiguracji

  // polecenia, ktore za dlugo czekaly, przepadaja: spoznione "nastepny" tylko by przeszkadzalo
  { bool stare = false, dotkniecie = false; { Zamek z(m); for (int g = 0; g <= G_PRZENIES; g++) if (miejsca[g].jest) { if (!miejsca[g].proby && t - miejsca[g].od > STARE_POLECENIE) { miejsca[g].jest = false; stare = true; } else if (!miejsca[g].proby) dotkniecie = true; } }
    { Zamek z(m); auto &x = miejsca[G_GLOSNOSC]; if (x.jest && t - x.od > GLOSNOSC_CZEKA_MS) glosnoscWroc(); }
    if (stare) { sr.log("SPOTIFY;stare polecenie pominiete"); if (http.naMinute() >= LIMIT_NA_MINUTE) ustawBlad(Blad::ZA_DUZO_ZAPYTAN, "limit 30/min"); }
    if (wstrzNa && t - wstrzOd < wstrzNa && !(bledy > 3 && dotkniecie && t - wstrzOd > 2000)) return 30; }
  if (!auth.gotowy()) {
    auto w = auth.odswiez();
    if (w == AuthManager::ODRZUCONY) { odrzucony = true; ustawBlad(Blad::TOKEN, auth.kod); } else if (w == AuthManager::PONOW) porazka(auth.ostatniStatus); else if (w == AuthManager::OK) sukces();
    return 50;
  }
  if (http.naMinute() < LIMIT_NA_MINUTE) {
    int g = -1; Miejsce x; { Zamek z(m); for (int i = 0; i < ILE_GRUP; i++) if (i == G_GLOSNOSC ? glosnoscMoze(t) : miejsca[i].jest && !(i <= G_PRZENIES && t - ostKom[i] < ODSTEP_POLECEN) && (g < 0 || miejsca[i].nr < miejsca[g].nr)) g = i; if (g >= 0) { x = miejsca[g]; miejsca[g].jest = false; wTrakcie = g; if (g == G_GLOSNOSC) { glosWTrakcie = x.k.wartosc; odpytano = false; } KOPIUJ(staryUtwor, wsp.utworId); } }
    if (g >= 0) { ostKom[g] = t; wykonaj((Grupa)g, x); Zamek z(m); wTrakcie = -1; return 0; }
  }
#if TEST_PROBA
  if (probaSerce.exchange(false)) { char id[24] = ""; bool tak = false; { Zamek z(m); if (utwGotowe && utwIle) KOPIUJ(id, utw[0].id); } if (id[0]) api.polubiony(id, tak); return 0; }
#endif
  if (minelo(t, nastepny)) { odpytaj(); return 0; }
  { char id[24] = ""; { Zamek z(m); if (wsp.wolnoPolubic && strcmp(wsp.utworId, sprawdzony)) KOPIUJ(id, wsp.utworId); }
    if (id[0] && !kontrole && http.naMinute() < LIMIT_ODPYTYWANIA) {
      bool tak = false; int s = api.polubiony(id, tak); if (s == 200) { sukces(); KOPIUJ(sprawdzony, id); Zamek z(m); if (!strcmp(wsp.utworId, id) && !miejsca[G_SERCE].jest) { wsp.postepMs = postepTeraz(); wspCzas = sr.ms(); wsp.polubiony = tak; wer++; } }
      else if (s == 401) { odrzucony = true; ustawBlad(Blad::TOKEN, auth.kod[0] ? auth.kod : "401"); } else if (s < 0 || s >= 500) porazka(s); else KOPIUJ(sprawdzony, id);
      return 0;
    } }
  if (!kontrole && minelo(t, oklOd)) { Okladka *o = nullptr; { Zamek z(mo); if (duza.chce) o = &duza; else for (auto &k : male) if (k.chce && !o) o = &k; } if (o) { pobierzOkladke(*o); return 0; } }
  return 30;
}
// Pogoda z Open-Meteo: tylko gdy widac zegar i nic innego nie czeka. Nie liczy sie do limitu Spotify.
bool SpotifyWorker::sprawdzPogode(uint32_t t) {
  if (nowyPunkt.exchange(false)) { pogCo = 0; Zamek z(m); if (pogJest) { pogJest = false; werPog++; } }
  if (pogJest && t - pogOd > POGODA_WAZNA) { { Zamek z(m); pogJest = false; } werPog++; }
  if (!zegar || (pogCo && t - pogProba < pogCo)) return false;
  bool spotify = auth.jestRefresh() && !odrzucony && !http.zatrzymany();
  if (spotify && (kontrole || (int32_t)(nastepny - t) < 3000)) return false;         // najpierw Spotify
  { Zamek z(m); for (auto &x : miejsca) if (x.jest && spotify) return false; }
  float sz = 0, dl = 0; sr.wczytajMiejsce(sz, dl); char q[190]; snprintf(q, sizeof q, "/v1/forecast?latitude=%.2f&longitude=%.2f&current=temperature_2m,weather_code,cloud_cover,wind_speed_10m", sz, dl);
  Zapytanie z; z.nazwa = "pogoda"; z.metoda = "GET"; z.host = "api.open-meteo.com"; z.sciezka = q; z.pogoda = true;
  Pogoda p{}; int mam = 0; char b[64]; JsonStrumien j(b, sizeof b, [&](const char *s, J r, const char *w) {
    if (r != J::LICZBA) return; float v = atof(w); auto o = [](float x, float a, float b) { return x < a ? a : x > b ? b : x; };
    if (!strcmp(s, "current.temperature_2m")) { p.temp = (int8_t)floorf(o(v, -90, 90) + 0.5f); mam |= 1; } else if (!strcmp(s, "current.weather_code")) { p.kod = (uint8_t)o(v, 0, 99); mam |= 2; }
    else if (!strcmp(s, "current.cloud_cover")) p.chmury = (uint8_t)o(v, 0, 100); else if (!strcmp(s, "current.wind_speed_10m")) p.wiatr = (uint8_t)o(v, 0, 200);
  });
  bool dobry = true; int s = http.wyslij(z, [&](const char *d, size_t n) { dobry = dobry && j.karm(d, n); }); pogProba = sr.ms();
  if (s == 200 && dobry && j.kompletny() && mam == 3) {
    pogOd = pogProba; pogCo = POGODA_CO; bool inna; { Zamek zz(m); inna = !pogJest || memcmp(&p, &pog, sizeof p); pog = p; pogJest = true; } if (inna) werPog++;
  } else pogCo = s >= 400 && s < 500 ? POGODA_CO : POGODA_PONOW;                      // blad niczego nie pokazuje: zostaje ostatnia pogoda, a po 2 h sam krajobraz
  return true;
}
void SpotifyWorker::odpytaj() {
  odpytano = true; uint32_t licz; { Zamek z(m); licz = licznikKomend; } PlayerState n; int s = api.stan(n), kt = kontrole; if (kontrole) kontrole--; uint32_t t = sr.ms();
  if (s == 200 || s == 204) {
    sukces();
    uint32_t du = s == 204 ? 0 : n.urzadzenie; int gl = s == 204 ? -1 : n.glosnosc; bool wg = s == 200 && n.wolnoGlosnosc;
    if (s == 204) { Zamek z(m); n = wsp; n.postepMs = postepTeraz(); n.gra = false; }
    else if (!n.jestUtwor) { Zamek z(m); bool g = n.gra; n = wsp; n.gra = g && wsp.jestUtwor; n.postepMs = postepTeraz(); }        // chwila miedzy utworami
    bool pierwszyBrak = false; { Zamek z(m); if (du) brakRaz = false; else if (wsp.urzadzenie && !brakRaz) { brakRaz = pierwszyBrak = true; du = wsp.urzadzenie; gl = glosPrawdziwa; wg = wsp.wolnoGlosnosc; } }      // jedna odpowiedz bez urzadzenia nic nie zmienia: ikona glosnosci nie mruga
    n.urzadzenie = du; n.glosnosc = gl; n.wolnoGlosnosc = wg;
    bool dobry = zgodne(n), nowsze; { Zamek z(m); nowsze = licz != licznikKomend; }
    if (nowsze) { nastepny = t + KONTROLA_1; return; }                     // w miedzyczasie bylo dotkniecie: ta odpowiedz jest juz nieaktualna
    if (kt == 2 && !dobry) { nastepny = t + KONTROLA_2; return; }          // Spotify jeszcze nie nadazyl; jeszcze jedno sprawdzenie
    kontrole = 0; oczG = ILE_GRUP; opublikuj(n); if (n.gra && bl == Blad::BRAK_URZADZENIA) bl = Blad::BRAK;
    uint32_t za = s == 204 ? CO_NIC : !n.gra ? CO_PAUZA : CO_GRA;
    if (n.gra && n.dlugoscMs > n.postepMs) { uint32_t kon = n.dlugoscMs - n.postepMs + 700; if (kon < za) za = kon < 1000 ? 1000 : kon; }
    if (pierwszyBrak && za > BRAK_SPRAWDZ_MS) za = BRAK_SPRAWDZ_MS;
    nastepny = t + za; return;
  }
  if (s == 401) { odrzucony = true; ustawBlad(Blad::TOKEN, auth.kod[0] ? auth.kod : "401"); }
  else if (s == 403) { bool pr = strcasestr(api.powod, "premium"); ustawBlad(pr ? Blad::BRAK_PREMIUM : Blad::SPOTIFY_CHWILOWY, "403"); nastepny = t + PRZERWA_DLUGA; }
  else if (s < 0 || s >= 500 || s == 429) porazka(s); else { nastepny = t + PRZERWA_DLUGA; }
}
static std::string tekstJson(const char *t) { std::string s = "\""; for (; *t; t++) if (*t != '"' && *t != '\\' && (uint8_t)*t >= 32) s += *t; return s + "\""; }
int SpotifyWorker::wyslijPolecenie(Grupa g, const SpotifyCommand &k) {
  const std::string P = "/v1/me/player";
  switch (k.typ) {
    case CommandType::TOGGLE_PLAY_PAUSE: return k.wartosc ? api.polecenie("graj", "PUT", P + "/play") : api.polecenie("pauza", "PUT", P + "/pause");
    case CommandType::NEXT_TRACK: return api.polecenie("nastepny", "POST", P + "/next", "", false);
    case CommandType::PREV_TRACK: return api.polecenie("poprzedni", "POST", P + "/previous", "", false);
    case CommandType::SEEK_ZERO: return api.polecenie("od poczatku", "PUT", P + "/seek?position_ms=0");
    case CommandType::SET_REPEAT: { static const char *const R[] = {"off", "context", "track"}; return api.polecenie("zapetlanie", "PUT", P + "/repeat?state=" + R[k.wartosc % 3]); }
    case CommandType::SET_LIKED: return api.polecenie(k.wartosc ? "polub" : "cofnij polubienie", k.wartosc ? "PUT" : "DELETE", std::string("/v1/me/library?uris=spotify%3Atrack%3A") + k.id);
    case CommandType::PLAY_ALBUM: case CommandType::PLAY_ALBUM_TRACK: {
      std::string c = "{\"context_uri\":\"spotify:album:" + std::string(k.id) + "\""; if (k.id2[0]) c += ",\"offset\":{\"uri\":\"spotify:track:" + std::string(k.id2) + "\"}";
      return api.polecenie("graj album", "PUT", P + "/play", c + "}"); }
    case CommandType::TRANSFER_DEVICE:
      if (jestZap) {                             // wczesniej nie bylo gdzie grac: od razu wykonaj tamto polecenie na wybranym urzadzeniu
        std::string c; if (zap.typ != CommandType::TOGGLE_PLAY_PAUSE) { c = "{\"context_uri\":\"spotify:album:" + std::string(zap.id) + "\""; if (zap.id2[0]) c += ",\"offset\":{\"uri\":\"spotify:track:" + std::string(zap.id2) + "\"}"; c += "}"; }
        return api.polecenie("graj na urzadzeniu", "PUT", P + "/play?device_id=" + k.id, c);
      }
      return api.polecenie("zmien urzadzenie", "PUT", P, "{\"device_ids\":[" + tekstJson(k.id) + "]}");
    case CommandType::SET_VOLUME: return api.polecenie("glosnosc", "PUT", P + "/volume?volume_percent=" + std::to_string(k.wartosc));
    default: return 0;
  }
}
void SpotifyWorker::wykonaj(Grupa g, Miejsce x) {
  if (g == G_GLOSNOSC) { poGlosnosci(x, wyslijPolecenie(g, x.k)); return; }
  if (g <= G_PRZENIES) { poPoleceniu(g, x, wyslijPolecenie(g, x.k)); return; }
  int s = 200, ile = 0;
  if (g == G_URZADZENIA) { DeviceInfo d[5]; s = api.urzadzenia(d, 5, ile); if (s == 200) { Zamek z(m); memcpy(urz, d, sizeof d); urzIle = ile; urzGotowe = true; } }
  else if (g == G_OSTATNIE) {
    if (ostPobrane && sr.ms() - ostOd < OSTATNIE_CO) return;
    static AlbumSummary a[ILE_ALBUMOW]; s = api.ostatnie(a, ILE_ALBUMOW, ile); if (s == 200) { ostPobrane = true; ostOd = sr.ms(); { Zamek z(m); memcpy(ost, a, sizeof ost); ostIle = ile; } werAlb++; }
  } else {
    int razem = 0, mam = 0;                      // bufor utw jest niewidoczny dla ekranu, dopoki utwGotowe == false
    { Zamek z(m); utwGotowe = false; utwIle = 0; KOPIUJ(utwAlbum, x.k.id); }
    do { s = api.utwory(x.k.id, utw + mam, MAKS_UTWOROW - mam, mam, ile, razem); if (s == 200) mam += ile; } while (s == 200 && ile && mam < razem && mam < MAKS_UTWOROW);
    if (s >= 400 && s < 429 && s != 401) { mam = 0; } 
    if (s == 200 || (s >= 400 && s < 429 && s != 401)) { Zamek z(m); utwIle = mam; utwGotowe = true; }
  }
  if (s == 200) sukces();
  else if (s == 401) { odrzucony = true; ustawBlad(Blad::TOKEN, auth.kod[0] ? auth.kod : "401"); }
  else if (s < 0 || s >= 429) { if (s != 429 && s != S_STOP) porazka(s); Zamek z(m); if (!miejsca[g].jest) { x.proby++; miejsca[g] = x; } }     // lista jest potrzebna na ekranie, wiec czeka na swoja kolej
  else if (g == G_URZADZENIA) { Zamek z(m); urzIle = 0; urzGotowe = true; }
}
void SpotifyWorker::poPoleceniu(Grupa g, Miejsce &x, int s) {
  uint32_t t = sr.ms(); bool granie = g == G_ALBUM || (g == G_GRA && x.k.wartosc);
  if (s >= 200 && s < 300) {
    sukces(); if (g == G_SERCE) { KOPIUJ(sprawdzony, x.k.id); return; }
    if (granie || g == G_PRZENIES) jestZap = false;
    oczG = g; oczK = x.k; kontrole = 2; nastepny = t + KONTROLA_1; return;
  }
  if (s == 401) { odrzucony = true; ustawBlad(Blad::TOKEN, auth.kod[0] ? auth.kod : "401"); return; }
  if (s == 404 && g != G_SERCE) { if (granie) { zap = x.k; jestZap = true; } ustawBlad(Blad::BRAK_URZADZENIA, "404 NO_ACTIVE_DEVICE"); nastepny = t; return; }
  if (s == 403 && strcasestr(api.powod, "premium")) { ustawBlad(Blad::BRAK_PREMIUM, "403 PREMIUM_REQUIRED"); nastepny = t; return; }
  if (s < 0 || s >= 500 || s == 429) {
    bool powtarzalne = !(g == G_SKOK && x.k.typ != CommandType::SEEK_ZERO); bool jeszcze = porazka(s);
    if (s == S_LIMIT || (jeszcze && powtarzalne)) { Zamek z(m); if (!miejsca[g].jest) { if (s != S_LIMIT) x.proby++; miejsca[g] = x; } }
    return;
  }
  nastepny = t; if (g == G_SERCE) sprawdzony[0] = 0;          // odmowa (np. 403): pokaz znowu prawdziwy stan
}
void SpotifyWorker::pobierzOkladke(Okladka &o) {
  char u[84]; { Zamek z(mo); KOPIUJ(u, o.url); } Obraz d; int s = api.okladka(u, &o == &duza, d); uint32_t k = s == 200 ? kolorJpg(d) : 0;
  Zamek z(mo); if (strcmp(u, o.url)) { obrazZwolnij(d); return; }
  if (s == 200 && k) { obrazZwolnij(o.dane); o.dane = d; o.kolor = k; o.chce = false; werOkl++; char l[60]; snprintf(l, sizeof l, "OKLADKA;%s;bajtow=%lu;odczytana", &o == &duza ? "duza" : "mala", (unsigned long)d.n); sr.log(l); return; }
  obrazZwolnij(d); if (s == 200) s = 415;
  if (s == S_LIMIT || s == S_STOP || s == 429) { oklOd = sr.ms() + 3000; return; }
  if (++o.proby >= 2 || s >= 400) o.chce = false;
  oklOd = sr.ms() + 3000;
}
