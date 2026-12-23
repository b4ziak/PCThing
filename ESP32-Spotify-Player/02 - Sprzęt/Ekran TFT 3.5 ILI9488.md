---
title: Ekran TFT 3.5 ILI9488
created: 2026-12-22
updated: 2026-12-22
status: sprawdzone
tags:
  - esp32
  - spotify-player
  - hardware
  - wyswietlacz
  - ili9488
  - xpt2046
source: esp32-tft-screen
---

# Ekran TFT 3.5" ILI9488 + dotyk XPT2046

Powrót do: [[Sprzęt i schemat połączeń]] | [[00 - Index]]

> [!info] Źródło
> Przeniesione z projektu `esp32-tft-screen` (działająca wersja ekran + ESP32, 22.12.2026). Kod testowy leży w `firmware/tft-screen-testy/`.

| Cecha | Wartość | Skąd wiadomo |
|---|---|---|
| Typ | czerwony moduł TFT IPS na SPI, slot SD | zdjęcia (naklejka „IPS”) |
| Rozmiar | ok. 3,5", 320×480 | oszacowane z proporcji, niezmierzone |
| Sterownik obrazu | ILI9488 | karteczka na ekranie; test 1 działa z `ILI9488_DRIVER` |
| Dotyk | rezystancyjny, 4-przewodowy, XPT2046 (U2) | napis odczytany z układu; test 2 i kwadraty działają |
| Zasilanie | VDD przez U1, najpewniej stabilizator 3,3 V; zworka R0 pusta | zdjęcia, U1 nieodczytany |
| Podświetlenie | pin BL steruje tranzystorem Q1; podłączony do `GPIO 16` (PWM) | ścieżki na zdjęciu; PWM sprawdzone 22.12.2026 |
| Kolory | panel wymaga włączonego odwrócenia kolorów (inwersji) | test `LovyanGFX` 22.12.2026 |
| Karta SD | osobne złącze J2 (CS, MOSI, MISO, CLK), bez goldpinów | zdjęcia; nieużywane |

Logika: 3,3 V.

## Kolejność pinów złącza J1

| Nr | Pin | Do czego służy |
|---|---|---|
| 1 | VDD | zasilanie |
| 2 | GND | masa |
| 3 | CS | wybór ekranu |
| 4 | RST | reset ekranu |
| 5 | D/C | dane / komenda |
| 6 | SDI | dane do ekranu |
| 7 | SCK | zegar ekranu |
| 8 | BL | podświetlenie (`GPIO 16`, PWM) |
| 9 | SDO | dane z ekranu (nie podłączamy) |
| 10 | TCK | zegar dotyku |
| 11 | TCS | wybór dotyku |
| 12 | TDI | dane do dotyku |
| 13 | TDO | dane z dotyku |
| 14 | PEN | sygnał naciśnięcia (nie podłączamy) |

## Do potwierdzenia

- Rozmiar ekranu.
- Oznaczenie układu U1.

Podłączenie do płytki: [[Podłączenie ekranu i dotyku]]. Problemy: [[Problemy i rozwiązania]].
