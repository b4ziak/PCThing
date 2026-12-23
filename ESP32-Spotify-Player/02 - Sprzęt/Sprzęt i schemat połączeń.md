---
title: Sprzęt i schemat połączeń
created: 2026-12-21
updated: 2026-12-22
status: sprawdzone
tags:
  - esp32
  - spotify-player
  - hardware
  - esp32d
  - pinout
---

# Sprzęt i schemat połączeń

Powrót do: [[00 - Index]] | [[Plan działania]] | [[Decyzje i architektura]]

> [!success] Wybrana platforma sprzętowa (budżet < 100 zł)
> **ESP32 DevKit 38-pin (ESP32-WROOM-32D, CP2102)** + **ekran TFT 3.5" IPS 320×480 `ILI9488` z dotykiem rezystancyjnym `XPT2046`** — oba posiadane, obraz i dotyk działają (22.12.2026). Na start sterowanie wyłącznie ekranem dotykowym; w przyszłości możliwość rozbudowy o fizyczne przyciski + enkoder obrotowy.
> Opis elementów: [[Płytka ESP32 DevKit 38-pin]], [[Ekran TFT 3.5 ILI9488]].
> Szczegółowe porównanie modeli ekranów i kontrolerów dotyku: [[Dobór wyświetlacza i dotyku]].

---

## 1. Kluczowe parametry ESP32-WROOM-32D i konsekwencje projektowe

- **Procesor:** Dual-Core Xtensa LX6 240 MHz (pełna obsługa FreeRTOS na 2 rdzeniach: Core 0 sieć, Core 1 UI).
- **Pamięć:** 520 KB SRAM (~320 KB dostępnego heapu po starcie, ~160–200 KB po starcie Wi-Fi), 4 MB Flash, **brak PSRAM**.
- **Konsekwencje dla oprogramowania:**
  - Jedno połączenie HTTPS/TLS (`WiFiClientSecure` z Keep-Alive) w danym momencie — nigdy dwa równoległe gniazda TLS!
  - Obowiązkowe `?market=PL` i strumieniowe filtrowanie `ArduinoJson` (bez wczytywania całego JSON do `String`).
  - Brak pełnoekranowego framebuffera w RAM — rysowanie bezpośrednio przez SPI (lub bardzo mały bufor liniowy przy LVGL).
  - Okładki: pobieramy wersję **`300×300`** i dekodujemy ją blokami prosto na ekran, zmniejszoną do ok. `200×200`. Plan awaryjny: `64×64` (~2–4 KB JPEG).

---

## 2. Lista części (BOM)

| Element | Specyfikacja | Orientacyjny koszt | Status |
| :--- | :--- | :---: | :---: |
| **Mikrokontroler** | ESP32 DevKit 38-pin, **ESP32-D0WD-V3** (moduł ESP-32D), micro-USB, CP2102 | ~25–35 zł | ✅ Posiadany, działa |
| **Wyświetlacz + dotyk** | Czerwony moduł **TFT IPS 3.5" `320×480` `ILI9488`** + dotyk rezystancyjny **`XPT2046`**, slot SD (nieużywany), logika 3.3 V | ~38–55 zł | ✅ Posiadany, działa |
| **Przewody / prototyp** | Przewody DuPont (żeńsko-żeńskie i żeńsko-męskie) + mała płytka stykowa | ~10 zł | ✅ Posiadane (lista: [[Podłączenie ekranu i dotyku]]) |
| **Zasilanie** | Przewód USB z liniami danych + ładowarka 5V min. 1 A | posiadane | OK |
| **Gałka** | enkoder obrotowy **EC11 z przyciskiem**, sam, bez płytki i rezystorów; 20 ząbków na obrót | posiadany | ✅ Podłączony, działa (23.12.2026) |
| *(Przyszłość — Etap 4+)* | 3–4 przyciski tact switch | ~5 zł | Planowane później |

---

## 3. Pinout (sprawdzony na sprzęcie 22.12.2026)

> [!important] Źródło prawdy: działająca wersja
> Poniższy pinout pochodzi z działającego zestawu (obraz + dotyk). Szczegóły, kolory przewodów i schemat: [[Podłączenie ekranu i dotyku]], układ pinów płytki: [[Płytka ESP32 DevKit 38-pin]].

