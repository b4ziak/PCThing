---
title: Środowisko i konfiguracja
created: 2026-12-21
updated: 2026-12-22
status: w-trakcie
tags:
  - esp32
  - spotify-player
  - software
  - srodowisko
  - arduino-ide
---

# Środowisko i konfiguracja (Arduino IDE 2 + ESP32D + Python)

Powrót do: [[00 - Index]] | [[Plan działania]] | [[Decyzje i architektura]]

> [!success] Sprawdzona konfiguracja (działający ekran, 22.12.2026)
> Arduino IDE w **WSL (Ubuntu 24.04)**, pakiet `esp32` **3.3.7**, **`LovyanGFX` 1.3.1** (SPI 40 MHz, piny i `invert = true` w `Lcd.h`), płytka `ESP32 Dev Module`, port `/dev/ttyUSB0` przekazywany przez `usbipd attach --wsl`. Starsze programy testowe używają `TFT_eSPI` 2.5.44. Cofanie rdzenia do 2.0.x nie było potrzebne. Szczegóły: [[Testy ekranu TFT]].

---

## 1. IDE i rdzeń ESP32

- **Środowisko:** **Arduino IDE 2** (najnowsza wersja stabilna)
- **Pakiet płytek (Boards Manager):** `esp32` by **Espressif Systems** w wersji **3.x**
  - URL dodatkowy (w *Preferences → Additional Boards Manager URLs*):
    `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
  - *Dlaczego wersja 3.x?* Zawiera nowszy ESP-IDF 5.x, aktualny `mbedTLS` oraz wbudowany pakiet certyfikatów `esp_crt_bundle` dla HTTPS do Spotify.

### Kluczowe ustawienia w menu *Tools* (dla **ESP32-WROOM-32D**, 4 MB Flash, bez PSRAM)
- **Board:** `ESP32 Dev Module`
- **CPU Frequency:** `240MHz (WiFi/BT)`
- **Flash Size:** `4MB (32Mb)`
- **Partition Scheme:** **`Huge APP (3MB No OTA/1MB SPIFFS)`** *(ważne: Wi-Fi + TLS + WebServer + sterownik ekranu/UI potrafią przekroczyć domyślną partycję 1.2 MB — `Huge APP` daje aż 3 MB na kod i 1 MB na LittleFS/SPIFFS!)*
- **PSRAM:** `Disabled` *(ESP32-WROOM-32D nie posiada PSRAM)*
- **Upload Speed:** `921600` (lub `460800` przy problemach z wgrywaniem)

> [!note] Sterownik USB-UART dla płytek ESP32D
> Płytki DevKit z ESP32-WROOM-32D korzystają zwykle z mostka **CP2102** (Silicon Labs) lub **CH340** — jeśli po podłączeniu płytki nie pojawi się port `COM` w Arduino IDE 2, trzeba doinstalować sterownik odpowiedniego układu.

---

## 2. Planowane biblioteki (Library Manager w Arduino IDE 2)

| Biblioteka | Cel użycia | Etap |
| :--- | :--- | :---: |
| `WiFi`, `WiFiClientSecure`, `HTTPClient` | Łączność Wi-Fi i zapytania HTTPS do Spotify (wbudowane w rdzeń `esp32`) | Etap 2 |
| `Preferences` | Zapis konfiguracji i `refresh_token` w pamięci nieulotnej NVS (wbudowana) | Etap 2 |
| `WebServer`, `ESPmDNS` | Lokalna strona WWW `http://esp32-spotify.local/setup` do wklejania tokena (wbudowane) | Etap 2 |
| `ArduinoJson` (v7.x) | Strumieniowe parsowanie JSON z filtrem `DeserializationOption::Filter` (kluczowe przy braku PSRAM!) | Etap 2 |
| `LovyanGFX` **1.3.1** *(wybrana)* | Sterownik ekranu TFT SPI + dotyku oraz rysowanie UI | Etap 1 / 3 |
| `WiFiManager` 2.0.17 | Portal Wi-Fi w telefonie, bez haseł w kodzie | Etap 2 |
| dekoder JPEG z ROM-u ESP32 (`rom/tjpgd.h`) | Okładki `300×300` zmniejszane do ok. `200×200`, blokami, bez PSRAM | Etap 3 |

> [!tip] Dlaczego `LovyanGFX` jest szczególnie wygodne dla ESP32D + Arduino IDE 2?
> 1. Konfigurację pinów ekranu i dotyku (zarówno `XPT2046` SPI jak i `FT6336`/`CST816S` I2C) trzymasz **wewnątrz pliku projektu** (`Lcd.h`), zamiast grzebać w globalnym `User_Setup.h` jak w `TFT_eSPI`.
> 2. Ma minimalny narzut pamięci RAM, co przy **ESP32-WROOM-32D (bez PSRAM)** zostawia duży zapas dla mbedTLS (`WiFiClientSecure`).

---

## 3. Narzędzie pomocnicze na PC (Etap 0 — OAuth PKCE)

- **Python 3.10+** (do skryptu `tools/oauth-helper/zaloguj_spotify.py`)
- Skrypt korzysta wyłącznie ze standardowej biblioteki Pythona (`http.server`, `urllib`, `hashlib`, `base64`, `secrets`, `webbrowser`) — **zero dodatkowych pakietów `pip`**.

---

## 4. Struktura folderów poza skarbcem Obsidiana

Kod trzymamy obok folderu z notatkami, aby nie zaśmiecać Obsidiana plikami źródłowymi i tymczasowymi:

```text
D:\Projects\Arduino\Spotify-player\
├── ESP32-Spotify-Player\       ← Notatki Obsidian (ten vault)
├── tools\
│   └── oauth-helper\
│       └── zaloguj_spotify.py  ← Skrypt PC do OAuth PKCE (127.0.0.1:8888)
└── firmware\
    └── esp32_spotify_player\
        ├── esp32_spotify_player.ino
        ├── AppConfig.h
        └── ...                 ← Moduły opisane w [[Firmware i kod]]
```

> [!caution] Bezpieczeństwo sekretów (Git)
> Jeśli zainicjalizujesz repozytorium Git, dodaj wszelkie pliki `.env` / `token.json` do `.gitignore`, aby nie wypchnąć publicznie `refresh_token`. Haseł Wi-Fi w kodzie nie ma: są tylko w pamięci ESP32. `Client ID` przy PKCE nie jest tajny.
