// Ekran ILI9488 (IPS) i dotyk XPT2046 na wspolnej szynie, LovyanGFX.
#pragma once
#include <Arduino.h>
#include <LovyanGFX.hpp>
#include "AppConfig.h"
class Lcd : public lgfx::LGFX_Device {
  bool spi = false, ciemny = false; uint32_t obudzony = 0;
  void polecenie(uint8_t c) { startWrite(); writeCommand(c); endWrite(); }
  lgfx::Panel_ILI9488 lcd; lgfx::Bus_SPI szyna; lgfx::Touch_XPT2046 dotyk;
public:
  Lcd() {
    { auto c = szyna.config(); c.spi_host = VSPI_HOST; c.spi_mode = 0; c.freq_write = SPI_EKRAN_HZ; c.freq_read = 16000000; c.spi_3wire = false; c.use_lock = true; c.dma_channel = SPI_DMA_CH_AUTO;
      c.pin_sclk = PIN_SCLK; c.pin_mosi = PIN_MOSI; c.pin_miso = PIN_MISO; c.pin_dc = PIN_DC; szyna.config(c); lcd.setBus(&szyna); }
    { auto c = lcd.config(); c.pin_cs = PIN_LCD_CS; c.pin_rst = PIN_RST; c.pin_busy = -1; c.panel_width = 320; c.panel_height = 480;
      c.readable = false;       // SDO ekranu nie jest podlaczone
      c.invert = true;          // panel IPS: bez tego kolory sa jak na negatywie
      c.rgb_order = false; c.dlen_16bit = false; c.bus_shared = true; lcd.config(c); }
    { auto c = dotyk.config(); c.spi_host = VSPI_HOST; c.freq = SPI_DOTYK_HZ; c.bus_shared = true; c.pin_sclk = PIN_SCLK; c.pin_mosi = PIN_MOSI; c.pin_miso = PIN_MISO; c.pin_cs = PIN_DOTYK_CS; c.pin_int = -1; dotyk.config(c); lcd.setTouch(&dotyk); }
    setPanel(&lcd);
  }
  // Czasy typowe dla sterownikow ILI94xx (nie porownane z dokumentacja ILI9488): po Sleep In i Sleep Out 5 ms do nastepnego polecenia, miedzy Sleep Out a Sleep In 120 ms.
  void spij() {
    if (spi) return;
    uint32_t t = millis() - obudzony; if (t < 120) delay(120 - t);
    fillScreen(0x000000u); delay(40);      // dwie klatki czerni rozladowuja piksele
    polecenie(0x28); delay(20); getPanel()->setSleep(true); delay(5); spi = true;
  }
  void budz() { if (!spi) return; getPanel()->setSleep(false); obudzony = millis(); delay(5); spi = false; ciemny = true; }
  void pokaz() { if (!ciemny) return; uint32_t t = millis() - obudzony; if (t < 120) delay(120 - t); polecenie(0x29); delay(20); ciemny = false; }      // dopiero teraz mozna zapalic swiatlo
  bool uspiony() const { return spi; }
  void kalibracja(float w[6]) { static_cast<lgfx::Panel_Device *>(getPanel())->setCalibrateAffine(w); }
};
