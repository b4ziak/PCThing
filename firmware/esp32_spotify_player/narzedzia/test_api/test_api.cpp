// Prawdziwy SpotifyWorker kontra udawany serwer na 127.0.0.1. Czas plynie 20 razy szybciej. Zadnego polaczenia z internetem.
#include <LovyanGFX.hpp>
#include <chrono>
#include <signal.h>
#include <thread>
#include "Rysowanie.h"
#include "Glosnosc.h"
#include "SpotifyWorker.h"
#include "serwer.h"
static std::atomic<bool> brakPamieci{false};          // udaje brak pamieci przy jednym wiekszym kawalku
void *operator new(size_t n) { if (n == 3072 && brakPamieci.exchange(false)) throw std::bad_alloc(); void *p = malloc(n); if (!p) throw std::bad_alloc(); return p; }
void *operator new[](size_t n) { return operator new(n); }
void operator delete(void *p) noexcept { free(p); } void operator delete[](void *p) noexcept { free(p); } void operator delete(void *p, size_t) noexcept { free(p); } void operator delete[](void *p, size_t) noexcept { free(p); }
void setup() {} void loop() {}
static const int SKALA = 20; static auto T0 = std::chrono::steady_clock::now();
static uint32_t wirt() { return std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - T0).count() * SKALA / 1000; }
static Serwer S; static int port = 0; static bool gadaj = false;
struct Pc : Srodowisko {
  int fd = -1; std::string token = "udawany-refresh-0", ostatniLog; uint32_t blok = 0, zapisMs = 0; bool siecPadla = false; int zapisow = 0;
  uint32_t ms() override { return wirt(); }
  void czekaj(uint32_t t) override { std::this_thread::sleep_for(std::chrono::microseconds(t * 1000 / SKALA)); }
  uint32_t sekundy() override { return 1797975000 + wirt() / 1000; }
  bool polacz(const char *) override { if (siecPadla) return false; fd = socket(AF_INET, SOCK_STREAM, 0); sockaddr_in a{}; a.sin_family = AF_INET; a.sin_port = htons(port); a.sin_addr.s_addr = htonl(INADDR_LOOPBACK); return connect(fd, (sockaddr *)&a, sizeof a) == 0; }
  bool otwarte() override { if (fd < 0) return false; char c; ssize_t n = recv(fd, &c, 1, MSG_PEEK | MSG_DONTWAIT); return n != 0; }
  int pisz(const char *d, size_t n) override { return send(fd, d, n, MSG_NOSIGNAL); }
  int czytaj(char *d, size_t n, uint32_t lim) override { pollfd p{fd, POLLIN, 0}; int r = poll(&p, 1, lim / SKALA); return r <= 0 ? -1 : (int)recv(fd, d, n, 0); }
  void zamknij() override { if (fd >= 0) close(fd); fd = -1; for (int i = 0; i < 100 && S.polaczen; i++) usleep(50); }
  void log(const char *t) override { ostatniLog = t; if (gadaj) printf("      %6.1f %s\n", wirt() / 1000.0, t); }
  bool wczytajToken(char *t, size_t n) override { snprintf(t, n, "%s", token.c_str()); return !token.empty(); }
  bool zapiszToken(const char *t) override { token = t; zapisMs = wirt(); zapisow++; return true; }
  void wczytajClientId(char *t, size_t n) override { snprintf(t, n, "klient"); }
  void wczytajMiejsce(float &a, float &b) override { a = 52.126f; b = 19.004f; }
  uint32_t wczytajBlokade() override { return blok; } void zapiszBlokade(uint32_t v) override { blok = v; }
};
static Pc *pc; static SpotifyWorker *w; static std::thread *watek; static std::atomic<bool> koniec; static int zle = 0, razem = 0;
static void ok(bool b, const std::string &n) { razem++; if (!b) zle++; printf("%s %s\n", b ? "OK  " : "ZLE ", n.c_str()); }
static void nowy(const char *token = "udawany-refresh-0", uint32_t blok = 0) {
  if (w) { koniec = true; watek->join(); delete watek; pc->zamknij(); delete w; delete pc; }
  { std::lock_guard<std::recursive_mutex> g(S.m); S.z.clear(); S.awarie.clear(); S.gra = S.urzadzenie = S.rotuj = true; S.zlyGrant = S.polubiony = false; S.tryb = "track"; S.disallow = ""; S.powt = "off"; S.album = S.utwor = 0; S.postep = 60000; S.utworow = 12; }
  pc = new Pc; pc->token = token; pc->blok = blok; w = new SpotifyWorker(*pc); w->ustawSiec(true); koniec = false; w->start();
  watek = new std::thread([] { while (!koniec) { uint32_t p = w->krok(); pc->czekaj(p < 2 ? 1 : p); } });
}
static void czekaj(uint32_t t) { uint32_t k = wirt() + t; while ((int32_t)(k - wirt()) > 0) { w->tick(0); usleep(500); } w->tick(0); }
static void cmd(CommandType t, int v = 0, const char *a = "", const char *b = "") { SpotifyCommand k{}; k.typ = t; k.wartosc = v; KOPIUJ(k.id, a); KOPIUJ(k.id2, b); w->send(k); }
static bool bl(Blad b) { w->tick(0); return w->blad() == b; }
static bool w1(uint32_t v, uint32_t a, uint32_t b) { return v >= a && v <= b; }

