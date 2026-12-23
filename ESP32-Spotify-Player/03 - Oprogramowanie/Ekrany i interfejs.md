---
title: Ekrany i interfejs
created: 2026-12-22
updated: 2026-12-23
status: potwierdzone
tags:
  - esp32
  - spotify-player
  - ui
  - decyzje
---

# Ekrany i interfejs

Powrót do: [[00 - Index]] | [[Decyzje i architektura]] | [[Firmware i kod]]

Ustalenia z sesji `/grill-me` z 22.12.2026. Ekran 480×320 poziomo, sterowanie dotykiem. ESP32 jest tylko pilotem, muzyka gra na innym urządzeniu.

## Wspólny styl
- Motyw Spotify: tło prawie czarne (`#121212`), biały tekst, szary tekst drugorzędny, zielony akcent, okrągły przycisk play.
- Teksty po polsku, czcionka z polskimi znakami.
- Długie tytuły: przesuwają się na ekranach odtwarzania, na listach są ucięte z „…”.
- Mały zegar GG:MM w prawym górnym rogu każdego ekranu oprócz dużego zegara; dopóki godzina nie jest znana, nic się tam nie pokazuje.

## Ekrany

### 1. Odtwarzanie z okładką (domyślny)
- Okładka około 200×200, zmniejszona z wersji 300×300. Plan awaryjny: 64×64.
- Tytuł, wykonawca, przyciski: prev, play/pauza, next, zapętlanie, polubienie.
- Tło (zmiana z 23.12, wybór Filipa): gradient z żywego koloru okładki do ciemnego odcienia tego samego koloru.
  - Kolor to barwa, której jest na okładce najwięcej. Czerń i szarość liczą się dopiero, gdy żadna barwa nie zajmuje 8% okładki. Okładka czarno-biała daje szare tło.
  - Kolor jest ożywiany, ale nigdy tak jasny, żeby biały tekst był nieczytelny. Nazwa wykonawcy i czasy zostają szare.
  - W szarym i spokojnym widoku tło ma połowę tej jasności.
  - Podgląd: `firmware/esp32_spotify_player/podglad/tlo_okladki.png`.
- Prev: po 3 s utworu wraca na początek, wcześniej cofa do poprzedniego.

### 2. Same przyciski
- Tytuł i wykonawca małym tekstem, duże przyciski: prev, play/pauza, next, zapętlanie, polubienie.
- Bez okładki i losowego odtwarzania. Tło prawie czarne. Głośność od 23.12 jest też na tym ekranie, między sercem a zapętlaniem.

### Wspólne dla ekranów 1 i 2
- Pasek postępu na dole: czas, który minął, po lewej, długość utworu po prawej. Tylko pokazuje, nie przewija.
- Cztery ikony na górze: albumy, urządzenia, jasność, menu ekranów. Wybrany ekran jest pamiętany.
- Zapętlanie ma trzy stany: wyłączone (szare), album lub playlista (zielone z kropką), jeden utwór (zielone z „1”). Dotknięcie przełącza po kolei.
- Podcast: tytuł, okładka i play/pauza. Przyciski, na które Spotify nie pozwala, są szare.

### Głośność
Zmienia głośność urządzenia, na którym gra muzyka (dodane 23.12, sprawdzone przez Filipa).

- Mały głośnik z procentem: na „Okładce” pod wykonawcą, na „Przyciskach” między sercem a zapętlaniem. Pod wykonawcą na „Przyciskach” pole dotyku zachodziłoby na „poprzedni”. Rysunek jest inny, gdy jest wyciszone, cicho (do 50%) i głośno.
- Dotknięcie głośnika zamienia przyciski na suwak z „−” i „+” po 5%. Pasek można przeciągać albo dotknąć w wybranym miejscu.
- Suwak znika 4 s po ostatnim dotyku albo po dotknięciu obok. To dotknięcie nic innego nie naciska.
- Gdy urządzenie nie pozwala zmieniać głośności albo żadne nie jest aktywne, głośnika nie ma wcale, a jego miejsce nie reaguje na dotyk. Reszta ekranu stoi w miejscu. Głośnik wraca sam (zmiana na prośbę Filipa, 23.12).
- Gdy Spotify nie podaje poziomu, głośnik zostaje bez liczby, a dotknięcie pokazuje na dole powód.
- Gdy zgoda zniknie przy otwartym suwaku, suwak się zamyka i wracają przyciski.
- W spokojnym widoku głośnik znika razem z przyciskami.
- Podgląd: `firmware/esp32_spotify_player/podglad/glosnosc.png`.

### Gałka
**Zasada: gdy głównym elementem ekranu jest suwak, gałka zmienia ten suwak, a wszędzie indziej głośność.** Dziś własny suwak ma tylko ekran „Jasność”. Pasek postępu utworu pokazuje czas i gałka go nie rusza. Krótkie naciśnięcie zatrzymuje muzykę.

| Ruch | Działanie |
|---|---|
| Jeden ząbek | głośność o 2%; szybciej 4%, najszybciej 6% na ząbek |
| Krótkie naciśnięcie | graj albo pauza, w chwili puszczenia |
| Długie naciśnięcie (od 0,7 s) | na razie nic |

