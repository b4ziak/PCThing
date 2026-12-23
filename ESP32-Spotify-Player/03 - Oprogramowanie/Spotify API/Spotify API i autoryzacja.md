---
title: Spotify API i autoryzacja
created: 2026-12-21
updated: 2026-12-22
status: opracowane
tags:
  - esp32
  - spotify-player
  - spotify-api
  - oauth
  - dokumentacja
source: https://developer.spotify.com/personal/documentation/web-api
---

# Spotify Web API (Personal Tier) i autoryzacja na ESP32

Powrót do: [[00 - Index]]

> [!abstract] Podsumowanie analizy
> Niniejsza analiza opiera się na aktualnej dokumentacji **Spotify Web API — Personal Tier** (`developer.spotify.com/personal/documentation/web-api`, stan po zmianach platformy w 2026 r.) pod kątem budowy kontrolera na **ESP32** z obsługą Play/Pause, Next/Previous oraz wybierania konkretnego utworu z konkretnego albumu.

## Nawigacja po analizie API

- [[Endpointy Spotify - Sterowanie odtwarzaniem]] — Play/Pause, Next/Previous, stan odtwarzania, urządzenia, obsługa błędów
- [[Endpointy Spotify - Albumy i wybór utworu]] — pobieranie albumów, listy ścieżek, uruchamianie konkretnego utworu w kontekście albumu, optymalizacja JSON
- [[Architektura ESP32 pod Spotify API]] — ograniczenia RAM/TLS, Keep-Alive, FreeRTOS, polling bez `429`, NVS i UX przycisków

---

## 1. Fundamentalna zasada: Spotify Web API to pilot, nie odtwarzacz audio

> [!important] Kluczowe ograniczenie architektoniczne
> **Spotify Web API nie udostępnia strumienia audio (MP3/OGG/PCM).** Służy wyłącznie do **zdalnego sterowania** (Spotify Connect) oraz pobierania metadanych (albumy, utwory, okładki, stan odtwarzania).

Oznacza to, że ESP32 z oficjalnym Web API działa jako **fizyczny kontroler (pilot)**, a sama muzyka musi grać na aktywnym urządzeniu Spotify Connect:
- komputer (aplikacja Spotify Desktop / Web Player),
- smartfon / tablet z aplikacją Spotify,
- głośnik z obsługą Spotify Connect (np. Sonos, Google Nest, amplituner),
- minikomputer np. Raspberry Pi z `librespot` / `raspotify` (świetne połączenie, jeśli chcesz zrobić całkowicie samodzielny odtwarzacz z własnym głośnikiem).

> [!note] A co jeśli dźwięk miałby wychodzić bezpośrednio z ESP32?
> Oficjalne Spotify Web API na to nie pozwala. Istnieją nieoficjalne projekty open-source (np. `cspot` na ESP32 z DAC I2S + PSRAM), ale korzystają z nieudokumentowanego protokołu Spotify Connect i nie podlegają dokumentacji Web API — przy zmianach po stronie Spotify mogą przestać działać. Oficjalny Web API + aktywne urządzenie Spotify Connect to ścieżka stabilna i w pełni wspierana.

---

## 2. Zasady Spotify Web API — Personal Tier (2026)

W 2026 roku Spotify podzieliło platformę deweloperską na poziomy **Personal**, **Business** i **Partner**. Dla projektu hobbystycznego na ESP32 właściwy jest **Personal Tier** (dawny *Development Mode*):

