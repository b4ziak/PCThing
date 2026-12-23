#include "InputManager.h"
#include <algorithm>
#include <Arduino.h>
struct PunktD { int x, y; };
static const PunktD ROGI[4] = {{40, 40}, {440, 40}, {40, 280}, {440, 280}};

bool InputManager::start() { float w[6]; if (!pam.wczytajDotyk(w)) return false; lcd.kalibracja(w); return true; }
bool InputManager::surowy(int &x, int &y, int n) {        // mediana, wszystkie probki musza byc z lezacego palca
  int a[15], b[15]; lgfx::touch_point_t p;
  for (int i = 0; i < n; i++) { if (!lcd.getTouchRaw(&p)) return false; a[i] = p.x; b[i] = p.y; }
  std::sort(a, a + n); std::sort(b, b + n); x = a[n / 2]; y = b[n / 2]; return true;
}
void InputManager::tick(uint32_t ms, DisplayManager &d) {
  if (ms - ost < 12) return;
  ost = ms; int x, y;
  if (surowy(x, y, 7)) {
    puste = 0; lgfx::touch_point_t p; p.x = x; p.y = y; lcd.convertRawXY(&p, 1); x = p.x; y = p.y;
    if (!lezy) { if (++trafione >= 2) { lezy = true; dotkniec++; px = x; py = y;
#if TRYB_TESTOWY
        Serial.printf("DOTYK;%d;%d\n", x, y);      // prawdziwe dotkniecie, w odroznieniu od polecen z portu
#endif
        d.gest(Gest::DOTKNIECIE, x, y); } }
    else if (abs(x - px) + abs(y - py) > 3) { px = x; py = y; d.gest(Gest::RUCH, x, y); }
  } else { trafione = 0; if (lezy && ++puste >= 4) { lezy = false; d.gest(Gest::PUSZCZENIE, px, py); } }
}
// Rozwiazuje a*rx + b*ry + c = cel metoda najmniejszych kwadratow (4 punkty).
static bool dopasuj(const PunktD *r, const float *cel, float *w) {
  double m[3][4] = {};
  for (int i = 0; i < 4; i++) { double v[4] = {(double)r[i].x, (double)r[i].y, 1, cel[i]}; for (int a = 0; a < 3; a++) for (int b = 0; b < 4; b++) m[a][b] += v[a] * v[b]; }
  for (int k = 0; k < 3; k++) {
    int g = k; for (int i = k; i < 3; i++) if (fabs(m[i][k]) > fabs(m[g][k])) g = i;
    if (fabs(m[g][k]) < 1e-6) return false;
    for (int j = 0; j < 4; j++) std::swap(m[k][j], m[g][j]);
    for (int i = 0; i < 3; i++) if (i != k) { double f = m[i][k] / m[k][k]; for (int j = 0; j < 4; j++) m[i][j] -= f * m[k][j]; }
  }
  for (int i = 0; i < 3; i++) w[i] = m[i][3] / m[i][i];
  return true;
}
void InputManager::kalibruj() {
  for (;;) {
    PunktD r[4]; float X[4], Y[4], w[6];
    for (int i = 0; i < 4; i++) {
      lcd.fillScreen(0x121212u); { Plotno p(0, 140, 480, 40); p.tlo(0x121212, 0x121212); p.tekst(Czcionka::TEKST, "Przytrzymaj środek krzyżyka", 240, 166, 0xFFFFFF, Rowno::SRODEK); p.wyslij(lcd); }
      lcd.drawFastHLine(ROGI[i].x - 15, ROGI[i].y, 31, 0xFFFFFFu); lcd.drawFastVLine(ROGI[i].x, ROGI[i].y - 15, 31, 0xFFFFFFu);
      int x, y; for (uint32_t t = millis(); millis() - t < 200; delay(5)) if (surowy(x, y, 1)) t = millis();
      for (;;) { delay(5); if (surowy(x, y, 1)) { delay(50); if (surowy(x, y, 15)) break; } }
      r[i] = {x, y}; X[i] = 319 - ROGI[i].y; Y[i] = ROGI[i].x;        // panel liczy w rotacji 0
    }
    if (!dopasuj(r, X, w) || !dopasuj(r, Y, w + 3)) continue;
    lcd.kalibracja(w); float maks = 0;
    for (int i = 0; i < 4; i++) { lgfx::touch_point_t p; p.x = r[i].x; p.y = r[i].y; lcd.convertRawXY(&p, 1); maks = max(maks, hypotf(p.x - ROGI[i].x, p.y - ROGI[i].y)); }
    if (maks < 15) { pam.zapiszDotyk(w); return; }
  }
}
