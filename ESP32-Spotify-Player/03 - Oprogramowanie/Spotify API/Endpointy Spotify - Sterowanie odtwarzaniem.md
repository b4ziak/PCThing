---
title: Endpointy Spotify - Sterowanie odtwarzaniem
created: 2026-12-21
updated: 2026-12-21
status: opracowane
tags:
  - esp32
  - spotify-player
  - spotify-api
  - endpoints
  - playback
source: https://developer.spotify.com/personal/documentation/web-api
---

# Endpointy Spotify — Sterowanie odtwarzaniem (przyciski)

Powrót do: [[Spotify API i autoryzacja]] | [[00 - Index]]

Ten dokument opisuje wszystkie endpointy potrzebne do obsługi fizycznych przycisków: **Play / Pause**, **Next (Skip)**, **Previous (Cofnij)**, odczytu stanu oraz radzenia sobie z brakiem aktywnego urządzenia.

---

## 1. Zestawienie endpointów Player API

Baza URL dla wszystkich zapytań: `https://api.spotify.com/v1`  
Każde zapytanie wymaga nagłówka: `Authorization: Bearer <ACCESS_TOKEN>`.

| Funkcja | Metoda | Endpoint | Wymagany scope | Sukces | Body zapytania |
| :--- | :---: | :--- | :--- | :---: | :--- |
| **Start / Wznów (Play)** | `PUT` | `/me/player/play` | `user-modify-playback-state` | `204` | Opcjonalny JSON (`context_uri`, `offset`, `uris`, `position_ms`) |
| **Zatrzymaj (Pause)** | `PUT` | `/me/player/pause` | `user-modify-playback-state` | `204` | Puste (`Content-Length: 0`) |
| **Następny utwór (Skip)** | `POST` | `/me/player/next` | `user-modify-playback-state` | `204` | Puste (`Content-Length: 0`) |
| **Poprzedni utwór (Back)** | `POST` | `/me/player/previous` | `user-modify-playback-state` | `204` | Puste (`Content-Length: 0`) |
| **Stan odtwarzacza** | `GET` | `/me/player` | `user-read-playback-state` | `200` lub `204` | Brak |
| **Aktualny utwór (lekki)** | `GET` | `/me/player/currently-playing` | `user-read-currently-playing` | `200` lub `204` | Brak |
| **Lista urządzeń** | `GET` | `/me/player/devices` | `user-read-playback-state` | `200` | Brak |
| **Przełącz urządzenie** | `PUT` | `/me/player` | `user-modify-playback-state` | `204` | `{"device_ids":["..."],"play":true}` |
| **Głośność (opcja)** | `PUT` | `/me/player/volume?volume_percent=50` | `user-modify-playback-state` | `204` | Puste (`Content-Length: 0`) |
| **Przewiń (opcja)** | `PUT` | `/me/player/seek?position_ms=0` | `user-modify-playback-state` | `204` | Puste (`Content-Length: 0`) |

> [!warning] Uwaga na metody HTTP i `Content-Length: 0`!
> - `/me/player/play` i `/me/player/pause` używają **`PUT`**, natomiast `/me/player/next` i `/me/player/previous` używają **`POST`**! Pomylenie metody zwraca `405 Method Not Allowed`.
> - Przy `PUT` i `POST` z pustym ciałem **zawsze wysyłaj nagłówek `Content-Length: 0`** — serwery Spotify (zwłaszcza za load balancerami) potrafią zwrócić `411 Length Required`, jeśli klient `HTTPClient` na ESP32 nie dołączy tego nagłówka!
> - Sukces to **`204 No Content`** (pusta odpowiedź) — **nie próbuj parsować odpowiedzi jako JSON**, bo parser wyrzuci błąd.

---

## 2. Szczegóły sterowania dla poszczególnych przycisków

### A. Odtwarzanie i pauzowanie (Play / Pause)

#### Wznowienie bieżącego utworu
```http
PUT https://api.spotify.com/v1/me/player/play
Authorization: Bearer <ACCESS_TOKEN>
Content-Length: 0
```
*(Opcjonalny parametr query: `?device_id=<DEVICE_ID>`)*

