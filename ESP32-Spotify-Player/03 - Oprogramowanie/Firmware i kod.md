---
title: Firmware i kod
created: 2026-12-21
updated: 2026-12-23
status: w-trakcie
tags:
  - esp32
  - spotify-player
  - software
  - firmware
---

# Firmware i kod (Arduino IDE 2)

Powrót do: [[00 - Index]] | [[Plan działania]] | [[Architektura ESP32 pod Spotify API]]

Projekt firmware dzielimy na małe, czytelne pliki `.h` / `.cpp` w jednym folderze szkicu `esp32_spotify_player/`, dzięki czemu Arduino IDE 2 otwiera je automatycznie jako osobne zakładki i łatwo testować każdy moduł osobno.

---

## 1. Docelowa struktura modułów

> [!info] Stan na 23.12.2026: prawdziwe Spotify wgrane
> Program łączy się ze Spotify, gdy dostanie refresh token. Sprawdzony tylko z **udawanym serwerem**; na prawdziwym koncie jeszcze nie. Wersja na zmyślonych danych została jako opcja kompilacji.

```text
firmware/esp32_spotify_player/
├── esp32_spotify_player.ino    ← setup(), uruchomienie FreeRTOS tasks (Core 0 / Core 1)
├── AppConfig.h                 ← stałe (piny, timeouty, interwały pollingu, market "PL")
├── AppTypes.h                  ← struktury: PlayerState, AlbumSummary, TrackSummary, DeviceInfo, Command
├── StorageManager.h / .cpp     ← zapis i odczyt NVS (Preferences): jasność, widok, 6 albumów, kalibracja dotyku, client_id, refresh_token
├── SpotifySource.h             ← wspólny interfejs danych dla ekranów: SpotifyWorker albo FakeSpotify (zmyślone dane)
├── SpotifyWorker.h / .cpp      ← zadanie na Core 0: polecenia, odpytywanie stanu, okładki, błędy i ponowienia
├── SpotifyClient.h / .cpp      ← zapytania Spotify i czytanie odpowiedzi
├── AuthManager.h / .cpp        ← PKCE: odświeżanie dostępu, zapis nowego refresh tokena, invalid_grant
├── HttpKlient.h / .cpp         ← jedyne miejsce, które wysyła: limit na minutę, cisza po 429, Keep-Alive, licznik w logu
├── JsonStrumien.h / .cpp       ← czyta JSON w locie, bez trzymania całej odpowiedzi (zamiast ArduinoJson)
├── OkladkaJpg.h / .cpp         ← zmniejsza okładkę i wybiera jej główną barwę; ożywia ją tonTla w Rysowanie.cpp
├── SiecSpotify.h               ← połączenie TLS z kontrolą certyfikatu
├── WebSetupServer.h / .cpp     ← portal Wi-Fi i strona http://esp32-spotify.local/setup
├── Lcd.h                       ← LovyanGFX 1.3.1: piny ekranu i dotyku, 40 MHz
├── Rysowanie.h / .cpp          ← paski obrazu, tekst, ikony; Zasoby.h i Ikony.h tworzy narzedzia/generuj_zasoby.py
├── EkranZegara.h / .cpp        ← zegar z przyciemnionym krajobrazem (ScenaZegara.h)
├── Platforma.h                 ← to, czego ekrany potrzebują od płytki; pozwala testować je na komputerze (narzedzia/podglad)
├── WidokiOdtwarzania.h / .cpp  ← ekrany odtwarzania do wyboru w menu, tabela `WIDOKI`
├── Glosnosc.h / .cpp           ← wspólne zmienianie głośności dla suwaka i enkodera: poziom, kroki, kiedy wysłać
├── GlownySuwak.h               ← wspólny suwak dla palca i gałki: zakres, krok, zmiana, zapis po ostatnim ruchu
├── SuwakGlosnosci.h / .cpp     ← ikona głośnika i suwak na ekranie odtwarzania
├── Enkoder.h / .cpp            ← gałka EC11 na pinach 32, 33 i 27, zbocza liczy sprzętowy licznik (PCNT)
├── EnkoderLogika.h             ← ząbki, kierunek, szybkość i drgania styków, bez pinów, więc testuje się na komputerze
├── LogZasobow.h                ← raz na minutę linia ZASOBY: rdzenie, pamięć, stosy, sygnał, zapytania
├── TabelaUstawien.h / .cpp     ← wiersze ekranu „Ustawienia”, używane też przy zapisie
├── DisplayManager.h / .cpp     ← wszystkie ekrany i przejścia między nimi, inteligentne Previous (Core 1)
└── InputManager.h / .cpp       ← filtrowanie dotyku i kalibracja; w v2: łatwe dopięcie fizycznych przycisków na tych samych `SpotifyCommand`
```

