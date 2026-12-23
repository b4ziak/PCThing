# TFT_eSPI i LovyanGFX: wyniki testu

Data: 22.12.2026. Płytka ESP32-WROOM-32D bez PSRAM, ekran ILI9488 480×320, dotyk XPT2046, podświetlenie na GPIO 16.
Pakiet esp32 3.3.7, TFT_eSPI 2.5.44, LovyanGFX 1.3.1, partycja Huge APP. Oba programy robią to samo, z tą samą czcionką i tym samym zegarem SPI.

**Rekomendacja: LovyanGFX.** Gotowe obrazki z pamięci (tekst na gradiencie, przyciski) wysyła 3–5 razy szybciej, a okładkę JPEG pokazuje 2 razy szybciej. Kosztuje to ok. 54 KB flash i ok. 4 KB RAM.

## Czas (średnia, ms; mniej = lepiej)

| Test | TFT_eSPI 27 MHz | LovyanGFX 27 MHz | TFT_eSPI 40 MHz | LovyanGFX 40 MHz |
|---|---:|---:|---:|---:|
| Wypełnienie całego ekranu | 146,3 | 139,8 | 100,1 | 93,8 |
| Gradient linia po linii, cały ekran | 148,9 | 140,9 | 102,4 | 94,7 |
| Ekran odtwarzania bez okładki | 264,3 | 228,9 | 191,5 | 158,1 |
| 5 przycisków, prosto na ekran | 21,9 | 17,7 ¹ | 16,8 | 13,2 ¹ |
| 5 przycisków, przez pamięć (duszek) | 74,9 | 23,9 | 65,1 | 17,4 |
| Pasek postępu z czasem | 6,2 | 4,3 | 5,0 | 3,2 |
| Sam pasek postępu | 2,2 | 2,1 | 1,5 | 1,4 |
| Wysłanie obrazka 320×60 z pamięci | 63,2 | 17,4 | 54,5 | 11,7 |
| Tekst: wyczyszczenie i napis | 24,8 | 16,6 | 19,6 | 12,3 |
| Tekst: napis razem z tłem | 25,6 | 15,8 | 21,1 | 11,8 |
| Tekst na gradiencie: złożenie w pamięci | 2,9 | 3,4 | 2,9 | 3,4 |
| Tekst na gradiencie: wysłanie | 30,8 | 8,5 | 26,6 | 5,7 |
| JPEG 300→200, wspólny dekoder z ROM | 208,7 | 96,8 | 191,2 | 93,4 |
| w tym samo dekodowanie | 82,5 | 82,6 | 82,5 | 82,6 |
| JPEG 300→200, dekoder biblioteki | brak | 104,9 | brak | 91,3 |
| Odczyt dotyku bez palca | 12,2 | 0,2 | 13,0 | 0,2 |

Wiersze z przyciskami i paskiem postępu zmierzono ponownie po dodaniu ikon serca i pętli (pliki `surowe/*-rysowanie.txt`). Rozmiary programów i pamięć pochodzą z wersji sprzed tych poprawek.

¹ Krawędzie mieszają się z czernią zamiast z tłem, patrz „Pułapki”.

## Pamięć (bajty, przebiegi 40 MHz)

| Kiedy | TFT_eSPI | LovyanGFX |
|---|---:|---:|
| Wolna po starcie | 243 388 | 242 744 |
| Po uruchomieniu ekranu | 240 532 | 237 004 |
| Po połączeniu z Wi-Fi | 188 408 | 184 696 |
| Otwarte TLS do api.spotify.com (najmniej z 3 prób) | 141 560 | 137 856 |
| Najmniej wolnej podczas łączenia TLS | 134 920 | 131 212 |
| Najmniej wolnej: TLS otwarte i dekodowanie JPEG | 135 020 | 132 980 |
| Największy wolny blok (przez cały test) | 110 580 | 110 580 |
| Szczyt zużycia: JPEG, wspólny dekoder | 4 608 | 4 608 |
| Szczyt zużycia: JPEG, dekoder biblioteki | brak | 4 028 |
| Wczytana czcionka 28 px | 1 532 | 1 232 |
| Program (flash) | 1 324 011 | 1 377 871 |
| Zmienne statyczne (RAM) | 47 900 | 48 812 |

Przy otwartym TLS obie biblioteki mieszczą w pamięci obrazek najwyżej 480×112 (16 bitów). Cały ekran się nie zmieści, trzeba składać go kawałkami.
Połączenie TLS udało się 3 na 3 razy w każdym przebiegu, bez logowania. Trwało ok. 0,4–0,5 s; różnica między bibliotekami może pochodzić z sieci.
„Szczyt zużycia” przy włączonym Wi-Fi zawiera też pamięć samego Wi-Fi, dlatego się waha.

