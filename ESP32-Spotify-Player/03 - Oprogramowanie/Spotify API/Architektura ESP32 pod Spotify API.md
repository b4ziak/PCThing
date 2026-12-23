---
title: Architektura ESP32 pod Spotify API
created: 2026-12-21
updated: 2026-12-21
status: opracowane
tags:
  - esp32
  - spotify-player
  - architektura
  - freertos
  - tls
source: https://developer.spotify.com/personal/documentation/web-api
---

# Architektura oprogramowania ESP32 pod Spotify Web API

Powrót do: [[Spotify API i autoryzacja]] | [[00 - Index]]

Ten dokument łączy wymagania Spotify Web API z realiami sprzętowymi **ESP32** (pamięć RAM, TLS/HTTPS, opóźnienia sieciowe, dwurdzeniowość FreeRTOS, obsługa przycisków i unikanie limitów `429`).

> [!info] Jak zrobiono to naprawdę
> Program nie używa `xQueue` ani `ArduinoJson`. Obowiązujące zasady zapytań opisuje [[Firmware i kod]].

---

## 1. Architektura dwurdzeniowa (FreeRTOS) — klucz do płynnych przycisków

Zapytania HTTPS do `api.spotify.com` trwają zazwyczaj **200–1200 ms**. Gdyby wywoływać je bezpośrednio w głównej pętli `loop()`, przyciski i ekran „zamrażałyby się” przy każdym kliknięciu lub odświeżaniu stanu.

Rozwiązanie to podział na dwa niezależne zadania (FreeRTOS tasks) komunikujące się przez kolejkę:

```mermaid
flowchart LR
    subgraph Core1["Core 1: UI i Sprzęt (szybki, nieblokujący)"]
        BTN[Przyciski / Enkoder + Debounce] --> FSM[Maszyna stanów UI]
        FSM --> DISP[Wyświetlacz OLED / TFT + LED]
        FSM -->|Wysyła komendę| Q[(Kolejka komend\nxQueue)]
    end

    subgraph Core0["Core 0: Sieć i Spotify API"]
        Q --> WORKER[Spotify Worker Task]
        WORKER --> AUTH[Token Manager\nNVS + Auto-Refresh]
        WORKER --> HTTP[Jeden klient TLS\nWiFiClientSecure + Keep-Alive]
        HTTP <--> API((Spotify Web API\nHTTPS))
        WORKER -->|Aktualizacja stanu\nMutex / Snapshot| STATE[(Shared PlayerState)]
    end

    STATE --> DISP
    STATE --> FSM
```

### Korzyści tej architektury
- **Natychmiastowy feedback na przyciski** (np. podświetlenie/ikona „wysyłanie” lub optymistyczna zmiana Play ↔ Pause w < 10 ms).
- **Bezpieczeństwo RAM dla TLS:** dokładnie **jedno** połączenie HTTPS naraz (brak ryzyka równoległego otwarcia dwóch gniazd `WiFiClientSecure`, co natychmiast zużyłoby ~100 KB RAM i zresetowało ESP32).
- **Łatwe kolejkowanie / deduplikacja kliknięć:** jeśli użytkownik szybko kliknie `Next` 3 razy, kolejka prześle komendy po kolei albo połączy szybkie przewijanie listy na ekranie zanim wyśle zapytanie sieciowe.

---

## 2. Zarządzanie TLS / HTTPS i czasem reakcji (Latencja)

### Problem: RAM i czas handshake'u TLS
- Pojedyncza sesja TLS (mbedTLS) zajmuje ok. **35–55 KB RAM**.
- Pełny handshake TLS z `api.spotify.com` na ESP32 (240 MHz) trwa ok. **400–900 ms**.

### Rozwiązania:
1. **HTTP Keep-Alive (`http.setReuse(true)`):**
   - Trzymanie otwartego połączenia `WiFiClientSecure` z `api.spotify.com` sprawia, że kolejne kliknięcia przycisków (Next, Pause, Play) omijają handshake TLS i wykonują się w **~150–300 ms**!
   - Uwaga: `accounts.spotify.com` (odświeżanie tokena raz na ~55 min) to inny host — używaj osobnego krótkotrwałego połączenia lub zamykaj bieżące przed odświeżeniem tokena i łącz ponownie z `api.spotify.com`.
2. **Weryfikacja certyfikatów SSL/TLS:**
   - W Arduino-ESP32 3.x / ESP-IDF używaj wbudowanego pakietu certyfikatów **`esp_crt_bundle`** (`client.setCACertBundle(...)`) albo root CA Spotify — dzięki temu nie musisz ręcznie aktualizować pojedynczego certyfikatu liścia przy rotacji po stronie Spotify.
   - `client.setInsecure()` traktuj wyłącznie jako szybkie rozwiązanie na etap pierwszych testów na biurku (wyłącza weryfikację tożsamości serwera).
3. **Wykorzystanie ESP32-S3 / PSRAM (opcjonalnie):**
   - Jeśli planujesz wyświetlać **okładki albumów (JPEG)** na kolorowym ekranie TFT, wybór płytki z **PSRAM** (np. ESP32-S3 N8R8 lub ESP32-WROVER) ogromnie ułatwi dekodowanie obrazków i buforowanie większych list. Do samego tekstu (OLED/mały TFT) standardowe ESP32 bez PSRAM w zupełności wystarczy.

---

## 3. Strategia synchronizacji stanu i ochrona przed `429 Too Many Requests`

Spotify Web API **nie oferuje WebSockets ani Push Notifications** dla zmian stanu odtwarzania — stan trzeba odpytywać (polling). Aby nie dostać bana czasowego `429`:

