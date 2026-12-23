---
title: Podłączenie ekranu i dotyku
created: 2026-12-22
updated: 2026-12-22
status: sprawdzone
tags:
  - esp32
  - spotify-player
  - hardware
  - pinout
  - podlaczenie
source: esp32-tft-screen
---

# Podłączenie ekranu i dotyku do ESP32

Powrót do: [[Sprzęt i schemat połączeń]] | [[00 - Index]]

> [!info] Źródło
> Przeniesione z projektu `esp32-tft-screen` (działająca wersja ekran + ESP32, 22.12.2026). Kod testowy leży w `firmware/tft-screen-testy/`.

Schemat pokazuje też enkoder EC11 (gałkę). Opis elementów: [[Ekran TFT 3.5 ILI9488]], [[Płytka ESP32 DevKit 38-pin]].

**Przed podłączaniem odłącz USB.** Położenie pinów: widok z góry, USB skierowane do góry, licząc od USB.

**Stan: obraz i dotyk działają z tym podłączeniem (22.12.2026).**

![[schemat_podlaczenia.png]]

> [!warning] Schemat jest nieaktualny w jednym miejscu
> Pokazuje `BL` podłączone do `3V3`. Od 22.12.2026 `BL` idzie do **GPIO 16**, jak w tabeli niżej.

Wersja wektorowa: [[schemat_podlaczenia.svg]]

Linie przerywane na schemacie to przewody, których na początku brakowało.
Kolory w tabelach pochodzą ze zdjęć sprzed podłączenia dotyku.

## Etap 1: obraz

| Ekran | Przewód | ESP32 | Położenie od USB |
|---|---|---|---|
| VDD | **czarny** | 5V | prawa, 1. |
| GND | **biały** | GND | lewa, 19. |
| CS | szary | 15 | lewa, 4. |
| RST | fioletowy | 4 | lewa, 7. |
| D/C | niebieski | 2 | lewa, 5. |
| SDI | zielony | 23 | lewa, 18. |
| SCK | żółty | 18 | lewa, 11. |
| BL | – | 16 (PWM) | lewa, 8. |

## Etap 2: dotyk

Dopiero gdy obraz działa.

| Ekran | Przewód | ESP32 | Położenie od USB |
|---|---|---|---|
| TCK | – | 18 (wspólny z SCK) | lewa, 11. |
| TDI | – | 23 (wspólny z SDI) | lewa, 18. |
| TDO | – | 19 | lewa, 12. |
| TCS | – | 21 | lewa, 14. |

Piny 18 i 23 obsługują po dwa przewody, dlatego rozdziela się je na płytce stykowej.
Każda grupa to trzy przewody wpięte w jeden rząd:

- rząd A: ESP32 `18`, ekran SCK, ekran TCK
- rząd B: ESP32 `23`, ekran SDI, ekran TDI

Do płytki stykowej wchodzi tylko szpilka, dlatego żółty (SCK) i zielony (SDI) trzeba tu wymienić na przewody żeńsko-męskie.

## Enkoder EC11

| Enkoder | ESP32 | Położenie od USB |
|---|---|---|
| strona z 3 pinami, skrajny (A) | 32 | prawa, 13. |
| strona z 3 pinami, środkowy (C) | GND | prawa, 6. |
| strona z 3 pinami, drugi skrajny (B) | 33 | prawa, 12. |
| strona z 2 pinami, jeden (przycisk) | 27 | prawa, 9. |
| strona z 2 pinami, drugi (przycisk) | GND | lewa, 13. |

Bez `3V3` i `5V`. Kolory przewodów na schemacie są umowne. Uwagi: [[Sprzęt i schemat połączeń#Gałka EC11 (głośność i pauza)]].

## Nie podłączać

SDO i PEN na ekranie. Dwie metalowe blaszki enkodera służą tylko do mocowania.

## Uwagi krytyczne

1. **Czarny to plus (VDD), biały to masa.** Odwrotnie niż zwykle; pomyłka może spalić moduł.
2. **D/C idzie do pinu `2`, nie `D2`.** `D0`–`D3`, `CLK` i `CMD` to piny pamięci flash, nic tam nie podłączać.
3. **BL jest na GPIO 16.** Każdy program musi ustawić ten pin w stan wysoki albo PWM, inaczej ekran zostanie czarny.
4. Pin `0` wygląda na płytce jak „C”; zostawić wolny.

## Sprawdzenie przed włączeniem USB

- [ ] czarny: od VDD do 5V
- [ ] biały: od GND do GND
- [ ] niebieski w pinie `2`, nie `D2`
- [ ] BL w pinie `16`, nie w 5V
- [ ] nic nie jest wpięte w `CLK`, `CMD`, `D0`–`D3` ani `0`

## Zakupy (przewody do drugiego zestawu)

**Załatwione: obraz i dotyk są podłączone i działają.** Lista zostaje na wypadek składania drugiego zestawu.

**Najpierw sprawdź wolne końce obecnych 7 przewodów:** dziurka (żeński) czy szpilka (męski).

### Gdy obecne przewody kończą się dziurkami

| Co | Do samego obrazu | Do obrazu i dotyku | Po co |
|---|---|---|---|
| przewód żeńsko-żeński | 1 | 3 | BL, a przy dotyku także TDO i TCS |
| przewód żeńsko-męski | – | 6 | rozdzielenie SCK/TCK i SDI/TDI |
| mała płytka stykowa | – | 1 | rozdzielenie SCK/TCK i SDI/TDI |

### Gdy kończą się szpilkami

Do samego obrazu potrzeba 8 przewodów żeńsko-żeńskich.

### Wymagania

- Długość przewodów: 10–20 cm.
- Kabel micro-USB musi przesyłać dane, a nie tylko ładować.
