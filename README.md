# ESP32 Spotify Player

Biurkowy pilot do Spotify na ESP32 z dotykowym ekranem 3,5". Pokazuje okładkę i utwór, steruje odtwarzaniem, a gdy nic nie gra, zamienia się w zegar z pogodą. Muzyka gra na innym urządzeniu (Spotify Connect).

![Zegar z pogodą](firmware/esp32_spotify_player/podglad/pogoda_wszystkie.png)

## Co jest w środku

| Folder | Zawartość |
|---|---|
| `firmware/esp32_spotify_player` | właściwy program |
| `firmware/testy-bibliotek` | porównanie TFT_eSPI i LovyanGFX na płytce, [wyniki](firmware/testy-bibliotek/WYNIKI.md) |
| `firmware/tft-screen-testy` | pierwsze programy testowe ekranu i dotyku |
| `tools/oauth-helper` | skrypt logowania do Spotify, daje refresh token |
| `ESP32-Spotify-Player` | notatki projektu (Obsidian), zacznij od [indeksu](ESP32-Spotify-Player/00%20-%20Index.md) |

## Sprzęt

ESP32 DevKit 38-pin (ESP32-WROOM-32D, bez PSRAM) i ekran TFT 3,5" ILI9488 z dotykiem XPT2046. Połączenia: [Podłączenie ekranu i dotyku](ESP32-Spotify-Player/02%20-%20Sprzęt/Podłączenie%20ekranu%20i%20dotyku.md).

## Uruchomienie

1. Zainstaluj w Arduino pakiet `esp32` 3.3.7 oraz biblioteki LovyanGFX 1.3.1 i WiFiManager 2.0.17.
2. Utwórz aplikację w Spotify Developer Dashboard (potrzebne Premium).
3. Skopiuj `firmware/esp32_spotify_player/Prywatne.przyklad.h` jako `Prywatne.h` i wpisz swój Client ID. Można to pominąć i wpisać go później na stronie konfiguracji.
4. Pobierz refresh token: `python tools/oauth-helper/zaloguj_spotify.py`. W ustawieniach aplikacji Spotify musi być Redirect URI `http://127.0.0.1:8888/callback`. Token zapisze się obok skryptu w `refresh_token.txt`, którego git nie bierze.
5. Wgraj program: płytka **ESP32 Dev Module**, partycja **Huge APP**. Z WSL: `bash firmware/esp32_spotify_player/narzedzia/buduj.sh wgraj`.
6. Ekran poprowadzi przez ustawienie Wi-Fi telefonem i wklejenie refresh tokena Spotify (PKCE, bez Client Secret) na stronie `http://esp32-spotify.local/setup`.

## Prywatne dane

Hasło Wi-Fi, token Spotify i miejsce pogody są tylko w pamięci płytki. `Prywatne.h` i pliki z tokenami są w `.gitignore`.

Po sklonowaniu włącz kontrolę, która zatrzymuje commit i push z prywatnymi danymi:

```
git config core.hooksPath .githooks
```