| Sytuacja | Interwał odpytywania `GET /me/player/currently-playing` | Uwagi |
| :--- | :---: | :--- |
| **Muzyka gra (`is_playing = true`)** | Co **5 sekund** (lub 3–5 s) | Pasek postępu i czas utworu ESP32 dolicza **lokalnie co 1 s** (`progress_ms += 1000`) bez zapytań do API! |
| **Zbliża się koniec utworu** | **1 jednorazowe zapytanie** ~1 s po oczekiwanym końcu utworu (`duration_ms - progress_ms`) | Natychmiastowa aktualizacja tytułu nowej piosenki bez agresywnego pollingu |
| **Muzyka zapauzowana / brak odtwarzania** | Co **15–30 sekund** | Oszczędność limitów API i prądu |
| **Po kliknięciu przycisku (Play/Pause/Next/Prev)** | **1 zapytanie po 500 ms** (i ewentualnie drugie po 1.5 s, jeśli stan jeszcze się nie zmienił) | Kompensuje asynchroniczność Spotify Connect |
| **Po otrzymaniu `429 Too Many Requests`** | **Pauza na `Retry-After + 1 s`** | Bezwzględnie wstrzymaj również polling! |

---

## 4. Przechowywanie konfiguracji i tokenów (NVS / `Preferences`)

Na ESP32 wykorzystujemy wbudowaną partycję **NVS** (przez bibliotekę `Preferences.h`), która przeżywa restart zasilania i aktualizację firmware (OTA / USB):

| Klucz w NVS | Typ | Opis |
| :--- | :--- | :--- |
| `wifi_ssid` / `wifi_pass` | `string` | Dane sieci Wi-Fi (lub zarządzane przez WiFiManager) |
| `sp_client_id` | `string` | Client ID z Spotify Developer Dashboard |
| `sp_client_sec` | `string` | Client Secret (niepotrzebny przy PKCE) |
| `sp_refresh` | `string` | Aktualny `refresh_token` (nadpisywany przy rotacji!) |
| `sp_def_dev` | `string` | ID domyślnego urządzenia Spotify Connect (do Auto-Wake przy `404`) |
| `sp_market` | `string` | Kod rynku, np. `"PL"` |

> [!tip] Bezpieczne zarządzanie cyklem życia NVS
> Zapisuj `sp_refresh` do NVS **tylko wtedy**, gdy nowy token faktycznie różni się od poprzedniego (`strcmp != 0`), aby niepotrzebnie nie zużywać cykli zapisu pamięci Flash. `access_token` trzymaj **wyłącznie w RAM** (i tak wygasa po godzinie).

---

## 5. Wstępna koncepcja obsługi przycisków i nawigacji

Pod wymagania projektu (*Play/Pause, Skip, Cofanie, wybór konkretnej piosenki z konkretnego albumu*) bardzo dobrze sprawdzają się dwa układy sterowania:

### Układ A: 4 przyciski dedykowane + enkoder obrotowy z przyciskiem (NAJWYGODNIEJSZY)
- **Przycisk 1:** `Play / Pause`
- **Przycisk 2:** `Previous` (krótkie kliknięcie: poprzedni / początek; dwuklik: wymuszone cofnięcie)
- **Przycisk 3:** `Next`
- **Przycisk 4:** `Back / Mode` (powrót z listy utworów → albumy → ekran „Teraz odtwarzane”)
- **Enkoder obrotowy (EC11):**
  - Na ekranie *Teraz odtwarzane*: obrót = **głośność** (`PUT /me/player/volume` z debouncem 250 ms!), klik = wejście do listy **Albumów**.
  - Na liście *Albumów / Utworów*: obrót = przewijanie pozycji, klik = wejście do albumu / odtworzenie wybranej piosenki.

### Układ B: Same przyciski (np. 5–6 przycisków tact switch, bez enkodera)
- `Play/Pause`, `Prev`, `Next` (w trybie menu mogą też pełnić rolę `Wstecz / Góra / Dół` lub osobne przyciski nawigacyjne `Up`, `Down`, `Select/OK`, `Back`).

### Debouncing i ochrona przed spamowaniem API
- Sprzętowo/programowo debounce przycisków **30–50 ms**.
- Dla głośności (enkoder) — **coalescing / throttle**: nie wysyłaj zapytania na każdy „ząbek” enkodera! Zbieraj zmianę głośności lokalnie i wyślij **jedno** zapytanie `PUT /me/player/volume` po **250–300 ms** od zatrzymania kręcenia gałką.

---

## 6. Otwarte decyzje projektowe przed kodowaniem

Do ustalenia w kolejnym kroku (zapiszemy je w [[Decyzje i architektura]] oraz [[Sprzęt i schemat połączeń]]):
1. **Model ESP32:** klasyczne ESP32 (WROOM) czy ESP32-S3 (z PSRAM, np. pod kolorowy ekran i okładki albumów)?
2. **Wyświetlacz:** czy planujesz ekran (np. OLED 0.96"/1.3" SSD1306/SH1106, kolorowy TFT ST7789/ILI9341) do przeglądania albumów i piosenek, czy sterowanie z panelu WWW / presetów?
3. **Sterowanie fizyczne:** same przyciski, czy przyciski + enkoder obrotowy?
4. **Środowisko programistyczne:** PlatformIO (VS Code) czy Arduino IDE?
5. **Urządzenie docelowe audio:** telefon/PC/głośnik przez Spotify Connect, czy planujesz w przyszłości także własny odbiornik audio (np. Raspberry Pi z `librespot`)?