---

## 2. Kluczowe typy danych i komendy (komunikacja Core 1 → Core 0)

Przyciski i ekran dotykowy **nigdy** nie wywołują sieci bezpośrednio. Zostawiają `SpotifyCommand`, a wysyła go `SpotifyWorker`. Zamiast kolejki każdy rodzaj polecenia ma jedno miejsce, więc szybkie stukanie nie tworzy zaległości:

```cpp
enum class CommandType : uint8_t {
    TOGGLE_PLAY_PAUSE,
    PLAY,
    PAUSE,
    NEXT_TRACK,
    PREV_TRACK,
    SEEK_ZERO,
    SET_REPEAT,           // payload: wyłączone / album / utwór
    SET_LIKED,            // payload: 0 / 1
    PLAY_ALBUM,           // payload: albumId
    PLAY_ALBUM_TRACK,     // payload: albumId + trackId
    FETCH_CURRENT_STATE,
    FETCH_ALBUM_TRACKS,   // payload: albumId
    FETCH_DEVICES,
    TRANSFER_DEVICE,      // payload: deviceId
    FETCH_RECENT,
    RETRY,                // „Spróbuj ponownie” na ekranie błędu
    SET_VOLUME            // payload: 0–100, wartość pośrednia albo końcowa
};
```

### Zasady zapytań do Spotify

| Co | Jak działa |
|---|---|
| Limit | najwyżej **30 zapytań w dowolnej minucie**; odpytywanie stanu staje przy 24, reszta jest dla dotyku |
| Okładki | osobny serwer i osobny limit: 20 na minutę |
| Odpytywanie | co 5 s, gdy gra; co 20 s na pauzie; co 30 s, gdy nic nie gra |
| Po poleceniu | sprawdzenie po 0,5 s, drugie tylko, gdy Spotify jeszcze nie nadążył |
| Szybkie stukanie | najwyżej jedno polecenie danego rodzaju na 0,4 s, liczy się ostatni wybór; starsze niż 5 s przepada |
| `429` | pełna cisza przez `Retry-After` + 1 s; bez tego nagłówka 61 s. Dłuższa niż 30 s przetrwa restart |
| `5xx`, brak odpowiedzi | ponowienia po 1, 2 i 5 s, potem jedna próba co 30 s |
| `401` | jedno odświeżenie dostępu i jedno ponowienie |
| `invalid_grant` | ekran logowania i żadnych zapytań do czasu nowego tokena |
| `404` brak urządzenia | wybór urządzenia, potem od razu rusza to, co było wybrane |
| Głośność | w trakcie zmieniania najwyżej co 700 ms, wartość końcowa 300 ms po ostatnim ruchu; osobne zasady niżej |
| Ostatnie albumy | tylko po otwarciu ekranu, najwyżej raz na minutę |

„Następny” i „poprzedni” nigdy nie są ponawiane, żeby nie przeskoczyć dwóch utworów.

### Głośność

`Glosnosc` dostaje kroki (`zmien`) albo gotowy poziom (`ustaw`) i nie wie, czy to palec, czy enkoder. Wysyła `SpotifyWorker`, zawsze po innych poleceniach i po odpytywaniu:

