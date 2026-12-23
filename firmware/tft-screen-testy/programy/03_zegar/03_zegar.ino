// Zegar z krajobrazem, ktory zmienia sie razem z pora dnia.
// Czas pobiera z internetu. Dotyk nie jest potrzebny.
//
// Pierwsze uruchomienie: polacz telefon z siecia Wi-Fi "Zegar-ESP32"
// i wybierz na stronie swoja domowa siec. Zegar ja zapamieta.
//
// Biblioteki: TFT_eSPI (z config/User_Setup.h z tego projektu) i WiFiManager.

#include <WiFiManager.h>
#include <TFT_eSPI.h>
#include <time.h>
#include "scena.h"

// Miejsce na mapie: od niego zalezy godzina wschodu i zachodu slonca.
// Domyslnie srodek Polski.
const float SZEROKOSC = 52.0;
const float DLUGOSC = 19.0;

// Czas polski, zmiana na letni i zimowy dzieje sie sama.
const char *STREFA = "CET-1CEST,M3.5.0,M10.5.0/3";

const char *NAZWA_SIECI = "Zegar-ESP32";

const char *DNI[] = { "niedziela", "poniedziałek", "wtorek", "środa", "czwartek", "piątek", "sobota" };
const char *MIESIACE[] = { "stycznia", "lutego", "marca", "kwietnia", "maja", "czerwca", "lipca",
                           "sierpnia", "września", "października", "listopada", "grudnia" };

TFT_eSPI tft;
int ostatniaMinuta = -1;
int ostatniaSekunda = -1;

void pokazScene() {
  static uint16_t wiersz[SZER];
  for (int y = 0; y < WYS; y++) {
    rysujWiersz(y, wiersz);
    tft.pushImage(0, y, SZER, 1, wiersz);
  }
}

void pokazKomunikat(const char *a, const char *b, const char *c) {
  Niebo noc = { -14, false, 0.5 };
  ustawScene(noc);
  wyczyscNapisy();
  dodajNapis(&MALA, 110, 0.85, a);
  dodajNapis(&MALA, 146, 1.0, b);
  dodajNapis(&MALA, 182, 0.85, c);
  pokazScene();
}

void trybUstawien(WiFiManager *) {
  pokazKomunikat("Połącz telefon z siecią Wi-Fi", NAZWA_SIECI, "i wybierz swoją domową sieć");
}

void pokazZegar(time_t teraz) {
  struct tm lok, utc;
  localtime_r(&teraz, &lok);
  gmtime_r(&teraz, &utc);

  char godzina[8], data[48];
  snprintf(godzina, sizeof(godzina), "%d:%02d", lok.tm_hour, lok.tm_min);
  snprintf(data, sizeof(data), "%s, %d %s", DNI[lok.tm_wday], lok.tm_mday, MIESIACE[lok.tm_mon]);

  ustawScene(policzNiebo(utc.tm_yday + 1, utc.tm_hour + utc.tm_min / 60.0f, SZEROKOSC, DLUGOSC));
  wyczyscNapisy();
  dodajNapis(&DUZA, 176, 1.0, godzina);
  dodajNapis(&MALA, 215, 0.9, data);
  pokazScene();
}

// Cienka linia na dole rosnie przez cala minute.
void pokazSekundy(int s) {
  tft.fillRect(0, WYS - 3, SZER * (s + 1) / 60, 3, tft.color565(255, 214, 160));
}

void setup() {
  Serial.begin(115200);
  tft.init();
  // tft.invertDisplay(true);   // odkomentuj, jesli kolory sa jak na negatywie
  tft.setRotation(1);
  tft.setSwapBytes(true);

  pokazKomunikat("Łączę z Wi-Fi…", "", "");

  WiFiManager wm;
  wm.setAPCallback(trybUstawien);
  wm.setConnectTimeout(20);
  wm.setConfigPortalTimeout(180);   // po 3 minutach sprobuj od nowa, np. po awarii pradu
  if (!wm.autoConnect(NAZWA_SIECI)) ESP.restart();

  pokazKomunikat("Pobieram czas…", "", "");
  configTzTime(STREFA, "pl.pool.ntp.org", "pool.ntp.org", "time.google.com");
}

void loop() {
  time_t teraz = time(nullptr);
  if (teraz < 1700000000) {   // czas jeszcze nie przyszedl z internetu
    delay(200);
    return;
  }

  struct tm lok;
  localtime_r(&teraz, &lok);
  if (lok.tm_min != ostatniaMinuta) {
    ostatniaMinuta = lok.tm_min;
    ostatniaSekunda = -1;
    pokazZegar(teraz);
  }
  if (lok.tm_sec != ostatniaSekunda) {
    ostatniaSekunda = lok.tm_sec;
    pokazSekundy(lok.tm_sec);
  }
  delay(50);
}
