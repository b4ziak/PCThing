// Test na komputerze: ten sam kod ekranow, udawana plytka, wirtualny czas. Zapisuje obrazy PPM i sprawdza zasady.
#include <LovyanGFX.hpp>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <vector>
#include "DisplayManager.h"
#include "TabelaUstawien.h"
void setup() {} void loop() {}

struct Plytka : Platforma {
  int zapalen = 0; int jasnosc = -1, zapisyUst = 0, zapisyAlb = 0; StanWifi w = StanWifi::POLACZONE; uint32_t baza = 1797975000, ms = 0; Ustawienia ust{};
  bool spi = false, zla = false, poBudzeniu = false; int spania = 0; void panelSpij() override; void panelBudz() override; void swieci();
  void podswietlenie(int p) override { if (p) swieci(); if (p && jasnosc == 0) zapalen++; jasnosc = p; }
  void zapiszUstawienia(const Ustawienia &u) override { ust = u; zapisyUst++; }
  void zapiszAlbumy(const AlbumSummary *, int) override { zapisyAlb++; }
  uint32_t sekundy() override { return baza ? baza + ms / 1000 : 0; }
  StanWifi wifi() override { return w; }
  const char *wifiHaslo() override { return "12345678"; }
  void wifiKonfiguruj() override { w = StanWifi::KONFIGURACJA; }
  void wifiAnuluj() override { w = StanWifi::POLACZONE; }
  void wifiPonow() override { w = StanWifi::POLACZONE; }
  StanSetup su = StanSetup::ZAMKNIETY;
  void setupOtworz() override { su = StanSetup::OTWARTY; }
  void setupZamknij() override { su = StanSetup::ZAMKNIETY; }
  StanSetup setupStan() override { return su; }
  const char *setupKod() override { return su == StanSetup::OTWARTY ? "123456" : ""; }
  Miejsce miejsce() override { return {"", 52, 19}; }
  const char *setupAdres() override { return "192.168.0.10"; }
};
static LGFX_Sprite ek; static Plytka pl; struct Zrodlo : FakeSpotify { bool gotowa = true; bool okladkaGotowa(const char *) override { return gotowa; } bool widac = false; void zegarWidoczny(bool t) override { widac = t; } };
static Zrodlo sp; static DisplayManager *ui; static std::string kat; static int zle = 0, razem = 0;
void Plytka::panelSpij() { if (jasnosc || spi) zla = true; ek.fillScreen(0); spi = true; spania++; }
void Plytka::panelBudz() { if (!spi || jasnosc) zla = true; spi = false; poBudzeniu = true; }
void Plytka::swieci() { if (spi) zla = true; if (poBudzeniu) { poBudzeniu = false; int n = 0; for (int y = 4; y < 320; y += 8) for (int x = 4; x < 480; x += 8) n += ek.readPixel(x, y) != 0; if (n < 1500) zla = true; } }      // swiatlo dopiero, gdy caly nowy obraz jest gotowy
static void zapisz(const char *n) {
  FILE *f = fopen((kat + "/" + n + ".ppm").c_str(), "wb"); fprintf(f, "P6 480 320 255\n");
  for (int y = 0; y < 320; y++) for (int x = 0; x < 480; x++) { auto c = ek.readPixelRGB(x, y); fputc(c.r, f); fputc(c.g, f); fputc(c.b, f); }
  fclose(f);
}
static void czekaj(uint32_t t) { for (uint32_t k = pl.ms + t; pl.ms < k;) { pl.ms += 20; ui->tick(pl.ms); } }
static void tap(int x, int y) { ui->gest(Gest::DOTKNIECIE, x, y); czekaj(60); ui->gest(Gest::PUSZCZENIE, x, y); czekaj(40); }
static void ok(bool w, const char *n) { razem++; if (!w) zle++; printf("%s %s\n", w ? "OK  " : "ZLE ", n); }
static void wybierz(int i) { tap(390, 28); tap(i % 2 ? 300 : 60, 90 + i / 2 * 80); }      // kafelek nr i, gdy jest jedna strona
static void przelacz() { wybierz(pl.ust.widok ? 0 : 1); }
static void krotki(int n) { SpotifyCommand k{}; k.typ = CommandType::PLAY_ALBUM_TRACK; KOPIUJ(k.id, "alb3"); snprintf(k.id2, sizeof k.id2, "t3_%d", n); sp.send(k); }      // krotki tytul: przewijanie dlugiego nie jest zmiana miejsca
#define E(x) (ui->aktualny() == Ekran::x)

