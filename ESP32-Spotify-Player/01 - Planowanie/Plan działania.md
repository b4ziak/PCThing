---
title: Plan działania
created: 2026-12-21
updated: 2026-12-23
status: w-trakcie
tags:
  - esp32
  - spotify-player
  - plan
  - roadmap
---

# Plan działania — ESP32 Spotify Player

Powrót do: [[00 - Index]] | [[Decyzje i architektura]]

> [!abstract] Cel projektu
> Zbudowanie biurkowego kontrolera **Spotify Connect** na **ESP32-WROOM-32D (ESP32D)** (zasilanie 5V USB, budżet < 100 zł) z kolorowym ekranem **TFT SPI z dotykiem** (na start sterowanie wyłącznie dotykiem; w przyszłości możliwość dopięcia fizycznych przycisków i enkodera obrotowego), pozwalającego na:
> - **Play / Pause**, **Next (Skip)**, **Previous (Cofnij — inteligentne `0:00` vs poprzedni)**,
> - wybór aktywnego **urządzenia Spotify Connect** (PC / telefon / głośnik),
> - wybór jednego z **6 ostatnio słuchanych albumów** i uruchamianie **konkretnej piosenki z konkretnego albumu**,
> - wygodne odnawianie `refresh_token` co 6 miesięcy przez lokalną stronę WWW na ESP32 (bez kabla USB).

---

## Mapa etapów (Roadmap)

```mermaid
flowchart LR
    E0["Etap 0\nDashboard + OAuth PKCE\n(na PC, bez ESP32)"] --> E1["Etap 1\nESP32D + TFT Dotyk +\nArduino IDE 2"]
    E1 --> E2["Etap 2\nWi-Fi + NVS +\nPKCE + Setup WWW"]
    E2 --> E3["Etap 3 (MVP)\nSterowanie dotykowe +\nAlbumy + Utwory + Urządzenia"]
    E3 --> E4["Etap 4 (v2)\nPrzyciski/Enkoder\n+ Panel WWW + Obudowa"]
```

---

## Etap 0 — Spotify Dashboard i narzędzie OAuth PKCE na PC *(można wykonać od razu, bez sprzętu!)*

**Cel:** Mieć działające poświadczenia Spotify Web API i przetestować wszystkie wymagane endpointy jeszcze przed zakupem płytki.

- [ ] Utworzyć aplikację w Spotify Developer Dashboard (**Personal Tier**, konto Premium) z Redirect URI `http://127.0.0.1:8888/callback` (szczegóły: [[Spotify API i autoryzacja]])
- [ ] Napisać prosty skrypt pomocniczy w Pythonie (`tools/oauth-helper/zaloguj_spotify.py`) realizujący **OAuth 2.0 PKCE** (generuje `code_verifier`, `code_challenge`, uruchamia lokalny serwer na `127.0.0.1:8888`, wymienia `code` na `access_token` i `refresh_token`)
- [ ] Przetestować na PC (skryptem / `curl`) kluczowe operacje:
  - `GET /v1/me/player/devices`
  - `PUT /v1/me/player/play`, `PUT /v1/me/player/pause`, `POST /v1/me/player/next`, `POST /v1/me/player/previous`
  - `GET /v1/me/player/recently-played` (z tego powstaje lista 6 ostatnich albumów)
  - `GET /v1/albums/{id}/tracks?limit=20&market=PL`
  - `PUT /v1/me/player/play` z `context_uri` + `offset.uri`
- [ ] Zapisać wyniki testów i ewentualne pułapki w [[Problemy i rozwiązania]]

> [!success] Kryterium ukończenia (DoD) Etapu 0
> Skrypt Python na PC generuje działający `refresh_token` (PKCE) i potrafi nim zdalnie uruchomić konkretną piosenkę z wybranego albumu na Twoim telefonie lub komputerze.

---

## Etap 1 — Kompletacja sprzętu (ESP32D + TFT) i konfiguracja Arduino IDE 2

**Cel:** Podłączyć wybrany sprzęt (**ESP32-WROOM-32D** + **ekran TFT SPI z dotykiem**) i uruchomić bazowy szkic wyświetlający tekst oraz odczytujący dotyk.

