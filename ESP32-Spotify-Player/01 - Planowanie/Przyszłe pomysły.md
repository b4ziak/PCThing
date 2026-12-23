---
title: Przyszłe pomysły
created: 2026-12-23
updated: 2026-12-23
status: pomysł
tags:
  - esp32
  - spotify-player
  - pomysły
---

# Przyszłe pomysły

Powrót do: [[00 - Index]] | [[Plan działania]]

## Ekrany z korektorem

Korektor oznacza tu skaczące słupki, a nie ustawienia dźwięku. Pomysł odłożony 23.12.2026, nic z niego nie jest zrobione.

| Ekran | Co pokazuje |
|---|---|
| „Equalizer” | duże słupki prawie na cały ekran, mały tytuł, pasek postępu i godzina; przyciski pojawiają się po dotknięciu słupków |
| „Okładka + EQ” | okładka, tytuł, przyciski i pas słupków, np. pod tytułem obok okładki |

Oba dodaje się jako wpisy w tabeli ekranów i od razu pojawiają się w menu „Wybierz ekran”: [[Firmware i kod#Jak dodać ekran odtwarzania]].

### Dlaczego to nie jest proste

- Płytka tylko steruje odtwarzaniem. Dźwięk płynie ze Spotify prosto do telefonu, komputera albo głośnika.
- Lista zapytań Spotify dla aplikacji Personal nie ma analizy dźwięku (sprawdzone 23.12.2026: [Web API Reference](https://developer.spotify.com/personal/documentation/web-api/reference)).

Poziomy słupków muszą więc pochodzić skądinąd.

### Sposób 1: animacja bez dźwięku

- **Jak:** program sam wymyśla ruch słupków: niskie tony żywsze, szybki wzrost, wolniejsze opadanie, inny ruch dla każdego utworu. Na pauzie słupki opadają.
- **Co kupić:** nic.
- **Plusy:** działa zawsze, także ze słuchawkami, bez dodatkowych zapytań.
- **Minusy:** słupki nie trafiają w rytm.

### Sposób 2: mikrofon przy płytce

- **Jak:** cyfrowy mikrofon I2S (np. INMP441) słucha pokoju, a ESP32 liczy z próbek FFT (rozkład na częstotliwości) i łączy wynik w słupki.
- **Co kupić:** moduł mikrofonu I2S na 3,3 V i 5–6 przewodów. Przed zakupem sprawdzić napięcie i opis pinów w dokumentacji modułu.
- **Plusy:** działa z każdym głośnikiem, komputer nie jest potrzebny.
- **Minusy:** słyszy też rozmowy i hałas, ze słuchawkami nie pokaże nic, zajmuje najwięcej pamięci. Głośność w pokoju trzeba wyrównywać w programie.

Piny sprawdzone z obecną listą połączeń ([[Sprzęt i schemat połączeń]]), jeszcze nie na płytce:

| Mikrofon | GPIO | Dlaczego |
|---|---|---|
| SCK (zegar bitów) | 22 | wolny, nie wpływa na start płytki |
| WS (wybór kanału) | 17 | wolny; na modułach z PSRAM jest zajęty, ale ESP32-WROOM-32D nie ma PSRAM |
| SD (dane) | 34 | tylko wejście, a mikrofon tylko wysyła |
| VDD / GND / L/R | 3V3 / GND / GND | L/R do masy wybiera lewy kanał |

Piny odłożone na przyciski i enkoder (13, 14, 25, 26, 27, 32, 33) zostają wolne.

### Sposób 3: program na komputerze

- **Jak:** mały program (np. w Pythonie) nagrywa dźwięk systemu przez [WASAPI loopback](https://learn.microsoft.com/en-us/windows/win32/coreaudio/loopback-recording), liczy słupki i 20–30 razy na sekundę wysyła do płytki kilkadziesiąt bajtów przez UDP.
- **Co kupić:** nic.
- **Plusy:** dokładny, bez hałasu z pokoju, lekki dla płytki, działa ze słuchawkami podłączonymi do komputera.
- **Minusy:** działa tylko, gdy muzyka gra na tym komputerze, a program jest włączony. Nagrywa wszystkie dźwięki systemu, także powiadomienia. Nie zadziała przy wyłącznym dostępie do karty dźwiękowej ani przy dźwięku chronionym DRM; czy dotyczy to aplikacji Spotify, trzeba sprawdzić najpierw.
- **Bezpieczeństwo:** Zapora systemu Windows może zapytać o zgodę dla programu; zgodzić się tylko dla sieci prywatnej. Płytka ma przyjmować pakiety tylko z sieci lokalnej, o stałej długości i ze znanym początkiem, resztę odrzucać. Gdy pakiety przestaną przychodzić, słupki opadają.

### Porównanie

Pamięć i nakład pracy to **szacunki**, nie pomiary. Dziś w najcięższym teście z udawanym serwerem zostaje najmniej **21,9 KB** wolnej pamięci. Na prawdziwym koncie bywało mniej, 13,7–16,2 KB ([[Zużycie zasobów ESP32]]), więc mikrofon tym bardziej wymaga najpierw odzyskania pamięci.

| | Animacja | Mikrofon | Program na komputerze |
|---|---|---|---|
| Zgodność z muzyką | brak | dobra, z hałasem pokoju | najlepsza |
| Telefon lub głośnik jako źródło | tak | tak, gdy głośnik słychać | nie |
| Słuchawki | tak | nie | tak, przy komputerze |
| Zakupy | nic | mikrofon | nic |
| Nakład pracy | mały | duży | średni |
| Dodatkowa pamięć płytki | poniżej 1 KB | ok. 12–18 KB | ok. 2–4 KB |
| Co zostaje z 21,9 KB | ok. 21 KB | ok. 4–10 KB, za mało | ok. 18–20 KB |

Z czego bierze się szacunek dla mikrofonu:

| Część | Pamięć |
|---|---|
| Bufory I2S: 4 × 256 ramek × 2 kanały × 4 bajty | 8 KB |
| FFT z 256–512 próbek | 2–6 KB |
| Osobne zadanie programu | 3–4 KB |

Mniejsze bufory (4 × 128 ramek, FFT z 256 próbek) dają ok. 9–10 KB. Pamięć można brać tylko na czas pokazywania tego ekranu, ale i tak trzeba ją najpierw zmierzyć razem z okładką i szyfrowanym połączeniem.

### Zalecana kolejność

1. Animacja, ale poziomy słupków za jednym prostym interfejsem („podaj N wartości od 0 do 1 na teraz”). Ekrany nie wiedzą wtedy, skąd są poziomy.
2. Potem jedno prawdziwe źródło za tym samym interfejsem: **program na komputerze**, jeśli muzyka gra zwykle z komputera, albo **mikrofon**, jeśli zwykle z głośnika.

### O czym pamiętać

- **Ślady na panelu:** same słupki się ruszają, ale ich dolna linia, tytuł, godzina i pasek postępu też muszą zmieniać miejsce w spokojnym widoku ([[Ekrany i interfejs#Długie odtwarzanie bez dotyku]]).
- **Płynność:** przerysowywać tylko zmieniony kawałek każdego słupka, cel 20–25 klatek na sekundę, bez dużego bufora.
- **Dotyk i sieć** nie mogą zwolnić; zmierzyć czas klatki, wolną pamięć i największy blok z pełną okładką.

## Enkoder do głośności

Pokrętło zmienia głośność na urządzeniu, na którym gra muzyka (telefon, komputer, głośnik), a nie w płytce. Pomysł zapisany 23.12.2026, nic z niego nie jest zrobione.

### Sprzęt

- Enkoder obrotowy **EC11 z przyciskiem**.
- Obroty może liczyć wbudowany licznik impulsów ESP32 (PCNT), bez obciążania programu.
- Jeśli to gotowy moduł z rezystorami, zasilać go z **3,3 V, nie z 5 V**: rezystory podają napięcie zasilania na piny ESP32, a te nie znoszą 5 V.
- Sam enkoder bez płytki potrzebuje podciągania; piny 13, 32 i 33 mają je w ESP32.

Wspólny plan pinów dla enkodera i mikrofonu, sprawdzony z obecną listą połączeń ([[Sprzęt i schemat połączeń]]), jeszcze nie na płytce:

| Część | Sygnał | GPIO |
|---|---|---|
| Enkoder | A (`CLK`) | 32 |
| Enkoder | B (`DT`) | 33 |
| Enkoder | przycisk (`SW`) | 13 |
| Mikrofon | SCK | 22 |
| Mikrofon | WS | 17 |
| Mikrofon | SD | 34 |

Żaden z tych pinów nie jest używany przez ekran i dotyk (2, 4, 15, 16, 18, 19, 21, 23) ani nie decyduje o starcie płytki (0, 2, 5, 12, 15). Wolne zostają 14, 25, 26 i 27, np. na przyciski.

### Spotify

Sprawdzone w dokumentacji 23.12.2026: [ustawianie głośności](https://developer.spotify.com/documentation/web-api/reference/set-volume-for-users-playback), [stan odtwarzania](https://developer.spotify.com/documentation/web-api/reference/get-information-about-the-users-current-playback).

- Zmiana: `PUT /me/player/volume?volume_percent=0..100`. Bez `device_id` dotyczy aktywnego urządzenia. Wymaga Premium i zgody `user-modify-playback-state`, którą program już ma.
- Odczyt: `GET /me/player` zwraca `device.volume_percent` (może być puste) i `device.supports_volume`. Program i tak pobiera ten stan, więc nie trzeba dodatkowych zapytań.
- Gdy `supports_volume` to `false`: krótki napis „To urządzenie nie pozwala zmieniać głośności” i żadnego zapytania.

### Jak wysyłać

1. Nowy poziom od razu widać na ekranie.
2. Obroty zbierają się w płytce, a jedno zapytanie idzie ok. 300 ms po ostatnim ruchu.
3. Przy długim kręceniu najwyżej jedno zapytanie na sekundę, w ramach obecnego limitu 30 na minutę. Liczy się tylko ostatni poziom.
4. Przez ok. 2–3 s po zmianie pomijać starszy poziom z odpytywania, żeby pasek nie skakał z powrotem.

### Zachowanie do ustalenia

- Krok 2–5% na ząbek, przy szybkim kręceniu większy.
- Mały pasek głośności widoczny ok. 2 s po ostatnim ruchu.
- Kręcenie budzi też zgaszony ekran. Do wyboru: czy pierwszy ząbek tylko budzi, jak dotyk, czy od razu zmienia głośność.
- Przycisk: play/pauza albo wyciszenie. Wyciszenie musi pamiętać poprzedni poziom.
- Największa głośność w nocy, np. po 22:00.

Pamięć: poniżej 1 KB (szacunek). Nakład pracy: średni, bo trzeba dodać czytanie głośności, polecenie, pasek i obsługę pokrętła.

### Bez dodatkowych części

Przyciski głośności „−” i „+” na ekranie. Wysyłanie i pasek są takie same, więc można zacząć od nich, a enkoder podpiąć później.

## Ekran z tekstem piosenki

Ekran „Tekst” w stylu karaoke: tekst przewija się razem z muzyką. Pomysł zapisany 23.12.2026, nic z niego nie jest zrobione. Nakład pracy: średni, bez zakupów.

### Wygląd

- Aktualna linijka duża i jasna, poprzednia i następna przygaszone. Podświetla się cała linijka, nie pojedyncze słowa.
- Godzina i pasek postępu małe.
- Gdy tekstu nie ma: „Brak tekstu”. Gdy utwór jest bez słów: „Utwór instrumentalny”.
- Długie linijki łamią się na dwa wiersze. Czcionka musi mieć polskie litery, a znak spoza niej potrzebuje zamiennika.
- Linijki same się zmieniają, więc ślady na panelu są mniej groźne, ale godzina i pasek nadal muszą zmieniać miejsce.

### Skąd wziąć tekst

Lista zapytań Spotify dla aplikacji Personal nie ma tekstów piosenek. Darmowa baza [LRCLIB](https://lrclib.net/docs) nie wymaga klucza. Sprawdzone w jej dokumentacji 23.12.2026:

| Co | Jak |
|---|---|
| Zapytanie | `GET /api/get` z `track_name` i `artist_name`; zalecane też `album_name` i `duration` w sekundach (dopasowanie do 2 s) |
| Brak tekstu | `404` |
| Druga próba | `GET /api/search` zwraca do 20 pełnych wyników, za dużo dla płytki; lżejsze jest `/api/v2/search` (beta, bez tekstów), a potem `/api/get/{id}` |
| Pola | `syncedLyrics` (linijki z czasem), `plainLyrics` (sam tekst), `instrumental`, `hasWordSync` |
| Limit | ok. 45 zapytań na minutę bez przedstawienia się, ok. 90 z nazwą programu; może się zmienić |
| `429` i `503` | odczekać tyle, ile podaje `Retry-After`, i trochę dłużej |

**Niesprawdzone:** warunki i licencja samych tekstów (dokumentacja ich nie podaje), ile jest polskich piosenek i czy czasy pojedynczych słów do czegoś się nadają.

**Prywatność:** LRCLIB dostaje tytuł, wykonawcę i długość utworu. Dokumentacja wymaga w `User-Agent` nazwy programu, wersji i adresu strony albo e-maila. Dać neutralną nazwę i najwyżej adres repozytorium, bez e-maila.

### Pamięć

- Jedno zapytanie na utwór, tym samym jednym połączeniem co reszta, dopiero po pobraniu okładki.
- Z odpowiedzi czytać w locie tylko `syncedLyrics`. Tekst piosenki to kilka KB, ale odpowiedź zawiera go kilka razy (`plainLyrics`, `lyricsfile`).
- Gotowy tekst zapisać w nieużywanej części pamięci na pliki (0,9 MB), a w RAM trzymać tylko kilka linijek wokół aktualnej i mały spis czasów. Ograniczyć liczbę i łączny rozmiar plików.
- Szacunek, nie pomiar: 2–4 KB RAM podczas pokazywania. Dziś w najcięższym teście zostaje najmniej 21,9 KB. Szyfrowane połączenie z drugim serwerem trzeba zmierzyć osobno.

### Zgranie z muzyką

- Program pyta Spotify co 5 s. Pomiędzy zapytaniami miejsce w utworze = ostatnie `progress_ms` + czas od odpowiedzi, z poprawką o mniej więcej połowę czasu zapytania.
- Małe różnice wyrównywać powoli, a powyżej ok. 1,5 s przeskoczyć od razu (przewinięcie albo nowy utwór). Na pauzie tekst stoi.
- W ustawieniach ręczna poprawka od −2 do +2 s.
- Przewinięcie na telefonie program zauważy dopiero przy następnym zapytaniu, czyli do ok. 5 s później.

Do testów i notatek używać tylko wymyślonych linijek, nigdy prawdziwych tekstów piosenek.
