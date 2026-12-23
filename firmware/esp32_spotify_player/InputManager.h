// Dotyk: filtrowanie, kalibracja i zamiana na gesty.
#pragma once
#include "DisplayManager.h"
#include "Lcd.h"
#include "StorageManager.h"
class InputManager {
public:
  InputManager(Lcd &l, StorageManager &p) : lcd(l), pam(p) {}
  bool start();                          // false: brak zapisanej kalibracji
  void kalibruj();
  void tick(uint32_t ms, DisplayManager &d);
  uint32_t ile() const { return dotkniec; }      // do logu: czy panel nie zglasza dotkniec sam z siebie
private:
  bool surowy(int &x, int &y, int probek);
  Lcd &lcd; StorageManager &pam;
  bool lezy = false; int trafione = 0, puste = 0, px = 0, py = 0; uint32_t ost = 0, dotkniec = 0;
};
