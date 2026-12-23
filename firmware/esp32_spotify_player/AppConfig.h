// Stale projektu. Zadnych hasel ani kluczy: siec i ustawienia sa w pamieci plytki.
#pragma once
#include <stdint.h>

// Wlasny Client ID lezy w Prywatne.h, ktorego nie ma w repozytorium (wzor: Prywatne.przyklad.h).
// Bez tego pliku program tez dziala: Client ID wpisuje sie wtedy na stronie /setup.
#if __has_include("Prywatne.h")
#include "Prywatne.h"
#endif
#ifndef MOJ_CLIENT_ID
#define MOJ_CLIENT_ID ""
#endif

// 0: prawdziwe Spotify. 1: zmyslone dane, bez polaczen ze Spotify (narzedzia/buduj.sh ... test).
#ifndef ZRODLO_TESTOWE
#define ZRODLO_TESTOWE 0
#endif
// 1: prawdziwy klient, ale zamiast Spotify rozmawia z udawanym serwerem na komputerze (narzedzia/test_api).
#ifndef TEST_SERWER
#define TEST_SERWER 0
#endif
// 1: proba na prawdziwym Spotify TYLKO DO ODCZYTU: sterowanie i polubienia sa zablokowane, token mozna podac przez USB.
#ifndef TEST_PROBA
#define TEST_PROBA 0
#endif
// Ekran testowy pod przyciskiem BOOT i polecenia przez port szeregowy. W prawdziwej wersji ich nie ma.
#define TRYB_TESTOWY (ZRODLO_TESTOWE || TEST_SERWER || TEST_PROBA)

static const int PIN_SCLK = 18, PIN_MOSI = 23, PIN_MISO = 19, PIN_LCD_CS = 15, PIN_DC = 2, PIN_RST = 4, PIN_DOTYK_CS = 21, PIN_BL = 16, PIN_BOOT = 0;
static const int PIN_GALKA_A = 32, PIN_GALKA_B = 33, PIN_GALKA_SW = 27;      // sama EC11 bez rezystorow: podciaganie w ESP32, srodkowy pin i drugi koniec przycisku do GND
static const uint32_t SPI_EKRAN_HZ = 40000000, SPI_DOTYK_HZ = 2500000;

static const uint32_t ZEGAR_PO_MS = 2 * 60 * 1000;     // tyle bez muzyki i dotykania
static const uint32_t ZGAS_PO_MS = 30 * 60 * 1000;     // tyle nieprzerwanego zegara, potem ekran gasnie calkiem
static const uint32_t SPOKOJ_PO_MS = 2 * 60 * 1000;    // tyle odtwarzania bez dotyku, potem stale elementy ekranu szarzeja
static const uint32_t CICHY_PO_MS = 5 * 60 * 1000;     // tyle odtwarzania bez dotyku, potem znikaja przyciski
static const uint32_t CICHY_RUCH_MS = 5 * 60 * 1000;   // najrzadziej co tyle spokojny widok zmienia uklad (poza tym przy kazdym utworze)
static const uint32_t MENU_PO_MS = 2 * 60 * 1000;      // tyle zostawione menu ekranow czeka, potem wraca odtwarzanie
static const int JASNOSC_ZEGARA = 20;                  // procent, nigdy wyzej niz ustawiona jasnosc
static const uint32_t PREV_OD_POCZATKU_MS = 3000;
static const uint32_t WIFI_LACZENIE_MS = 20000;        // tyle trwa proba polaczenia, zanim pokaze sie blad
static const uint32_t WIFI_ZANIK_MS = 8000;            // krotszy zanik sieci nie jest pokazywany

static const char *const SIEC_KONFIGURACJI = "Spotify-Player";
static const char *const NAZWA_W_SIECI = "esp32-spotify";      // http://esp32-spotify.local/setup
static const char *const CLIENT_ID = MOJ_CLIENT_ID;             // jawny przy PKCE
static const char *const MIEJSCE_NAZWA = "środek Polski";          // domyslne; wlasne ustawia sie na stronie /setup
static const float MIEJSCE_SZER = 52.0f, MIEJSCE_DL = 19.0f;
static const uint32_t SETUP_MAKS_MS = 10 * 60 * 1000;
static const char *const STREFA = "CET-1CEST,M3.5.0,M10.5.0/3";
