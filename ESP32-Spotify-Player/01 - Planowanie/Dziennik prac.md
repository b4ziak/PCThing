---
title: Dziennik prac
created: 2026-12-21
updated: 2026-12-23
tags:
  - esp32
  - spotify-player
  - dziennik
---

# Dziennik prac

Powrót do: [[00 - Index]]

## 2026-12-21

- Zainicjalizowano strukturę notatek pod Obsidian w folderze `ESP32-Spotify-Player`.
- Utworzono główną notatkę nawigacyjną [[00 - Index]] z mapą planowanych działów projektu.
- Przeprowadzono dogłębną analizę **Spotify Web API (Personal Tier, 2026)** pod kątem ESP32 i zapisano ją w 4 powiązanych notatkach:
  - [[Spotify API i autoryzacja]] — zasady Personal Tier (Premium, maks. 5 użytkowników, 6-mies. `refresh_token`, blokada `localhost` i prywatnych IP w Redirect URI), architektura Spotify Connect (brak surowego audio w Web API) oraz przepływ OAuth dla ESP32.
  - [[Endpointy Spotify - Sterowanie odtwarzaniem]] — specyfikacja Play/Pause (`PUT`), Next/Previous (`POST`), obsługa braku aktywnego urządzenia (`404` Auto-Wake), logika przycisku toggle i błędy HTTP (`401`, `403`, `404`, `429`).
  - [[Endpointy Spotify - Albumy i wybór utworu]] — wybieranie konkretnego utworu w kontekście albumu (`context_uri` + `offset.uri`), strategie pobierania albumów (`/me/albums`, presety, `/search` z limitem 10), optymalizacja JSON (`?market=PL`, strumieniowe filtrowanie `ArduinoJson`).
  - [[Architektura ESP32 pod Spotify API]] — dwurdzeniowa architektura FreeRTOS, jedno połączenie TLS z Keep-Alive, adaptacyjny polling bez `429`, zapis w NVS i propozycja układu przycisków/enkodera.
- Uporządkowano vault w foldery tematyczne (`01 - Planowanie`, `02 - Sprzęt`, `03 - Oprogramowanie/Spotify API`, `04 - Debugowanie`) i przeniesiono do nich notatki z analizy API.
- Dodano notatki-zalążki dla działów z [[00 - Index]]: [[Decyzje i architektura]] (z listą decyzji podjętych i otwartych), [[Sprzęt i schemat połączeń]], [[Obudowa i mechanika]], [[Środowisko i konfiguracja]], [[Firmware i kod]], [[Problemy i rozwiązania]].
- Przeprowadzono sesję planowania (`/grill-me`) i ustalono plan realizacji całej aplikacji:
  - Utworzono kompletny roadmap [[Plan działania]] (Etapy 0–4: od testów OAuth PKCE na PC bez sprzętu, przez MVP tekstowe, po okładki JPEG i panel WWW).
  - Zaktualizowano [[Decyzje i architektura]] (wybrano: ESP32-S3 z PSRAM + TFT z dotykiem, biurkowe USB-C 5V, Arduino IDE 2, OAuth 2.0 PKCE + strona `/setup` na ESP32, wybór urządzenia Spotify Connect z listy, wdrożenie etapowe).
  - Uzupełniono [[Sprzęt i schemat połączeń]] (porównanie wariantu All-in-One vs modułowy DevKit), [[Środowisko i konfiguracja]] (konfiguracja Arduino IDE 2 i bibliotek), [[Firmware i kod]] (podział na 10 modułów i maszyna stanów ekranów) oraz doprecyzowano odświeżanie PKCE w [[Spotify API i autoryzacja]].
- Opracowano porównanie ekranów z dotykiem w [[Dobór wyświetlacza i dotyku]] (pojemnościowy I2C vs rezystancyjny SPI; Waveshare ESP32-S3-Touch-LCD 3.5"/2.8", moduły DIY ST7789/ST7796 + FT6336/CST816S, LilyGO T-Display-S3 Touch).
- Ustalono budżet sprzętowy **poniżej 100 zł** i dodano 4 konkretne konfiguracje cenowe (PL Allegro + AliExpress) do [[Dobór wyświetlacza i dotyku]] oraz [[Decyzje i architektura]].