| Wymaganie / Limit | Wartość w Personal Tier | Wpływ na projekt ESP32 |
| :--- | :--- | :--- |
| **Konto Spotify Premium** | **Wymagane** (dla właściciela aplikacji i do sterowania odtwarzaniem) | Bez Premium endpointy `/me/player/*` zwrócą `403 Forbidden` |
| **Maks. liczba użytkowników** | Do **5** ręcznie dodanych użytkowników (allowlist w Dashboardzie) | Wystarczające dla projektu osobistego / domowego |
| **Liczba aplikacji (Client ID)** | Do 25 na konto | Bez ograniczeń praktycznych dla naszego projektu |
| **Limit wyników `/v1/search`** | Maks. **10** elementów na zapytanie | Ważne przy ewentualnym wyszukiwaniu albumów — patrz [[Endpointy Spotify - Albumy i wybór utworu]] |
| **Czas życia `access_token`** | **3600 sekund** (1 godzina) | ESP32 musi automatycznie odświeżać token w tle |
| **Czas życia `refresh_token`** | **6 miesięcy** (wymuszane przez Spotify) | Po 6 mies. API zwróci `invalid_grant` — potrzebna prosta procedura ponownej autoryzacji |
| **Redirect URI** | Tylko `https://...` lub jawny loopback `http://127.0.0.1:<port>/...` (lub `[::1]`) | **`localhost` oraz prywatne IP LAN (`http://192.168.x.x`) są zablokowane!** |

---

## 3. Wymagane uprawnienia (OAuth Scopes)

Aby obsłużyć wszystkie zakładane funkcje (Play/Pause, Skip/Back, odczyt stanu, przełączanie urządzenia oraz przeglądanie zapisanych albumów), potrzebujemy **6 scopes** (dwa ostatnie dodane 22.12.2026, patrz [[Ekrany i interfejs]]):

| Scope | Cel użycia w ESP32 |
| :--- | :--- |
| `user-modify-playback-state` | Play, Pause, Next, Previous, wybór konkretnej piosenki z albumu, Transfer Playback, regulacja głośności |
| `user-read-playback-state` | Odczyt pełnego stanu odtwarzacza (`is_playing`, urządzenie, postęp, głośność) oraz lista dostępnych urządzeń (`/devices`) |
| `user-read-currently-playing` | Lekki odczyt aktualnie granego utworu (mniejszy JSON niż pełny `/me/player`) |
| `user-library-read` | Odczyt zapisanych albumów użytkownika (`GET /v1/me/albums`) do wyboru albumu z biblioteki |
| `user-read-recently-played` | Ostatnio odtwarzane utwory, z których powstaje lista 6 ostatnich albumów |
| `user-library-modify` | Dodawanie i usuwanie polubień *(do potwierdzenia przy testach API)* |

> [!tip] Minimalizacja uprawnień
> Jeśli zrezygnujesz z pobierania zapisanych albumów z konta (i zamiast tego będziesz używać ręcznie wpisanej listy ulubionych `album_id` na ESP32), scope `user-library-read` nie jest potrzebny, bo `GET /v1/albums/{id}/tracks` działa bez niego. Warto jednak dodać `user-library-read` od razu przy pierwszej autoryzacji, żeby nie przechodzić jej ponownie później.

---

## 4. Autoryzacja OAuth 2.0 na ESP32 — jak obejść blokadę `192.168.x.x`

### Dlaczego klasyczne „OAuth bezpośrednio na ESP32” ma problem?
Spotify wymaga, aby Redirect URI było:
- pod adresem `https://` (z zaufanym certyfikatem), **albo**
- jawnym adresem loopback: `http://127.0.0.1:8888/callback`.

Zwykły serwer HTTP postawiony na ESP32 pod adresem np. `http://192.168.1.50/callback` zostanie **odrzucony przez Spotify Dashboard**.

### Rekomendowane rozwiązanie dla projektu Personal (najprostsze i niezawodne)

Zastosowanie **Authorization Code Flow** z jednorazowym skryptem pomocniczym na komputerze (PC/laptop) + zapisem `refresh_token` na ESP32:

```mermaid
sequenceDiagram
    participant U as Użytkownik (Przeglądarka na PC)
    participant H as Skrypt pomocniczy (127.0.0.1:8888)
    participant S as Spotify Accounts (accounts.spotify.com)
    participant E as ESP32 (NVS / Preferences)

    Note over U,H: Jednorazowa konfiguracja (raz na 6 miesięcy)
    U->>S: Otwiera /authorize z redirect_uri=http://127.0.0.1:8888/callback
    S-->>U: Logowanie i zgoda na scopes
    S-->>H: Redirect z ?code=AUTH_CODE
    H->>S: POST /api/token (code + Client ID + Client Secret)
    S-->>H: access_token + refresh_token
    H->>E: Zapis refresh_token (przez Serial / stronę WWW ESP32 / config)

    Note over E,S: Codzienna praca autonomiczna ESP32
    loop Co ~50–55 minut (lub przy 401)
        E->>S: POST /api/token (grant_type=refresh_token)
        S-->>E: Nowy access_token (i opcjonalnie nowy refresh_token)
        E->>E: Jeśli przyszedł nowy refresh_token -> zapisz w NVS
    end
```

