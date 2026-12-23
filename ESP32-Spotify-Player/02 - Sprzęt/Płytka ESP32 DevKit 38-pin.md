---
title: Płytka ESP32 DevKit 38-pin
created: 2026-12-22
updated: 2026-12-22
status: sprawdzone
tags:
  - esp32
  - spotify-player
  - hardware
  - esp32d
  - pinout
source: esp32-tft-screen
---

# Płytka ESP32 DevKit (38 pinów, ESP32-D0WD-V3)

Powrót do: [[Sprzęt i schemat połączeń]] | [[00 - Index]]

> [!info] Źródło
> Przeniesione z projektu `esp32-tft-screen` (działająca wersja ekran + ESP32, 22.12.2026). Kod testowy leży w `firmware/tft-screen-testy/`.

ESP32 DevKit, 38 pinów, moduł ESP-32D, micro-USB, konwerter USB CP2102, goldpiny wlutowane.
Układ odczytany przy wgrywaniu: ESP32-D0WD-V3 (rewizja 3.1).

## Układ pinów

Widok z góry, złącze USB skierowane do góry. Numer to pozycja licząc od USB.

| Lewa strona | Nr | Prawa strona |
|---|---|---|
| CLK ⛔ | 1 | **5V** → VDD |
| D0 ⛔ | 2 | CMD ⛔ |
| D1 ⛔ | 3 | D3 ⛔ |
| **15** → CS | 4 | D2 ⛔ |
| **2** → D/C | 5 | 13 |
| 0 (zostawić wolny) | 6 | GND |
| **4** → RST | 7 | 12 |
| **16** → BL (PWM) | 8 | 14 |
| 17 | 9 | **27** → przycisk gałki |
| 5 | 10 | 26 |
| **18** → SCK, TCK | 11 | 25 |
| **19** → TDO | 12 | **33** → gałka B |
| GND | 13 | **32** → gałka A |
| **21** → TCS | 14 | 35 |
| RX | 15 | 34 |
| TX | 16 | VN |
| 22 | 17 | VP |
| **23** → SDI, TDI | 18 | EN |
| **GND** → GND | 19 | 3V3 |

⛔ – piny pamięci flash, nic tam nie podłączać.

## Łatwo się pomylić

- `2` i `D2` to dwa różne piny. Do ekranu idzie `2` (lewa strona, 5. od USB).
- Pin `0` wygląda na płytce jak „C”.

Pełna tabela połączeń: [[Podłączenie ekranu i dotyku]], gałka: [[Sprzęt i schemat połączeń#Gałka EC11 (głośność i pauza)]].
