---
title: Problemy i rozwiązania
created: 2026-12-21
updated: 2026-12-22
status: w-trakcie
tags:
  - esp32
  - spotify-player
  - debug
---

# Problemy i rozwiązania

Powrót do: [[00 - Index]]

Sprzęt: [[Ekran TFT 3.5 ILI9488]], [[Podłączenie ekranu i dotyku]]. Błędy Spotify API (HTTP 401/403/404/429): [[Endpointy Spotify - Sterowanie odtwarzaniem]].

# Ekran, płytka i dotyk (z projektu `esp32-tft-screen`)

**Coś mocno się grzeje: natychmiast odłącz USB**, potem sprawdź VDD i GND.

## Ekran

| Objaw | Co sprawdzić |
|---|---|
| Całkiem czarny ekran | program musi sterować BL na `GPIO 16` (stan wysoki lub PWM); zasilanie |
| Świeci, ale pusty lub biały | CS, D/C, RST; potem w `User_Setup.h` `ST7796_DRIVER` zamiast `ILI9488_DRIVER` |
| Kolory jak na negatywie | ten panel wymaga inwersji: w `LovyanGFX` `cfg.invert = true`, w `TFT_eSPI` odkomentować `tft.invertDisplay(true);` po `init()` |
| Obwódki wokół liter i okrągłych przycisków (`LovyanGFX`) | ekran nie daje się odczytać (SDO niepodłączone), więc krawędzie mieszają się z czernią; składać w pamięci (`LGFX_Sprite`) razem z tłem i wysyłać gotowe |
| Po długo stojącym obrazie zostaje blady ślad (np. cyfry zegara), który sam znika | chwilowe „utrwalenie” obrazu na panelu LCD. Program przesuwa zegar, przygasza i przestawia ekran odtwarzania, a przy zgaszonym ekranie wyłącza panel. Możliwa przyczyna w ustawieniach: `Panel_ILI9488` w LovyanGFX ma VCOM `0x12`, a wersja dla paneli IPS (`Panel_ILI9488IPS`) `0x53`; nie sprawdzone, zmieniać tylko w próbie pod okiem |
| Kropki lub pionowy grzebień na ciemnych częściach okładki | obcinanie kolorów do RGB565; okładka idzie teraz jako RGB888 z rozproszeniem do 6 bitów |
| Śmieci na ekranie | `SPI_FREQUENCY` zmniejszyć do 10000000, krótsze przewody |

## Płytka i wgrywanie

| Objaw | Co sprawdzić |
|---|---|
| ESP32 resetuje się przy starcie | pakiet esp32 2.0.x (np. 2.0.17) zamiast 3.x |
| Brak portu COM | sterownik CP210x (Silicon Labs) albo inny kabel USB |
| Wgrywanie stoi na `Connecting...` | przytrzymać przycisk **Boot** |

## Dotyk

| Objaw | Co sprawdzić |
|---|---|
| Liczby w teście 2 nie reagują | TCS (`21`), TDO (`19`), połączenia na płytce stykowej |
| Dotyk nie trafia w to, co na ekranie | powtórzyć kalibrację: przycisk **BOOT** w programie `04_kwadraty` |
| Współrzędne około 65 000 | ujemna liczba zapisana jako `uint16_t`; czytać dotyk do `int32_t` i przycinać do krawędzi ekranu |
| Po podłączeniu dotyku zniknął obraz | SCK i SDI na płytce stykowej |

## Arduino w WSL

| Objaw | Co zrobić |
|---|---|
| `TFT_eSPI.h: No such file or directory` | zainstalować bibliotekę w Arduino w WSL i skopiować `User_Setup.h` |
| Brak `/dev/ttyUSB0` | w PowerShell `usbipd list`, potem `usbipd attach --wsl --busid` z numerem przy CP2102 |
| Port zajęty przy wgrywaniu z terminala | zamknąć Serial Monitor |
| `multiple definition of setup / loop` | kod wklejony do pliku innego projektu; programy otwierać przez **File → Open** |
| `I/O error`, Ubuntu nie czyta dysku | wystąpiło 22.12.2026 przy 2,1 GB wolnego na C: (przyczyna niepotwierdzona); po ponownym starcie WSL ustąpiło. Pilnować wolnego miejsca na C: |

Po zmianie `firmware/tft-screen-testy/config/User_Setup.h` skopiuj go ponownie do folderu biblioteki TFT_eSPI i wgraj program jeszcze raz.

# Spotify API i firmware

| Problem | Przyczyna | Rozwiązanie |
| :--- | :--- | :--- |
| Przy wyłączonym „Przesuwaniu elementów” okładka i napisy po 5 minutach stają gdzie indziej | przełącznik zatrzymywał tylko kolejne zmiany układu, ale samo wejście w spokojny widok używało osobnego układu z innymi miejscami | przy wyłączonym przesuwaniu zostaje zwykły układ, a znikają tylko przyciski i ikony (`schowane` w `DisplayManager.cpp`) |