### Szczegóły odświeżania tokena na ESP32 (Wybrany wariant: OAuth 2.0 PKCE)

Ponieważ wybraliśmy **Authorization Code Flow z PKCE** (patrz [[Decyzje i architektura]]), ESP32 **nie musi przechowywać `Client Secret`** w firmware!

- **Endpoint:** `POST https://accounts.spotify.com/api/token`
- **Nagłówki:**
  - `Content-Type: application/x-www-form-urlencoded`
- **Body (PKCE):**
  ```text
  grant_type=refresh_token&refresh_token=<TWÓJ_REFRESH_TOKEN>&client_id=<TWÓJ_CLIENT_ID>
  ```
  *(W klasycznym Authorization Code Flow bez PKCE zamiast `client_id` w body wysyła się nagłówek `Authorization: Basic <base64(CLIENT_ID:CLIENT_SECRET)>`.)*
- **Odpowiedź (`200 OK`):**
  ```json
  {
    "access_token": "BQA...",
    "token_type": "Bearer",
    "expires_in": 3600,
    "scope": "user-modify-playback-state user-read-playback-state user-read-currently-playing user-library-read user-read-recently-played user-library-modify"
  }
  ```

> [!warning] Obsługa rotacji i wygasania `refresh_token`
> 1. **Rotacja tokena (szczególnie ważna w PKCE!):** Przy odświeżaniu tokena w trybie PKCE Spotify regularnie zwraca **nowe pole `refresh_token`** i może unieważnić stare. Jeśli w odpowiedzi JSON pojawia się `refresh_token`, ESP32 **musi natychmiast nadpisać** stary token w pamięci nieulotnej (NVS / `Preferences`).
> 2. **Wygaśnięcie po 6 miesiącach:** Jeśli `POST /api/token` zwróci `400 Bad Request` z `"error": "invalid_grant"`, token wygasł lub został unieważniony. ESP32 wyświetla ekran *NeedAuth* i przyjmuje nowy `refresh_token` przez swoją lokalną stronę WWW (`http://esp32-spotify.local/setup`) bez potrzeby podłączania kabla USB.

### Alternatywy dla autoryzacji
1. **Authorization Code + PKCE** — działa bez `Client Secret` w kodzie firmware (zalecane, jeśli kiedyś udostępnisz kod lub urządzenie komuś innemu; przy odświeżaniu tokena wysyła się wtedy `client_id` w body zamiast nagłówka `Basic`).
2. **Lokalny panel konfiguracyjny ESP32 z wklejeniem `refresh_token`** — ESP32 wystawia w sieci domowej stronę np. `http://esp32-spotify.local/setup`, gdzie po 6 miesiącach wklejasz nowy token wygenerowany skryptem na PC bez ponownego wgrywania firmware!

---

## 5. Konfiguracja aplikacji w Spotify Developer Dashboard (Checklista)

- [ ] Zaloguj się na `https://developer.spotify.com/dashboard` kontem z aktywnym **Spotify Premium**
- [ ] Utwórz nową aplikację (*Create app*) w trybie **Personal**
- [ ] W polu **Redirect URIs** dodaj dokładnie: `http://127.0.0.1:8888/callback`
- [ ] Zaznacz dostęp do **Web API**
- [ ] Zapisz `Client ID` oraz `Client Secret` (trzymaj poza repozytorium Git — np. w `secrets.h` dodanym do `.gitignore`)
- [ ] W zakładce *User Management* sprawdź, czy Twoje konto (i ewentualni domownicy, maks. 5 osób) jest na liście dozwolonych użytkowników