## 2026-12-22

- Zamknięto pozostałe decyzje projektowe (sesja `/grill-me`):
  - **Sprzęt:** wybrano **ESP32-WROOM-32D (ESP32D)** + osobny **ekran TFT SPI z dotykiem** (bez PSRAM — budżet poniżej 100 zł).
  - **Sterowanie:** na start (MVP) wyłącznie **ekran dotykowy**, z architekturą i wolnymi GPIO przygotowanymi pod przyszłe dopięcie **fizycznych przycisków + enkodera obrotowego**.
  - **Zachowanie `Previous`:** inteligentne (`> 3 s` → `seek(0)`, `<= 3 s` → `previous`, z flagą `PREV_SMART_SEEK`).
  - **Biblioteka graficzna UI:** zostawiona do wyboru przy programowaniu (faworyt pod brak PSRAM: `LovyanGFX` + lekkie własne UI).
- Dostosowano notatki do ESP32D (bez PSRAM): [[Decyzje i architektura]], [[Sprzęt i schemat połączeń]] (wstępny bezpieczny pinout VSPI + wolne piny pod przyszłe przyciski/enkoder), [[Środowisko i konfiguracja]] (`ESP32 Dev Module`, partycja `Huge APP`), [[Plan działania]] (okładki `64×64` strumieniowo w Etapie 4) oraz [[Firmware i kod]].
- Połączono vault z notatkami działającej wersji ekranu (projekt `esp32-tft-screen`): obraz i dotyk na ESP32D + TFT 3.5" `ILI9488` / `XPT2046` działają.
  - Nowe notatki: [[Płytka ESP32 DevKit 38-pin]], [[Ekran TFT 3.5 ILI9488]], [[Podłączenie ekranu i dotyku]], [[Testy ekranu TFT]]; problemy sprzętowe trafiły do [[Problemy i rozwiązania]].
  - Schemat i podgląd zegara w `99 - Załączniki/`, kod testowy w `firmware/tft-screen-testy/`.
  - [[Sprzęt i schemat połączeń]], [[Decyzje i architektura]], [[Środowisko i konfiguracja]] i [[Plan działania]] zaktualizowane do faktycznego sprzętu (inny pinout i rozmiar ekranu niż w pierwotnym planie, `TFT_eSPI` sprawdzone).
- Porównano `TFT_eSPI` i `LovyanGFX` na płytce (`firmware/testy-bibliotek/WYNIKI.md`) i wybrano **`LovyanGFX` 1.3.1 przy 40 MHz**. Obraz przy 40 MHz jest tak samo czysty jak przy 27 MHz.
- Podświetlenie `BL` przepięto z `3V3` na `GPIO 16`; ściemnianie PWM działa.
- Test wykrył odwrócone kolory panelu i błąd w obliczaniu dotyku, oba opisane w [[Problemy i rozwiązania]]. Średni błąd dotyku po nowej kalibracji: 16,9 px.
- Szyfrowane połączenie z `api.spotify.com` (bez logowania) działa; zostaje przy nim ok. 138 KB wolnej pamięci *(poprawka z 23.12: ten pomiar zawyża o ok. 41 KB, patrz [[Firmware i kod]])*.
- Ustalono wygląd i zachowanie wszystkich ekranów (sesja `/grill-me`): [[Ekrany i interfejs]].

## 2026-12-23