- Wartości pośrednie idą tylko poniżej 18 zapytań w ostatniej minucie. Końcowe do 22 bez ograniczeń, a do 26 na zmianę z odpytywaniem. Reszta limitu zostaje dla dotyku.
- Przez 3 s po zmianie odczytany poziom jest pomijany, żeby suwak nie skakał z powrotem. Inne urządzenie liczy się od razu, a stara zmiana wtedy przepada.
- `403` przywraca prawdziwy poziom i ukrywa głośnik do zmiany urządzenia. Brak urządzenia (`204`) ukrywa go dopiero po drugiej takiej odpowiedzi, sprawdzanej po 3 s, żeby nie mrugał; po `404` wystarczy jedna. Po `429` obowiązuje zwykła cisza.
- Po trzech nieudanych próbach albo po minucie czekania zmiana przepada i wraca prawdziwy poziom.

### Gałka EC11

- Licznik impulsów (PCNT) liczy wszystkie zbocza obu styków, także gdy program rysuje. Filtr sprzętowy usuwa zakłócenia krótsze niż 10 µs, a drganie jednego styku znosi się samo (+1 i −1).
- Ząbek ma 4 zbocza albo 2, zależnie od egzemplarza. Program rozpoznaje to po pozycji spoczynkowej i zapamiętuje (`galka_zb`).
- Szybkość liczy się z odstępu ząbków: od 120 ms 2%, od 60 ms 4%, krócej 6%. Po zmianie kierunku znowu 2%.
- Przycisk: 25 ms bez zmian, żeby pominąć drgania. Zwarty od włączenia płytki jest pomijany do puszczenia.
- Co minutę port szeregowy dostaje linię `GALKA` z liczbą zboczy, ząbków, naciśnięć i wybudzeń.
- W wersji `serwer` polecenia `g` i `p` zwierają te piny od środka, więc odczyt można sprawdzić bez gałki.

### Jak dodać ekran odtwarzania

Cały ekran to jeden wpis w tabeli `WIDOKI` na końcu `WidokiOdtwarzania.cpp`. Menu, zapis wyboru i spokojny widok działają wtedy same.

1. Wybierz nowy numer `id` (0 i 1 są zajęte, 200–206 służą testom). Numer jest zapisywany w pamięci płytki, więc nigdy go nie zmieniaj ani nie używaj drugi raz.
2. Napisz funkcje i wpisz je do tabeli:

| Pole | Co robi |
|---|---|
| `tytul` | krótki tytuł do menu, do ok. 10 znaków |
| `miniatura` | mały rysunek 99 × 66 px do menu |
| `rysuj` | cały ekran razem z tłem; górne ikony i godzinę dorysowuje program. Gdy `k.schowane` albo `k.suwak`, pominąć przyciski, a resztę zostawić na miejscu |
| `odswiez` | wywoływane bez przerwy; ma przerysować tylko to, co się zmieniło, przez `k.maluj()` |
| `dotyk` | dotknięcia poza górnymi ikonami |
| `okladka` | gdzie stoi okładka 200 × 200, albo `nullptr` |
| `ileCichych`, `rysujCichy`, `godzinaCicha` | układy spokojnego widoku; każdy element w każdym układzie gdzie indziej |
| `glosnosc` | gdzie stoi ikona głośnika i które miejsce zasłania suwak, albo `nullptr` |
| `suwak` | główny suwak ekranu (`GlownySuwak`), albo `nullptr` |
| `start`, `koniec` | branie i oddawanie pamięci, tylko gdy ekran jej potrzebuje; inaczej `nullptr` |

**Gdy głównym elementem ekranu jest suwak, podaj go w polu `suwak`: gałka sama zmienia wtedy jego, a bez tego głośność.** Suwak to klasa pochodna `GlownySuwak`: zakres, krok na ząbek, `daj`, `ustaw` i `zatwierdz` (np. zapis po ostatnim ruchu). Otwarty suwak głośności ma pierwszeństwo. Ekrany spoza tej tabeli podają swój suwak w `DisplayManager::glownySuwak()`, jak „Jasność”.

