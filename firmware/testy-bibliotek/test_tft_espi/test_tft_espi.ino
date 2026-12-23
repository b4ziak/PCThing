// Porownanie bibliotek: TFT_eSPI. Budowanie: narzedzia/test.sh
// Ustawienia ekranu sa w build_opt.h, wiec User_Setup.h biblioteki nie jest uzywany ani zmieniany.
#include <WiFiManager.h>   // przed TFT_eSPI: ta ukrywa nazwy z FS.h, ktorych potrzebuje WebServer
#include <TFT_eSPI.h>
#define BIBLIOTEKA "TFT_eSPI"
using Ekran = TFT_eSPI;
using Duszek = TFT_eSprite;
Ekran tft;

void ekranStart() { tft.init(); tft.setRotation(1); tft.setSwapBytes(true); }
void ekranKoniec() {}   // wszystkie operacje sa blokujace
template <class G> void kolorTekstu(G &g, uint16_t fg, uint16_t bg, bool tlo) { g.setTextColor(fg, bg, tlo); }
template <class G> void kolko(G &g, int x, int y, int r, uint16_t k, uint16_t tlo) { g.fillSmoothCircle(x, y, r, k, tlo); }
template <class G> void zaokr(G &g, int x, int y, int w, int h, int r, uint16_t k, uint16_t tlo) { g.fillSmoothRoundRect(x, y, w, h, r, k, tlo); }
bool jpgWlasny(int, int, float) { return false; }   // biblioteka nie ma dekodera JPEG
void dotykKalibracja(uint16_t *d) { tft.setTouch(d); }
bool dotyk(uint16_t &x, uint16_t &y) { return tft.getTouch(&x, &y); }

#include <testy_wspolne.h>
void setup() { testyStart(); }
void loop() { testyPetla(); }
