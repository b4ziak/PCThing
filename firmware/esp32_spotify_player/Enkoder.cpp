#include "Enkoder.h"
#include <Arduino.h>
#include <driver/pulse_cnt.h>
static pcnt_unit_handle_t licznik = nullptr;
bool Enkoder::start() {
  pcnt_unit_config_t u = {}; u.low_limit = -32000; u.high_limit = 32000; if (pcnt_new_unit(&u, &licznik) != ESP_OK) return false;
  pcnt_glitch_filter_config_t f = {}; f.max_glitch_ns = 10000; pcnt_unit_set_glitch_filter(licznik, &f);
  int p[2] = {PIN_GALKA_A, PIN_GALKA_B};
  for (int i = 0; i < 2; i++) {      // oba styki, oba zbocza: 4 na pelny cykl
    pcnt_chan_config_t c = {}; c.edge_gpio_num = p[i]; c.level_gpio_num = p[1 - i]; pcnt_channel_handle_t k; if (pcnt_new_channel(licznik, &c, &k) != ESP_OK) return false;
    pcnt_channel_set_edge_action(k, i ? PCNT_CHANNEL_EDGE_ACTION_INCREASE : PCNT_CHANNEL_EDGE_ACTION_DECREASE, i ? PCNT_CHANNEL_EDGE_ACTION_DECREASE : PCNT_CHANNEL_EDGE_ACTION_INCREASE);
    pcnt_channel_set_level_action(k, PCNT_CHANNEL_LEVEL_ACTION_KEEP, PCNT_CHANNEL_LEVEL_ACTION_INVERSE);
  }
  for (int n : {PIN_GALKA_A, PIN_GALKA_B, PIN_GALKA_SW}) { gpio_config_t g = {}; g.pin_bit_mask = 1ULL << n; g.pull_up_en = GPIO_PULLUP_ENABLE;
#if TEST_SERWER
    gpio_set_level((gpio_num_t)n, 1); g.mode = GPIO_MODE_INPUT_OUTPUT_OD;
#else
    g.mode = GPIO_MODE_INPUT;
#endif
    gpio_config(&g); }
  delay(2); pcnt_unit_enable(licznik); pcnt_unit_clear_count(licznik); pcnt_unit_start(licznik); return jest = true;
}
void Enkoder::tick(uint32_t ms, DisplayManager &d) {
  if (!jest) return;
  int v = 0; pcnt_unit_get_count(licznik, &v); int r = v - ostatni; if (abs(r) > 16000) r = 0;      // licznik sam wraca do zera przy 32000
  ostatni = v; int przed = galka.zboczy, p = galka.krok(ms, r, gpio_get_level((gpio_num_t)PIN_GALKA_A), gpio_get_level((gpio_num_t)PIN_GALKA_B));
  if (galka.zboczy != przed) d.galkaRodzaj(galka.zboczy);
  if (p) d.galkaObrot(p);
  switch (przycisk.krok(ms, !gpio_get_level((gpio_num_t)PIN_GALKA_SW))) { case PrzyciskLogika::NACISK: d.galkaNacisk(); break; case PrzyciskLogika::KROTKO: d.galkaKrotko(); break; default: break; }
  if (ms - logOd >= 60000) { logOd = ms; Serial.printf("GALKA;s=%lu;zboczy=%lu;zabkow=%lu;nacisniec=%lu;wybudzen=%lu;zboczy na zabek=%d\n", ms / 1000, galka.ruchow, galka.zabkow, przycisk.nacisniec, d.galkaWybudzen(), galka.zboczy); }
}
#if TEST_SERWER
struct Udaj { int zabki, zbocza, coMs, drgania, trzymaj; };
static void pin(int n, int v) { gpio_set_level((gpio_num_t)n, v); }
static void drzyj(int n, int v) { for (int k = 0; k < 6; k++) { pin(n, v); delayMicroseconds(40 + k * 30); pin(n, !v); delayMicroseconds(50); } }
static void udajWatek(void *q) {      // osobno od petli ekranu, jak prawdziwa galka
  Udaj u = *(Udaj *)q; delete (Udaj *)q; static int faza = 0; static const uint8_t A[4] = {1, 0, 0, 1}, B[4] = {1, 1, 0, 0};
  for (int i = 0; i < abs(u.zabki) * u.zbocza; i++) {
    int n = (faza + (u.zabki > 0 ? 1 : 3)) & 3, p = A[n] != A[faza] ? PIN_GALKA_A : PIN_GALKA_B, v = p == PIN_GALKA_A ? A[n] : B[n];
    if (u.drgania) drzyj(p, v);
    pin(p, v); faza = n; vTaskDelay(pdMS_TO_TICKS(u.coMs));
  }
  if (u.trzymaj) { drzyj(PIN_GALKA_SW, 0); pin(PIN_GALKA_SW, 0); vTaskDelay(pdMS_TO_TICKS(u.trzymaj)); drzyj(PIN_GALKA_SW, 1); pin(PIN_GALKA_SW, 1); }
  Serial.println("UDAJE;koniec"); vTaskDelete(nullptr);
}
void Enkoder::udawaj(int zabki, int zbocza, int coMs, bool drgania, int trzymaj) { xTaskCreatePinnedToCore(udajWatek, "udaje", 2560, new Udaj{zabki, zbocza, coMs, drgania, trzymaj}, 2, nullptr, 0); }
#endif
