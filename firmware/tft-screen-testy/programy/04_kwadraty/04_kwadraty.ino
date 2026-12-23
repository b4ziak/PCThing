// Cztery kwadraty. Dotkniety kwadrat zmienia kolor na nastepny z listy.
//
// Pierwsze uruchomienie: kalibracja. Dotykaj strzalek w rogach ekranu.
// Wynik zapisuje sie w plytce, wiec robi sie to tylko raz.
// Zeby powtorzyc kalibracje, nacisnij przycisk BOOT, gdy program dziala.

#include <TFT_eSPI.h>
#include <Preferences.h>

TFT_eSPI tft;
Preferences pamiec;

// ---------- wyglad: tu mozna zmieniac ----------
const int BOK = 140;      // dlugosc boku kwadratu
const int ODSTEP = 14;    // przerwa miedzy kwadratami
const int ROG = 18;       // zaokraglenie rogow

const uint32_t TLO = 0x10162A;
const uint32_t KOLORY[] = {
  0xFF6B6B,   // koralowy
  0xFFD166,   // zolty
  0x06D6A0,   // mietowy
  0x4D96FF,   // niebieski
  0xB388EB,   // fioletowy
  0xFF9F5A,   // pomaranczowy
};
const int ILE_KOLOROW = sizeof(KOLORY) / sizeof(KOLORY[0]);
// -----------------------------------------------

const int LEWY = (480 - 2 * BOK - ODSTEP) / 2;
const int GORNY = (320 - 2 * BOK - ODSTEP) / 2;
const int PRZYCISK_BOOT = 0;

int kolorKwadratu[4] = { 0, 1, 2, 3 };   // numer koloru z listy
bool bylDotyk = false;
unsigned long ostatniDotyk = 0;

uint16_t kolor(uint32_t rgb) {
  return tft.color565(rgb >> 16, (rgb >> 8) & 255, rgb & 255);
}

// Kwadraty maja numery:  0 1
//                        2 3
int kwadratX(int i) { return LEWY + (i % 2) * (BOK + ODSTEP); }
int kwadratY(int i) { return GORNY + (i / 2) * (BOK + ODSTEP); }

void rysujKwadrat(int i) {
  tft.fillSmoothRoundRect(kwadratX(i), kwadratY(i), BOK, BOK, ROG,
                          kolor(KOLORY[kolorKwadratu[i]]), kolor(TLO));
}

void rysujWszystko() {
  tft.fillScreen(kolor(TLO));
  for (int i = 0; i < 4; i++) rysujKwadrat(i);
}

// Zwraca numer kwadratu pod punktem albo -1, gdy to tlo.
int ktoryKwadrat(int x, int y) {
  for (int i = 0; i < 4; i++) {
    if (x >= kwadratX(i) && x < kwadratX(i) + BOK &&
        y >= kwadratY(i) && y < kwadratY(i) + BOK) return i;
  }
  return -1;
}

void kalibruj() {
  uint16_t dane[5];
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("Kalibracja", 240, 140, 4);
  tft.drawString("Dotykaj strzalek w rogach", 240, 175, 2);
  tft.calibrateTouch(dane, TFT_WHITE, TFT_BLACK, 20);
  tft.setTouch(dane);
  pamiec.putBytes("dotyk", dane, sizeof(dane));
}

void setup() {
  Serial.begin(115200);
  pinMode(PRZYCISK_BOOT, INPUT_PULLUP);
  tft.init();
  // tft.invertDisplay(true);   // odkomentuj, jesli kolory sa jak na negatywie
  tft.setRotation(1);

  pamiec.begin("ekran", false);
  uint16_t dane[5];
  if (pamiec.getBytesLength("dotyk") == sizeof(dane)) {
    pamiec.getBytes("dotyk", dane, sizeof(dane));
    tft.setTouch(dane);
  } else {
    kalibruj();
  }

  rysujWszystko();
  bylDotyk = true;            // palec z kalibracji nie liczy sie jako klikniecie
  ostatniDotyk = millis();
}

void loop() {
  if (digitalRead(PRZYCISK_BOOT) == LOW) {
    kalibruj();
    rysujWszystko();
    bylDotyk = true;
    ostatniDotyk = millis();
  }

  uint16_t x, y;
  if (tft.getTouch(&x, &y)) {
    ostatniDotyk = millis();
    if (!bylDotyk) {          // tylko poczatek dotkniecia, trzymanie nic nie robi
      bylDotyk = true;
      int i = ktoryKwadrat(x, y);
      Serial.printf("x=%u y=%u kwadrat=%d\n", x, y, i);
      if (i >= 0) {
        kolorKwadratu[i] = (kolorKwadratu[i] + 1) % ILE_KOLOROW;
        rysujKwadrat(i);
      }
    }
  } else if (millis() - ostatniDotyk > 80) {
    bylDotyk = false;         // palec na pewno podniesiony
  }
  delay(10);
}
