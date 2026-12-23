---
title: Testy ekranu TFT
created: 2026-12-22
updated: 2026-12-22
status: sprawdzone
tags:
  - esp32
  - spotify-player
  - software
  - tft_espi
  - testy
source: esp32-tft-screen
---

# Testy ekranu TFT (działająca wersja ekran + ESP32)

Powrót do: [[Środowisko i konfiguracja]] | [[00 - Index]]

> [!info] Źródło
> Przeniesione z projektu `esp32-tft-screen` (działająca wersja ekran + ESP32, 22.12.2026). Kod testowy leży w `firmware/tft-screen-testy/`.

Uruchomienie ekranu TFT 3,5" z dotykiem na płytce ESP32 DevKit.
**Obraz i dotyk działają na sprzęcie (22.12.2026).**

## Stan projektu

- [x] Rozpoznany ekran i płytka
- [x] Podłączony ekran i dotyk – [[Podłączenie ekranu i dotyku]]
- [x] Test 1: obraz działa
- [x] Test 2: dotyk działa
- [x] Cztery kwadraty: kalibracja i trafianie dotykiem działają
- [ ] Zegar z krajobrazem: skompilowany, jeszcze niesprawdzony na ekranie

## Sprawdzona konfiguracja

| Co | Wartość |
|---|---|
| Arduino IDE | w WSL, Ubuntu-24.04 |
| Pakiet płytek | esp32 3.3.7 (cofanie do 2.0.x nie było potrzebne) |
| Biblioteka | TFT_eSPI 2.5.44 z `config/User_Setup.h` |
| Sterownik obrazu | `ILI9488_DRIVER` |
| Płytka i port | ESP32 Dev Module, `/dev/ttyUSB0` |
| Projekt w WSL | `/home/arduino/Arduino/esp32-tft-screen` |
| Biblioteka w WSL | `/home/arduino/Arduino/libraries/TFT_eSPI` |

Po każdym ponownym podłączeniu USB trzeba przekazać płytkę do WSL. W PowerShell:
`usbipd attach --wsl --busid 4-7`. Numer zależy od gniazda USB; pokazuje go `usbipd list` przy nazwie CP2102.

## Najważniejsze ostrzeżenia

1. **Czarny przewód to plus (VDD), biały to masa (GND).** Odwrotnie niż zwykle; pomyłka może spalić moduł.
2. **D/C idzie do pinu `2`, nie `D2`.** Do `D0`–`D3`, `CLK` i `CMD` nic nie podłączać.
3. **BL jest podłączony do GPIO 16** (od 22.12.2026). Programy testowe z `firmware/tft-screen-testy/` nie sterują tym pinem, więc z obecnym podłączeniem ekran może być czarny. Trzeba dopisać `pinMode(16, OUTPUT); digitalWrite(16, HIGH);` albo na czas testu przełożyć BL na 3V3.
4. Przewody podłączać tylko przy odłączonym USB.

## Programy testowe (`firmware/tft-screen-testy/`)

| Plik | Zawartość |
|---|---|
| `config/User_Setup.h` | konfiguracja biblioteki TFT_eSPI (kopiować do folderu biblioteki) |
| `programy/01_test_ekranu` | test samego obrazu |
| `programy/02_test_dotyku` | test dotyku |
| `programy/03_zegar` | zegar z krajobrazem zależnym od pory dnia; wymaga też biblioteki WiFiManager |
| `programy/04_kwadraty` | cztery kwadraty zmieniające kolor po dotknięciu, z kalibracją dotyku (zapis w NVS, przestrzeń `ekran`) |

Podgląd zegara:

![[zegar_podglad.png]]

Notatki o sprzęcie: [[Ekran TFT 3.5 ILI9488]], [[Płytka ESP32 DevKit 38-pin]], [[Podłączenie ekranu i dotyku]]. Zdjęcia sprzętu: folder `99 - Załączniki/Zdjęcia sprzętu` (na razie pusty). Gdy coś nie działa: [[Problemy i rozwiązania]].

## Uruchomienie (Arduino IDE)

1. Zainstaluj pakiet płytek **esp32** (Espressif) i bibliotekę **TFT_eSPI**.
   Biblioteka bywa niezgodna z pakietem 3.x; gdy ESP32 się resetuje, użyj wersji 2.0.x (np. 2.0.17).
2. Skopiuj `firmware/tft-screen-testy/config/User_Setup.h` do folderu biblioteki, zastępując istniejący plik.
   W WSL to `/home/arduino/Arduino/libraries/TFT_eSPI/`, w Windows `Dokumenty/Arduino/libraries/TFT_eSPI/`.
   Aktualizacja biblioteki może go nadpisać; wtedy skopiuj go ponownie.
3. Wybierz płytkę **ESP32 Dev Module** i właściwy port COM.
   Gdy portu nie ma: zainstaluj sterownik CP210x (Silicon Labs) albo użyj innego kabla USB.
4. Otwórz i wgraj `firmware/tft-screen-testy/programy/01_test_ekranu/01_test_ekranu.ino`.
   Gdy wgrywanie stoi na `Connecting...`, przytrzymaj przycisk **Boot**.
5. Powinny pojawić się kolejno: czerwony, zielony, niebieski, a potem napis „Dziala!”.
6. Dopiero gdy obraz działa, odłącz USB, podłącz dotyk i wgraj `programy/02_test_dotyku/02_test_dotyku.ino`.
   Wyniki widać w Monitorze portu szeregowego (115200).
7. Na koniec wgraj `programy/04_kwadraty/04_kwadraty.ino`. Przy pierwszym uruchomieniu przeprowadzi kalibrację dotyku i zapamięta ją w płytce.
   Przycisk **BOOT** wciśnięty w trakcie działania powtarza kalibrację.
