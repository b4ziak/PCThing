// Test 1: sam obraz. Dotyk nie musi byc podlaczony.
// Oczekiwany wynik: czerwony, zielony, niebieski, a potem napis "Dziala!".
// Wymaga biblioteki TFT_eSPI i pliku config/User_Setup.h z tego projektu.

#include <TFT_eSPI.h>

TFT_eSPI tft;

void setup() {
  tft.init();
  // tft.invertDisplay(true);   // odkomentuj, jesli kolory sa jak na negatywie
  tft.setRotation(1);           // poziomo, 480x320

  tft.fillScreen(TFT_RED);
  delay(1000);
  tft.fillScreen(TFT_GREEN);
  delay(1000);
  tft.fillScreen(TFT_BLUE);
  delay(1000);

  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE);
  tft.drawString("Dziala!", 20, 20, 4);
}

void loop() {
}
