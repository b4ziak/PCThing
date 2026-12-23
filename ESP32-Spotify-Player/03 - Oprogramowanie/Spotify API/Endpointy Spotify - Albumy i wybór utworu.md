---
title: Endpointy Spotify - Albumy i wybór utworu
created: 2026-12-21
updated: 2026-12-21
status: opracowane
tags:
  - esp32
  - spotify-player
  - spotify-api
  - albums
  - json-optimization
source: https://developer.spotify.com/personal/documentation/web-api
---

# Endpointy Spotify — Wybieranie konkretnej piosenki z konkretnego albumu

Powrót do: [[Spotify API i autoryzacja]] | [[00 - Index]]

Jednym z kluczowych wymagań projektu jest **wybranie konkretnego utworu z konkretnego albumu** za pomocą ESP32. Poniżej znajduje się analiza najlepszego sposobu realizacji tego przepływu w API Spotify z uwzględnieniem limitów Personal Tier (2026) i ograniczonej pamięci RAM w ESP32.

---

## 1. Jak uruchomić konkretną piosenkę z konkretnego albumu (kluczowy endpoint)

Używamy endpointu **`PUT https://api.spotify.com/v1/me/player/play`** z dwoma kluczowymi polami: `context_uri` (album) oraz `offset` (wybrany utwór).

### Wariant A — wybór po URI utworu (ZALECANY)
```json
{
  "context_uri": "spotify:album:4aawyAB9vmqN3uQ7FjRGTy",
  "offset": {
    "uri": "spotify:track:6rqhFgbbKwnb9MLmUQDhG6"
  },
  "position_ms": 0
}
```

### Wariant B — wybór po pozycji 0-based w albumie
```json
{
  "context_uri": "spotify:album:4aawyAB9vmqN3uQ7FjRGTy",
  "offset": {
    "position": 4
  },
  "position_ms": 0
}
```
*(Gdzie `"position": 4` oznacza **5. utwór** z kolei, ponieważ indeksowanie zaczyna się od `0`.)*

> [!important] Dlaczego `context_uri` + `offset` jest dużo lepsze niż samo `uris: ["spotify:track:..."]`?
> - Jeśli wyślesz tylko `{"uris": ["spotify:track:..."]}`, Spotify odtworzy ten jeden utwór i **zatrzyma się** (albo przejdzie do radia/kolejki), a przycisk **Next / Previous** nie będzie poruszać się po albumie!
> - Jeśli wyślesz **`context_uri` (album) + `offset` (utwór)**, Spotify startuje dokładnie od wybranej piosenki, a po niej gra dalej cały album — i fizyczne przyciski **Skip / Back** działają naturalnie w ramach tego albumu!

> [!tip] Dlaczego `offset.uri` jest bezpieczniejsze niż `offset.position`?
> W albumach wielopłytowych (CD1 / CD2) pole `track_number` resetuje się do `1` na drugiej płycie, natomiast `offset.position` liczy utwory ciągle od `0` w kolejności zwracanej przez API. Użycie `offset.uri` (`spotify:track:<id>`) eliminuje błędy indeksowania i jest odporne na wielopłytowe wydania.

---

## 2. Skąd ESP32 bierze listę albumów i listę utworów?

W zależności od tego, jaki interfejs (ekran / przyciski / enkoder / NFC / panel WWW) wybierzemy w [[Decyzje i architektura]], mamy **3 strategie** pozyskiwania albumów:

### Strategia 1: Zapisane albumy z biblioteki użytkownika (najlepsza do przeglądania na ekranie)
1. **Pobierz stronę albumów:**
   ```http
   GET https://api.spotify.com/v1/me/albums?limit=10&offset=0&market=PL
   ```
   - Wymagany scope: `user-library-read`.
   - `limit`: od 1 do 50 (dla ESP32 **zalecane `10`** — mały JSON, szybkie parsowanie, pasuje do paginacji na małym ekranie).
   - Zwraca m.in. `total` (ile masz wszystkich zapisanych albumów), `items[].album.id`, `items[].album.uri`, `items[].album.name`, `items[].album.artists[0].name`, `items[].album.total_tracks`.
