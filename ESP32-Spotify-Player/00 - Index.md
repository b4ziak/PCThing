---
title: ESP32 Spotify Player - Index
created: 2026-12-21
updated: 2026-12-23
status: w-trakcie
tags:
  - esp32
  - spotify-player
  - moc
  - projekt
---

# ESP32 Spotify Player

> [!info] O projekcie
> Centralny punkt dokumentacji projektu **ESP32 Spotify Player**. Wszystkie decyzje, schematy, kod, konfiguracje i postępy będą dokumentowane tutaj w formacie kompatybilnym z Obsidianem.

## Struktura folderów

```text
00 - Index.md                 ← ta notatka (MOC)
01 - Planowanie/              ← plan działania, dziennik prac, decyzje
02 - Sprzęt/                  ← BOM, schematy, obudowa
03 - Oprogramowanie/          ← środowisko, firmware
   └─ Spotify API/            ← analiza Spotify Web API
04 - Debugowanie/             ← problemy i rozwiązania
99 - Załączniki/              ← schematy, podglądy, zdjęcia sprzętu
```

Kod trzymamy poza vaultem, w `D:\Projects\Arduino\Spotify-player\firmware\` (programy testowe ekranu: `firmware/tft-screen-testy/`).

## Spis treści (MOC)

### Planowanie i postępy
- [[Plan działania]] — pełny roadmap projektu (Etap 0 → Etap 4) i kryteria ukończenia
- [[Decyzje i architektura]] — założenia projektu, podjęte decyzje i punkty otwarte
- [[Dziennik prac]] — chronologiczny zapis postępów, testów i zmian
- [[Przyszłe pomysły]] — odłożone na później: ekrany z korektorem, enkoder do głośności, tekst piosenki

### Sprzęt (Hardware)
- [[Sprzęt i schemat połączeń]] — lista części (BOM), pinout ESP32, schematy i zasilanie
  - [[Płytka ESP32 DevKit 38-pin]] — posiadana płytka, układ pinów ✅
  - [[Ekran TFT 3.5 ILI9488]] — posiadany ekran 3.5" z dotykiem XPT2046 ✅
  - [[Podłączenie ekranu i dotyku]] — sprawdzone połączenia, schemat i ostrzeżenia ✅
  - [[Dobór wyświetlacza i dotyku]] — porównanie ekranów TFT (tło decyzji)
- [[Obudowa i mechanika]] — projekt obudowy, wymiary, montaż

### Oprogramowanie (Software)
- [[Środowisko i konfiguracja]] — Arduino IDE, biblioteki, konfiguracja płytki
  - [[Testy ekranu TFT]] — działająca wersja ekran + ESP32 (TFT_eSPI, WSL, programy testowe) ✅
- [[Spotify API i autoryzacja]] — analiza Spotify Web API (Personal Tier 2026), OAuth 2.0, tokeny i ograniczenia
  - [[Endpointy Spotify - Sterowanie odtwarzaniem]] — Play/Pause, Next/Previous, stan odtwarzania, urządzenia, obsługa `404`/`429`
  - [[Endpointy Spotify - Albumy i wybór utworu]] — wybór konkretnej piosenki z konkretnego albumu (`context_uri` + `offset`), optymalizacja JSON
  - [[Architektura ESP32 pod Spotify API]] — FreeRTOS (2 rdzenie), TLS Keep-Alive, polling, NVS i koncepcja przycisków
- [[Ekrany i interfejs]] — potwierdzony wygląd i zachowanie wszystkich ekranów ✅
- [[Firmware i kod]] — struktura kodu, moduły, obsługa wyświetlacza, przycisków/enkodera, Wi-Fi
  - [[Zużycie zasobów ESP32]] — zmierzone: pamięć, procesor, stosy, sieć, piny

### Debugowanie
- [[Problemy i rozwiązania]] — napotkane błędy, przyczyny i sposoby naprawy

## Status zadań

- [x] Utworzenie bazy notatek pod Obsidian
- [x] Dogłębna analiza Spotify Web API (Personal Tier) pod ESP32
- [x] Zaplanowanie architektury i roadmapy całej aplikacji ([[Plan działania]])
- [x] Wybór platformy sprzętowej i głównych decyzji (ESP32D + TFT 3.5" ILI9488 z dotykiem, [[Decyzje i architektura]])
- [ ] **Etap 0:** Spotify Developer Dashboard + skrypt OAuth PKCE na PC i testy API
- [ ] **Etap 1:** Podłączenie ESP32D + TFT z dotykiem i konfiguracja Arduino IDE — *ekran, dotyk i Wi-Fi działają, biblioteka UI wybrana (`LovyanGFX`)*
- [ ] **Etap 2:** Wi-Fi, NVS, AuthManager (PKCE) i lokalna strona WWW `/setup`
- [ ] **Etap 3 (MVP):** Sterowanie dotykowe, okładki, lista albumów/utworów i przełączanie urządzeń
- [ ] **Etap 4 (v2):** Fizyczne przyciski + enkoder, rozszerzony panel WWW i obudowa