#### Zatrzymanie odtwarzania
```http
PUT https://api.spotify.com/v1/me/player/pause
Authorization: Bearer <ACCESS_TOKEN>
Content-Length: 0
```

#### Logika jednego przycisku `PLAY / PAUSE` (toggle)
Spotify nie ma osobnego endpointu „toggle”. Aby obsłużyć jeden przycisk:
1. ESP32 utrzymuje lokalną zmienną `bool isPlaying` synchronizowaną z `GET /v1/me/player` (pole `"is_playing"`).
2. Po wciśnięciu przycisku ESP32 **od razu** wysyła `pause` (gdy `isPlaying == true`) albo `play` (gdy `isPlaying == false`), bez robienia najpierw osobnego `GET` (oszczędność ~300–600 ms opóźnienia!).
3. Po otrzymaniu `204` zmienia lokalnie `isPlaying = !isPlaying`, a po ~500 ms robi pojedynczy `GET /v1/me/player/currently-playing`, żeby potwierdzić rzeczywisty stan.
4. Jeśli użytkownik zmienił stan na telefonie w międzyczasie (np. zapauzował), a ESP32 wyśle ponownie `pause`, API zwróci `403` (`Player command failed: Restriction violated`) — wtedy ESP32 może odczytać świeży stan i automatycznie wykonać przeciwną akcję lub zsynchronizować stan.

---

### B. Przełączanie do następnego utworu (Skip / Next)

```http
POST https://api.spotify.com/v1/me/player/next
Authorization: Bearer <ACCESS_TOKEN>
Content-Length: 0
```

- Przeskakuje do kolejnego utworu w aktywnej kolejce lub kontekście (np. następna piosenka w wybranym albumie).
- **Asynchroniczność Spotify Connect:** kod `204` oznacza, że serwer Spotify *przyjął* komendę i przekazał ją do urządzenia. Urządzenie może potrzebować **200–700 ms**, zanim zaktualizuje stan widoczny w `GET /me/player/currently-playing`.
- **Wniosek dla ESP32:** po `POST /next` nie odpytuj stanu natychmiast (0 ms), bo dostaniesz jeszcze stary tytuł! Odczekaj ok. **400–600 ms** przed pobraniem nowych metadanych utworu.

---

### C. Cofanie do poprzedniego utworu (Previous / Back)

```http
POST https://api.spotify.com/v1/me/player/previous
Authorization: Bearer <ACCESS_TOKEN>
Content-Length: 0
```

> [!tip] Pułapka UX przy `POST /me/player/previous`
> W zależności od urządzenia Spotify Connect i postępu utworu:
> - Jeśli piosenka gra już kilka sekund (zwykle > 3 s), część klientów Spotify po wywołaniu `/previous` cofa **do `0:00` bieżącego utworu**, a dopiero drugie wywołanie cofa do poprzedniej ścieżki.
> - Na innych urządzeniach `/previous` od razu przechodzi do poprzedniego utworu.
>
> **Jak zrobić to przewidywalnie w firmware ESP32?**
> - **Opcja 1 (klasyczna jak w Spotify):** pojedyncze kliknięcie = `/previous`, jeśli użytkownik chce na pewno poprzednią piosenkę w połowie utworu — klika 2 razy (lub przytrzymuje / dwuklik wysyła dwa razy `/previous` z małym odstępem).
> - **Opcja 2 (deterministyczna na bazie `progress_ms`):** jeśli lokalny `progress_ms > 3000`, pojedyncze kliknięcie robi `PUT /v1/me/player/seek?position_ms=0`, a podwójne kliknięcie (albo klik gdy `progress_ms <= 3000`) robi `POST /v1/me/player/previous`.

---

## 3. Problem „Brak aktywnego urządzenia” (`404 Not Found`)

To **najczęstszy problem** w sprzętowych kontrolerach Spotify! Jeśli aplikacja Spotify na telefonie/PC była przez pewien czas uśpiona lub nic nie grało, żaden sprzęt nie ma flagi `"is_active": true`, a wysłanie `/play`, `/pause`, `/next` kończy się kodem **`404`** (`NO_ACTIVE_DEVICE`).

### Strategia automatycznego ratowania (Auto-Wake / Fallback Device) na ESP32

