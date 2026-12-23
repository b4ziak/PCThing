// Porownanie bibliotek: LovyanGFX. Budowanie: narzedzia/test.sh
#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include <dane_testowe.h>
#define BIBLIOTEKA "LovyanGFX"

class Ekran : public lgfx::LGFX_Device {
  lgfx::Panel_ILI9488 panel;
  lgfx::Bus_SPI szyna;
  lgfx::Touch_XPT2046 dotyk;
public:
  Ekran() {
    { auto c = szyna.config();
      c.spi_host = VSPI_HOST; c.spi_mode = 0;
      c.freq_write = SPI_FREQUENCY; c.freq_read = 16000000;
      c.spi_3wire = false; c.use_lock = true; c.dma_channel = SPI_DMA_CH_AUTO;
      c.pin_sclk = 18; c.pin_mosi = 23; c.pin_miso = 19; c.pin_dc = 2;
      szyna.config(c); panel.setBus(&szyna); }
    { auto c = panel.config();
      c.pin_cs = 15; c.pin_rst = 4; c.pin_busy = -1;
      c.panel_width = 320; c.panel_height = 480;
      c.readable = false;      // SDO ekranu nie jest podlaczone
      c.invert = true; /* panel IPS: bez tego kolory sa jak na negatywie */ c.rgb_order = false; c.dlen_16bit = false; c.bus_shared = true;
      panel.config(c); }
    { auto c = dotyk.config();
      c.spi_host = VSPI_HOST; c.freq = SPI_TOUCH_FREQUENCY; c.bus_shared = true;
      c.pin_sclk = 18; c.pin_mosi = 23; c.pin_miso = 19; c.pin_cs = 21; c.pin_int = -1;
      dotyk.config(c); panel.setTouch(&dotyk); }
    setPanel(&panel);
  }
};
using Duszek = LGFX_Sprite;
Ekran tft;

void ekranStart() { tft.init(); tft.setRotation(1); tft.setSwapBytes(true); }
void ekranKoniec() { tft.waitDMA(); }
template <class G> void kolorTekstu(G &g, uint16_t fg, uint16_t bg, bool tlo) { if (tlo) g.setTextColor(fg, bg); else g.setTextColor(fg); }
// Gladkie ksztalty mieszaja krawedz z tym, co odczytaja z ekranu. Tu odczytu nie ma,
// wiec bezposrednio na ekranie krawedz miesza sie z czernia; w duszku jest poprawna.
template <class G> void kolko(G &g, int x, int y, int r, uint16_t k, uint16_t) { g.fillSmoothCircle(x, y, r, k); }
template <class G> void zaokr(G &g, int x, int y, int w, int h, int r, uint16_t k, uint16_t) { g.fillSmoothRoundRect(x, y, w, h, r, k); }
bool jpgWlasny(int x, int y, float s) { return tft.drawJpg(OKLADKA_JPG, sizeof(OKLADKA_JPG), x, y, 200, 200, 0, 0, s, s); }

// Przelicza kalibracje zapisana przez TFT_eSPI (rotacja 1) na 4 narozniki w rotacji 0.
void dotykKalibracja(uint16_t *d) {
  uint16_t p[8];
  for (int i = 0; i < 4; i++) {
    float X0 = (i & 2) ? 319 : 0, Y0 = (i & 1) ? 479 : 0;
    float sx = Y0, sy = 319 - X0;
    if (d[4] & 2) sx = 480 - sx;
    if (d[4] & 4) sy = 320 - sy;
    uint16_t a = d[0] + sx * d[1] / 480, b = d[2] + sy * d[3] / 320;
    p[i * 2] = (d[4] & 1) ? b : a;
    p[i * 2 + 1] = (d[4] & 1) ? a : b;
  }
  tft.setTouchCalibrate(p);
}
bool dotyk(uint16_t &x, uint16_t &y) { return tft.getTouch(&x, &y); }

#include <testy_wspolne.h>
void setup() { testyStart(); }
void loop() { testyPetla(); }