2. **Po wybraniu albumu pobierz jego utwory:**
   ```http
   GET https://api.spotify.com/v1/albums/{album_id}/tracks?limit=20&offset=0&market=PL
   ```
   - Nie wymaga dodatkowego scope (działa z naszym tokenem użytkownika).
   - Zwraca lekkie obiekty `SimplifiedTrackObject`: `id`, `uri`, `name`, `track_number`, `disc_number`, `duration_ms`.
3. **Po wybraniu utworu wyślij `PUT /v1/me/player/play`** z `context_uri` + `offset.uri`.

### Strategia 2: Presety / Ulubione albumy zapisane lokalnie na ESP32 (najlepsza bez ekranu lub z tagami NFC / przyciskami szybkiego wyboru)
- W pamięci Flash (LittleFS/SPIFFS w pliku `albums.json`) albo w kodzie trzymasz listę ulubionych albumów (np. 10–30 pozycji z `name` i `album_id`), albo przypisujesz `album_id` do fizycznych przycisków / kart RFID/NFC.
- Pomijasz zapytanie `/me/albums` — po wybraniu albumu ESP32 od razu woła `GET /v1/albums/{album_id}/tracks?limit=20&offset=0&market=PL` (lub odtwarza od razu od utworu nr 0 albo konkretnego `offset`).
- **Zalety:** błyskawiczne działanie, zero zużycia RAM na listę biblioteki, działa nawet przy bardzo minimalistycznym UI (np. mały OLED 128×64 lub brak ekranu).

### Strategia 3: Wyszukiwanie albumów (`GET /v1/search`)
```http
GET https://api.spotify.com/v1/search?q=Dark%20Side%20of%20the%20Moon&type=album&limit=10&market=PL
```
- **Uwaga (zmiana Personal Tier 2026):** `limit` dla `/v1/search` w Personal Tier jest ograniczony do maksymalnie **10 wyników** na zapytanie!
- Wpisywanie nazwy albumu przyciskami na ESP32 jest uciążliwe — ta strategia ma największy sens jako **dodatkowy lokalny panel WWW serwowany przez ESP32** (otwierasz na telefonie w domowym Wi-Fi stronę ESP32, wpisujesz nazwę albumu, dodajesz do presetów lub puszczasz).

### Porównanie strategii

| Strategia | Liczba zapytań do odtworzenia utworu | Obciążenie RAM ESP32 | Potrzebny interfejs na ESP32 |
| :--- | :---: | :---: | :--- |
| **1. Biblioteka (`GET /me/albums`)** | 3 (`albums` → `tracks` → `play`) | Średnie (z paginacją `limit=10`) | Ekran (OLED/TFT) + enkoder lub przyciski góra/dół/OK |
| **2. Lokalne presety / NFC** | 1–2 (`tracks` → `play` lub samo `play`) | Bardzo niskie | Dowolny (nawet same przyciski / NFC / mały OLED) |
| **3. Wyszukiwanie (`GET /search`)** | 3 (`search` → `tracks` → `play`) | Średnie (maks. 10 wyników) | Klawiatura lub wbudowany panel WWW na ESP32 |

> [!tip] Rekomendacja dla naszego projektu
> Najlepiej połączyć **Strategię 1 (`GET /v1/me/albums` z paginacją)** + opcjonalnie **ulubione presety (Strategia 2)**. Dzięki temu nie trzeba ręcznie przepisywać ID albumów — wystarczy kliknąć serduszko (zapisz album) w aplikacji Spotify na telefonie, a album automatycznie pojawi się na ESP32!

---

## 3. Krytyczne optymalizacje JSON dla ESP32

Odpowiedzi z Spotify API są bardzo rozbudowane. Bez optymalizacji pojedyncze `GET /v1/me/albums?limit=20` potrafi mieć **150–300 KB JSON**, co natychmiast wysypie ESP32 (Out of Memory / fragmentacja sterty).

### 1. Zawsze dodawaj `?market=PL`
Jeśli nie podasz `market`, Spotify w każdym obiekcie albumu i w każdym utworze dokleja tablicę `"available_markets": ["AD", "AE", "AG", ...]` liczącą ok. 185 kodów krajów.  
Dodanie `?market=PL` (lub kodu kraju konta) **usuwa tę tablicę z odpowiedzi**, zmniejszając rozmiar JSON nawet o **70–85%**!