static void podstawy() {
  nowy(); czekaj(2000); auto &s = w->stan();
  ok(s.gra && s.jestUtwor && !strcmp(s.utworId, "utwor0_0") && s.dlugoscMs == 200000, "stan odtwarzania odczytany"); ok(!strncmp(s.tytul, "Utwór 0", 8) && !strcmp(s.wykonawca, "Zażółć, Drugi \"cudzysłów\""), std::string("polskie litery i kilku wykonawcow: ") + s.wykonawca);
  ok(!strcmp(s.album.okladka, "https://i.scdn.co/image/300_0") && !strcmp(s.album.okladkaMala, "https://i.scdn.co/image/64_0"), "okladki 300 i 64 wybrane po rozmiarze");
  uint32_t uzycie = 0; { std::lock_guard<std::recursive_mutex> g(S.m); for (auto &x : S.z) if (!x.auth.empty() && !uzycie) uzycie = x.ms; } ok(pc->token == "udawany-refresh-1" && pc->zapisMs <= uzycie, "nowy refresh token zapisany przed uzyciem dostepu");
  int p0 = S.ile("GET /v1/me/player?"); czekaj(60000); int p = S.ile("GET /v1/me/player?") - p0; ok(w1(p, 9, 13), "gra: " + std::to_string(p) + " odpytan na minute"); ok(S.ile("contains") == 1, "polubienie sprawdzone raz na utwor");
  cmd(CommandType::TOGGLE_PLAY_PAUSE); w->tick(0); ok(!s.gra, "pauza widoczna od razu"); czekaj(1000); ok(!S.gra && !s.gra && S.ile("PUT /v1/me/player/pause") == 1, "pauza doszla"); czekaj(4000);
  p0 = S.ile("GET /v1/me/player?"); czekaj(60000); p = S.ile("GET /v1/me/player?") - p0; ok(w1(p, 2, 4), "pauza: " + std::to_string(p) + " odpytan na minute");
  cmd(CommandType::TOGGLE_PLAY_PAUSE); czekaj(1500); ok(S.gra && s.gra, "graj");
  cmd(CommandType::NEXT_TRACK); czekaj(1500); ok(!strcmp(s.utworId, "utwor0_1"), "nastepny"); cmd(CommandType::PREV_TRACK); czekaj(1500); ok(!strcmp(s.utworId, "utwor0_0"), "poprzedni");
  cmd(CommandType::SEEK_ZERO); czekaj(1500); ok(S.ile("seek?position_ms=0") == 1 && s.postepMs < 6000, "od poczatku");
  cmd(CommandType::SET_REPEAT, 1); czekaj(1500); ok(S.powt == "context" && s.powtarzanie == Powtarzanie::ALBUM, "petla: album"); cmd(CommandType::SET_REPEAT, 2); czekaj(1500); ok(S.powt == "track", "petla: utwor");
  cmd(CommandType::SET_LIKED, 1); czekaj(1500); ok(S.polubiony && s.polubiony && S.ile("PUT /v1/me/library?uris=spotify%3Atrack%3Autwor0_0") == 1, "polubienie"); cmd(CommandType::SET_LIKED, 0); czekaj(1500); ok(!S.polubiony && S.ile("DELETE /v1/me/library") == 1, "cofniecie polubienia");
  cmd(CommandType::PLAY_ALBUM_TRACK, 0, "album3", "utwor3_4"); czekaj(2500); ok(S.album == 3 && !strcmp(s.utworId, "utwor3_4"), "utwor z albumu"); { std::lock_guard<std::recursive_mutex> g(S.m); bool c = true, t = false; for (auto &x : S.z) { if (x.metoda != "GET" && !x.dlugosc) c = false; if (x.sciezka.find("refresh") != std::string::npos || x.sciezka.find("dostep") != std::string::npos) t = true; } ok(c, "kazdy PUT/POST/DELETE ma Content-Length"); ok(!t, "zadnego tokena w adresie"); }
}
static void listy() {
  nowy(); S.utworow = 120; czekaj(1500); cmd(CommandType::FETCH_RECENT); czekaj(1500); AlbumSummary a[6]; int n = w->ostatnieAlbumy(a, 6); ok(n == 6 && !strcmp(a[5].id, "album5") && a[0].grany == 1797976740, "6 roznych albumow, godzina " + std::to_string(a[0].grany));
  for (int i = 0; i < 5; i++) { cmd(CommandType::FETCH_RECENT); czekaj(3000); } ok(S.ile("recently") == 1, "ostatnie najwyzej raz na minute");
  cmd(CommandType::FETCH_ALBUM_TRACKS, 0, "album2"); czekaj(1500); TrackSummary t; ok(w->utworyGotowe("album2") && w->ileUtworow() == 100 && w->utwor(99, t) && !strcmp(t.tytul, "Piosenka 100") && S.ile("/tracks") == 2, "dlugi album: 100 utworow w 2 zapytaniach");
  cmd(CommandType::FETCH_DEVICES); czekaj(1500); DeviceInfo d[5]; ok(w->urzadzenia(d, 5) == 2 && d[1].typ == TypUrzadzenia::TELEFON && d[0].aktywne, "urzadzenia bez zakazanych");
}
static void rodzaje() {
  nowy(); auto &s = w->stan(); S.tryb = "episode"; S.disallow = "\"skipping_next\":true,\"skipping_prev\":true,\"seeking\":true"; czekaj(1500); ok(s.podcast && !strcmp(s.wykonawca, "Podcast") && !s.wolnoNext && !s.wolnoPrev && !s.wolnoPolubic && !strcmp(s.album.okladka, "https://i.scdn.co/image/300_9"), "podcast z blokadami");
  S.disallow = ""; S.tryb = "ad"; czekaj(6000); ok(s.podcast && !strcmp(s.tytul, "Reklama"), "reklama"); S.tryb = "local"; czekaj(6000); ok(!strcmp(s.tytul, "Plik z dysku") && !s.album.id[0] && !s.album.okladka[0] && !s.wolnoPolubic, "plik z dysku bez okladki");
  S.tryb = "track"; czekaj(6000); S.tryb = "null"; czekaj(6000); ok(s.jestUtwor && !strcmp(s.utworId, "utwor0_0"), "puste item: zostaje poprzedni utwor"); S.urzadzenie = false; czekaj(6000); ok(s.jestUtwor && !s.gra && bl(Blad::BRAK), "204: ostatni utwor, pauza, bez bledu");
  int p0 = S.ile("GET /v1/me/player?"); czekaj(90000); ok(w1(S.ile("GET /v1/me/player?") - p0, 2, 4), "nic nie gra: co 30 s");
}
static void limit() {
  nowy(); czekaj(1500); for (int i = 0; i < 700; i++) { cmd(i % 3 ? CommandType::NEXT_TRACK : i % 2 ? CommandType::TOGGLE_PLAY_PAUSE : CommandType::SET_REPEAT, i % 3); if (i % 50 == 0) cmd(CommandType::FETCH_DEVICES); czekaj(200); }
  uint32_t t = wirt(); int M = S.maksWMinucie(false); ok(M <= 30 && M >= 28, "700 stukniec w 140 s: najwyzej " + std::to_string(M) + " zapytan w dowolnej minucie"); ok(S.maksPolaczen == 1, "nigdy wiecej niz jedno polaczenie");
  czekaj(8000); uint32_t t2 = wirt(); czekaj(60000); ok(S.ile("POST", t2) == 0 && S.ile("PUT", t2) == 0, "po stukaniu nie ma zaleglych polecen"); (void)t;
}
static void seria() {
  nowy(); czekaj(2000); for (int i = 1; i <= 25; i++) { cmd(CommandType::SET_REPEAT, i % 3); czekaj(40); } czekaj(2500); int n = S.ile("PUT"); ok(n <= 4 && S.powt == "context" && w->stan().powtarzanie == Powtarzanie::ALBUM, "25 stukniec w petle w 1 s: " + std::to_string(n) + " zapytania, zostaje ostatni wybor");
}
static void blokada() {          // tylko w wersji z -DTEST_PROBA=1
  nowy(); czekaj(2000); cmd(CommandType::TOGGLE_PLAY_PAUSE); czekaj(1000); cmd(CommandType::NEXT_TRACK); czekaj(1000); cmd(CommandType::PREV_TRACK); czekaj(1000); cmd(CommandType::SEEK_ZERO); czekaj(1000); cmd(CommandType::SET_REPEAT, 1); czekaj(1000); cmd(CommandType::SET_LIKED, 1); czekaj(1000); cmd(CommandType::SET_LIKED, 0); czekaj(1000);
  cmd(CommandType::PLAY_ALBUM, 0, "album3"); czekaj(1000); cmd(CommandType::PLAY_ALBUM_TRACK, 0, "album3", "utwor3_1"); czekaj(1000); cmd(CommandType::TRANSFER_DEVICE, 0, "d1"); czekaj(1000); cmd(CommandType::SET_VOLUME, 30); czekaj(1000); cmd(CommandType::FETCH_RECENT); czekaj(2000);
  ok(S.ile("PUT ") == 0 && S.ile("DELETE ") == 0 && S.ile("POST /v1") == 0 && S.ile("POST /api/token") == 1, "tryb tylko do odczytu: zadne polecenie nie dotarlo do serwera"); ok(S.ile("recently") == 1 && w->stan().gra && bl(Blad::BRAK), "  odczyt dziala dalej");
}
static void cisza() {
  auto test = [](const char *ra, uint32_t od, uint32_t doo, const char *n) { nowy(); czekaj(1500); S.awaria(Aw::STATUS, 1, 429, ra, "", "/me/player?"); while (!S.awarie[0].ile == 0 || S.awarie[0].ile) czekaj(200); uint32_t t = S.z.back().ms; czekaj(300); bool b = bl(Blad::ZA_DUZO_ZAPYTAN);
    for (int i = 0; i < 20; i++) { cmd(CommandType::NEXT_TRACK); cmd(CommandType::FETCH_DEVICES); czekaj(od / 25); } int w0 = S.ile("", t + 1); while (S.ile("", t + 1) == 0 && wirt() - t < doo) czekaj(50); uint32_t po = S.ile("", t + 1) ? 0 : 1; { std::lock_guard<std::recursive_mutex> g(S.m); for (auto &x : S.z) if (x.ms > t && !po) po = x.ms - t; }
    ok(b && w0 == 0 && w1(po, od, doo), std::string("429 ") + n + ": pasek i cisza " + std::to_string(po / 1000.0).substr(0, 5) + " s mimo stukania"); czekaj(1500); ok(bl(Blad::BRAK) && S.ile("POST /v1") == 0, "  potem wraca samo, bez zaleglych polecen"); };
  test("10", 11000, 12000, "Retry-After 10"); test("", 61000, 62500, "bez Retry-After"); test("Wed, 21 Oct 2026 07:28:00 GMT", 61000, 62500, "z data zamiast liczby");
  nowy(); czekaj(1500); S.awaria(Aw::STATUS, 1, 429, "99999999999", "", "/me/player?"); czekaj(6000); int n = S.ile(); czekaj(300000); ok(S.ile() == n && bl(Blad::ZA_DUZO_ZAPYTAN) && w->ciszaSekund() > 600000, "ogromny Retry-After: 5 minut bez zapytania"); uint32_t b = pc->blok; nowy("udawany-refresh-0", b); czekaj(60000); ok(S.ile() == 0 && b, "cisza przetrwala restart");
  nowy("udawany-refresh-0", 1797975000 + wirt() / 1000 + 20); czekaj(17000); n = S.ile(); czekaj(6000); ok(n == 0 && S.ile() > 0, "po restarcie czeka tylko reszte ciszy");
}
static void awarie5xx() {
  nowy(); czekaj(1500); S.awaria(Aw::STATUS, 6, 503); czekaj(6000); uint32_t t = 0; std::vector<uint32_t> r; czekaj(85000); { std::lock_guard<std::recursive_mutex> g(S.m); size_t i = 0; while (i < S.z.size() && S.z[i].ms < 1) i++; for (size_t k = 3; k < S.z.size() && r.size() < 5; k++) r.push_back((S.z[k].ms - S.z[k - 1].ms) / 100); } (void)t;
  std::string o; for (auto x : r) o += std::to_string(x / 10) + "." + std::to_string(x % 10) + " "; bool ciag = false; for (size_t i = 0; i + 3 < r.size(); i++) if (w1(r[i], 10, 13) && w1(r[i + 1], 20, 23) && w1(r[i + 2], 50, 54) && w1(r[i + 3], 300, 308)) ciag = true; ok(ciag, "503: odstepy " + o + "s (1, 2, 5, potem 30)"); czekaj(35000); ok(bl(Blad::BRAK), "503: samo wraca");
  nowy(); czekaj(1500); S.awaria(Aw::CISZA, 1, 0, "", "", "/next"); cmd(CommandType::NEXT_TRACK); czekaj(8500); ok(bl(Blad::SPOTIFY_CHWILOWY), "brak odpowiedzi: pasek"); czekaj(8000); ok(S.ile("/next") == 1 && bl(Blad::BRAK), "nastepny bez odpowiedzi nie jest powtarzany");
  nowy(); czekaj(1500); S.awaria(Aw::STATUS, 2, 502, "", "", "/pause"); cmd(CommandType::TOGGLE_PLAY_PAUSE); czekaj(6000); ok(S.ile("/pause") == 3 && !S.gra, "pauza po 502 powtorzona i doszla");
  nowy(); czekaj(1500); S.awaria(Aw::ZEPSUTY, 1, 0, "", "", "/me/player?"); czekaj(5500); ok(bl(Blad::SPOTIFY_CHWILOWY) || S.awarie[0].ile == 0, "zepsuty JSON zauwazony"); czekaj(4000); ok(bl(Blad::BRAK) && !strcmp(w->stan().utworId, "utwor0_0"), "zepsuty JSON nie psuje stanu");
  nowy(); czekaj(1500); S.awaria(Aw::POLOWA, 1, 0, "", "", "/me/player?"); S.awaria(Aw::ZERWANE, 2, 0, "", "", "/me/player?"); czekaj(20000); ok(bl(Blad::BRAK) && w->stan().jestUtwor, "zerwane polaczenia: samo wraca"); ok(S.maksWMinucie(false) <= 30, "  bez lawiny: " + std::to_string(S.maksWMinucie(false)) + " na minute");
}
static void logowanie() {
  nowy(); czekaj(1500); int t = S.ile("/api/token"); { std::lock_guard<std::recursive_mutex> g(S.m); S.wazny = "Bearer inny"; } czekaj(6000); ok(S.ile("/api/token") == t + 1 && bl(Blad::BRAK), "401: jedno odswiezenie i dziala dalej"); ok(pc->token == "udawany-refresh-2", "  drugi refresh token zapisany");
  nowy(); czekaj(1500); S.awaria(Aw::STATUS, 100, 401, "", "{\"error\":{\"status\":401,\"message\":\"x\"}}", "/v1/"); t = S.ile("/api/token"); czekaj(6000); int n = S.ile(); ok(bl(Blad::TOKEN) && S.ile("/api/token") == t + 1, "stale 401: ekran logowania po jednym odswiezeniu"); czekaj(120000); ok(S.ile() == n, "  i dalej cisza");
  nowy(); S.zlyGrant = true; czekaj(1500); ok(bl(Blad::TOKEN) && !strcmp(w->kodBledu(), "invalid_grant"), "invalid_grant: ekran logowania"); n = S.ile(); czekaj(120000); ok(S.ile() == n && n == 1, "  jedno zapytanie i cisza"); S.zlyGrant = false; pc->token = "nowy-od-osoby"; w->nowyToken(); czekaj(1500); ok(bl(Blad::BRAK) && w->stan().jestUtwor, "  nowy token: dziala bez restartu"); { std::lock_guard<std::recursive_mutex> g(S.m); ok(S.z[n].cialo.find("nowy-od-osoby") != std::string::npos && S.z[n].cialo.find("client_id=klient") != std::string::npos, "  wyslany nowy token i Client ID"); }
  nowy(); czekaj(1500); { std::lock_guard<std::recursive_mutex> g(S.m); S.wazny = "Bearer inny"; } brakPamieci = true; czekaj(12000); ok(!brakPamieci && bl(Blad::BRAK) && w->stan().jestUtwor && S.ile("/api/token") == 2, "brak pamieci przy odswiezaniu: samo wraca, bez awarii");
  nowy(""); czekaj(60000); ok(bl(Blad::BRAK_TOKENA) && S.ile() == 0, "bez tokena: zadnego zapytania");
}
static void odmowy() {
  nowy(); S.urzadzenie = false; czekaj(1500); cmd(CommandType::PLAY_ALBUM_TRACK, 0, "album4", "utwor4_2"); czekaj(800); ok(bl(Blad::BRAK_URZADZENIA), "404: brak urzadzenia"); czekaj(5000); ok(bl(Blad::BRAK_URZADZENIA) && S.ile("PUT /v1/me/player/play") == 1, "  ekran zostaje, polecenie nie jest powtarzane");
  cmd(CommandType::FETCH_DEVICES); czekaj(1000); cmd(CommandType::TRANSFER_DEVICE, 0, "d1"); czekaj(2500); ok(S.ile("play?device_id=d1") == 1 && S.album == 4 && S.utwor == 2 && bl(Blad::BRAK), "  po wyborze urzadzenia gra to, co wybrano"); cmd(CommandType::TRANSFER_DEVICE, 0, "d0"); czekaj(1500); { std::lock_guard<std::recursive_mutex> g(S.m); bool j = false; for (auto &x : S.z) j |= x.metoda == "PUT" && x.sciezka == "/v1/me/player" && x.cialo == "{\"device_ids\":[\"d0\"]}"; ok(j, "zwykla zmiana urzadzenia"); }
  S.awaria(Aw::STATUS, 1, 403, "", "{\"error\":{\"status\":403,\"message\":\"Player command failed: Premium required\",\"reason\":\"PREMIUM_REQUIRED\"}}", "/pause"); cmd(CommandType::TOGGLE_PLAY_PAUSE); czekaj(1500); ok(bl(Blad::BRAK_PREMIUM), "403 Premium"); cmd(CommandType::RETRY); czekaj(1000); ok(bl(Blad::BRAK), "  Sprobuj ponownie");
  S.awaria(Aw::STATUS, 1, 403, "", "{\"error\":{\"status\":403,\"message\":\"Restriction violated\",\"reason\":\"UNKNOWN\"}}", "/pause"); cmd(CommandType::TOGGLE_PLAY_PAUSE); czekaj(1500); ok(bl(Blad::BRAK) && w->stan().gra, "403 bez Premium w tresci: wraca prawdziwy stan");
}
// glosnosc: ten sam kontroler, ktorego uzywa suwak
static Glosnosc *G;
static void gczekaj(uint32_t t, std::function<void()> f = nullptr, uint32_t co = 50) { uint32_t k = wirt() + t, n = wirt(); while ((int32_t)(k - wirt()) > 0) { w->tick(0); G->tick(wirt()); if (f && (int32_t)(wirt() - n) >= 0) { f(); n += co; } usleep(300); } w->tick(0); }
static void gnowy() { nowy(); delete G; G = new Glosnosc(*w); { std::lock_guard<std::recursive_mutex> g(S.m); S.glosnosc = 45; S.moze = 1; S.urz = "d0"; } gczekaj(2000); }
static std::vector<std::pair<uint32_t, int>> gl(uint32_t od = 0) { std::lock_guard<std::recursive_mutex> g(S.m); std::vector<std::pair<uint32_t, int>> r; for (auto &x : S.z) if (x.ms >= od && x.sciezka.find("/volume") != std::string::npos) r.push_back({x.ms, atoi(S.param(x.sciezka, "volume_percent").c_str())}); return r; }
static void glosnosc() {
  gnowy(); auto &s = w->stan(); ok(s.glosnosc == 45 && s.wolnoGlosnosc && s.urzadzenie && G->poziom() == 45, "poziom odczytany"); ok(gl().empty(), "  samo patrzenie nic nie wysyla");
  uint32_t t = wirt(); G->ustaw(60); ok(G->poziom() == 60, "nowy poziom widoczny od razu"); gczekaj(1500); auto z = gl(t); ok(z.size() == 1 && z[0].second == 60 && z[0].first - t < 300 && S.glosnosc == 60, "jedno stukniecie: jedno polecenie"); ok(S.ile("PUT /v1/me/player/volume?volume_percent=60") == 1, "  adres zgodny z dokumentacja");
  // przeciaganie 3 s
  t = wirt(); int v = 80; gczekaj(3000, [&] { G->ustaw(v = v > 5 ? v - 1 : v); }); uint32_t kon = wirt(); gczekaj(2500); z = gl(t); uint32_t naj = 99999; for (size_t i = 1; i + 1 < z.size(); i++) naj = std::min(naj, z[i].first - z[i - 1].first); printf("     3 s przeciagania: %zu polecen, najkrotszy odstep %u ms, koncowa %d po %d ms\n", z.size(), naj, z.back().second, (int)(z.back().first - kon)); ok(z.size() <= 6 && z.size() >= 4 && naj >= 600, "przeciaganie: nie czesciej niz co 700 ms"); ok(z.back().second == v && S.glosnosc == v && (int)(z.back().first - kon) < 800, "  wartosc koncowa wyslana po zatrzymaniu"); bool mal = true; for (size_t i = 1; i < z.size(); i++) mal = mal && z[i].second <= z[i - 1].second; ok(mal, "  bez kolejki starych wartosci");
  // odpytanie w trakcie: serwer dlugo oddaje stara wartosc
  gnowy(); { bool skok = false; int p0 = S.ile("GET /v1/me/player?"); v = 45; gczekaj(9000, [&] { G->ustaw(v = v < 95 ? v + 1 : 45); }); skok = false; gczekaj(400); { std::lock_guard<std::recursive_mutex> g(S.m); S.glosnosc = 45; } int cel = G->poziom(); cmd(CommandType::SET_REPEAT, 1); gczekaj(2300, [&] { skok = skok || G->poziom() != cel; }, 1); int p = S.ile("GET /v1/me/player?") - p0; ok(p >= 3 && !skok, "odpytania w trakcie i zaraz po (" + std::to_string(p) + ") nie cofaja suwaka"); gczekaj(9000); ok(G->poziom() == 45, "  a po 3 s liczy sie znowu to, co mowi Spotify"); }
  gnowy(); { std::lock_guard<std::recursive_mutex> g(S.m); S.glosnosc = 80; } gczekaj(6500); ok(G->poziom() == 80, "zmiana z telefonu widoczna"); ok(gl().empty(), "  bez wysylania czegokolwiek");
  // pierwszenstwo
  gnowy(); { v = 45; int k = 0; gczekaj(2000, [&] { G->ustaw(v = v < 95 ? v + 1 : 45); if (++k == 20) cmd(CommandType::NEXT_TRACK); if (k == 30) cmd(CommandType::TOGGLE_PLAY_PAUSE); }); gczekaj(3000); ok(S.ile("POST /v1/me/player/next") == 1 && S.ile("/pause") == 1 && S.glosnosc == v, "stukniecia w trakcie przeciagania dochodza"); }
  gnowy(); v = 45; t = wirt(); gczekaj(90000, [&] { G->ustaw(v = v < 95 ? v + 1 : 45); }); { int n = (int)gl(t).size(), p = S.ile("GET /v1/me/player?", t); uint32_t t1 = wirt(); cmd(CommandType::NEXT_TRACK); gczekaj(700, [&] { G->ustaw(v = v < 95 ? v + 1 : 45); }); ok(S.ile("POST /v1/me/player/next", t1) == 1, "90 s przeciagania: nastepny dziala od razu"); gczekaj(1500); printf("     zmian glosnosci %d, odpytan %d, najwiecej na minute %d\n", n, p, S.maksWMinucie(false)); ok(p >= 13 && S.maksWMinucie(false) <= 26, "  odpytywanie idzie dalej, zapas na dotkniecia zostaje"); gczekaj(20000); ok(S.glosnosc == v && G->poziom() == v, "  koncowa i tak dochodzi"); }
  gnowy(); t = wirt(); v = 0; gczekaj(90000, [&] { G->ustaw(v = (v + 5) % 100); }, 1000); { int p = S.ile("GET /v1/me/player?", t); gczekaj(25000); printf("     osobne stukniecia co 1 s przez 90 s: glosnosc %zu, odpytan %d, najwiecej %d\n", gl(t).size(), p, S.maksWMinucie(false)); ok(p >= 9 && S.maksWMinucie(false) <= 27 && S.glosnosc == v, "stukanie co 1 s: odpytywanie nie staje, koncowa dochodzi"); }
  // null, zablokowane, brak urzadzenia
  gnowy(); S.glosnosc = -1; gczekaj(6500); ok(G->stan() == Glosnosc::Stan::NIEZNANA && G->poziom() == -1 && !G->ustaw(30) && !G->zmien(1), "null: nieznana, nie da sie zmienic"); S.glosnosc = 33; gczekaj(6000); ok(G->poziom() == 33, "  potem sama wraca");
  S.moze = 0; gczekaj(6500); ok(G->stan() == Glosnosc::Stan::NIE_POZWALA && !G->ustaw(50) && gl().empty(), "supports_volume false: zadnego zapytania"); S.moze = 1; gczekaj(6000); ok(G->stan() == Glosnosc::Stan::DZIALA, "  wraca, gdy urzadzenie juz pozwala"); S.urzadzenie = false; gczekaj(9500); ok(G->stan() == Glosnosc::Stan::BRAK_URZADZENIA && !G->widoczna() && !G->ustaw(50) && gl().empty(), "204 dwa razy: brak urzadzenia, ikony nie ma"); S.urzadzenie = true; gczekaj(31000); ok(G->widoczna(), "  wraca sama");
  gnowy(); { bool mruga = false; int p0 = S.ile("GET /v1/me/player?"); S.urzadzenie = false; while (S.ile("GET /v1/me/player?") == p0) gczekaj(100, [&] { mruga = mruga || !G->widoczna(); }); S.urzadzenie = true; gczekaj(8000, [&] { mruga = mruga || !G->widoczna(); }); ok(!mruga && G->poziom() == 45, "jedna odpowiedz bez urzadzenia: ikona nie mruga"); S.awaria(Aw::STATUS, 1, 502, "", "", "/v1/me/player?"); gczekaj(12000, [&] { mruga = mruga || !G->widoczna(); }); ok(!mruga, "  jedno nieudane odpytanie tez nie"); }
  gnowy(); S.urzadzenie = false; G->ustaw(70); gczekaj(1500); ok(gl().size() == 1 && G->stan() == Glosnosc::Stan::BRAK_URZADZENIA && bl(Blad::BRAK), "404: ikony nie ma, bez ekranu bledu");
  // 403
  gnowy(); t = G->odmowy(); S.awaria(Aw::STATUS, 1, 403, "", "{\"error\":{\"status\":403,\"message\":\"Player command failed: Cannot control device volume\",\"reason\":\"VOLUME_CONTROL_DISALLOW\"}}", "/volume"); G->ustaw(90); gczekaj(1500); ok(gl().size() == 1 && G->odmowy() == t + 1 && s.glosnosc == 45 && G->stan() == Glosnosc::Stan::NIE_POZWALA && bl(Blad::BRAK), "403: prawdziwy poziom wraca, jedna odmowa"); gczekaj(150000); ok(!G->ustaw(50) && !G->widoczna() && gl().size() == 1, "  po 2,5 minuty dalej nie probuje, ikony nie ma"); S.urzadzenie = false; gczekaj(9500); S.urzadzenie = true; gczekaj(31000); ok(!G->widoczna(), "  przerwa bez urzadzenia tego nie zmienia"); S.urz = "d7"; gczekaj(6500); ok(G->widoczna() && G->ustaw(50), "  na innym urzadzeniu dziala");
  gnowy(); S.awaria(Aw::STATUS, 1, 403, "", "{\"error\":{\"status\":403,\"message\":\"Premium required\",\"reason\":\"PREMIUM_REQUIRED\"}}", "/volume"); G->ustaw(90); gczekaj(1000); ok(bl(Blad::BRAK_PREMIUM), "403 Premium: ekran jak zawsze");
  // 429
  gnowy(); S.awaria(Aw::STATUS, 1, 429, "20", "", "/volume"); t = wirt(); v = 45; gczekaj(15000, [&] { G->ustaw(v = v < 95 ? v + 1 : 45); }); ok(S.ile("", t) <= 3 && gl(t).size() == 1 && bl(Blad::ZA_DUZO_ZAPYTAN) && G->poziom() == 45 && G->stan() == Glosnosc::Stan::PRZERWA, "429: cisza mimo przeciagania, poziom prawdziwy"); gczekaj(10000); ok(bl(Blad::BRAK) && gl(t).size() == 1 && S.glosnosc == 45, "  po przerwie nic zaleglego nie idzie"); ok(G->ustaw(50), "  i znowu dziala");
  // 502, brak odpowiedzi
  gnowy(); S.awaria(Aw::STATUS, 2, 502, "", "", "/volume"); G->ustaw(20); gczekaj(6500); ok(S.glosnosc == 20 && gl().size() == 3 && G->poziom() == 20, "502: powtorzone i doszlo"); gnowy(); S.awaria(Aw::STATUS, 99, 502, "", "", "/volume"); G->ustaw(20); gczekaj(20000); ok(G->poziom() == 45, "  stale 502: wraca prawdziwy poziom, prob " + std::to_string(gl().size()));
  // zmiana urzadzenia
  gnowy(); G->ustaw(90); G->tick(wirt()); { std::lock_guard<std::recursive_mutex> g(S.m); S.urz = "d9"; S.glosnosc = 25; } gczekaj(6500); { int x = G->poziom(); ok(x == 25 || x == 90, "zmiana urzadzenia z telefonu: poziom z serwera " + std::to_string(x)); ok(x == S.glosnosc, "  zgodny"); }
  gnowy(); { std::lock_guard<std::recursive_mutex> g(S.m); S.urz = "d1"; S.glosnosc = 20; } cmd(CommandType::TRANSFER_DEVICE, 0, "d1"); w->tick(0); ok(G->poziom() == -1 && !G->zmien(1), "wybor urzadzenia: stary poziom od razu niewazny"); gczekaj(2500); ok(G->poziom() == 20 && gl().empty(), "  po chwili poziom nowego, nic nie wyslane");
  gnowy(); w->ustawSiec(false); G->ustaw(30); gczekaj(61000); w->ustawSiec(true); gczekaj(3000); ok(gl().empty() && G->poziom() == 45, "bez sieci ponad minute: zmiana przepada, poziom prawdziwy");
}
static void pogoda() {
  nowy(); czekaj(3000); Pogoda p; ok(S.ile("/v1/forecast") == 0 && !w->pogoda(p), "pogoda: bez zegara zadnego zapytania"); w->zegarWidoczny(true); czekaj(8000); ok(w->pogoda(p) && p.kod == 73 && p.temp == -3 && p.chmury == 88 && p.wiatr == 12, "pogoda odczytana"); ok(S.ile("latitude=52.13&longitude=19.00&") == 1, "  polozenie zaokraglone do 0,01");
  int a0 = S.ile("GET /v1/me/player?"); czekaj(60000); int a = S.ile("GET /v1/me/player?") - a0; ok(w1(a, 9, 13) && w->naMinute() <= 15, "  odpytywanie Spotify bez zmian: " + std::to_string(a) + " na minute"); ok(S.maksPolaczen == 1, "  nadal jedno polaczenie");
  S.gra = false; S.awaria(Aw::STATUS, 100, 429, "3600", "", "/v1/forecast"); czekaj(1000000); ok(S.ile("/v1/forecast") == 1, "  przez 17 minut bez nowego zapytania"); czekaj(190000); ok(S.ile("/v1/forecast") == 2, "  po 20 minutach nowe");
  int n = S.ile("/v1/me/player?"); czekaj(60000); ok(S.ile("/v1/me/player?") > n && bl(Blad::BRAK) && w->pogoda(p), "429 z pogody nie zatrzymuje Spotify, zostaje ostatnia pogoda"); w->noweMiejsce(); czekaj(25000); ok(!w->pogoda(p), "  nowe miejsce kasuje stara pogode");
  nowy(""); w->zegarWidoczny(true); czekaj(3000); ok(w->pogoda(p) && S.ile("/v1/me") == 0, "pogoda dziala tez bez tokena");
}
static void wifi() {
  nowy(); czekaj(1500); w->ustawSiec(false); czekaj(500); int n = S.ile(); czekaj(60000); ok(S.ile() == n && S.polaczen == 0, "bez Wi-Fi zadnych prob"); w->ustawSiec(true); czekaj(1500); ok(S.ile() > n && bl(Blad::BRAK), "Wi-Fi wrocilo");
  pc->siecPadla = true; pc->zamknij(); uint32_t t = wirt(); czekaj(60000); ok(bl(Blad::SPOTIFY_CHWILOWY) && S.ile("", t + 50) == 0, "Wi-Fi jest, internetu brak: pasek"); pc->siecPadla = false; czekaj(32000); ok(bl(Blad::BRAK), "  wraca samo");
}
static void okladki(const std::string &kat) {
  nowy(); czekaj(1500); LGFX_Sprite e; e.setColorDepth(16); e.createSprite(480, 320); e.setSwapBytes(true); auto rys = [&] { e.fillScreen(0); w->rysujOkladke(e, 10, 10, 200, w->stan().album.okladka); for (int i = 0; i < 6; i++) { char u[60]; snprintf(u, 60, "https://i.scdn.co/image/64_%d", i); w->rysujOkladke(e, 230 + (i % 3) * 80, 10 + (i / 3) * 80, 66, u); } };
  rys(); ok(e.readPixel(100, 100) == 0, "przed pobraniem pusto"); czekaj(4000); rys(); int n = S.ile("GET /image/"); ok(n == 7 && w->wersjaOkladek() == 7, "7 okladek, po jednym zapytaniu"); rys(); czekaj(5000); ok(S.ile("GET /image/") == n, "ponowne rysowanie nic nie pobiera"); auto c = e.readPixelRGB(20, 20); ok(c.r > 180 && c.g < 90 && c.b < 90, "kolory okladki: czerwony rog"); uint32_t k = w->kolorOkladki(w->stan().album.okladka); printf("      kolor tla %06X\n", k);
  FILE *f = fopen((kat + "/okladki.ppm").c_str(), "wb"); fprintf(f, "P6 480 320 255\n"); for (int y = 0; y < 320; y++) for (int x = 0; x < 480; x++) { auto q = e.readPixelRGB(x, y); fputc(q.r, f); fputc(q.g, f); fputc(q.b, f); } fclose(f);
  uint8_t *d; (void)d; w->rysujOkladke(e, 0, 0, 200, "https://zly.example.com/image/1"); czekaj(3000); w->rysujOkladke(e, 0, 0, 200, "http://i.scdn.co/a"); czekaj(3000); ok(S.ile("GET /image/") == n && S.ile("GET /a") == 0, "obce adresy odrzucone");
}
int main(int, char **v) {
  std::string co = v[1], kat = v[2]; signal(SIGPIPE, SIG_IGN); gadaj = getenv("GADAJ"); rysowanieStart(); S.zegar = wirt; S.jpg300 = S.plik(kat + "/300.jpg"); S.jpg64 = S.plik(kat + "/64.jpg");
  int l = socket(AF_INET, SOCK_STREAM, 0); sockaddr_in a{}; a.sin_family = AF_INET; a.sin_addr.s_addr = htonl(INADDR_LOOPBACK); bind(l, (sockaddr *)&a, sizeof a); listen(l, 8); socklen_t n = sizeof a; getsockname(l, (sockaddr *)&a, &n); port = ntohs(a.sin_port);
  std::thread([l] { for (;;) { int f = accept(l, nullptr, nullptr); if (f >= 0) std::thread([f] { S.obsluz(f); }).detach(); } }).detach();
  std::map<std::string, std::function<void()>> T = {{"podstawy", podstawy}, {"listy", listy}, {"rodzaje", rodzaje}, {"limit", limit}, {"seria", seria}, {"blokada", blokada}, {"cisza", cisza}, {"5xx", awarie5xx}, {"logowanie", logowanie}, {"odmowy", odmowy}, {"glosnosc", glosnosc}, {"wifi", wifi}, {"pogoda", pogoda}, {"okladki", [&] { okladki(kat); }}};
  T[co](); if (S.maksWMinucie(false) > 30) ok(false, "limit 30 przekroczony"); printf("%s: %d sprawdzen, zle %d\n", co.c_str(), razem, zle); fflush(stdout); _exit(zle != 0);
}