```mermaid
flowchart TD
    A[Kliknięcie PLAY / wybór utworu] --> B[Wyślij PUT /me/player/play]
    B --> C{Kod odpowiedzi?}
    C -- 204 OK --> D[Sukces! Odśwież UI po 500 ms]
    C -- 404 No Active Device --> E[Wyślij GET /me/player/devices]
    E --> F{Są dostępne urządzenia?}
    F -- Tak --> G[Wybierz domyślne lub pierwsze nieograniczone urządzenie]
    G --> H[Wyślij PUT /me/player/play?device_id=ID]
    H --> I{204 OK?}
    I -- Tak --> D
    I -- Nie --> J[Wyślij PUT /me/player Transfer Playback, potem powtórz]
    F -- Nie --> K[Pokaż na ekranie / LED: Otwórz Spotify na urządzeniu]
```

#### Przykładowa odpowiedź `GET /v1/me/player/devices`:
```json
{
  "devices": [
    {
      "id": "5fbb3ba6aa454b5534c4ba43a8c7e8e45a63ad0e",
      "is_active": false,
      "is_private_session": false,
      "is_restricted": false,
      "name": "Głośnik Salon",
      "type": "Speaker",
      "volume_percent": 65
    }
  ]
}
```
> [!caution] Pole `is_restricted`
> Jeśli urządzenie ma `"is_restricted": true`, Web API **nie może** nim sterować — filtruj takie urządzenia w kodzie ESP32.

---

## 4. Odczyt stanu: `/me/player` vs `/me/player/currently-playing`

| Cecha | `GET /v1/me/player` | `GET /v1/me/player/currently-playing` |
| :--- | :--- | :--- |
| **Rozmiar JSON** | Większy (zawiera obiekt `device`, `shuffle_state`, `repeat_state`, `context`, `item`) | Mniejszy (tylko `is_playing`, `progress_ms`, `context`, `item`) |
| **Wymagany scope** | `user-read-playback-state` | `user-read-currently-playing` |
| **Gdy nic nie gra** | Zwraca `204 No Content` | Zwraca `204 No Content` |
| **Kiedy używać na ESP32** | Przy starcie ESP32 oraz gdy potrzebujesz znać `device_id`, głośność lub stan shuffle/repeat | W regularnym odświeżaniu tytułu, artysty, okładki i `is_playing` |

> [!tip] Pamiętaj o `?market=PL` (lub `additional_types=track`)
> Dodanie parametru `?market=PL` również do `GET /v1/me/player/currently-playing` usuwa z odpowiedzi tablicę `available_markets` (~185 kodów krajów w obiekcie `album` oraz w `item`), redukując rozmiar odpowiedzi z kilkunastu KB do ok. **3–5 KB**!

---

## 5. Tabela kodów błędów HTTP i reakcja firmware

| Kod HTTP | Znaczenie w Spotify API | Co powinno zrobić ESP32 |
| :---: | :--- | :--- |
| **`200 OK`** | Sukces, w body jest JSON | Sparsuj z użyciem filtra `ArduinoJson` |
| **`204 No Content`** | Sukces (komenda przyjęta) lub brak aktywnego odtwarzania przy `GET` | Nie parsuj body; przy `GET` ustaw stan `IDLE / brak odtwarzania` |
| **`401 Unauthorized`** | Wygasł `access_token` | Odśwież token przez `POST /api/token` i **ponów ostatnią komendę 1 raz** |
| **`403 Forbidden`** | Brak Premium, brak scope lub naruszenie ograniczeń (np. `pause` na już zapauzowanym) | Zaloguj komunikat błędu z pola `error.message`; przy błędzie stanu zrób `GET /me/player` |
| **`404 Not Found`** | Brak aktywnego urządzenia (`NO_ACTIVE_DEVICE`) | Uruchom procedurę Auto-Wake (`GET /me/player/devices` + `device_id`) |
| **`429 Too Many Requests`** | Przekroczony rate limit | Odczytaj nagłówek **`Retry-After`** (sekundy) i wstrzymaj WSZYSTKIE zapytania (w tym polling!) na `Retry-After + 1 s` |
| **`500 / 502 / 503`** | Chwilowy błąd po stronie Spotify | Exponential backoff (np. 1 s → 2 s → 5 s), maksymalnie 2–3 próby |