> [!warning] Ważne zasady pinów w ESP32-WROOM-32D
> - **NIE używaj GPIO 6–11** (piny `CLK`, `CMD`, `D0`–`D3` na płytce, zajęte przez pamięć Flash).
> - Piny strappingowe: `GPIO 0` (zostawić wolny), `GPIO 2` i `GPIO 15` **są używane przez ekran (D/C i CS) i działa to poprawnie** — przy problemach z wgrywaniem warto o nich pamiętać. `GPIO 12` nadal omijać.
> - `GPIO 34, 35, 36, 39` są wyłącznie wejściowe i nie mają `INPUT_PULLUP`.

| Sygnał | GPIO ESP32D | Uwagi |
| :--- | :---: | :--- |
| `VDD` | `5V` | Moduł ma własny stabilizator (U1); logika 3.3 V |
| `GND` | `GND` | |
| `CS` (LCD) | `GPIO 15` | |
| `D/C` | `GPIO 2` | Pin `2`, **nie** `D2`! |
| `RST` | `GPIO 4` | |
| `SDI` (MOSI) + `TDI` | `GPIO 23` | Wspólne VSPI, rozdzielone na płytce stykowej |
| `SCK` + `TCK` | `GPIO 18` | Wspólne VSPI, rozdzielone na płytce stykowej |
| `TDO` (MISO dotyku) | `GPIO 19` | `SDO` ekranu niepodłączone |
| `TCS` (CS dotyku XPT2046) | `GPIO 21` | |
| `BL` | `GPIO 16` | Podświetlenie, jasność przez PWM (przepięte z `3V3` 22.12.2026) |
| `PEN` (IRQ dotyku), `SDO` | — | Niepodłączone |

> [!note] Różnica względem pierwotnego planu
> Plan zakładał `CS=5`, `DC=16`, `RST=17`, `BL=GPIO 4` (PWM jasności) i ekran 2.4–2.8". W działającej wersji jest ekran 3.5" i pinout jak wyżej. `BL` jest na `GPIO 16` (PWM).

### Gałka EC11 (głośność i pauza)

**Przed podłączaniem odłącz USB.** Położenie na płytce: widok z góry, USB do góry, licząc od USB. Na gałce nie ma napisów: po jednej stronie są trzy piny, po drugiej dwa.

| Pin gałki | ESP32 | Położenie od USB |
|---|---|---|
| strona z 3 pinami, skrajny (A) | 32 | prawa, 13. |
| strona z 3 pinami, **środkowy** (C) | GND | prawa, 6. |
| strona z 3 pinami, drugi skrajny (B) | 33 | prawa, 12. |
| strona z 2 pinami, jeden (przycisk) | 27 | prawa, 9. |
| strona z 2 pinami, drugi (przycisk) | GND | lewa, 13., albo ten sam rząd GND na płytce stykowej |
| dwie szerokie metalowe blaszki po bokach | nic | tylko mocowanie |

- Rysunek: [[schemat_podlaczenia.png]].
- Nie podłączać `3V3` ani `5V`. Podciąganie jest w ESP32, więc rezystory nie są potrzebne.
- Zamiana A z B tylko odwraca kierunek. Poprawia to „Ustawienia” → „Kierunek gałki”.
- Dwa piny przycisku można zamienić miejscami.

### Zarezerwowane wolne GPIO na przyszłość (Etap 4+: przyciski fizyczne)
Wszystkie poniższe piny mają wewnętrzny `INPUT_PULLUP` (wystarczy zwierać przyciskiem do `GND`, bez zewnętrznych rezystorów):
- `GPIO 13`, `GPIO 14`, `GPIO 25`, `GPIO 26` — np. fizyczne przyciski `Prev`, `Play/Pause`, `Next`, `Back`
- Wolne zapasowo: `GPIO 5`, `17`, `22` (`17` i `22` przewidziane dla mikrofonu, [[Przyszłe pomysły]]) (wszystkie nadal niezajęte w działającej wersji)

---

## 4. Zasilanie

- **Źródło:** stałe zasilanie **5 V przez USB** (pobór prądu ESP32D + Wi-Fi + podświetlenie TFT 2.8" to typowo **180–380 mA**, chwilowo w szczytach transmisji Wi-Fi do ~500 mA).
- **Wskazówka:** użyj ładowarki 5V min. **1 A** lub sprawnego portu USB komputera; słaby zasilacz lub cienki kabel USB powoduje resety `Brownout detector was triggered` przy uruchamianiu Wi-Fi!