3. Jeśli ekran ma tylko inny układ pięciu przycisków, wystarczy nowa stała `Uklad` i gotowe funkcje, tak jak robi to „Przyciski”.
4. Sprawdź obrazy z `narzedzia/podglad/podglad.sh`, potem wgraj wersję `serwer` i na końcu zwykłą.

Reszta programu nie sprawdza, który ekran jest wybrany. Nieznany numer w pamięci oznacza „Okładkę”. Numery 0 i 1 są takie same jak w zapisie sprzed menu, więc stary wybór pasuje bez przeliczania.

### Jak dodać ustawienie

1. W `AppTypes.h` dopisz pole do `struct Ustawienia`, razem z wartością domyślną.
2. W `TabelaUstawien.cpp` dopisz wiersz: klucz, tytuł, opis dla „włączone” i „wyłączone”, rodzaj i `POLE(nazwa pola)`.
3. Użyj `ust.nazwa_pola` tam, gdzie ma działać.

Ekran, zapis i odczyt korzystają z tej samej tabeli. Klucz ma najwyżej 13 znaków i nie wolno go potem zmieniać. Gdy w pamięci płytki nie ma zapisu, zostaje wartość domyślna. Jedyny rodzaj to na razie przełącznik. Powyżej 4 wierszy pojawiają się strzałki.

### Pogoda w zegarze

- `SpotifyWorker` pobiera ją tym samym jedynym połączeniem co Spotify i tylko wtedy, gdy nic innego nie czeka. Ma własny limit (4 na minutę), a `429` z Open-Meteo nie zatrzymuje Spotify.
- Po błędzie następna próba jest po 5 minutach (po `4xx` po 20).
- Miejsce jest zapisane tylko w pamięci płytki (NVS, klucz `miejsce`). W kodzie domyślnie jest środek Polski.
- Efekty są w `EfektyPogody.h`. Każdy piksel zależy tylko od czasu, więc przerysowuje się małe prostokąty wokół kropel i po 8 wierszy chmur na klatkę, bez bufora całego ekranu.

| Efekt | Średni czas klatki (co 60 ms) |
|---|---|
| Bezchmurnie | brak animacji |
| Chmury, mgła | 8–9 ms |
| Mżawka, słaby deszcz, śnieg | 17–22 ms |
| Burza | 44 ms |
| Ulewa | 50 ms |

Przy zmianie pogody i co minutę cały ekran rysuje się raz z góry na dół, po kawałku, razem ok. 0,3 s. Pamięć na zegarze z pogodą: wolne 40–42 KB, najmniej 31 KB, największy blok 32–37 KB.

### Strona konfiguracji (token i miejsce pogody)

Działa tylko, gdy ekran pokazuje kod, najwyżej 10 minut. Zapis wymaga tego kodu; po pięciu złych próbach strona się zamyka. Token nie jest nigdy pokazywany ani zapisywany w logu. Strona nie jest szyfrowana (`http`), więc token idzie siecią domową otwartym tekstem.

### Pamięć

> [!warning] `ESP.getFreeHeap()` zawyża
> Liczy też ok. 41 KB IRAM, w którym nie da się trzymać zwykłych danych. Prawdziwy zapas pokazuje `heap_caps_get_free_size(MALLOC_CAP_8BIT)`.

- Co minutę port szeregowy dostaje linię `ZASOBY` bez danych konta i sieci. Komplet pomiarów: [[Zużycie zasobów ESP32]].
- Bez połączenia wolne jest ok. 88 KB, szyfrowane połączenie zajmuje ok. 48 KB. Pomiar na prawdziwym Spotify:

| Sytuacja | Wolne | Największy blok |
|---|---|---|
| Zegar, połączenie otwarte (35 min) | 49 KB, bez spadku | 39 KB |
| Wszystkie okładki i połączenie | 22–27 KB, najmniej 13,7 KB | 12–21 KB |

