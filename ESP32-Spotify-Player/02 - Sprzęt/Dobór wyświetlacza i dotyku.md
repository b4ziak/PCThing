---
title: Dobór wyświetlacza i dotyku
created: 2026-12-21
updated: 2026-12-21
status: opracowane
tags:
  - esp32
  - spotify-player
  - hardware
  - wyswietlacz
  - dotyk
---

# Dobór wyświetlacza z dotykiem pod ESP32 Spotify Player

Powrót do: [[Sprzęt i schemat połączeń]] | [[00 - Index]]

> [!success] Ostateczny wybór (22.12.2026)
> Użyty został czerwony moduł **3.5" IPS 320×480 `ILI9488` + dotyk rezystancyjny `XPT2046`** z klasycznym ESP32D (bez PSRAM) — wariant spoza tabel poniżej. Działa: [[Ekran TFT 3.5 ILI9488]]. Ta notatka zostaje jako tło decyzji.

Ten dokument porównuje najlepsze ekrany TFT z panelem dotykowym pod projekt biurkowego kontrolera Spotify (przewijanie list albumów/utworów, klikanie przycisków ekranowych oraz docelowo okładki albumów w Etapie 4).

> [!important] Ustalony budżet: **poniżej 100 zł**
> Markowe płytki Waveshare ESP32-S3-Touch-LCD w polskich sklepach kosztują zazwyczaj **120–220 zł** (ponad budżet). Poniżej znajdują się **3 konkretne zestawy mieszczące się w 100 zł**.

---

## 0. Najlepsze zestawy poniżej 100 zł (rekomendowane pod nasz budżet)