int main(int, char **v) {
  kat = v[1]; setenv("TZ", STREFA, 1); tzset();
  ek.setColorDepth(16); ek.createSprite(480, 320); if (!rysowanieStart()) return 2;
  DisplayManager u(ek, sp, pl); ui = &u; u.test = &sp;
  pl.w = StanWifi::LACZENIE; u.start(0, {80, 0}, nullptr, 0); zapisz("00_start"); czekaj(1500); ok(E(START), "czeka na Wi-Fi");
  pl.w = StanWifi::POLACZONE; czekaj(1200); ok(E(ODTWARZANIE), "po polaczeniu odtwarzanie"); ok(pl.jasnosc == 80, "jasnosc 80");
  zapisz("01_okladka"); ok(pl.zapisyAlb == 1, "albumy zapisane raz");
  czekaj(5000); ok(sp.stan().postepMs > 5000, "postep plynie");
  tap(146, 252); ok(sp.stan().postepMs < 200 && !strcmp(sp.stan().utworId, "t0_0"), "Poprzedni po 3 s: od poczatku");
  tap(334, 252); tap(334, 252); ok(!strcmp(sp.stan().utworId, "t0_2"), "Nastepny x2"); czekaj(5000); zapisz("02_dlugi_tytul");
  tap(334, 252); tap(146, 252); ok(!strcmp(sp.stan().utworId, "t0_2"), "Poprzedni przed 3 s: poprzedni utwor");
  bool l = sp.stan().polubiony; tap(52, 252); ok(sp.stan().polubiony != l, "polubienie");
  tap(428, 252); ok(sp.stan().powtarzanie == Powtarzanie::ALBUM, "petla album"); zapisz("03_petla_album");
  tap(428, 252); ok(sp.stan().powtarzanie == Powtarzanie::UTWOR, "petla utwor"); tap(240, 252); ok(!sp.stan().gra, "pauza"); zapisz("04_petla_utwor_pauza");
  przelacz(); ok(pl.ust.widok == 1, "widok zapamietany"); czekaj(300); zapisz("05_przyciski"); tap(330, 238); ok(sp.stan().powtarzanie == Powtarzanie::WYLACZONE, "petla wylaczona (widok 2)");
  tap(240, 134); ok(sp.stan().gra, "graj (widok 2)"); zapisz("06_przyciski_gra");
  // czesciowe odswiezanie musi dac ten sam obraz co pelne
  czekaj(700); { std::string a((char *)ek.getBuffer(), 480 * 320 * 2); u.odswiez(); ok(!memcmp(a.data(), ek.getBuffer(), a.size()), "czesciowe = pelne odswiezenie"); }
  przelacz(); tap(246, 28); ok(E(ALBUMY) && u.ileAlbumow() == 6, "6 albumow"); zapisz("07_albumy");
  tap(350, 90); ok(E(UTWORY), "otwarty album"); czekaj(600); tap(28, 24); ok(E(ALBUMY), "wstecz do albumow");
  tap(100, 170); zapisz("08_wczytywanie"); czekaj(600); zapisz("09_utwory"); tap(448, 220); tap(448, 220); tap(448, 220); zapisz("10_utwory_koniec");
  int za = pl.zapisyAlb; tap(100, 115); ok(E(ODTWARZANIE) && !strcmp(sp.stan().utworId, "t2_11"), "utwor z listy gra"); czekaj(100);
  ok(!strcmp(u.album(0).id, "alb2") && pl.zapisyAlb == za + 1, "album na poczatku listy, jeden zapis"); zapisz("11_z_listy");
  tap(246, 28); tap(100, 90); czekaj(500); tap(382, 25); ok(!strcmp(sp.stan().utworId, "t2_0"), "graj caly album");
  tap(294, 28); czekaj(600); ok(E(URZADZENIA), "urzadzenia"); zapisz("12_urzadzenia"); tap(100, 160); ok(E(ODTWARZANIE), "wybor urzadzenia");
  tap(342, 28); ok(E(JASNOSC), "jasnosc"); zapisz("13_jasnosc"); int zu = pl.zapisyUst;
  u.gest(Gest::DOTKNIECIE, 200, 140); for (int x = 200; x >= 0; x -= 10) { u.gest(Gest::RUCH, x, 140); czekaj(20); } u.gest(Gest::PUSZCZENIE, 0, 140);
  ok(pl.ust.jasnosc == 10 && pl.jasnosc == 10 && pl.zapisyUst == zu + 1, "suwak do 10%, jeden zapis"); tap(480, 140); ok(pl.jasnosc == 100, "suwak 100%");
  tap(120, 240); ok(u.zgaszony() && pl.jasnosc == 0, "wygaszenie"); czekaj(200000); ok(pl.jasnosc == 0, "zgaszony zostaje zgaszony");
  bool g = sp.stan().gra; tap(240, 252); ok(!u.zgaszony() && pl.jasnosc == 100 && sp.stan().gra == g, "pierwszy dotyk tylko budzi");
  if (sp.stan().gra) tap(240, 252); 
  tap(246, 28); czekaj(119000); ok(E(ALBUMY), "przed 2 min bez zegara"); czekaj(2000); ok(E(ZEGAR) && pl.jasnosc == 20, "po 2 min zegar 20%"); zapisz("14_zegar_teraz");
  tap(100, 90); ok(E(ALBUMY) && pl.jasnosc == 100, "wybudzenie wraca do albumow i nic nie klika");
  tap(28, 24); u.testAkcja(8); sp.testGraj(true); czekaj(60); ok(E(ODTWARZANIE), "muzyka z telefonu zamyka zegar");
  sp.testGraj(false); tap(342, 28); tap(0, 140); tap(28, 24); u.testAkcja(8); ok(pl.jasnosc == 10, "zegar nie jasniejszy niz ustawienie");
  { tap(1, 1); uint32_t dom = 60 - pl.sekundy() % 60; zapisz("15_minuta_przed"); std::string a((char *)ek.getBuffer(), 480 * 320 * 2); czekaj(dom * 1000 + 40);
    uint16_t *n = (uint16_t *)ek.getBuffer(), *o = (uint16_t *)a.data(); int w = 0, poza = 0; for (int i = 0; i < 480 * 320; i++) if (n[i] != o[i]) { int x = i % 480, y = i / 480; if (x >= 410 && x < 474 && y >= 14 && y < 42) w++; else poza++; }
    ok(w > 0 && poza == 0, "nowa minuta zmienia tylko maly zegar"); a.assign((char *)ek.getBuffer(), a.size()); u.odswiez(); ok(!memcmp(a.data(), ek.getBuffer(), a.size()), "maly zegar: czesciowe = pelne"); }
  // zgaszony recznie, muzyka z telefonu
  tap(1, 1); tap(342, 28); tap(440, 140); tap(120, 240); sp.testGraj(true); czekaj(1000); ok(u.zgaszony() && pl.jasnosc == 0, "muzyka nie wlacza zgaszonego ekranu"); tap(9, 200);
  struct { Blad b; const char *n; } B[] = {{Blad::BRAK_WIFI, "20_blad_wifi"}, {Blad::TOKEN, "21_blad_token"}, {Blad::BRAK_URZADZENIA, "22_blad_urzadzenie"}, {Blad::BRAK_PREMIUM, "23_blad_premium"}};
  for (auto &b : B) { sp.testBlad(b.b); czekaj(60); ok(E(BLAD), b.n); zapisz(b.n); if (b.b == Blad::BRAK_URZADZENIA) { tap(130, 236); czekaj(600); ok(E(URZADZENIA), "blad -> urzadzenia"); tap(100, 70); czekaj(60); } else { if (b.b == Blad::TOKEN) { tap(100, 236); ok(E(LOGOWANIE) && pl.su == StanSetup::OTWARTY, "Wpisz token otwiera strone"); zapisz("21b_logowanie"); czekaj(200000); ok(E(LOGOWANIE), "zegar nie zaslania logowania"); tap(240, 280); ok(E(BLAD) && pl.su == StanSetup::ZAMKNIETY, "Anuluj zamyka strone"); } tap(b.b == Blad::BRAK_PREMIUM ? 240 : 350, 236); czekaj(1500); } ok(E(ODTWARZANIE), "  powrot po bledzie"); }
  sp.testBlad(Blad::ZA_DUZO_ZAPYTAN); czekaj(60); ok(E(ODTWARZANIE), "drobny blad bez zmiany ekranu"); zapisz("24_pasek"); czekaj(6000); zapisz("25_po_pasku");
  sp.testBlad(Blad::BRAK_WIFI); czekaj(60); tap(130, 236); ok(E(WIFI), "Zmien siec"); zapisz("26_wifi"); tap(240, 280); czekaj(1500); ok(E(ODTWARZANIE), "anulowanie portalu");
  pl.w = StanWifi::BRAK; czekaj(60); ok(E(BLAD), "prawdziwy brak sieci"); zapisz("26b_prawdziwy_brak_wifi"); pl.w = StanWifi::POLACZONE; czekaj(60); ok(E(ODTWARZANIE), "siec wrocila");
  u.testAkcja(8); pl.w = StanWifi::BRAK; czekaj(60); ok(E(ZEGAR), "brak sieci nie zamyka zegara"); tap(1, 1); ok(E(BLAD), "blad po wybudzeniu"); pl.w = StanWifi::POLACZONE; sp.testGraj(true); czekaj(60);
  sp.testPodcast(); czekaj(60); zapisz("27_podcast"); tap(334, 252); ok(!strcmp(sp.stan().utworId, "pod0"), "podcast: nastepny zablokowany"); przelacz(); zapisz("28_podcast_przyciski"); przelacz();
  u.testEkran(); zapisz("29_test"); tap(28, 24); sp.testGraj(false);
  const uint32_t DZIEN = 1797897600; int godz[] = {3, 7, 12, 15}; for (int h : godz) { pl.baza = DZIEN + h * 3600 - pl.ms / 1000 - 1; u.testAkcja(8); char n[32]; snprintf(n, sizeof n, "30_zegar_%02d", h); zapisz(n); tap(1, 1); }
  pl.baza = 0; u.testAkcja(8); zapisz("31_zegar_bez_czasu");
  tap(1, 1); zapisz("32_bez_czasu_brak_zegara");
  // odtwarzanie bez dotyku szarzeje po 2 minutach
  pl.baza = 1797975000; sp.testBlad(Blad::BRAK); sp.testGraj(true); czekaj(60); if (!E(ODTWARZANIE)) tap(1, 1);
  for (int w = 0; w < 2; w++) {
    przelacz(); tap(334, 252); if (pl.ust.widok) tap(380, 134); tap(100, 280); { int k = 0; while (sp.stan().dlugoscMs - sp.stan().postepMs < 135000 && k++ < 8) tap(pl.ust.widok ? 380 : 334, pl.ust.widok ? 134 : 252); } std::string o0((char *)ek.getBuffer(), 480 * 320 * 2);
    czekaj(118000); ok(!u.spokojny(), "przed 2 min pelne kolory"); std::string przed((char *)ek.getBuffer(), 480 * 320 * 2); czekaj(3000); ok(u.spokojny() && E(ODTWARZANIE), "po 2 min spokojne"); zapisz(pl.ust.widok ? "34_spokojny_przyciski" : "33_spokojny_okladka");
    { uint32_t js = 0, jp = 0; uint16_t *n = (uint16_t *)ek.getBuffer(), *q = (uint16_t *)przed.data(); auto j = [](uint16_t v) { v = v >> 8 | v << 8; return (v >> 11) * 2 + (v >> 5 & 63) + (v & 31) * 2; }; int ma = 0, mb = 0; bool okl = true; for (int i = 0; i < 480 * 320; i++) { int x = i % 480, y = i / 480; if (!pl.ust.widok && x >= 16 && x < 216 && y >= 16 && y < 216) { okl = okl && n[i] == q[i]; continue; } int a = j(n[i]), b = j(q[i]); js += a; jp += b; if (a > ma) ma = a; if (b > mb) mb = b; } ok(ma < mb * 7 / 10 && js < jp && okl, "  najjasniejsze miejsce ciemniejsze o ponad 30%, okladka bez zmian"); }
    std::string a((char *)ek.getBuffer(), 480 * 320 * 2); tap(100, 280); ok(!u.spokojny(), "  dotyk przywraca kolory"); }
  // spokojny widok po 5 minutach
  for (int w = 0; w < 2; w++) {
    u.testAkcja(6); czekaj(100); if (pl.ust.widok != w) przelacz(); if (!sp.stan().gra) tap(w ? 240 : 240, w ? 134 : 252); tap(100, 290); czekaj(295000); ok(u.cichyUklad() < 0 && u.spokojny(), "przed 5 min przyciski sa"); std::string o0((char *)ek.getBuffer(), 480 * 320 * 2);
    czekaj(6000); ok(u.cichyUklad() == 0, "po 5 min spokojny widok"); int ile = w ? 4 : 2; std::string ob[4]; bool pelne = true, ruch = true;
    for (int k = 0; k < ile; k++) { char n[40]; snprintf(n, sizeof n, "%d_cichy_%s_%d", 35 + w, w ? "przyciski" : "okladka", k); zapisz(n); czekaj(700); std::string a((char *)ek.getBuffer(), 480 * 320 * 2); u.odswiez(); pelne = pelne && !memcmp(a.data(), ek.getBuffer(), a.size()); ob[k].assign((char *)ek.getBuffer(), a.size()); ruch = ruch && u.cichyUklad() == k; czekaj(300000 - 700); }
    ok(ruch && u.cichyUklad() == 0, "  uklad zmienia sie co 5 min i wraca do pierwszego"); ok(pelne, "  czesciowe = pelne odswiezenie");
    int wspolne = 0; for (int i = 0; i < 480 * 320; i++) { auto j = [](const std::string &t, int i) { uint16_t v = ((const uint16_t *)t.data())[i]; v = v >> 8 | v << 8; return (v >> 5 & 63) > 26; }; bool wsz = true; for (int k = 0; k < ile; k++) { int x = i % 480, y = i / 480; bool okl = !w && ((k ? x >= 16 && x < 216 && y >= 12 && y < 212 : x >= 264 && x < 464 && y >= 108 && y < 308)); wsz = wsz && !okl && j(ob[k], i); } wspolne += wsz; }
    printf("   jasnych pikseli wspolnych dla wszystkich ukladow: %d\n", wspolne); ok(wspolne < 60, "  nic jasnego nie stoi w miejscu");
    bool g = sp.stan().gra; char id[32]; snprintf(id, sizeof id, "%s", sp.stan().utworId); tap(240, w ? 134 : 252); ok(u.cichyUklad() < 0 && !u.spokojny() && sp.stan().gra == g && !strcmp(id, sp.stan().utworId), "  dotyk tylko przywraca pelny ekran"); tap(240, w ? 134 : 252); ok(sp.stan().gra != g, "  drugi dotyk dziala"); tap(240, w ? 134 : 252);
  }
  if (pl.ust.widok) przelacz();
  sp.testBlad(Blad::BRAK); tap(100, 290); czekaj(301000); ok(u.cichyUklad() == 0, "spokojny widok"); sp.gotowa = false; czekaj(301000); ok(u.cichyUklad() == 0, "bez okladki w pamieci uklad zostaje"); SpotifyCommand kn{}; kn.typ = CommandType::NEXT_TRACK; sp.gotowa = true; czekaj(100); ok(u.cichyUklad() == 1, "  a gdy jest, zmienia sie");
  tap(1, 290); u.testAkcja(0); sp.testBlad(Blad::BRAK); { FakeSpotify *f = &sp; (void)f; } for (int i = 0; i < 9 && sp.stan().podcast; i++) { tap(246, 28); tap(350, 90); czekaj(600); tap(100, 115); czekaj(100); }
  ok(!sp.stan().podcast && sp.stan().gra, "zwykly utwor gra"); { uint32_t k = 0; while (u.cichyUklad() < 0 && k++ < 40) czekaj(10000); int a = u.cichyUklad(); sp.send(kn); czekaj(100); ok(a >= 0 && u.cichyUklad() >= 0 && u.cichyUklad() != a, "nowy utwor zmienia uklad, przyciski nie wracaja"); }
  sp.testBlad(Blad::TOKEN); czekaj(60); ok(E(BLAD) && u.cichyUklad() < 0, "blad przerywa spokojny widok"); sp.testBlad(Blad::BRAK); czekaj(60);
  // menu ekranow
  { sp.testBlad(Blad::BRAK); sp.testGraj(true); czekaj(60); if (!E(ODTWARZANIE)) tap(1, 1); if (pl.ust.widok) przelacz(); int z = pl.zapisyUst; tap(390, 28); ok(E(WIDOKI), "ikona otwiera menu"); zapisz("40_menu"); { std::string a((char *)ek.getBuffer(), 480 * 320 * 2); czekaj(5000); ok(!memcmp(a.data(), ek.getBuffer(), a.size()), "  menu stoi spokojnie"); }
    tap(28, 24); ok(E(ODTWARZANIE) && u.idWidoku() == 0 && pl.zapisyUst == z, "  wstecz nic nie zmienia"); tap(390, 28); tap(240, 300); tap(60, 250); ok(E(WIDOKI), "  puste miejsce nic nie robi"); bool g = sp.stan().gra; tap(300, 90); ok(E(ODTWARZANIE) && u.idWidoku() == 1 && pl.ust.widok == 1 && pl.zapisyUst == z + 1 && sp.stan().gra == g, "  kafelek wybiera i zapisuje"); tap(390, 28); zapisz("41_menu_przyciski"); tap(60, 90); ok(u.idWidoku() == 0 && pl.ust.widok == 0, "  z powrotem");
    tap(390, 28); czekaj(119000); ok(E(WIDOKI), "przed 2 min menu zostaje"); czekaj(2000); ok(E(ODTWARZANIE) && u.idWidoku() == 0, "  po 2 min samo wraca");
    tap(390, 28); czekaj(90000); sp.testGraj(false); czekaj(31000); ok(E(ODTWARZANIE), "  muzyka stanela w trakcie: tez wraca"); czekaj(87000); ok(E(ODTWARZANIE), "  zegar liczy od konca muzyki"); czekaj(4000); ok(E(ZEGAR), "  i przychodzi po 2 min"); tap(1, 1); tap(390, 28); czekaj(121000); ok(E(ZEGAR), "gdy nic nie gra, z menu wchodzi zegar"); tap(300, 90); ok(E(ODTWARZANIE) && u.idWidoku() == 0, "  a po dotknieciu odtwarzanie, nie menu");
    sp.testGraj(true); czekaj(60); tap(390, 28); sp.testBlad(Blad::TOKEN); czekaj(60); ok(E(BLAD), "blad zamyka menu"); sp.testBlad(Blad::BRAK); czekaj(60);
    testWidoki = 1; tap(390, 28); zapisz("42_menu_trzy"); tap(60, 170); ok(u.idWidoku() == 200 && pl.ust.widok == 200 && testPamiec == 1, "trzeci ekran dziala i ma pamiec"); tap(100, 290); czekaj(301000); ok(u.cichyUklad() == 0, "  ma spokojny widok"); tap(1, 290); wybierz(1); ok(u.idWidoku() == 1 && testPamiec == 0, "  po zmianie oddaje pamiec");
    testWidoki = 7; tap(390, 28); zapisz("43_menu_strona1"); tap(448, 100); ok(E(WIDOKI), "strzalka w gore na 1. stronie nic nie robi"); tap(448, 220); zapisz("44_menu_strona2"); tap(448, 220); tap(300, 250); ok(E(WIDOKI), "  pusty kafelek i koniec listy nic nie robia"); tap(300, 90); ok(u.idWidoku() == 205 && testPamiec == 1, "  wybor z 2. strony"); tap(390, 28); zapisz("45_menu_od_wybranego"); tap(60, 90); ok(u.idWidoku() == 204 && testPamiec == 1, "menu otwiera sie na stronie wybranego"); tap(390, 28); tap(448, 100); tap(60, 90); ok(u.idWidoku() == 0 && testPamiec == 0, "  i mozna wrocic na 1. strone"); testWidoki = 0; }
  { struct { uint8_t zap; int jest; } M[] = {{0, 0}, {1, 1}, {77, 0}, {200, 0}, {255, 0}}; bool w = true; for (auto &m : M) { int z = pl.zapisyUst; DisplayManager n(ek, sp, pl); n.start(pl.ms, {80, m.zap}, nullptr, 0); w = w && n.idWidoku() == m.jest && pl.zapisyUst == z; } ok(w, "zapis starszej wersji 0 i 1 pasuje, nieznany numer: Okladka"); u.odswiez(); }
  // ustawienia: wygaszacz i przesuwanie, wszystkie cztery polaczenia
  { extern void gdzieNapisy(int &, int &, int &, int &); auto ustaw = [&](bool wyg, bool ruch) { tap(390, 28); tap(376, 24); if ((bool)u.ustawienia().wygaszacz != wyg) tap(430, 78); if ((bool)u.ustawienia().ruch != ruch) tap(60, 138); tap(28, 24); tap(28, 24); };
    auto obraz = [] { return std::string((char *)ek.getBuffer(), 480 * 320 * 2); };
    sp.testBlad(Blad::BRAK); sp.testGraj(true); czekaj(60); if (!E(ODTWARZANIE)) tap(1, 1); if (pl.ust.widok) przelacz();
    tap(390, 28); tap(352, 2); ok(E(USTAWIENIA), "zebatka otwiera ustawienia"); zapisz("50_ustawienia"); ok(u.ustawienia().wygaszacz && u.ustawienia().ruch, "  domyslnie oba wlaczone"); int z = pl.zapisyUst; tap(430, 78); ok(!pl.ust.wygaszacz && pl.ust.ruch && pl.zapisyUst == z + 1, "  przelacznik zapisuje od razu"); tap(60, 138); ok(!pl.ust.wygaszacz && !pl.ust.ruch && pl.zapisyUst == z + 2, "  drugi tez"); zapisz("51_ustawienia_wylaczone");
    { auto a = obraz(); u.odswiez(); ok(a == obraz(), "  czesciowe = pelne odswiezenie"); } tap(200, 290); ok(pl.zapisyUst == z + 2 && E(USTAWIENIA), "  puste miejsce nic nie robi"); { DisplayManager n(ek, sp, pl); n.start(pl.ms, pl.ust, nullptr, 0); ok(!n.ustawienia().wygaszacz && !n.ustawienia().ruch, "  start z zapisanych"); u.odswiez(); }
    tap(430, 78); tap(60, 138); ok(pl.ust.wygaszacz && pl.ust.ruch, "  z powrotem"); tap(28, 24); ok(E(WIDOKI), "  wstecz do menu ekranow"); tap(376, 24); czekaj(119000); ok(E(USTAWIENIA), "  przed 2 min zostaja"); czekaj(2000); ok(E(ODTWARZANIE), "  po 2 min wraca odtwarzanie");
    testUstawienia = 7; tap(390, 28); tap(376, 24); zapisz("52_ustawienia_strzalki"); tap(448, 220); tap(448, 220); tap(448, 220); tap(100, 78); ok(ustawienieNr(8).daj(pl.ust) == 1, "  strony i ostatni wiersz"); zapisz("53_ustawienia_ostatnia"); testUstawienia = 0; tap(28, 24); tap(28, 24);
    for (int wyg = 0; wyg < 2; wyg++) for (int ruch = 0; ruch < 2; ruch++) for (int w = 0; w < 2; w++) for (int bez = 0; bez < 2; bez++) {
      char n[80]; snprintf(n, sizeof n, "[wygaszacz %d, ruch %d, %s, %s]", wyg, ruch, w ? "Przyciski" : "Okladka", bez ? "bez utworu" : "pauza"); if (pl.ust.widok != w) przelacz(); ustaw(wyg, ruch); if (bez) sp.testBezUtworu(); else { krotki(0); sp.testGraj(false); } czekaj(60); tap(1, 290); sp.widac = false; int zap = pl.zapalen;
      if (wyg) { czekaj(121000); bool a = E(ZEGAR) && sp.widac; int x, y, c, d, x2, y2, m = 0; gdzieNapisy(x, y, c, d); int sx = x + c, sy = y + d, dol = d; for (int i = 0; i < 5; i++) { czekaj(60000); gdzieNapisy(x2, y2, c, d); m += ruch ? x2 != x || y2 != y : abs(x2 - x) > 1 || d != dol;      // gora zalezy od ksztaltu cyfr, liczy sie linia tekstu
        } a = a && (ruch ? m >= 4 : m == 0 && abs(sx - 480) <= 12 && abs(sy - 320) <= 4); if (!ruch && !w && !bez) zapisz("54_zegar_na_srodku"); czekaj(26 * 60000); ok(a && u.zgaszony(), n); tap(1, 1); }
      else { bool zeg = false; auto cz = [&](uint32_t t) { for (uint32_t i = 0; i < t; i += 1000) { czekaj(1000); zeg = zeg || (E(ZEGAR) && !u.zgaszony()) || sp.widac; } };
        cz(121000); bool a = u.spokojny(); cz(180000); a = a && u.bezPrzyciskow() && u.cichyUklad() == (ruch ? 0 : -1); auto o1 = obraz(); u.odswiez(); a = a && o1 == obraz(); if (ruch) { char p[40]; snprintf(p, sizeof p, "55_cichy_%s_%s", w ? "przyciski" : "okladka", bez ? "pusto" : "pauza"); zapisz(p); } int uk = 0; for (int i = 0; i < 3; i++) { cz(300000); uk += u.cichyUklad() > 0; } a = a && (ruch ? uk > 0 : uk == 0); cz(1801000 - 121000 - 180000 - 900000 - 6000); a = a && !u.zgaszony(); cz(8000); a = a && u.zgaszony() && pl.jasnosc == 0 && !zeg && pl.zapalen == zap;
        auto ciemny = obraz(); sp.testBlad(Blad::BRAK_WIFI); czekaj(5000); a = a && ciemny == obraz() && pl.jasnosc == 0; sp.testBlad(Blad::BRAK); czekaj(600000); a = a && ciemny == obraz();
        if (w) { tap(240, 134); a = a && !sp.stan().gra; } else { sp.testPodcast(); sp.testGraj(true); czekaj(60); } a = a && E(ODTWARZANIE) && !u.zgaszony() && pl.jasnosc > 0 && !u.bezPrzyciskow(); ok(a, n); } }
    if (pl.ust.widok) przelacz(); ustaw(false, true); sp.testPodcast(); sp.testGraj(false); czekaj(60); tap(1, 290); czekaj(100000); tap(390, 28); tap(376, 24); tap(430, 78); czekaj(100000); ok(E(USTAWIENIA), "zmiana w trakcie liczenia zaczyna od nowa"); czekaj(21000); ok(E(ZEGAR), "  i po 2 min zegar"); tap(1, 1); ustaw(false, true);
    tap(246, 28); czekaj(121000); ok(E(ODTWARZANIE), "bez wygaszacza lista tez wraca do odtwarzania"); czekaj(1690000); ok(u.zgaszony(), "  30 min liczy od dotyku, nie od powrotu"); tap(1, 1); ustaw(true, true); }
  // wylaczone przesuwanie: normalny, szary i spokojny widok maja wszystko w tych samych miejscach. Polozenie to ramka jasnych pikseli w kazdym polu.
  { auto ustaw = [&](bool wyg, bool ruch) { tap(1, 290); tap(1, 290); tap(390, 28); tap(376, 24); if ((bool)u.ustawienia().wygaszacz != wyg) tap(430, 78); if ((bool)u.ustawienia().ruch != ruch) tap(60, 138); tap(28, 24); tap(28, 24); };
    auto jas = [&](int x, int y) { auto c = ek.readPixelRGB(x, y); return (int)c.r + c.g + c.b; };
    auto ramka = [&](Obszar o) { int naj = 0; for (int y = o.y; y < o.y + o.h; y++) for (int x = o.x; x < o.x + o.w; x++) naj = std::max(naj, jas(x, y)); int x0 = 999, y0 = 999, x1 = -1, y1 = -1;
      for (int y = o.y; y < o.y + o.h; y++) { int tlo = 9999; for (int x = o.x; x < o.x + o.w; x++) tlo = std::min(tlo, jas(x, y)); for (int x = o.x; x < o.x + o.w; x++) if (naj - tlo > 24 && jas(x, y) - tlo > 24 && jas(x, y) > tlo + (naj - tlo) * 35 / 100) { x0 = std::min(x0, x); x1 = std::max(x1, x); y0 = std::min(y0, y); y1 = std::max(y1, y); } }
      char b[40]; snprintf(b, sizeof b, "%d,%d-%d,%d ", x0, y0, x1, y1); return std::string(b); };
    auto miejsca = [&](int w) { return (w ? ramka({16, 4, 204, 27}) + ramka({16, 31, 204, 23}) : ramka({232, 74, 236, 40}) + ramka({232, 114, 236, 28})) + "godzina " + ramka({414, 12, 60, 30}) + "czasy " + ramka({10, 292, 55, 26}) + ramka({415, 292, 60, 26}) + "pasek " + ramka({66, 296, 350, 14}); };
    auto wycinek = [&](Obszar o) { std::string r; for (int y = o.y; y < o.y + o.h; y++) for (int x = o.x; x < o.x + o.w; x++) { auto c = ek.readPixelRGB(x, y); r += (char)c.r; r += (char)c.g; r += (char)c.b; } return r; };
    auto blisko = [](const std::string &a, const std::string &b) { std::string x, y; std::vector<int> l[2]; int k = 0; for (auto *q : {&a, &b}) { int v = -1; for (char c : *q + " ") if (c >= '0' && c <= '9') v = (v < 0 ? 0 : v * 10) + c - '0'; else if (v >= 0) { l[k].push_back(v); v = -1; } k++; } if (l[0].size() != l[1].size()) return false; for (size_t i = 0; i < l[0].size(); i++) if (abs(l[0][i] - l[1][i]) > 1) return false; return true; };      // inna jasnosc zmienia widocznosc wygladzonych brzegow liter
    auto napisy = [&](int w) { return (w ? wycinek({0, 0, 222, 56}) : wycinek({216, 58, 264, 104}) + wycinek({322, 162, 158, 36}) + wycinek({216, 198, 264, 18}) + wycinek({0, 0, 216, 220})) + wycinek({414, 0, 66, 58}) + wycinek({0, 288, 480, 32}); };      // wszystko oprocz przyciskow i ikon
    uint32_t minuta0 = 0; auto minuta = [&] { pl.baza -= pl.sekundy() - minuta0; czekaj(60); };      // ta sama godzina do porownania
    for (int w = 0; w < 2; w++) for (int bez = 0; bez < 2; bez++) for (int ruch = 0; ruch < 2; ruch++) {
      char n[90]; snprintf(n, sizeof n, "[%s, %s, ruch %d] miejsca elementow", w ? "Przyciski" : "Okladka", bez ? "bez utworu" : "pauza", ruch);
      sp.testBlad(Blad::BRAK); u.testAkcja(6); czekaj(100); if (!E(ODTWARZANIE)) tap(1, 1); if (pl.ust.widok != w) przelacz(); ustaw(false, ruch); if (bez) sp.testBezUtworu(); else { krotki(0); sp.testGraj(false); } czekaj(100); tap(1, 290); minuta0 = pl.sekundy(); czekaj(60);
      Obszar okl = {16, 16, 200, 200}; std::string m0 = miejsca(w), c0 = wycinek(okl), f0 = wycinek({0, 0, 480, 320}); czekaj(121000); minuta(); std::string m1 = miejsca(w), s1 = napisy(w); bool szary = u.spokojny(); bool znak = !w && !bez && !ruch; if (znak) ek.fillRect(100, 100, 4, 4, 0xFFFF); czekaj(181000); if (znak) { ok(jas(101, 101) == 765, "  okladka nie jest rysowana drugi raz"); u.odswiez(); } minuta(); std::string m2 = miejsca(w), c2 = wycinek(okl); bool puste = w ? ramka({40, 80, 400, 200}) == "999,999--1,-1 " : ramka({20, 220, 440, 66}) == "999,999--1,-1 ";
      { char z[40]; snprintf(z, sizeof z, "6%d_%s_%s_ruch%d", w * 2 + bez, w ? "przyciski" : "okladka", bez ? "pusto" : "pauza", ruch); zapisz(z); }
      bool stoi = blisko(m0, m2) && s1 == napisy(w) && (w || bez || c0 == c2); if (!ruch && !stoi) printf("     normalny %s\n     szary    %s\n     spokojny %s\n", m0.c_str(), m1.c_str(), m2.c_str());
      ok(szary && blisko(m0, m1) && (ruch ? !stoi : stoi), n); if (!ruch) { ok(puste, "  przyciski zniknely"); czekaj(600000); minuta(); ok(miejsca(w) == m2, "  po kolejnych 10 min tez stoi"); auto a = wycinek({0, 0, 480, 320}); u.odswiez(); { auto b = wycinek({0, 0, 480, 320}); int x0 = 999, y0 = 999, x1 = -1, y1 = -1, n = 0; for (int i = 0; i < 480 * 320; i++) if (a.compare(i * 3, 3, b, i * 3, 3)) { n++; x0 = std::min(x0, i % 480); x1 = std::max(x1, i % 480); y0 = std::min(y0, i / 480); y1 = std::max(y1, i / 480); } if (n) printf("     rozne %d: %d,%d-%d,%d\n", n, x0, y0, x1, y1); } ok(a == wycinek({0, 0, 480, 320}), "  czesciowe = pelne odswiezenie"); }
      tap(w ? 240 : 240, w ? 134 : 252); minuta(); ok(f0 == wycinek({0, 0, 480, 320}) && !sp.stan().gra, "  dotyk tylko przywraca ten sam obraz"); }
    for (int w = 0; w < 2; w++) { u.testAkcja(6); czekaj(100); if (pl.ust.widok != w) przelacz(); ustaw(true, false); sp.testGraj(true); czekaj(60); tap(1, 290); czekaj(301000); char id[32]; snprintf(id, sizeof id, "%s", sp.stan().utworId); krotki(1); czekaj(60);
      Obszar okl = {16, 16, 200, 200}; std::string a = miejsca(w), c = wycinek(okl); bool szary = u.spokojny(); tap(240, w ? 134 : 252); if (a != miejsca(w)) printf("     przed %s\n     po    %s\n", a.c_str(), miejsca(w).c_str()); ok(strcmp(id, sp.stan().utworId) && sp.stan().gra && szary && blisko(a, miejsca(w)) && (w || c == wycinek(okl)), w ? "[Przyciski, gra] nowy utwor nic nie przesuwa" : "[Okladka, gra] nowy utwor nic nie przesuwa"); }
    if (pl.ust.widok) przelacz(); ustaw(true, true); }
  // glosnosc: ikona, suwak, zapytania
  { sp.testBlad(Blad::BRAK); sp.testGraj(true); czekaj(60); if (!E(ODTWARZANIE)) tap(1, 1); u.testAkcja(6); sp.testGraj(false); czekaj(100); Glosnosc &gl = u.glosnosc(); auto obraz = [] { return std::string((char *)ek.getBuffer(), 480 * 320 * 2); };
    auto dolne = [&](Obszar o) { std::string r; for (int y = o.y; y < o.y + o.h; y++) r.append((char *)ek.getBuffer() + (y * 480 + o.x) * 2, o.w * 2); return r; };
    for (int w = 0; w < 2; w++) {
      if (pl.ust.widok != w) przelacz(); krotki(0); sp.testGraj(false); sp.testGlosnosc(1, 45, true); czekaj(100); const char *W = w ? "przyciski" : "okladka"; int ix = w ? 230 : 250, iy = w ? 240 : 180, sy = w ? 172 : 252; char n[60]; printf(" [%s]\n", W);
      auto nazwa = [&](const char *t) { snprintf(n, sizeof n, "7%d_glosnosc_%s_%s", w, W, t); return n; };
      zapisz(nazwa("ikona")); auto przed = obraz(); int il = sp.ileGlosnosci; tap(ix, iy); ok(u.suwakGlosnosci() && sp.ileGlosnosci == il, "ikona otwiera suwak i nic nie wysyla"); czekaj(100); zapisz(nazwa("suwak"));
      { auto a = obraz(); int zle = 0; for (int i = 0; i < 480 * 320; i++) if (((uint16_t *)a.data())[i] != ((uint16_t *)przed.data())[i]) { int y = i / 480; zle += w ? y < 60 || y >= 282 : y < 218 || y >= 286; } ok(!zle, "  pasek postepu, tytul i gorne ikony bez zmian"); }
      czekaj(3700); ok(u.suwakGlosnosci(), "  przed 4 s otwarty"); czekaj(400); ok(!u.suwakGlosnosci() && obraz() == przed, "  po 4 s przyciski wracaja, obraz ten sam");
      tap(ix, iy); tap(36, sy); ok(gl.poziom() == 40 && sp.ostatniaGlosnosc == 40, "minus: 5 mniej, wyslane od razu"); czekaj(400); tap(444, sy); tap(444, sy); ok(gl.poziom() == 50, "  dwa razy plus"); czekaj(400); ok(sp.ostatniaGlosnosc == 50, "  wartosc koncowa wyslana");
      tap(88 + 252 * 3 / 4, sy); czekaj(400); ok(gl.poziom() == 75 && sp.ostatniaGlosnosc == 75 && u.suwakGlosnosci(), "stukniecie w pasek"); zapisz(nazwa("75")); { auto a = obraz(); u.odswiez(); ok(a == obraz(), "  czesciowe = pelne odswiezenie"); }
      il = sp.ileGlosnosci; u.gest(Gest::DOTKNIECIE, 200, sy); for (int i = 0; i < 100; i++) { u.gest(Gest::RUCH, 200 + i, sy + i / 3); czekaj(20); } int wt = sp.ileGlosnosci - il; czekaj(400); int po = sp.ileGlosnosci - il; printf("     w trakcie %d, razem %d\n", wt, po); ok(wt <= 4 && po <= 5 && sp.ostatniaGlosnosc == gl.poziom() && gl.poziom() == (299 - 88) * 100 / 252, "przeciaganie 2 s: najwyzej 5 polecen, koncowa doszla");
      czekaj(6000); ok(u.suwakGlosnosci() && sp.ileGlosnosci - il == po, "  palec lezy: suwak zostaje, nic wiecej nie idzie"); u.gest(Gest::RUCH, 479, sy); czekaj(20); ok(gl.poziom() == 100, "  az do 100%"); u.gest(Gest::RUCH, 0, sy); czekaj(400); ok(gl.poziom() == 0 && sp.ostatniaGlosnosc == 0, "  i do 0"); u.gest(Gest::PUSZCZENIE, 0, sy); czekaj(100); zapisz(nazwa("zero")); tap(36, sy); czekaj(400); ok(gl.poziom() == 0, "  nizej sie nie da");
      { bool g = sp.stan().gra; char id[32]; snprintf(id, sizeof id, "%s", sp.stan().utworId); Ekran e0 = u.aktualny(); struct { int x, y; } P[] = {{246, 28}, {390, 28}, {w ? 330 : ix, w ? 268 : 180}, {240, 308}}; bool a = true; for (auto &q : P) { if (!u.suwakGlosnosci()) tap(ix, iy); tap(200, sy); czekaj(400); il = sp.ileGlosnosci; tap(q.x, q.y); a = a && !u.suwakGlosnosci() && u.aktualny() == e0 && sp.ileGlosnosci == il; } ok(a && sp.stan().gra == g && !strcmp(id, sp.stan().utworId), "dotkniecie obok zamyka i nic innego nie naciska"); }
      if (w) { tap(ix, iy); tap(240, 134); ok(!u.suwakGlosnosci() && !sp.stan().gra, "  takze w miejscu play"); }
      tap(240, w ? 134 : 252); ok(sp.stan().gra, "  a nastepne dziala"); tap(240, w ? 134 : 252);
      // utwor zmienia sie przy otwartym suwaku, granice pola ikony, przyciski obok
      tap(ix, iy); krotki(1); sp.testGraj(false); czekaj(100); ok(u.suwakGlosnosci(), "nowy utwor nie zamyka suwaka"); { auto a = obraz(); u.odswiez(); ok(a == obraz(), "  i nie dorysowuje przyciskow"); } czekaj(4100);
      { Obszar o = w ? Obszar{192, 212, 96, 60} : Obszar{224, 156, 130, 48}; bool a = o.w >= 44 && o.h >= 44; int X[2] = {o.x, o.x + o.w - 1}, Y[2] = {o.y, o.y + o.h - 1}; for (int x : X) for (int y : Y) { tap(x, y); a = a && u.suwakGlosnosci(); czekaj(4200); } ok(a, "pole ikony ma co najmniej 44 px"); }
      // poziomy i stany
      struct { int u, g; bool w; const char *t; } St[] = {{1, 0, true, "wyciszone"}, {1, 20, true, "cicho"}, {1, 90, true, "glosno"}, {2, 60, false, "niepozwala"}, {2, -1, true, "nieznana"}, {0, -1, false, "brakurzadzenia"}}; std::string ob[6]; for (int i = 0; i < 6; i++) { sp.testGlosnosc(St[i].u, St[i].g, St[i].w); czekaj(100); ob[i] = obraz(); zapisz(nazwa(St[i].t)); } bool rozne = true; for (int i = 0; i < 4; i++) for (int j = 0; j < i; j++) rozne = rozne && ob[i] != ob[j]; ok(rozne, "rysunek inny: wyciszone, cicho, glosno, zablokowane");
      for (int i = 3; i < 6; i++) { sp.testGlosnosc(St[i].u, St[i].g, St[i].w); czekaj(100); auto a0 = obraz(); il = sp.ileGlosnosci; tap(ix, iy); bool nap = obraz() != a0; czekaj(3600); ok(!u.suwakGlosnosci() && nap == (i == 4) && obraz() == a0 && sp.ileGlosnosci == il && !gl.zmien(1), (std::string(St[i].t) + (i == 4 ? ": ikona zostaje, dotkniecie mowi dlaczego" : ": ikony nie ma, dotkniecie nic nie robi")).c_str()); }
      { int sx = w ? 214 : 246; bool inne = false, tlo = true; for (int y = 0; y < 320; y++) for (int x = 0; x < 480; x++) { int q = y * 480 + x; bool wIkonie = x >= sx - 16 && x < sx + 72 && y >= iy - 16 && y < iy + 16; auto r = [&](const std::string &a, const std::string &b) { return ((const uint16_t *)a.data())[q] != ((const uint16_t *)b.data())[q]; }; if (y >= 60 && !wIkonie) inne = inne || r(ob[2], ob[3]); if (y >= 60) tlo = tlo && !r(ob[3], ob[5]); } ok(!inne && tlo, "  poza ikona nic sie nie przesuwa"); }
      sp.testGlosnosc(1, 45, true); czekaj(100); { auto a0 = obraz(); tap(ix, iy); czekaj(100); bool o = u.suwakGlosnosci(); sp.testGlosnosc(1, 45, false); czekaj(100); bool z = !u.suwakGlosnosci(); czekaj(4000); auto bez = obraz(); u.odswiez(); ok(o && z && bez == obraz() && bez != a0, "zgoda znika przy otwartym suwaku: wracaja przyciski"); sp.testGlosnosc(1, 45, true); czekaj(100); ok(!obraz().compare(60 * 960, std::string::npos, a0, 60 * 960, std::string::npos), "  a ikona wraca sama");      // bez zegara u gory
      }
      // odmowa i zmiana urzadzenia przy otwartym suwaku
      sp.testGlosnosc(1, 45, true); czekaj(100); tap(ix, iy); u.gest(Gest::DOTKNIECIE, 250, sy); czekaj(20); sp.testOdmowa(); czekaj(60); u.gest(Gest::PUSZCZENIE, 250, sy); ok(!u.suwakGlosnosci() && gl.stan() == Glosnosc::Stan::NIE_POZWALA, "odmowa urzadzenia zamyka suwak"); zapisz(nazwa("odmowa")); czekaj(4000);
      sp.testGlosnosc(1, 45, true); czekaj(100); tap(ix, iy); u.gest(Gest::DOTKNIECIE, 250, sy); czekaj(340); u.gest(Gest::RUCH, 300, sy); il = sp.ileGlosnosci; sp.testGlosnosc(3, 30, true); czekaj(2000); ok(gl.poziom() == 30 && sp.ileGlosnosci == il && u.suwakGlosnosci(), "inne urzadzenie: jego poziom, stara zmiana nie idzie"); u.gest(Gest::PUSZCZENIE, 300, sy); czekaj(4100);
      // spokojny widok
      sp.testGlosnosc(1, 45, true); czekaj(100); tap(1, 290); krotki(0); sp.testGraj(false); czekaj(100); auto pelny = dolne({216, 60, 264, 222}); sp.testGraj(true); czekaj(122000); sp.testGraj(false); czekaj(40); bool szara = gl.poziom() == 45 && u.spokojny(); tap(ix, iy); ok(szara && u.suwakGlosnosci() && !u.spokojny(), "z szarego widoku ikona dziala"); czekaj(4200); ok(dolne({216, 60, 264, 222}) == pelny, "  i wraca ten sam obraz");
      sp.testGraj(false); sp.testBezUtworu(); czekaj(100); tap(ix, iy); ok(u.suwakGlosnosci(), "bez utworu, ale z urzadzeniem dziala"); czekaj(4200); tap(ix, iy); sp.testBlad(Blad::TOKEN); czekaj(100); ok(E(BLAD) && !u.suwakGlosnosci(), "blad zamyka suwak"); sp.testBlad(Blad::BRAK); czekaj(100); ok(E(ODTWARZANIE) && !u.suwakGlosnosci(), "  i nie otwiera go potem"); }
    // kroki jak z enkodera
    { sp.testGlosnosc(1, 45, true); czekaj(1000); int il = sp.ileGlosnosci; for (int i = 0; i < 40; i++) { gl.zmien(i < 30 ? 1 : -1); czekaj(60); } ok(gl.poziom() == 50, "enkoder: 40 krokow, granica 100% i z powrotem"); czekaj(400); printf("     polecen %d\n", sp.ileGlosnosci - il); ok(sp.ostatniaGlosnosc == 50 && sp.ileGlosnosci - il <= 6, "  najwyzej 6 polecen, koncowa doszla"); il = sp.ileGlosnosci; for (int i = 0; i < 5; i++) { gl.zmien(-1); czekaj(1000); } ok(sp.ostatniaGlosnosc == 25, "  pojedyncze kroki co 1 s"); }
    if (pl.ust.widok) przelacz(); }
  // galka
  { Glosnosc &gl = u.glosnosc(); auto nacisk = [&](int ms) { u.galkaNacisk(); czekaj(ms); u.galkaKrotko(); czekaj(60); }; auto start = [&] { sp.testBlad(Blad::BRAK); czekaj(60); if (!E(ODTWARZANIE)) { tap(1, 1); czekaj(400); } if (!E(ODTWARZANIE)) tap(28, 24); krotki(0); sp.testGraj(false); sp.testGlosnosc(1, 40, true); czekaj(5000); tap(1, 290); czekaj(100); };
    for (int w = 0; w < 2; w++) { start(); if (pl.ust.widok != w) przelacz(); printf(" [galka, %s]\n", w ? "Przyciski" : "Okladka"); czekaj(100);
      std::string przed((char *)ek.getBuffer(), 480 * 320 * 2); u.galkaObrot(2); czekaj(100); ok(u.suwakGlosnosci() && gl.poziom() == 42, "obrot otwiera suwak i zmienia o 2%"); czekaj(3000); u.galkaObrot(-6); czekaj(3800); ok(u.suwakGlosnosci() && gl.poziom() == 36 && sp.ostatniaGlosnosc == 36, "  liczy 4 s od ostatniego obrotu"); czekaj(400); ok(!u.suwakGlosnosci(), "  i zamyka"); sp.testGlosnosc(1, 40, true); czekaj(100); ok(!memcmp(przed.data() + 60 * 960, (char *)ek.getBuffer() + 60 * 960, przed.size() - 60 * 960), "  obraz ten sam");      // bez zegara u gory
      u.galkaObrot(2); czekaj(40); tap(200, w ? 172 : 252); czekaj(400); ok(u.suwakGlosnosci() && gl.poziom() == (200 - 88) * 100 / 252, "  palec dziala na tym samym suwaku"); czekaj(4100);
      nacisk(100); ok(sp.stan().gra, "nacisniecie: graj"); nacisk(100); ok(!sp.stan().gra, "  i pauza"); u.galkaNacisk(); czekaj(1500); ok(!sp.stan().gra, "  dlugie nic nie robi");
      // szary, spokojny, zegar, zgaszony
      sp.testGraj(true); sp.testGlosnosc(1, 40, true); czekaj(121000); bool sz = u.spokojny(); u.galkaObrot(2); czekaj(60); ok(sz && !u.spokojny() && gl.poziom() == 42 && u.suwakGlosnosci(), "szary widok: kolory i od razu glosniej"); { std::string a((char *)ek.getBuffer(), 480 * 320 * 2); u.odswiez(); ok(!memcmp(a.data(), ek.getBuffer(), a.size()), "  czesciowe = pelne odswiezenie"); }
      for (int ruch = 1; ruch >= 0; ruch--) { czekaj(5000); tap(390, 28); tap(376, 24); if ((bool)pl.ust.ruch != ruch) tap(60, 138); tap(28, 24); tap(28, 24); krotki(0); czekaj(100); u.odswiez(); { SpotifyCommand r{}; r.typ = CommandType::SET_REPEAT; r.wartosc = 2; sp.send(r); } sp.testGlosnosc(1, 40, true); czekaj(302000); bool c = u.bezPrzyciskow(); u.galkaObrot(-2); czekaj(60); ok(c && !u.bezPrzyciskow() && gl.poziom() == 38 && u.suwakGlosnosci(), ruch ? "spokojny widok: przyciski wracaja, od razu ciszej" : "  to samo bez przesuwania"); czekaj(5000); czekaj(302000); c = u.bezPrzyciskow(); nacisk(100); ok(c && !u.bezPrzyciskow() && !sp.stan().gra, "  nacisniecie: wraca i pauza"); sp.testGraj(true); czekaj(60); }
      tap(390, 28); tap(376, 24); tap(60, 138); tap(28, 24); tap(28, 24);
      sp.testGraj(false); sp.testGlosnosc(1, 40, true); czekaj(122000); ok(E(ZEGAR), "zegar"); uint32_t wb = u.galkaWybudzen(); for (int i = 0; i < 6; i++) { u.galkaObrot(2); czekaj(100); } ok(E(ODTWARZANIE) && gl.poziom() == 40 && u.galkaWybudzen() == wb + 1, "  cale pierwsze krecenie tylko budzi"); czekaj(400); u.galkaObrot(2); czekaj(60); ok(gl.poziom() == 42, "  nastepne zmienia"); czekaj(5000);
      czekaj(122000); nacisk(100); ok(E(ODTWARZANIE) && !sp.stan().gra, "  nacisniecie tez tylko budzi"); nacisk(100); ok(sp.stan().gra, "  drugie: graj"); sp.testGraj(false); czekaj(122000 + 1802000); ok(u.zgaszony(), "zgaszony"); u.galkaObrot(-2); czekaj(400); ok(!u.zgaszony() && pl.jasnosc > 0 && gl.poziom() == 42 && E(ODTWARZANIE), "  obrot tylko budzi");
      tap(342, 28); tap(120, 240); czekaj(100); ok(u.zgaszony(), "zgaszony recznie"); u.galkaNacisk(); czekaj(900); ok(!u.zgaszony() && !sp.stan().gra, "  nacisniecie budzi od razu, nic nie gra"); }
    if (pl.ust.widok) przelacz(); start();
    // inne ekrany
    tap(246, 28); { std::string przed((char *)ek.getBuffer(), 480 * 320 * 2); u.galkaObrot(6); czekaj(60); zapisz("80_galka_albumy"); ok(E(ALBUMY) && gl.poziom() == 46 && !u.suwakGlosnosci(), "na liscie: maly pasek na dole"); { std::string a((char *)ek.getBuffer(), 480 * 320 * 2); u.odswiez(); ok(!memcmp(a.data(), ek.getBuffer(), a.size()), "  czesciowe = pelne odswiezenie"); } czekaj(4100); ok(!memcmp(przed.data(), ek.getBuffer(), przed.size()), "  po 4 s znika"); } tap(28, 24);
    sp.testGlosnosc(2, 60, false); czekaj(100); int il = sp.ileGlosnosci; for (int i = 0; i < 5; i++) { u.galkaObrot(2); czekaj(50); } zapisz("81_galka_niepozwala"); ok(!u.suwakGlosnosci() && sp.ileGlosnosci == il && gl.poziom() == 60, "urzadzenie nie pozwala: napis, nic nie idzie"); { auto pasek = [&] { return ((uint16_t *)ek.getBuffer())[290 * 480 + 5]; }; uint16_t z = pasek(); int zmian = 0, widac = 0; uint16_t p = z; for (int i = 0; i < 280; i++) { u.galkaObrot(2); czekaj(50); uint16_t n = pasek(); zmian += n != p; p = n; widac += n == z; } ok(zmian >= 2 && zmian <= 4 && widac < 170 && sp.ileGlosnosci == il, "  krecenie bez przerwy 14 s: napis znika i wraca najwyzej co 7 s"); } czekaj(4000); sp.testGlosnosc(1, 40, true); sp.testBlad(Blad::TOKEN); czekaj(100); u.galkaObrot(2); nacisk(100); ok(E(BLAD) && gl.poziom() == 40 && !sp.stan().gra, "na ekranie bledu galka nic nie robi"); sp.testBlad(Blad::BRAK); czekaj(100);
    tap(390, 28); tap(376, 24); int z = pl.zapisyUst; zapisz("82_ustawienia"); tap(60, 198); ok(pl.ust.galkaOdwr == 1 && pl.zapisyUst == z + 1, "Kierunek galki w ustawieniach"); zapisz("83_ustawienia_odwrocony"); u.galkaObrot(2); czekaj(60); ok(gl.poziom() == 38, "  odwrocony: ten sam obrot scisza"); czekaj(4200); tap(60, 198); u.galkaObrot(2); czekaj(60); ok(gl.poziom() == 40 && !pl.ust.galkaOdwr, "  i z powrotem"); czekaj(4200); tap(28, 24); tap(28, 24);
    for (int i = 0; i < 60; i++) u.galkaObrot(6); czekaj(60); ok(gl.poziom() == 100, "granica 100%"); for (int i = 0; i < 60; i++) u.galkaObrot(-6); czekaj(60); ok(gl.poziom() == 0, "  i 0"); czekaj(5000); u.galkaRodzaj(2); ok(pl.ust.galkaZboczy == 2, "rodzaj galki zapamietany"); u.galkaRodzaj(4); sp.testGlosnosc(1, 45, true); }
  // zegar co minute w innym miejscu
  { extern void gdzieNapisy(int &, int &, int &, int &); sp.testGraj(false); u.testAkcja(8); int px = -999, py = 0, zle0 = 0, mx = 999, Mx = 0, my = 999, My = 0, blisko = 0; static int hx[400], hy[400]; for (int i = 0; i < 400; i++) { if (u.zgaszony()) { tap(1, 1); u.testAkcja(8); } int a, b, c, d; gdzieNapisy(a, b, c, d); if (a < 0 || b < 0 || c > 480 || d > 320) zle0++; if (px > -999 && abs(a - px) < 15 && abs(b - py) < 15) blisko++; for (int k = 1; k <= 5 && k <= i; k++) if (abs(a - hx[i - k]) < 12 && abs(b - hy[i - k]) < 12) blisko++; hx[i] = px = a; hy[i] = py = b; if (a < mx) mx = a; if (a > Mx) Mx = a; if (b < my) my = b; if (b > My) My = b; czekaj(60000); }
    printf("   lewy gorny rog napisow: x %d-%d, y %d-%d\n", mx, Mx, my, My); ok(!zle0, "napisy nigdy nie wychodza za ekran"); ok(!blisko, "kazde miejsce rozne od 5 poprzednich"); ok(Mx - mx > 60 && My - my > 150, "wykorzystane cale wolne miejsce"); tap(1, 1); }
  // zegar sam gasnie po 30 minutach
  pl.baza = 1797975000; sp.testBlad(Blad::BRAK); sp.testGraj(false); czekaj(60); if (!E(ODTWARZANIE)) { tap(1, 1); } tap(342, 28); tap(400, 140); int jas = pl.jasnosc; tap(28, 24); tap(246, 28); czekaj(121000); ok(E(ZEGAR) && sp.widac, "zegar przed zgaszeniem");
  czekaj(29 * 60000 - 2000); ok(E(ZEGAR) && !u.zgaszony() && pl.jasnosc == 20, "po 29 min zegara swieci"); czekaj(62000); ok(u.zgaszony() && pl.jasnosc == 0 && !sp.widac, "po 30 min zgaszony, bez pogody");
  { std::string a((char *)ek.getBuffer(), 480 * 320 * 2); int zap = pl.zapalen; czekaj(3 * 3600000); ok(!memcmp(a.data(), ek.getBuffer(), a.size()) && pl.zapalen == zap && pl.jasnosc == 0, "3 h zgaszony: zadnego rysowania ani zapalenia"); }
  bool gr = sp.stan().gra; tap(100, 90); ok(E(ALBUMY) && pl.jasnosc == jas && sp.stan().gra == gr && !u.zgaszony(), "dotyk budzi do albumow i nic nie klika"); czekaj(121000); ok(E(ZEGAR) && sp.widac, "  potem znow zegar i pogoda");
  czekaj(20 * 60000); tap(100, 90); czekaj(121000); czekaj(20 * 60000); ok(E(ZEGAR) && !u.zgaszony(), "dotyk liczy 30 min od nowa"); czekaj(11 * 60000); ok(u.zgaszony(), "  i gasnie");
  { SpotifyCommand rp{}; rp.typ = CommandType::SET_REPEAT; rp.wartosc = 1; sp.send(rp); }      // zeby album nie skonczyl sie w trakcie
  sp.testGraj(true); czekaj(60); ok(E(ODTWARZANIE) && pl.jasnosc == jas && !u.zgaszony(), "muzyka budzi do odtwarzania"); czekaj(3600000); ok(E(ODTWARZANIE) && pl.jasnosc == jas, "gdy gra, nie gasnie przez godzine"); sp.testGraj(false); czekaj(121000); czekaj(1801000); ok(u.zgaszony(), "po zatrzymaniu 2 + 30 min i gasnie");
  pl.w = StanWifi::BRAK; czekaj(5000); ok(pl.jasnosc == 0, "blad nie zapala ekranu"); tap(1, 1); ok(E(BLAD) && pl.jasnosc == jas, "  widac go po wybudzeniu"); pl.w = StanWifi::POLACZONE; czekaj(60);
  tap(342, 28); tap(120, 240); czekaj(3600000); sp.testGraj(true); czekaj(5000); ok(u.zgaszony() && pl.jasnosc == 0, "zgaszony recznie: muzyka nie budzi"); tap(1, 1); sp.testGraj(false); ok(!u.zgaszony() && pl.jasnosc == jas, "  a dotyk budzi");
  czekaj(100); { uint32_t p = 0xFFFFFFFFu - pl.ms; pl.baza = 0; ok(p > 0, "przed przewinieciem licznika"); pl.ms = 0xFFFFFFFFu - 10 * 60000; pl.ms -= pl.ms % 20; ui->tick(pl.ms); tap(1, 1); }
  auto czekajP = [&](uint32_t t) { for (uint32_t i = 0; i < t / 20; i++) { pl.ms += 20; ui->tick(pl.ms); } };
  czekajP(121000); ok(E(ZEGAR) && !u.zgaszony(), "przewiniecie millis: zegar"); czekajP(1740000); ok(pl.ms < 0x80000000u && !u.zgaszony(), "  po 29 min swieci"); czekajP(62000); ok(u.zgaszony() && pl.jasnosc == 0, "  po 30 min zgaszony");
  ok(!pl.zla && pl.spania >= 6, "panel: najpierw gasnie swiatlo, potem panel; swiatlo wraca po narysowaniu calosci");
  printf("RAZEM %d, ZLE %d\n", razem, zle); return zle != 0;
}