- Obrót pokazuje ten sam suwak co dotyk. Znika 4 s po ostatnim ruchu. Na listach, w menu i ustawieniach zamiast niego jest wąski pasek na dole.
- Na ekranie „Jasność” obrót zmienia jasność tak samo: 2% na ząbek, szybciej do 6%, od 10 do 100%. Działa od razu, a zapisuje się 1 s po ostatnim obrocie. Suwak pod palcem działa jak wcześniej.
- Kręcenie w chwili zmiany ekranu jest pomijane, aż gałka na chwilę stanie (0,3 s).
- W szarym i spokojnym widoku obrót od razu zmienia głośność i przywraca zwykły ekran.
- Na zegarze i przy zgaszonym ekranie pierwszy obrót albo naciśnięcie tylko budzi. Kręcenie bez przerwy liczy się jako jeden obrót.
- Gdy urządzenie nie pozwala zmieniać głośności, obrót pokazuje tylko krótki napis, najwyżej raz na 7 s, i nic nie wysyła.
- Na ekranie błędu, startu i konfiguracji gałka nic nie zmienia.

### Menu „Wybierz ekran”
- Otwiera je ikona z czterema kafelkami na górze ekranu odtwarzania (zmiana z 23.12; wcześniej ikona od razu przełączała widok).
- Kafelki 2 × 3, każdy z małym rysunkiem układu i krótkim tytułem: „Okładka” i „Przyciski”. Wybrany jest zielony.
- Dotknięcie kafelka od razu zmienia ekran, zapisuje wybór i wraca do odtwarzania. Strzałka wstecz nic nie zmienia.
- Powyżej 6 ekranów pojawiają się strzałki, jak na liście utworów.
- Zostawione na 2 minuty samo wraca do odtwarzania (`MENU_PO_MS`), żeby nie zostawić śladu. Gdy nic nie gra, wchodzi zegar.
- Dodawanie kolejnych ekranów: [[Firmware i kod#Jak dodać ekran odtwarzania]].

### Ustawienia
Otwiera je mała szara zębatka na górze menu „Wybierz ekran” (zmiana z 23.12). Przełączniki działają od razu i są pamiętane po wyłączeniu. Wstecz wraca do menu, a po 2 minutach bez dotyku wraca odtwarzanie.

| Ustawienie | Włączone (domyślnie) | Wyłączone |
|---|---|---|
| Wygaszacz (zegar) | zegar po 2 minutach bez muzyki, po kolejnych 30 ekran gaśnie | zegar się nie pojawia; zostaje ekran odtwarzania, a ekran gaśnie po 30 minutach bez muzyki i dotyku |
| Przesuwanie elementów | zegar co minutę i spokojny widok co jakiś czas zmieniają miejsce | wszystko stoi w miejscu: zegar na środku, a po 5 minutach z ekranu odtwarzania znikają tylko przyciski i ikony; mogą zostawać ślady |
| Kierunek gałki | odwrócony: w lewo głośniej | zwykły: w prawo głośniej (**domyślnie**) |

Bez wygaszacza:
- ekran odtwarzania szarzeje po 2 minutach i przechodzi w spokojny widok po 5, także na pauzie i gdy nic nie gra (wtedy widać „Nic nie gra” i godzinę);
- albumy, utwory, urządzenia i jasność wracają do odtwarzania po 2 minutach bez dotyku;
- zgaszony ekran budzi dotyk albo muzyka, jak zwykle;
- ekran błędu stoi w miejscu, dopóki ekran nie zgaśnie;
- pogoda nie jest pobierana, bo jest potrzebna tylko zegarowi.

### Długie odtwarzanie bez dotyku
Żeby na panelu nie zostawał ślad po przyciskach (zmiana z 23.12):

| Bez dotyku | Co widać |
|---|---|
| do 2 min | pełne kolory |
| 2–5 min | przyciski, ikony, tytuł i godzina szarzeją; dotyk działa od razu, a nowy utwór przywraca kolory |
| od 5 min | spokojny widok bez przycisków i ikon: okładka, tytuł, wykonawca, godzina i pasek postępu |

- Spokojny widok zmienia układ przy każdym utworze i najrzadziej co 5 minut. Z okładką są 2 układy (okładka po prawej i po lewej), bez okładki 4.
- Gdy przesuwanie elementów jest wyłączone, układ się nie zmienia: okładka, napisy, godzina i pasek zostają dokładnie tam, gdzie na zwykłym ekranie, także po zmianie utworu i po dotyku. Za długi tytuł nadal się przewija.
- Pierwszy dotyk w spokojnym widoku tylko przywraca przyciski, a [[#Gałka|gałka]] działa od razu. Błąd wymagający działania też go przerywa.
- Czasy: `SPOKOJ_PO_MS`, `CICHY_PO_MS` i `CICHY_RUCH_MS` w `AppConfig.h`.

### 3. Albumy
- 6 ostatnio słuchanych albumów, najnowszy na górze. ESP pamięta je po wyłączeniu i zapisuje tylko przy zmianie.
- Źródło: ostatnio odtwarzane utwory ze Spotify oraz to, co ESP widzi na bieżąco.
- Każdy album: mała okładka, tytuł, wykonawca. Układ 2 kolumny × 3 wiersze, bez przewijania.

### 4. Utwory albumu
- Lista ze strzałkami góra/dół, na górze zielony przycisk play dla całego albumu.
- Wybór piosenki uruchamia ją, dalej gra reszta albumu, a ekran wraca do odtwarzania.

### 5. Urządzenia
- Lista miejsc, gdzie może grać muzyka (PC, telefon, głośnik). ESP nie ma na niej siebie.

### 6. Jasność
- Suwak 10–100%, zapamiętywany. Pod nim przyciski „Wygaś ekran” i „Miejsce pogody”.

### 7. Zegar (wygaszacz)
- Po 2 minutach bez grającej muzyki, o ile wygaszacz jest włączony w ustawieniach. Jasność około 20%, nigdy wyżej niż ustawiona.
- Duże jasnoszare cyfry, data po polsku. Co minutę stają w innym miejscu ekranu, żeby nie zostawiały śladu. Tło: dotychczasowy krajobraz, ciemny i mało kontrastowy, niebo według prawdziwego wschodu i zachodu słońca.
- Po 30 minutach nieprzerwanego zegara ekran gaśnie całkowicie (zmiana z 23.12). Panel jest wtedy czyszczony na czarno i wyłączany, tak samo przy ręcznym wygaszeniu. Czas ustawia stała `ZGAS_PO_MS` w `AppConfig.h`.
- Obok daty temperatura, np. „3°”. Tło pokazuje aktualną pogodę, ciemno i powoli, żeby nie przeszkadzać cyfrom:

| Pogoda | Co widać |
|---|---|
| Bezchmurnie | w nocy słabe gwiazdy, w dzień łagodna poświata słońca |
| Chmury | wolno płynące miękkie chmury, im więcej ich jest, tym bardziej szare niebo |
| Mgła | jasne pasma nisko nad ziemią |
| Mżawka, deszcz, ulewa | cienkie smugi, gęstsze przy większym opadzie |
| Śnieg | małe, powolne płatki |
| Burza | deszcz i co ok. 45 s łagodne rozjaśnienie nieba, bez błysków |

- Pogoda pochodzi z Open-Meteo i odświeża się co 20 minut, tylko gdy widać zegar. Bez internetu ostatnia zostaje do 2 godzin, potem jest sam krajobraz, bez komunikatu o błędzie.
- Miejsce wybiera się w przeglądarce: **Jasność → Miejsce pogody**, potem wyszukiwarka miejscowości albo współrzędne. Liczy się z niego także wschód i zachód słońca.
- Podgląd wszystkich efektów: `firmware/esp32_spotify_player/podglad/pogoda_wszystkie.png`.

### 8. Błędy
- Drobne (za dużo zapytań, chwilowy błąd Spotify): krótki pasek, urządzenie ponawia samo.
- Wymagające działania (brak Wi-Fi, wygasły token, brak urządzenia, brak Premium): pełny ekran z opisem, podpowiedzią i małym kodem błędu.

### 9. Wi-Fi
- Sieć i hasło wpisuje się w telefonie, na stronie nadawanej przez ESP. Nic nie jest zapisane w kodzie.
- Ekran pokazuje instrukcję. Po utracie sieci ekran błędu ma przycisk „Zmień sieć”.

## Budzenie
- Pierwsze dotknięcie tylko budzi i wraca do poprzedniego ekranu, niczego nie klika.
- Muzyka puszczona z telefonu zamyka zegar i pokazuje odtwarzanie.
- Ekran, który zgasł sam po długim zegarze, budzi dotknięcie (wraca do ekranu sprzed zegara) albo muzyka (pokazuje odtwarzanie). Spotify jest wtedy sprawdzany co 30 s, więc obudzenie muzyką może chwilę potrwać. Błąd nie zapala ekranu, widać go dopiero po wybudzeniu.
- Ekran zgaszony ręcznie zostaje zgaszony aż do dotknięcia, także gdy zacznie grać muzyka.

## Technicznie
- Biblioteka ekranu: **LovyanGFX 1.3.1, SPI 40 MHz**, z włączonym odwróceniem kolorów. Wyniki testu: `firmware/testy-bibliotek/WYNIKI.md`.
- Przyciski i tekst na gradiencie składać w pamięci i wysyłać gotowe.
- Współrzędne dotyku spoza ekranu przycinać do krawędzi. Średni błąd po nowej kalibracji: 16,9 px.
- Podświetlenie `BL` jest przepięte z 3V3 na **GPIO 16** (PWM).
- Dodatkowe zgody Spotify: `user-read-recently-played` oraz `user-library-modify` do polubień (drugą potwierdzić przy testach API).
- Stan zapętlania zwraca tylko `GET /me/player`, nie lżejsze `currently-playing`.
- Polubienia: `PUT` / `DELETE /me/library`, sprawdzanie: `GET /me/library/contains`.

## Otwarte
- [ ] Pobranie prawdziwej okładki z internetu i działanie po zalogowaniu do Spotify.