| Wariant | Co kupujesz | Orientacyjna cena | Dotyk / PSRAM | Dla kogo |
| :--- | :--- | :---: | :---: | :--- |
| **🥇 DIY z Polski (Allegro)** | `ESP32-S3 N16R8` (~40–45 zł) + `TFT 2.8" SPI ILI9341 + XPT2046` (~38–45 zł) + 4 przyciski (~5 zł) | **~85–95 zł** | Rezystancyjny / **8 MB PSRAM** | Szybka dostawa z PL + fizyczne przyciski (Play/Prev/Next) odciążają dotyk |
| **🥇 DIY z AliExpress (najlepszy stosunek jakość/cena)** | `ESP32-S3 N16R8` (~20–25 zł) + `TFT 2.8" IPS pojemnościowy (CST816S/FT6336)` (~40–50 zł) + przyciski (~5 zł) | **~65–80 zł** | **Pojemnościowy** / **8 MB PSRAM** | Jeśli możesz poczekać ~1–2 tyg. — dostajesz IPS + dotyk jak w telefonie + PSRAM |
| **🥈 Gotowiec All-in-One (AliExpress / okazje PL)** | `Guition / Sunton ESP32-S3 2.8"` (`JC2432W328C`) lub `3.5"` (`JC3248W535`) | **~60–95 zł** | **Pojemnościowy** / **8 MB PSRAM** | Zero lutowania ekranu, estetyczna jedna płytka (szukaj wersji **S3** i końcówki **C** = Capacitive!) |
| **🥉 Najtańszy gotowiec z PL (kompromis RAM)** | `ESP32-2432S028R` („CYD” 2.8" `240×320`) | **~65–85 zł** | Rezystancyjny / **brak PSRAM** | Tylko jeśli chcesz najtaniej od ręki — OK do MVP tekstowego, ale ciasny RAM pod okładki JPEG i mało wolnych GPIO na przyciski |

> [!tip] Praktyczna wskazówka pod budżet < 100 zł
> Jeśli wybierzesz **zestaw DIY z Polski za ~90 zł** (z tańszym dotykiem rezystancyjnym `XPT2046`), dodanie **3–4 fizycznych przycisków tact switch** za ~5 zł genialnie rozwiązuje kwestię wygody: Play/Pause, Next i Previous klikasz fizycznie (błyskawicznie!), a ekranu dotykowego używasz głównie do wyboru albumu, utworu i urządzenia.

---

## 1. Najważniejszy wybór: Dotyk pojemnościowy vs rezystancyjny

> [!important] Do przewijania list albumów i piosenek wybieraj **dotyk pojemnościowy**!
> | Cecha | Dotyk pojemnościowy (Capacitive) | Dotyk rezystancyjny (Resistive) |
> | :--- | :--- | :--- |
> | **Popularne układy** | `FT6336`, `CST816S`, `CST328`, `GT911` | `XPT2046` |
> | **Interfejs** | **I2C** (tylko 2 linie danych + INT/RST) | **SPI** (często dzieli magistralę z ekranem — trudniejsza konfiguracja) |
> | **Komfort obsługi** | Lekkie muśnięcie palcem jak na smartfonie, płynne przewijanie list | Wymaga wyraźnego docisku paznokciem lub rysikiem, mniej precyzyjny na rogach |
> | **Jakość obrazu** | Zwykle szklana tafla + matryca **IPS** (świetne kąty widzenia na biurku) | Często plastikowa warstwa + tańsza matryca **TN** (kolory uciekają pod kątem) |

---

## 2. Rekomendowane propozycje (od najlepszej pod ten projekt)

### 🥇 Opcja 1 (Rekomendacja All-in-One): Waveshare ESP32-S3-Touch-LCD-3.5 (lub 2.8")
Gotowa płytka z wbudowanym **ESP32-S3R8 (16 MB Flash + 8 MB PSRAM)**, ekranem **IPS** i dotykiem pojemnościowym.

| Wersja | Ekran i rozdzielczość | Sterownik LCD | Sterownik dotyku | Dlaczego warto |
| :--- | :--- | :--- | :--- | :--- |
| **Waveshare 3.5"** *(faworyt)* | 3.5" IPS, **320×480** | `ST7796` (SPI) *(wersja 3.5B: QSPI `AXS15231B`)* | `FT6336` (I2C) | W poziomie idealny układ Spotify: po lewej duża okładka (np. 200×200), po prawej tytuł + sterowanie; na liście mieści się 6–8 pozycji naraz |
| **Waveshare 2.8"** | 2.8" IPS, **240×320** | `ST7789` (SPI) | `CST328` / `CST3530` (I2C) | Bardziej kompaktowy na biurko, tańszy, nadal świetny IPS + dotyk pojemnościowy |

- **Plusy:** zero plątaniny kabli do ekranu, 8 MB PSRAM (idealne pod LVGL + HTTPS + okładki JPEG), USB-C, gotowe przykłady producenta pod Arduino IDE i LVGL, wyprowadzone złącze z wolnymi GPIO pod fizyczne przyciski.
- **Na co uważać:** przed zakupem sprawdź dokładną rewizję płytki (np. 2.8 V1 vs V2 lub 3.5 vs 3.5B), bo różnią się układem dotyku/pinami — Waveshare dokumentuje każdą na swojej Wiki.

---

### 🥈 Opcja 2 (Modułowa DIY): ESP32-S3-DevKitC (N16R8) + osobny ekran TFT SPI z dotykiem
Dla osób, które chcą samodzielnie połączyć komponenty na płytce stykowej / własnym PCB i mieć pełną swobodę doboru pinów pod przyciski.

- **Wersja zalecana (komfortowa):** osobny moduł **2.8" (`240×320`, ILI9341/ST7789) lub 3.5" (`320×480`, ST7796)** z **IPS + dotykiem pojemnościowym (`FT6336` lub `CST816S`, I2C)** — np. moduły oznaczone jako *MSP2834 / MSP3526* lub podobne moduły z opisem *Capacitive Touch SPI 3.3V*.
- **Wersja budżetowa (klasyk Arduino):** popularny czerwony moduł **2.8" `240×320` ILI9341 + XPT2046 (dotyk rezystancyjny)** (~35–55 zł).
  - **Plusy:** bardzo tani, dziesiątki gotowych poradników dla `TFT_eSPI` i `LovyanGFX`.
  - **Minusy:** słabsze kąty widzenia (TN) i twardy dotyk rezystancyjny (ryzyko frustracji przy przewijaniu listy albumów — wtedy fizyczne przyciski/enkoder bardzo się przydadzą!).

---

### 🥉 Opcja 3 (Kompaktowy All-in-One): LilyGO T-Display-S3 Touch
- **Specyfikacja:** ESP32-S3 (16 MB Flash + 8 MB PSRAM), **1.9" IPS `170×320` (`ST7789`)**, dotyk pojemnościowy **`CST816S` (I2C)**, USB-C, wyprowadzone goldpiny po bokach.
- **Plusy:** bardzo wysoka jakość wykonania, świetne wsparcie w Arduino IDE / `LovyanGFX` / `TFT_eSPI`, gotowe obudowy do druku 3D w sieci.
- **Minusy:** mała przekątna (1.9") — fajny jako miniaturowy pasek „Teraz odtwarzane” pod monitorem, ale mniejszy komfort przy wybieraniu piosenek z długiej listy palcem.

---

### Opcja 4 (Budżetowe All-in-One): Guition / Sunton ESP32-S3 (2.8" / 3.5" Capacitive) vs klasyczny CYD
- **Uwaga na klasyczny CYD (`ESP32-2432S028R`):** choć bardzo tani (~50–70 zł), używa **starego ESP32 bez PSRAM** i **dotyku rezystancyjnego XPT2046**, a do tego ma bardzo mało wolnych GPIO na fizyczne przyciski. Do naszego projektu z HTTPS + LVGL + okładkami JPEG **lepiej go ominąć** i wybrać jego odpowiednik na **ESP32-S3 z PSRAM i dotykiem pojemnościowym** (np. płytki *Guition JC3248W535* lub *Sunton ESP32-S3 2.8"/3.5" capacitive*).

---

## 3. Szybka tabela porównawcza

| Propozycja | Rozmiar / Rozdz. | Dotyk | PSRAM | Trudność podłączenia | Ocena pod Spotify Player |
| :--- | :---: | :---: | :---: | :---: | :---: |
| **Waveshare ESP32-S3-Touch-LCD-3.5** | 3.5" (320×480) IPS | Pojemnościowy (`FT6336`) | 8 MB | Bardzo łatwa | ⭐⭐⭐⭐⭐ Najwygodniejszy UI + okładki |
| **Waveshare ESP32-S3-Touch-LCD-2.8** | 2.8" (240×320) IPS | Pojemnościowy (`CST328`) | 8 MB | Bardzo łatwa | ⭐⭐⭐⭐⭐ Świetny balans ceny i rozmiaru |
| **ESP32-S3 N16R8 + 2.8"/3.5" Cap. TFT** | 2.8"–3.5" IPS | Pojemnościowy (`FT6336`/`CST816S`) | 8 MB | Średnia (kable SPI+I2C) | ⭐⭐⭐⭐ Najlepszy pod własne przyciski i DIY |
| **ESP32-S3 N16R8 + 2.8" ILI9341 XPT2046** | 2.8" (240×320) TN | Rezystancyjny (`XPT2046`) | 8 MB | Średnia | ⭐⭐⭐ Tani, ale dotyk mniej wygodny |
| **LilyGO T-Display-S3 Touch** | 1.9" (170×320) IPS | Pojemnościowy (`CST816S`) | 8 MB | Bardzo łatwa | ⭐⭐⭐ Świetna jakość, ale mały ekran |

> [!tip] Checklista przed kliknięciem „Kup”
> 1. Czy płytka/ekran ma **matrycę IPS** i **dotyk pojemnościowy (capacitive)**?
> 2. Czy ESP32-S3 ma co najmniej **8 MB PSRAM** (np. oznaczenie `R8` / `N16R8`)?
> 3. Czy na płytce All-in-One są wyprowadzone **min. 3–4 wolne GPIO**, jeśli planujesz dorzucić fizyczne przyciski?
> 4. Jeśli bierzesz osobny ekran SPI — czy logika pinów to **3.3 V** i czy znany jest dokładny model sterownika LCD oraz dotyku (ułatwia konfigurację w `LovyanGFX` / `TFT_eSPI`)?
