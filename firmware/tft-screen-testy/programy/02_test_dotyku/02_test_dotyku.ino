// Test 2: dotyk (XPT2046). Uruchom dopiero, gdy test 1 pokazuje obraz.
// Otworz Monitor portu szeregowego (115200) i naciskaj ekran.
// Dziala, gdy "nacisk" wyraznie rosnie, a x i y zaleza od miejsca.
// To surowe wartosci z przetwornika, nie piksele.

#include <TFT_eSPI.h>

TFT_eSPI tft;

void setup() {
  Serial.begin(115200);
  tft.init();
  // tft.invertDisplay(true);   // tak samo jak w tescie 1
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE);
  tft.drawString("Nacisnij ekran", 20, 20, 4);
}

void loop() {
  uint16_t x = 0, y = 0;
  uint16_t z = tft.getTouchRawZ();
  tft.getTouchRaw(&x, &y);
  Serial.printf("x=%u y=%u nacisk=%u\n", x, y, z);
  delay(200);
}
