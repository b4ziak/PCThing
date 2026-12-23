// Pilot Spotify na ESP32. Ekran i dotyk dzialaja na Core 1 (loop), zapytania do Spotify na Core 0 (SpotifyWorker).
// Wersja ze zmyslonymi danymi, bez polaczen ze Spotify: ZRODLO_TESTOWE w AppConfig.h.
// Plytka: ESP32 Dev Module, podzial pamieci Huge APP. Biblioteki: LovyanGFX 1.3.1, WiFiManager 2.0.17.
#include "AppConfig.h"
#include "DisplayManager.h"
#include "Enkoder.h"
#include "FakeSpotify.h"
#include "InputManager.h"
#include "Lcd.h"
#include "LogZasobow.h"
#include "SiecSpotify.h"
#include "SpotifyWorker.h"
#include "StorageManager.h"
#include "WebSetupServer.h"

static Lcd lcd; static StorageManager pamiec; static WebSetupServer siec; 
#if ZRODLO_TESTOWE
static FakeSpotify muzyka;
#else
static SiecSpotify siecSpotify(pamiec); static SpotifyWorker muzyka(siecSpotify);
static void watekSpotify(void *) { muzyka.start(); for (;;) { uint32_t p = muzyka.krok(); vTaskDelay(p < 2 ? 1 : pdMS_TO_TICKS(p)); } }
#endif

class Plytka : public Platforma {
public:
#if TEST_SERWER
  bool ciemno = true;                       // test na plytce idzie po ciemku; "n" zapala ekran
  void podswietlenie(int p) override { if (p) lcd.pokaz(); ledcWrite(PIN_BL, ciemno ? 0 : p * 256 / 100); }
#else
  void podswietlenie(int p) override { if (p) lcd.pokaz(); ledcWrite(PIN_BL, p * 256 / 100); }
#endif
  void zapiszUstawienia(const Ustawienia &u) override { pamiec.zapisz(u); }
  void zapiszAlbumy(const AlbumSummary *a, int ile) override { pamiec.zapiszAlbumy(a, ile); }
  uint32_t sekundy() override { time_t t = time(nullptr); return t > 1700000000 ? (uint32_t)t : 0; }
  StanWifi wifi() override { return siec.stan(); }
  const char *wifiHaslo() override { return siec.haslo(); }
  void wifiKonfiguruj() override { siec.konfiguruj(); }
  void wifiAnuluj() override { siec.anuluj(); }
  void wifiPonow() override { siec.ponow(); }
  void setupOtworz() override { siec.setupOtworz(pamiec); }
  void setupZamknij() override { siec.setupZamknij(); }
  StanSetup setupStan() override { return siec.setupStan(); }
  const char *setupKod() override { return siec.setupKod(); }
  Miejsce miejsce() override { if (!mam) { pamiec.wczytajMiejsce(m); mam = true; } return m; }
  void noweMiejsce() { mam = false; }
  void panelSpij() override { delay(1); lcd.spij(); }      // delay: PWM gasnie z koncem okresu
  void panelBudz() override { lcd.budz(); }
  const char *setupAdres() override { return siec.adres(); }
private:
  Miejsce m{}; bool mam = false;
};
#if TEST_PROBA
static uint32_t ileKl = 0, sumaKl = 0, najKl = 0;      // czas klatek zegara
#endif
static TaskHandle_t zadanie = nullptr; static LogZasobow zasoby;
static Plytka plytka;
static DisplayManager ekrany(lcd, muzyka, plytka);
static InputManager wejscie(lcd, pamiec); static Enkoder galka;

