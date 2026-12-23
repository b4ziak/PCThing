---
title: Zużycie zasobów ESP32
created: 2026-12-23
updated: 2026-12-23
status: gotowe
tags:
  - esp32
  - spotify-player
  - pomiary
---

# Zużycie zasobów ESP32

Powrót do: [[00 - Index]] | [[Firmware i kod]]

Pomiar z 23.12.2026: zwykła wersja z menu ekranów i ustawieniami, prawdziwe Spotify, 35 minut pracy. W tym czasie nie było restartu ani błędu. Liczby pochodzą z linii `ZASOBY` i `STAN` na porcie szeregowym.

Oznaczenie **(próba)**: zmierzone w wersji `proba` z tego samego kodu, tylko do odczytu, przez pierwsze 3 minuty pracy. Zwykła wersja nie weszła w te miejsca sama, bo wymagają dotyku.

## Pamięć flash

| Co | Zajęte | Całość |
|---|---|---|
| Układ flash | | 4 MB |
| Program | 1 846 659 B (58%) | 3 145 728 B |
| Miejsce na pliki | nieużywane | 896 KB |
| Ustawienia (NVS) | 346 wpisów | 630 wpisów, wolne 284 |

NVS trzyma też dane Wi-Fi, dlatego wpisów jest dużo więcej niż naszych ustawień.

## RAM

Zmienne stałe: 92 156 B (28% z 327 680 B). Reszta to pamięć przydzielana w trakcie pracy:

| Sytuacja | Wolne | Największy blok |
|---|---|---|
| Odtwarzanie z okładką | 38–50 KB, zwykle 48–49 KB | 18–41 KB, zwykle 41 KB |
| Zegar z pogodą | 49–50 KB | 41 KB |
| Menu ekranów (próba) | 42 KB | 37 KB |
| Ustawienia (próba) | 42 KB | 35 KB |
| Lista albumów z okładkami (próba) | 28,5 KB | 22,5 KB |
| Lista utworów (próba) | 27–28 KB | 20–22 KB |
| Zegar po obejrzeniu albumów (próba) | 24–28 KB | 16–21 KB |

Najmniej w całym pomiarze: **28,9 KB** w zwykłej wersji. W próbie, gdy po obejrzeniu albumów zegar pobierał pogodę: **16,2 KB**. Najniższy wynik z wcześniejszych prób to 13,7 KB ([[Firmware i kod#Pamięć]]). To jest prawdziwy zapas na nowe funkcje.

## Zadania i stosy

| Zadanie | Rdzeń | Stos | Najmniej wolnego |
|---|---|---|---|
| `loop` (ekran i dotyk) | 1 | 8192 B | 4716 B, w próbie 4064 B |
| `spotify` (sieć) | 0 | 10 240 B | 3988 B, w próbie 3952 B |

## Procesor

Zegar 240 MHz, dwa rdzenie. Obciążenie to średnia z minuty, liczona z czasu bezczynności FreeRTOS. Krótkie przerwania mogą się w nim nie znaleźć.

| Sytuacja | Rdzeń 0 (sieć) | Rdzeń 1 (ekran) |
|---|---|---|
| Odtwarzanie, długi tytuł się przewija | 2% | 25% |
| Odtwarzanie, nic się nie przewija | 2% | 5–6% |
| Minuta ze zmianą utworu i pobraniem okładki | 7–8% | 6–23% |
| Zegar z pogodą | 1,6% | 27–29% |

## Rysowanie

| Ekran | Klatek na sekundę | Średni czas klatki | Najdłuższy |
|---|---|---|---|
| Zegar z pogodą | ok. 17 | 14 ms | 37 ms |
| Odtwarzanie z przewijanym tytułem | ok. 21 | 10 ms | 23 ms |
| Cały ekran z dużą okładką | jednorazowo | | 0,35–0,41 s |

Liczba klatek jest ograniczona celowo, nie brakiem mocy.

## Sieć

| Co | Wynik |
|---|---|
| Sygnał Wi-Fi | od −64 do −73 dBm, zwykle −67: dobry |
| Zapytania do Spotify przy grającej muzyce | 12–13 na minutę |
| Zapytania na zegarze | 3 na minutę |
| Najwięcej w dowolnej minucie | 14, limit programu to 30 |
| Pogoda | co 20 minut, tylko gdy widać zegar: najwyżej ok. 3 na godzinę |

## Piny

| Grupa | GPIO |
|---|---|
| Ekran i dotyk | 2, 4, 15, 16, 18, 19, 21, 23 |
| Port szeregowy USB | 1, 3 |
| Wolne | 13, 14, 17, 22, 25, 26, 27, 32, 33 |
| Wolne, tylko wejście | 34, 35, 36, 39 |
| Omijać | 0, 5 i 12 (wpływają na start płytki), 6–11 (pamięć flash) |

## Czego nie zmierzono

- **Zgaszony ekran w tej wersji:** muzyka zagrała, zanim minęło 30 minut zegara. We wcześniejszej wersji było wtedy 50 KB wolnej pamięci. Obciążenia procesora nie zmierzono.
- **Temperatura układu:** czujnik w tym modelu ESP32 jest niedokładny, więc wynik byłby mylący.
- **Pobór prądu:** bez miernika to tylko szacunek, typowo 180–380 mA i do ok. 500 mA chwilowo przy nadawaniu Wi-Fi ([[Sprzęt i schemat połączeń#4. Zasilanie]]). Szacunek był robiony dla mniejszego ekranu, więc ten może brać więcej.

## Jak powtórzyć

Podłącz płytkę, otwórz monitor portu szeregowego (115200) i poczekaj na linię `ZASOBY`; przychodzi co minutę. Otwarcie portu może zrestartować płytkę.