- Duża okładka (do ok. 44 KB) leży w IRAM, a co się nie zmieści, w zwykłej pamięci; czyta się ją tylko przez `obrazCzytaj()`.
- Brak pamięci zamyka połączenie i ponawia próbę, zamiast restartować płytkę.

### Budowanie i testy

| Polecenie w WSL | Wynik |
|---|---|
| `narzedzia/buduj.sh wgraj` | prawdziwe Spotify |
| `narzedzia/buduj.sh wgraj test` | zmyślone dane, bez połączeń |
| `narzedzia/buduj.sh wgraj serwer` | płytka rozmawia z udawanym serwerem na komputerze |
| `narzedzia/buduj.sh wgraj proba` | prawdziwe Spotify, tylko odczyt: polecenia zmieniające cokolwiek na koncie są zablokowane |
| `narzedzia/test_api/test_api.sh <katalog>` | test zapytań na komputerze (129 sprawdzeń) |
| `narzedzia/test_galki/test_galki.sh` | odczyt gałki na komputerze (26 sprawdzeń) |
| `narzedzia/podglad/pogoda.sh <katalog>` | obrazy efektów pogody i kontrola, czy animacja nie zostawia śladów |

---

## 3. Mapa ekranów aplikacji (UI State Machine)

```mermaid
stateDiagram-v2
    [*] --> Start: Zasilanie
    Start --> Odtwarzanie: Wi-Fi połączone
    Start --> KonfiguracjaWiFi: Brak zapisanej sieci
    KonfiguracjaWiFi --> Start: Sieć zapisana lub Anuluj

    Odtwarzanie --> Albumy: Ikona albumów
    Albumy --> Utwory: Dotknięcie albumu
    Utwory --> Odtwarzanie: Dotknięcie utworu lub zielone „graj”
    Odtwarzanie --> Urzadzenia: Ikona urządzeń
    Urzadzenia --> Odtwarzanie: Wybór urządzenia
    Odtwarzanie --> Jasnosc: Ikona jasności
    Odtwarzanie --> MenuEkranow: Ikona kafelków
    MenuEkranow --> Odtwarzanie: Wybór, wstecz lub 2 min
    MenuEkranow --> Ustawienia: Zębatka
    Ustawienia --> MenuEkranow: Wstecz
    Ustawienia --> Odtwarzanie: 2 min

    Odtwarzanie --> Zegar: 2 min bez muzyki i dotykania
    Zegar --> Odtwarzanie: Dotknięcie lub start muzyki
    Blad --> Logowanie: Wpisz token
    Logowanie --> Odtwarzanie: Token zapisany
    Logowanie --> Blad: Anuluj lub 10 min
    Odtwarzanie --> Blad: Wi-Fi, token, urządzenie, Premium
    Blad --> KonfiguracjaWiFi: Zmień sieć
    Blad --> Urzadzenia: Wybierz urządzenie
    Blad --> Odtwarzanie: Błąd minął
```

Zegar włącza się z każdego ekranu i po dotknięciu wraca do tego, który był przed nim (z menu ekranów i ustawień: do odtwarzania). Można go wyłączyć w ustawieniach. Zawartość i zasady każdego ekranu opisuje notatka [[Ekrany i interfejs]].

---

## 4. Kolejność implementacji modułów

Pierwotna kolejność z [[Plan działania]]. W praktyce punkt 3 powstał jako pierwszy, na zmyślonych danych:
1. `StorageManager` + `AuthManager` + `WebSetupServer` *(Etap 2)*
2. `SpotifyClient` + `SpotifyWorker` *(Etap 3 — część sieciowa, testowana najpierw przez Serial Monitor!)*
3. `DisplayManager` + `InputManager` *(Etap 3 — ekran i sterowanie)*
4. Okładki JPEG 300×300 zmniejszane do ok. 200×200 *(Etap 3)*; głośność *(zrobiona 23.12)* i rozszerzony panel WWW *(Etap 4)*