## Podświetlenie na GPIO 16

PWM 5 kHz, 8 bitów, ten sam kod dla obu bibliotek. Zmierzone odczytem własnego pinu:
10% → 9,3–9,9%, 20% → 19,5–20,1%, 50% → 49,7–50,3%, 100% → 100%. Jasności widzianej okiem to nie potwierdza.

## Tekst i miganie

Polskie litery są w czcionce testowej (Ubuntu Sans, 28 i 18 px, wygładzana). Oceny migania okiem nie było.
Gdy najpierw czyści się tło, miejsce jest niepełne przez cały czas rysowania: ok. 20 ms w TFT_eSPI i 12 ms w LovyanGFX (40 MHz).
Na jednolitym tle pomaga napis razem z tłem. Na gradiencie potrzebny jest duszek; napis 260×36 zajmuje ok. 19 KB na chwilę rysowania.

## Błędy w pierwszej wersji testu (poprawione 22.12.2026)

- **Kolory jak na negatywie.** Potwierdza to zdjęcie ekranu. Panel jest typu IPS i wymaga włączonej inwersji: `c.invert = true` w LovyanGFX, `TFT_INVERSION_ON` w TFT_eSPI. Zainstalowany `User_Setup.h` jej nie włącza, więc dotychczasowe programy z TFT_eSPI najpewniej też mają odwrócone kolory (wniosek z kodu, nie z obejrzenia).
- **Obwódki liter.** Osobny błąd. Bez odczytu z ekranu LovyanGFX miesza krawędzie liter z kolorem bazowym (czarnym), a na negatywie czerń wygląda jak biel. Test rysował tekst prosto na gradiencie; teraz składa go w duszku.
- **Średni błąd dotyku 44 716,9 px.** Współrzędne wychodziły ujemne (np. −32), a test zapisywał je jako liczby bez znaku, czyli 65 504. Po zamianie na liczby ze znakiem błąd pierwszych 5 krzyżyków to ok. 57 px, więc sama kalibracja też nie pasowała. Nowy test robi własną i zapisuje ją osobno (`testy/dotyk6`).
- **Prostokąty zamiast ikon.** Skrajne przyciski miały w kodzie prostokąty zastępcze. Teraz są tam serce i pętla.

## Pułapki

- **LovyanGFX:** gładkie koła i zaokrąglenia rysowane prosto na ekran odczytują tło z ekranu. SDO nie jest podłączone, więc krawędzie wychodzą ciemne (wynika z kodu biblioteki). Rozwiązanie: rysować przyciski w duszku, 5 sztuk w 17 ms.
- **TFT_eSPI:** `User_Setup.h` nie włącza wygładzanych czcionek; test włącza je we własnym `build_opt.h`.
- **TFT_eSPI:** odczyt dotyku zatrzymuje program na ok. 12 ms za każdym razem.
- **WiFiManager z TFT_eSPI:** `WiFiManager.h` trzeba dołączyć przed `TFT_eSPI.h`, inaczej program się nie kompiluje.

## Czego nie zmierzono

- Trafianie i czas odczytu z palcem w TFT_eSPI. Na LovyanGFX zmierzono je na płytce: odczyt z palcem ok. 0,2 ms, średni błąd 5 krzyżyków 16,9 px, największy 21,4 px. Te same dotknięcia przeliczone starą kalibracją dają średnio 41,2 px (jedna próba, `surowe/ogladanie_lovyangfx-40.txt`).
- Pobieranie okładki z internetu (drugie połączenie) i zapytania do Spotify po zalogowaniu.

## Potwierdzone okiem (22.12.2026)

Po poprawkach kolory zgadzają się z podpisami, tekst składany w pamięci wygląda lepiej niż stary, a napisy przy 40 MHz są tak samo czyste jak przy 27 MHz.

## Jak powtórzyć

W WSL, z tego folderu: `bash narzedzia/test.sh test_lovyangfx 40` (albo `test_tft_espi`, `27`). Test do oglądania: `ogladanie_lovyangfx 40`. Trwa ok. 3 minuty z kompilacją.
Otwarcie portu szeregowego restartuje płytkę i test leci od nowa (ok. 1 minuty).
Po teście płytka na zmianę pokazuje dwa ekrany; dotknięcie zaczyna test trafiania w 5 krzyżyków.
Surowe wyniki z portu szeregowego i kompilacji: folder `surowe/`.