void setup() {
  ledcAttach(PIN_BL, 5000, 8); ledcWrite(PIN_BL, 0); pinMode(PIN_BOOT, INPUT_PULLUP);
#if TEST_PROBA
  Serial.setRxBufferSize(2048);
#endif
  Serial.begin(115200); Serial.printf("START;powod restartu=%d\n", (int)esp_reset_reason());
  lcd.init(); lcd.setRotation(1); lcd.setSwapBytes(true); lcd.fillScreen(0x121212u);
  if (!rysowanieStart()) { Serial.println("BLAD;brak pamieci na rysowanie"); return; }
  if (!wejscie.start()) { ledcWrite(PIN_BL, 256); wejscie.kalibruj(); }
  static AlbumSummary a[ILE_ALBUMOW]; Ustawienia u{80, 0}; pamiec.wczytaj(u); int ile = pamiec.wczytajAlbumy(a, ILE_ALBUMOW);
  Serial.printf("USTAWIENIA;jasnosc=%u;widok=%u;albumy=%d;wygaszacz=%u;ruch=%u;galka odwrocona=%u;zboczy=%u\n", u.jasnosc, u.widok, ile, u.wygaszacz, u.ruch, u.galkaOdwr, u.galkaZboczy);
  galka.galka.ustawZboczy(u.galkaZboczy); if (!galka.start()) Serial.println("GALKA;blad licznika impulsow");
  siec.start(); ekrany.start(millis(), u, a, ile);
#if TRYB_TESTOWY
#if ZRODLO_TESTOWE
  ekrany.test = &muzyka;
#endif
#endif
#if !ZRODLO_TESTOWE
  xTaskCreatePinnedToCore(watekSpotify, "spotify", 10240, nullptr, 1, &zadanie, 0);
#endif
}

void loop() {
  static uint32_t najdluzej = 0; uint32_t t = millis();
#if !ZRODLO_TESTOWE
  muzyka.ustawSiec(siec.stan() == StanWifi::POLACZONE && siec.setupStan() != StanSetup::OTWARTY);      // strona konfiguracji potrzebuje pamieci, ktora zajmuje szyfrowane polaczenie
  if (siec.odbierzNowyToken()) muzyka.nowyToken();
#endif
  if (siec.odbierzNoweMiejsce()) {
    plytka.noweMiejsce();
#if !ZRODLO_TESTOWE
    muzyka.noweMiejsce();
#endif
  }
  siec.tick(); wejscie.tick(t, ekrany);
  uint32_t u0 = micros(); galka.tick(t, ekrany); ekrany.tick(t); u0 = micros() - u0; zasoby.klatka(u0);
#if TEST_PROBA
  if (u0 > 500) { ileKl++; sumaKl += u0; if (u0 > najKl) najKl = u0; }
#endif
#if ZRODLO_TESTOWE
  zasoby.tick(t, 0, (int)ekrany.aktualny(), ekrany.zgaszony(), zadanie);
#else
  zasoby.tick(t, muzyka.naMinute(), (int)ekrany.aktualny(), ekrany.zgaszony(), zadanie);
#endif
#if TRYB_TESTOWY
  testTick(t);
#endif
  uint32_t trwalo = millis() - t; if (trwalo > najdluzej) najdluzej = trwalo;
  static uint32_t log = 0;
  if (t - log > 10000) { log = t; Serial.printf("STAN;s=%lu;ekran=%d;wifi=%d;czas=%d;wolne=%u;minimum=%u;blok=%u;stos=%u;zgaszony=%d;dotkniec=%lu;najdluzszy obrot=%lu ms\n", t / 1000, (int)ekrany.aktualny(), (int)siec.stan(), plytka.sekundy() != 0, heap_caps_get_free_size(MALLOC_CAP_8BIT), heap_caps_get_minimum_free_size(MALLOC_CAP_8BIT), heap_caps_get_largest_free_block(MALLOC_CAP_8BIT), uxTaskGetStackHighWaterMark(nullptr), ekrany.zgaszony(), (unsigned long)wejscie.ile(), najdluzej); najdluzej = 0;
#if !ZRODLO_TESTOWE
    Serial.printf("STAN;spotify;zapytan w minucie=%d;razem=%lu;blad=%d;stos watku=%u\n", muzyka.naMinute(), (unsigned long)muzyka.razem(), (int)muzyka.blad(), uxTaskGetStackHighWaterMark(zadanie));
#endif
  }
  delay(2);
}

