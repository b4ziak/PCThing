// Zuzycie plytki na porcie szeregowym: jedna linia "ZASOBY" na minute, bez danych konta i sieci. Tylko odczyt.
#pragma once
#include <WiFi.h>
#include <esp_heap_caps.h>
#include <nvs.h>

class LogZasobow {
public:
  void klatka(uint32_t us) { if (us < 1000) return; ile++; suma += us; if (us > naj) naj = us; }      // rysowanie krotsze niz 1 ms to samo sprawdzanie
  // zapytan: ile teraz jest w ostatniej minucie
  void tick(uint32_t ms, int zapytan, int ekran, bool zgaszony, TaskHandle_t siec) {
    if (zapytan > maks) maks = zapytan;
    if (!od) { od = ms ? ms : 1; for (int r = 0; r < 2; r++) wolny[r] = ulTaskGetIdleRunTimeCounterForCore(r); return; }
    uint32_t t = ms - od; if (t < 60000) return;
    int zajety[2]; for (int r = 0; r < 2; r++) { uint32_t w = ulTaskGetIdleRunTimeCounterForCore(r), d = w - wolny[r]; wolny[r] = w; zajety[r] = 1000 - (int)((uint64_t)d / t); if (zajety[r] < 0) zajety[r] = 0; }      // promile: licznik jest w mikrosekundach
    Serial.printf("ZASOBY;s=%lu;ekran=%d;zgaszony=%d;rdzen0=%d.%d%%;rdzen1=%d.%d%%;wolne=%u;minimum=%u;blok=%u;stos loop=%u;stos spotify=%u;rssi=%d;najwiecej zapytan w minucie=%d;klatek=%lu;srednio=%lu us;najdluzej=%lu us\n",
      (unsigned long)(ms / 1000), ekran, zgaszony, zajety[0] / 10, zajety[0] % 10, zajety[1] / 10, zajety[1] % 10, (unsigned)heap_caps_get_free_size(MALLOC_CAP_8BIT), (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_8BIT), (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT),
      (unsigned)uxTaskGetStackHighWaterMark(nullptr), siec ? (unsigned)uxTaskGetStackHighWaterMark(siec) : 0u, (int)WiFi.RSSI(), maks, (unsigned long)ile, (unsigned long)(ile ? suma / ile : 0), (unsigned long)naj);
    if (!raz) { raz = true; nvs_stats_t n{}; nvs_get_stats(nullptr, &n); Serial.printf("ZASOBY;procesor=%lu MHz;flash=%lu;program=%lu;nvs zajete=%u;nvs wolne=%u;nvs razem=%u\n", (unsigned long)ESP.getCpuFreqMHz(), (unsigned long)ESP.getFlashChipSize(), (unsigned long)ESP.getSketchSize(), (unsigned)n.used_entries, (unsigned)n.free_entries, (unsigned)n.total_entries); }
    od = ms; maks = ile = suma = naj = 0;
  }
private:
  uint32_t od = 0, wolny[2] = {}, ile = 0, suma = 0, naj = 0; int maks = 0; bool raz = false;
};