> [!info] Stan na 22.12.2026
> Ekran, dotyk i Wi-Fi działają na sprzęcie, biblioteka wybrana — patrz [[Testy ekranu TFT]].

- [x] Kupić i połączyć **ESP32-WROOM-32D** + **ekran TFT 3.5" ILI9488 z dotykiem XPT2046** — [[Podłączenie ekranu i dotyku]]
- [x] Skonfigurować **Arduino IDE** (`ESP32 Dev Module`, rdzeń `esp32` 3.3.7, w WSL) — patrz [[Środowisko i konfiguracja]] *(partycja `Huge APP`)*
- [x] Porównać biblioteki ekranu: wybrana **`LovyanGFX` 1.3.1, SPI 40 MHz** (szybsza od `TFT_eSPI`)
- [x] Uruchomić test sprzętowy („Hardware Smoke Test”):
  - Wi-Fi łączy się z siecią domową,
  - ekran TFT wyświetla czytelny tekst (z polskimi znakami),
  - kalibracja dotyku (zwłaszcza przy `XPT2046`) i pewne raportowanie współrzędnych `(x, y)` na Serial Monitorze.

> [!success] Kryterium ukończenia (DoD) Etapu 1
> ESP32D kompiluje się i wgrywa z Arduino IDE 2, ekran działa stabilnie, a dotknięcia ekranu są dokładnie odczytywane i mapowane na przyciski.

---

## Etap 2 — Fundament sieciowy, Token Manager (PKCE) i Setup WWW

**Cel:** ESP32D potrafi samodzielnie utrzymywać połączenie ze Spotify API i odnawiać token bez podłączania USB.

> [!info] Stan na 23.12.2026
> Kod etapów 2 i 3 jest wgrany i sprawdzony z udawanym serwerem. Odhaczone punkty znaczą „gotowe w kodzie”; na prawdziwym koncie jeszcze nic nie sprawdzono.

- [x] Zaimplementować moduł **Config / NVS** (`Preferences.h`): zapis/odczyt Wi-Fi, `client_id`, `refresh_token`, `default_device_id`, `market` (`"PL"`)
- [x] Zaimplementować **AuthManager (PKCE)**:
  - odświeżanie `access_token` przez `POST https://accounts.spotify.com/api/token` z `client_id` i `refresh_token` (bez `Client Secret`!),
  - automatyczne odświeżenie po 50–55 minutach lub natychmiast po otrzymaniu `401 Unauthorized`,
  - zapis nowego `refresh_token` do NVS przy rotacji,
  - sygnalizacja błędu `invalid_grant` (wygaśnięcie po 6 mies.) na ekranie
- [x] Zaimplementować **WebSetupServer** (`WebServer.h` + `ESPmDNS.h` pod np. `http://esp32-spotify.local/setup`):
  - prosty formularz HTML w sieci lokalnej do wklejenia nowego `refresh_token` (oraz konfiguracji `client_id` / domyślnego urządzenia),
  - portal Wi-Fi w telefonie (sieć `Spotify-Player`), gdy ESP32 nie ma zapisanego Wi-Fi lub po dotknięciu „Zmień sieć” *(gotowe w kodzie, do sprawdzenia telefonem)*.

> [!success] Kryterium ukończenia (DoD) Etapu 2
> Po restarcie zasilania ESP32D samo łączy się z Wi-Fi, pobiera świeży `access_token` z NVS i poprawnie odpowiada na `GET /v1/me/player/currently-playing`. Nowy `refresh_token` można wgrać z przeglądarki w LAN.

---

## Etap 3 — MVP Aplikacji (Sterowanie dotykowe + Wybór albumu, utworu i urządzenia)

**Cel:** W pełni działający kontroler z okładkami na ekranie TFT z płynnym, nieblokującym działaniem.

