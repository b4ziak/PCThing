---
title: Decyzje i architektura
created: 2026-12-21
updated: 2026-12-22
status: opracowane
tags:
  - esp32
  - spotify-player
  - decyzje
---

# Decyzje i architektura

Powrót do: [[00 - Index]] | [[Plan działania]]

Rejestr podjętych decyzji architektonicznych projektu **ESP32 Spotify Player** (zamknięty po sesjach `/grill-me`).

## Decyzje podjęte

### Sprzęt i środowisko
- **Budżet sprzętowy:** **poniżej 100 zł** (~65–90 zł za komplet ESP32D + TFT z dotykiem).
- **Mikrokontroler:** **ESP32-WROOM-32D (ESP32D)** — dwurdzeniowy 240 MHz, 520 KB SRAM, 4 MB Flash, **bez PSRAM** (patrz [[Sprzęt i schemat połączeń]]).
- **Wyświetlacz:** **TFT 3.5" IPS `320×480` `ILI9488` + dotyk rezystancyjny `XPT2046`** — posiadany i działający (22.12.2026), patrz [[Ekran TFT 3.5 ILI9488]]. *(Pierwotnie planowano 2.4"–2.8" `240×320`.)* UI projektujemy poziomo, `480×320`.
- **Sterowanie:**
  - **MVP (Etap 3):** wyłącznie **ekran dotykowy** (minimum okablowania na start).
  - **Przyszłość (Etap 4+):** architektura `InputManager` i pinout ESP32D od razu przygotowane na łatwe dopięcie **fizycznych przycisków + enkodera obrotowego** bez przepisywania logiki.
- **Zasilanie:** stałe biurkowe **USB-C / micro-USB (5V)** (bez akumulatora LiPo i bez deep sleep).
- **Środowisko programistyczne:** **Arduino IDE** (rdzeń `esp32` 3.x — sprawdzony 3.3.7, płytka `ESP32 Dev Module`). Działająca wersja ekranu jest budowana w **WSL (Ubuntu 24.04)** z `usbipd` — patrz [[Testy ekranu TFT]].

### Architektura i Spotify API
- **Rola urządzenia:** fizyczny **pilot / kontroler Spotify Connect** (bez strumienia audio) z możliwością wyboru i przełączania urządzenia z listy (PC / telefon / głośnik) — patrz [[Spotify API i autoryzacja]].
- **Autoryzacja:** **OAuth 2.0 PKCE** (bez `Client Secret` w kodzie firmware) + jednorazowy skrypt Python na PC (`http://127.0.0.1:8888/callback`).
- **Odnawianie `refresh_token` (co 6 miesięcy):** lekka **lokalna strona WWW serwowana przez ESP32** w sieci domowej (mDNS, np. `http://esp32-spotify.local/setup`) do wklejenia nowego tokena bez kabla USB; zapis tokena w pamięci nieulotnej NVS (`Preferences`).
- **Wybór konkretnej piosenki z albumu:** `PUT /v1/me/player/play` z `context_uri` (album) + `offset.uri` (utwór) — zachowuje kontekst albumu dla Next/Previous; patrz [[Endpointy Spotify - Albumy i wybór utworu]].
- **Zachowanie przycisku `Previous`:** **inteligentne** (jak w aplikacji Spotify) — gdy `progress_ms > 3000`, pierwsze kliknięcie przewija utwór na `0:00` (`PUT /me/player/seek?position_ms=0`), a ponowne kliknięcie lub `progress_ms <= 3000` cofa do poprzedniej piosenki (`POST /me/player/previous`), z możliwością przełączenia flagą `PREV_SMART_SEEK` w konfiguracji.
- **Strategia wdrożenia (etapowo):**
  - **MVP (Etap 3):** 6 ostatnio słuchanych albumów (z ostatnio odtwarzanych utworów, pamiętane w ESP), wybór piosenki, wybór urządzenia, okładka `300×300` zmniejszana do ok. `200×200` (plan awaryjny: `64×64`), interfejs dotykowy — patrz [[Ekrany i interfejs]].
  - **v2 (Etap 4):** głośność, rozszerzony panel WWW oraz opcjonalnie fizyczne przyciski + enkoder.
- **Architektura firmware:** **FreeRTOS na 2 rdzeniach** (Core 0: sieć, jedno połączenie TLS z Keep-Alive i kolejka komend; Core 1: ekran i dotyk) — patrz [[Architektura ESP32 pod Spotify API]].

### Ekran i interfejs
- **Biblioteka graficzna UI:** **`LovyanGFX` 1.3.1, SPI 40 MHz** + lekkie własne UI — wybrana 22.12.2026 po teście na płytce (`firmware/testy-bibliotek/WYNIKI.md`). Okładkę rysuje 2 razy szybciej niż `TFT_eSPI`, a obrazki składane w pamięci 3–5 razy szybciej.
- **Wygląd i zachowanie ekranów:** [[Ekrany i interfejs]].
- **Podświetlenie:** `BL` na `GPIO 16` (PWM), regulacja 10–100%.