- Wgrano wersję z prawdziwym Spotify; płytka czeka na wklejenie tokena. Zasady zapytań, strona konfiguracji i pamięć: [[Firmware i kod]].
- Testy z udawanym serwerem: 78 z 78 sprawdzeń na komputerze i 18 z 18 na płytce. Przy 700 stuknięciach w 140 s program wysłał najwyżej 30 zapytań w dowolnej minucie. Na prawdziwym koncie jeszcze nic nie sprawdzono.
- Test na płytce wykrył restart przy odświeżaniu tokena z braku pamięci. Naprawione: okładka leży w IRAM, a brak pamięci nie restartuje już płytki.
- Test na prawdziwym koncie, tylko odczyt: logowanie (także po restarcie), 6 albumów, lista utworów, stan polubienia i 6 z 6 dużych okładek działa. Największa okładka (44 KB) nie mieściła się w pamięci; po poprawce się mieści. Zwykła wersja pracowała 35 minut na zegarze: 0 restartów, 0 błędów, najwyżej 3 zapytania na minutę, pamięć bez spadku. Nie sprawdzono sterowania ani ekranu z grającym utworem.
- Dodano pogodę w zegarze: temperatura obok daty i dziewięć delikatnych efektów, dane z Open-Meteo, miejsce wybierane na stronie konfiguracji ([[Ekrany i interfejs]], [[Firmware i kod]]). Testy: 88 z 88 na komputerze i 23 z 23 na płytce z udawanym serwerem.
- Zwykła wersja z pogodą pracowała 25 minut: 0 restartów, 0 błędów, pogoda pobrana dwa razy co 20 minut. W tym czasie ktoś dotykał ekranu: utwór się wczytał, a pauza i graj na prawdziwym koncie zadziałały. Najmniej wolnej pamięci: 23 KB.
- Ekran gaśnie całkowicie po 30 minutach zegara, budzi go dotknięcie albo muzyka. Testy: 77 z 77 na komputerze i 33 z 33 na płytce (ze skróconym czasem). Zwykła wersja zgasła po pełnych 30 minutach; wolna pamięć przy zgaszonym ekranie: 50 KB. Wcześniejsza wersja pracowała przez noc 5 h 40 min bez restartu.
- Log pokazuje teraz liczbę dotknięć, żeby sprawdzić, czy panel nie zgłasza ich sam z siebie. Przez pierwsze 45 minut: 0.
- Zegar zostawiał na panelu blady, znikający ślad. Zmiany: cyfry co minutę w innym miejscu i szare, panel naprawdę wyłączany przy zgaszonym ekranie, po 5 minutach odtwarzania bez dotyku widok bez przycisków, który zmienia układ ([[Ekrany i interfejs]]). Testy: 109 z 109 na komputerze, 49 z 49 na płytce. Czy ślad zniknął, trzeba ocenić na żywo.
- Naprawiono pionowy grzebień na ciemnych częściach okładki ([[Problemy i rozwiązania]]).
- Ikona zmiany widoku otwiera menu „Wybierz ekran” z kafelkami, a oba dotychczasowe ekrany są wpisami w jednej tabeli, więc łatwo dodać kolejne ([[Ekrany i interfejs]], [[Firmware i kod]]). Oba ekrany wyglądają tak samo jak wcześniej, oprócz tej ikony. Testy: 132 z 132 i 88 z 88 na komputerze, 60 z 61 na płytce. To jedno sprawdzenie za wcześnie szukało ciszy po `429`; poprawiony jest test, nie program. Najmniej wolnej pamięci: 21,8 KB (wcześniej 21,9 KB), największy blok bez zmian.
- Do [[Przyszłe pomysły]] dopisano ekrany z korektorem, enkoder głośności i ekran z tekstem piosenki. Nic z tego nie jest zrobione.
- Dodano ekran „Ustawienia” (mała zębatka w menu ekranów) z dwoma przełącznikami: wygaszacz i przesuwanie elementów. Oba są domyślnie włączone i zapamiętywane ([[Ekrany i interfejs#Ustawienia]]). Testy: 164 z 164 na komputerze, w tym wszystkie cztery połączenia przełączników na pauzie i bez utworu.
- Test ustawień na płytce: 73 z 76. Raz ktoś w trakcie dotknął ekranu, a dwa sprawdzenia zawiodły, bo stuknięcie testu trafiło w spokojny widok, gdzie tylko budzi. Po poprawce testu powtórka tej części: 23 z 23. Najmniej wolnej pamięci w pełnym teście: 21,9 KB, jak wcześniej.
- Program co minutę wypisuje zużycie płytki, a zwykła wersja pracowała 35 minut z odtwarzaniem i zegarem: 0 restartów, 0 błędów. Wszystkie liczby: [[Zużycie zasobów ESP32]]. Zgaszonego ekranu w tej wersji nie zmierzono.
- Filip zauważył, że przy wyłączonym przesuwaniu elementy i tak zmieniają miejsce. Naprawione: po 5 minutach znikają tylko przyciski i ikony ([[Problemy i rozwiązania]]). Nowy test porównuje położenie elementów w zwykłym, szarym i spokojnym widoku; na starym kodzie 15 niepowodzeń, po poprawce 195 z 195. Na płytce 23 z 23. Wgrano zwykłą wersję, ustawienia zostały.
- Dodano zmianę głośności urządzenia, na którym gra muzyka: mały głośnik na obu ekranach odtwarzania i suwak w miejscu przycisków ([[Ekrany i interfejs#Głośność]], [[Firmware i kod#Głośność]]). Testy: 259 z 259 ekranów i 125 z 125 zapytań na komputerze, 21 z 21 na płytce z udawanym serwerem. Najmniej wolnej pamięci w tym teście: 37,7 KB. Na prawdziwym koncie głośności nie zmieniano, to musi sprawdzić Filip.
- Filip sprawdził suwak na prawdziwej muzyce: działa. Na jego prośbę głośnik znika całkiem, gdy urządzenie nie pozwala zmieniać głośności ([[Ekrany i interfejs#Głośność]]).
- Dodano obsługę gałki EC11 na pinach 32, 33 i 27 ([[Ekrany i interfejs#Gałka]], [[Firmware i kod#Gałka EC11]], [[Sprzęt i schemat połączeń#Gałka EC11 (głośność i pauza)]]). Testy: 323 z 323 ekranów, 129 z 129 zapytań i 26 z 26 odczytu gałki na komputerze; na płytce z udawanym serwerem 15 z 15 gałki i 6 z 6 ukrywania głośnika.
- Test ciszy bez gałki miał trwać 10 minut, ale nie jest pełny: przez co najmniej pierwsze 4 minuty licznik stał na zerze, potem w ok. 2 minuty doszły 762 zbocza (138 ząbków) i 10 zmian głośności bez dotykania ekranu, a przez następne 5 minut znowu nic. Według Filipa to prawdopodobnie on kręcił już podłączoną gałką. Później nie było śladu zakłóceń, a liczniki `GALKA` zostają w logu. Restartów nie było.
- Na prośbę Filipa gałka zmienia suwak, który jest głównym elementem ekranu; pierwszy jest ekran „Jasność” ([[Ekrany i interfejs#Gałka]], [[Firmware i kod#Jak dodać ekran odtwarzania]]). Testy: 352 z 352 ekranów na komputerze i 7 z 7 na płytce z udawanymi obrotami, razem z suwakiem pod palcem i zapisem po restarcie. Wersje testowe trzymają teraz jasność osobno, więc nie zmieniają prawdziwej.
- Filip potwierdził na prawdziwym urządzeniu: suwak głośności, gałka i gałka na ekranie „Jasność” działają.
- Na schemacie podłączeń jest teraz enkoder EC11 ([[Podłączenie ekranu i dotyku]]). `BL` nadal jest tam narysowane do `3V3`, choć naprawdę idzie do GPIO 16.
- Poprawiono schemat podłączeń: `BL` prowadzi teraz do GPIO 16, zgodnie z tabelą i programem.
- Filip zauważył, że tło z koloru okładki jest ponure. Przyczyna: kolor był uśredniany z ciemnymi fragmentami, przyciemniany o połowę i schodził prawie do czerni. Po pytaniach `/grill-me` tło jest żywsze, bierze barwę, której jest najwięcej, a spokojny widok też jest jaśniejszy ([[Ekrany i interfejs]]). Testy na komputerze: 354 z 354 ekranów i 129 z 129 zapytań. Wgrano zwykłą wersję: przez 2 minuty 0 restartów i 0 błędów, okładka się wczytała, wolne 48 KB (najmniej 38 KB); wygląd na prawdziwym ekranie musi jeszcze ocenić Filip.
- Wygląd efektów sprawdzono tylko na podglądach z komputera; na ekranie trzeba je jeszcze obejrzeć.
