// Zegar (wygaszacz): krajobraz zalezny od slonca, duza godzina, data po polsku i delikatna pogoda.
#pragma once
#include <stdint.h>
#include "AppTypes.h"
namespace lgfx { inline namespace v1 { class LovyanGFX; } }
// sekundy 0: czas jeszcze nieznany; p nullptr: pogoda nieznana, zostaje sam krajobraz; test: napis TEST
void rysujZegar(lgfx::LovyanGFX &g, uint32_t ms, uint32_t sekundy, const Miejsce &m, const Pogoda *p, bool test = false, bool calosc = true, bool przesuwaj = true);
// calosc false: obraz dorysuje sie po kawalku w kolejnych animujZegar (razem ok. 0,3 s), zeby dotyk nie czekal.
// Napisy co minute staja w innym miejscu, zeby nie zostawal po nich slad na panelu. przesuwaj false: zawsze na srodku.
bool animujZegar(lgfx::LovyanGFX &g, uint32_t ms);          // krotki krok animacji; false: jeszcze nie pora