### Warstwa sieciowa i FreeRTOS (Core 0)
- [x] Uruchomić **Spotify Worker Task** na Core 0 (jedno miejsce na każdy rodzaj polecenia zamiast `xQueue`) i jednym współdzielonym połączeniem TLS + **Keep-Alive** (szczegóły: [[Architektura ESP32 pod Spotify API]])
- [x] Zaimplementować **SpotifyClient** z metodami:
  - `play()`, `pause()`, `next()`, `previous()`, `seek(ms)`
  - `playTrackFromAlbum(albumId, trackId)` (`context_uri` + `offset.uri`)
  - `getCurrentlyPlaying()` (z `?market=PL` i własnym czytaniem JSON w locie)
  - `getDevices()` oraz `transferPlayback(deviceId, play)` + **Auto-Wake** przy `404 NO_ACTIVE_DEVICE`
  - `getRecentAlbums()` (6 albumów z `recently-played`) i `getAlbumTracks(albumId, limit, offset)`
- [x] Dodać adaptacyjny polling (5 s przy odtwarzaniu + lokalny timer `progress_ms`, 15–30 s na pauzie, +500 ms po komendzie, pauza `Retry-After + 1 s` przy `429`)

### Warstwa UI i sterowania (Core 1)
- [x] Zaimplementować ekrany z notatki [[Ekrany i interfejs]]: odtwarzanie z okładką, same przyciski, 6 ostatnich albumów, utwory albumu, urządzenia, jasność i wygaszanie, zegar, błędy, konfiguracja Wi-Fi
- [x] **Okładki:** JPEG 300×300 zmniejszany do ok. 200×200, pobierany tylko przy zmianie albumu
- [x] Podpiąć obsługę dotyku i inteligentne `Previous` (`> 3 s` → `seek(0)`, `<= 3 s` → `previous`) — z architekturą gotową pod przyszłe fizyczne przyciski i enkoder

- [x] Sprawdzić odczyt na prawdziwym koncie: logowanie, albumy, utwory, okładki, 35 minut pracy
- [x] Dodać pogodę w zegarze i wybór miejsca na stronie konfiguracji
- [ ] Sprawdzić sterowanie na prawdziwym koncie: pauza i graj działają; zostały następny, poprzedni, zapętlanie, polubienie, utwór z albumu, zmiana urządzenia i kilka godzin pracy
- [ ] Obejrzeć efekty pogody na ekranie

> [!success] Kryterium ukończenia (DoD) Etapu 3 (MVP)
> Na biurku działa stabilny kontroler na ESP32D: wybierasz urządzenie, wybierasz jeden z ostatnich albumów, odpalasz konkretną piosenkę z albumu, a ekran dotykowy (Play/Pause, Next, inteligentne Previous) reaguje płynnie bez zawieszania ekranu i bez błędów `429` / OOM.

---

## Etap 4 — Rozszerzenia (v2: Przyciski + Enkoder, Panel WWW, Obudowa)

**Cel:** Dopracowanie wizualne, fizyczne sterowanie i wygoda codziennego użytkowania.

- [ ] **Rozbudowa o fizyczne przyciski + enkoder obrotowy EC11:** podpięcie do zarezerwowanych wolnych GPIO z [[Sprzęt i schemat połączeń]] i dodanie obsługi w `InputManager` (głośność na urządzeniu docelowym + przewijanie list); gałka do głośności i pauzy jest w trakcie: [[Przyszłe pomysły#Enkoder do głośności]]
- [ ] **Rozszerzony panel WWW na ESP32:**
  - wyszukiwanie albumów przez `GET /v1/search?type=album&limit=10` z telefonu,
  - lista ulubionych presetów albumów zapisana w LittleFS (`albums.json`)
- [ ] **Obudowa biurkowa:** wymiary, kąt nachylenia ekranu, wycięcia na USB i ewentualne przyciski/enkoder — udokumentowane w [[Obudowa i mechanika]]

---

## Podział plików w repozytorium (propozycja)

Aby kod i pliki kompilacji nie zaśmiecały skarbca Obsidiana, trzymamy notatki i kod osobno w nadrzędnym folderze projektu `D:\Projects\Arduino\Spotify-player\`:

```text
Spotify-player/
├── ESP32-Spotify-Player/       ← Skarbiec Obsidiana (tylko notatki .md i załączniki)
├── tools/
│   └── oauth-helper/           ← Skrypt Python PKCE (Etap 0)
└── firmware/
    └── esp32_spotify_player/   ← Szkic Arduino IDE 2 (.ino + moduły .h/.cpp)
```