### 2. Mała paginacja (`limit=5..10` dla albumów, `limit=15..20` dla utworów)
- Nie pobieraj całych 50 albumów naraz — pobieraj po stronie (np. 5–8 albumów na ekranie) z użyciem `offset`.
- Dla `GET /v1/me/albums` szczególnie duże jest pole `tracks` zagnieżdżone wewnątrz każdego obiektu albumu! Dlatego przy `limit=5`–`8` i parsowaniu strumieniowym oszczędzamy dziesiątki KB RAM.

### 3. Strumieniowe parsowanie z filtrem (`ArduinoJson` Filter)
Zamiast wczytywać cały tekst HTTP do `String payload = http.getString()` (co dubluje zużycie RAM), parsuj bezpośrednio ze strumienia (`http.getStream()`) z włączonym filtrem `DeserializationOption::Filter`!

Przykładowy filtr dla `GET /v1/albums/{id}/tracks?limit=20&market=PL`:
```cpp
JsonDocument filter;
filter["total"] = true;
filter["items"][0]["uri"] = true;
filter["items"][0]["name"] = true;
filter["items"][0]["track_number"] = true;
filter["items"][0]["disc_number"] = true;
filter["items"][0]["duration_ms"] = true;

JsonDocument doc;
DeserializationError err = deserializeJson(
    doc,
    http.getStream(),
    DeserializationOption::Filter(filter)
);
```
Dzięki temu `ArduinoJson` **w locie ignoruje** wszystkie niepotrzebne pola (`external_urls`, `href`, `preview_url`, `artists` itd.) i zapisuje w RAM tylko kilka kilobajtów potrzebnych danych!

### 4. Minimalne struktury danych w C++ (bez `String` na stercie)
Aby uniknąć fragmentacji pamięci przy częstym przełączaniu albumów, używaj buforów stałej długości (`char[]`):
```cpp
struct AlbumSummary {
    char id[24];          // Spotify ID ma stałe 22 znaki + '\0'
    char name[48];        // Nazwa albumu (przycięta do szerokości ekranu)
    char artist[36];      // Główny wykonawca
    uint16_t totalTracks; // Liczba utworów w albumie
};

struct TrackSummary {
    char id[24];          // 22 znaki -> URI składamy jako "spotify:track:" + id
    char name[48];        // Tytuł utworu
    uint16_t trackNumber;
    uint8_t discNumber;
    uint32_t durationMs;
};
```
- 10 obiektów `AlbumSummary` zajmuje tylko **~1.1 KB RAM**.
- 20 obiektów `TrackSummary` zajmuje tylko **~1.6 KB RAM**.
- Zamiast trzymać pełne `spotify:track:...` (37 znaków), trzymasz samo `id` (22 znaki) i składasz URI dopiero przy wysyłaniu `PUT /v1/me/player/play`.

---

## 4. Przepływ nawigacji: Album → Utwór → Odtwarzanie

```mermaid
stateDiagram-v2
    [*] --> NowPlaying: Start ESP32
    NowPlaying --> AlbumList: Przycisk "Albumy" / klik enkodera
    AlbumList --> AlbumList: Przewijanie (paginacja offset += limit)
    AlbumList --> TrackList: Wybór albumu -> GET /albums/{id}/tracks
    TrackList --> TrackList: Przewijanie utworów (paginacja jeśli total > limit)
    TrackList --> NowPlaying: Wybór utworu -> PUT /me/player/play (context_uri + offset.uri)
    TrackList --> AlbumList: Przycisk "Wstecz"
    AlbumList --> NowPlaying: Przycisk "Wstecz"
```

> [!note] Polskie znaki (UTF-8) w tytułach albumów i utworów
> Nazwy ze Spotify API przychodzą w kodowaniu **UTF-8** (np. `ą, ć, ę, ł, ń, ó, ś, ź, ż`, ale też znaki japońskie czy emoji). Biblioteki ekranów na ESP32 (jak `U8g2`, `TFT_eSPI`, `LVGL`) wymagają albo fontu z glifami UTF-8 (Latin Extended-A), albo prostej funkcji transliteracji (`ą -> a`, `ł -> l`), jeśli używasz podstawowego fontu ASCII. Warto uwzględnić to już przy wyborze wyświetlacza w [[Sprzęt i schemat połączeń]].