#if TRYB_TESTOWY
// TYLKO TEST. BOOT otwiera ekran testowy. Port: "a N" sytuacja N, "d X Y" dotkniecie, "r X1 X2 Y" przeciagniecie, "t" ekran testowy, "k" kalibracja dotyku.
static void testTick(uint32_t t) {
  static uint32_t bootOd = 0; bool b = !digitalRead(PIN_BOOT);
  if (b && !bootOd) bootOd = t; else if (!b && bootOd) { if (t - bootOd > 40) ekrany.testEkran(); bootOd = 0; }
  static char w[32]; static int n = 0;
#if TEST_PROBA
  // "!suma:token" zapisuje token. Nic z tego, co przyszlo, nie jest odsylane ani wypisywane.
  static char tok[1100]; static int nt = -1;
  while (Serial.available() && (nt >= 0 || Serial.peek() == '!')) {
    char c = Serial.read(); if (nt < 0) { nt = 0; continue; }
    if (c != '\n') { if (nt < (int)sizeof tok - 1) tok[nt++] = c; continue; }
    tok[nt] = 0; nt = -1; char *p; uint32_t suma = strtoul(tok, &p, 10), s = 0; bool ok = *p++ == ':' && strlen(p) >= 20; for (char *q = p; ok && *q; q++) s = s * 31 + (uint8_t)*q;
    ok = ok && s == suma && pamiec.zapiszToken(p); memset(tok, 0, sizeof tok); if (ok) muzyka.nowyToken(); Serial.println(ok ? "TOKEN;zapisany" : "TOKEN;odrzucony");
  }
#endif
  while (Serial.available()) {
    char c = Serial.read(); if (c != '\n') { if (n < 31) w[n++] = c; continue; }
    w[n] = 0; n = 0; int x, y, z, q; (void)q;
    if (sscanf(w, "a %d", &x) == 1) ekrany.testAkcja(x);
    else if (sscanf(w, "d %d %d", &x, &y) == 2) { ekrany.gest(Gest::DOTKNIECIE, x, y); ekrany.gest(Gest::PUSZCZENIE, x, y); }
    else if (sscanf(w, "r %d %d %d", &x, &y, &z) == 3) { ekrany.gest(Gest::DOTKNIECIE, x, z); for (int i = 1; i <= 20; i++) { ekrany.gest(Gest::RUCH, x + (y - x) * i / 20, z); delay(10); } ekrany.gest(Gest::PUSZCZENIE, y, z); }
#if TEST_SERWER
#if TEST_SERWER
    else if (sscanf(w, "o %d %d", &x, &y) == 2) { ekrany.czasDoZegara = x; ekrany.czasDoZgaszenia = y; }
    else if (sscanf(w, "u %d %d %d", &x, &y, &z) == 3) { ekrany.czasDoSpokoju = x; ekrany.czasDoCichego = y; ekrany.czasRuchu = z; }
    else if (sscanf(w, "e %d %d", &x, &y) == 2) { testWidoki = x; ekrany.czasMenu = y; }
    else if (sscanf(w, "w %d", &x) == 1) { Ustawienia u{80, 0}; pamiec.wczytaj(u); u.widok = x; pamiec.zapisz(u); }      // jak zapis starszej albo nowszej wersji; dziala po restarcie
    else if (sscanf(w, "v %d", &x) == 1) ekrany.glosnosc().zmien(x);      // kroki jak z enkodera
    else if (sscanf(w, "g %d %d %d %d", &x, &y, &z, &q) == 4) galka.udawaj(x, y, z, q, 0);      // zabki, zboczy na zabek, ms na zbocze, drgania
    else if (sscanf(w, "p %d", &x) == 1) galka.udawaj(0, 4, 1, false, x);                      // przycisk na x ms
    else if (w[0] == 'n') { plytka.ciemno = !plytka.ciemno; ekrany.odswiez(); }
#endif
    else if (w[0] == 'i') Serial.printf("IP;%s\n", WiFi.localIP().toString().c_str());
#endif
    else if (w[0] == 't') ekrany.testEkran();
    else if (w[0] == 'k') { wejscie.kalibruj(); ekrany.odswiez(); }
#if TEST_PROBA
    if (w[0] == 'l') muzyka.probaSerce = true;
    // "m szer dl nazwa": miejsce pogody. "z N": zegar z pogoda N i zgaszonym ekranem, do pomiaru; "z -1": prawdziwa pogoda.
    { float a1, a2; int k = 0; if (sscanf(w, "m %f %f %n", &a1, &a2, &k) == 2 && k) { Miejsce m{}; m.szer = a1; m.dl = a2; KOPIUJ(m.nazwa, w + k); bool ok = pamiec.zapiszMiejsce(m); plytka.noweMiejsce(); muzyka.noweMiejsce(); Serial.println(ok ? "MIEJSCE;zapisane" : "MIEJSCE;blad"); continue; } }
    if (sscanf(w, "z %d", &x) == 1) { muzyka.probaPogody = x; ekrany.testZegar(); ledcWrite(PIN_BL, 0); ileKl = sumaKl = najKl = 0; }
    if (w[0] == 'p') { Pogoda p; bool j = muzyka.pogoda(p); Miejsce m = plytka.miejsce(); Serial.printf("POGODA;jest=%d;wlasne miejsce=%d;kod=%d;klatek=%lu;srednio=%lu us;najdluzej=%lu us\n", j, m.szer != MIEJSCE_SZER || m.dl != MIEJSCE_DL, p.kod, ileKl, ileKl ? sumaKl / ileKl : 0, najKl); ileKl = sumaKl = najKl = 0; }
    if (sscanf(w, "c %d", &x) == 1) { static AlbumSummary a[ILE_ALBUMOW]; if (x < muzyka.ostatnieAlbumy(a, ILE_ALBUMOW)) { uint32_t p = millis(); muzyka.rysujOkladke(lcd, 16, 60, 200, a[x].okladka); Serial.printf("PROBA;duza okladka %d;rysowanie=%lu ms;kolor=%d;wolne=%u;blok=%u;iram=%u\n", x, millis() - p, muzyka.kolorOkladki(a[x].okladka) != 0x303030, heap_caps_get_free_size(MALLOC_CAP_8BIT), heap_caps_get_largest_free_block(MALLOC_CAP_8BIT), heap_caps_get_largest_free_block(MALLOC_CAP_EXEC)); } }
    { DeviceInfo u[5]; static AlbumSummary a[ILE_ALBUMOW]; int na = muzyka.ostatnieAlbumy(a, ILE_ALBUMOW), z = 0; for (int i = 0; i < na; i++) z += a[i].okladkaMala[0] != 0; const PlayerState &s = muzyka.stan();
      Serial.printf("PROBA;ekran=%d;utwor=%d;gra=%d;podcast=%d;okladka=%d;kolor=%d;albumy=%d;z okladka=%d;utworow=%d;urzadzenia=%d;gotowe=%d;serce=%d;blad=%d\n", (int)ekrany.aktualny(), s.jestUtwor, s.gra, s.podcast, s.album.okladka[0] != 0, muzyka.kolorOkladki(s.album.okladka) != 0x303030, na, z, muzyka.ileUtworow(), muzyka.urzadzenia(u, 5), muzyka.urzadzeniaGotowe(), s.polubiony, (int)muzyka.blad()); }
    continue;                       // bez tresci z konta i bez powtarzania tego, co przyszlo
#endif
    delay(1);      // PWM przelacza sie z koncem okresu
    const PlayerState &s = muzyka.stan();
    Serial.printf("TEST;%s;ekran=%d;zgaszony=%d;pwm=%lu;utwor=%s;gra=%d;petla=%d;serce=%d;blad=%d;spi=%d;spokoj=%d;uklad=%d;chow=%d;widok=%d;wyg=%d;ruch=%d;glos=%d;gstan=%d;suwak=%d;jasn=%u;zabkow=%lu;naciskow=%lu;zboczy=%d;wybudzen=%lu;wolne=%u;blok=%u;kod=%s\n", w, (int)ekrany.aktualny(), ekrany.zgaszony(), (unsigned long)ledcRead(PIN_BL), s.utworId, s.gra, (int)s.powtarzanie, s.polubiony, (int)muzyka.blad(), lcd.uspiony(), ekrany.spokojny(), ekrany.cichyUklad(), ekrany.bezPrzyciskow(), ekrany.idWidoku(), ekrany.ustawienia().wygaszacz, ekrany.ustawienia().ruch, ekrany.glosnosc().poziom(), (int)ekrany.glosnosc().stan(), ekrany.suwakGlosnosci(), ekrany.ustawienia().jasnosc, galka.galka.zabkow, galka.przycisk.nacisniec, galka.galka.zboczy, ekrany.galkaWybudzen(), heap_caps_get_free_size(MALLOC_CAP_8BIT), heap_caps_get_largest_free_block(MALLOC_CAP_8BIT), siec.setupKod());      // kod strony widac tylko w wersji testowej
  }
}
#endif
