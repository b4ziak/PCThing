// Dekodowanie okladki JPEG z pamieci ze zmniejszeniem przez usrednianie. Bez trzymania calego obrazu.
#pragma once
#include <LovyanGFX.hpp>
// Duza okladka lezy w wolnym IRAM (ok. 41 KB), ktory pozwala czytac i pisac tylko calymi slowami po 4 bajty. To, co sie
// nie zmiesci, trafia do zwyklej pamieci. Do danych siega sie tylko przez te funkcje.
struct Obraz { uint8_t *a = nullptr, *b = nullptr; uint32_t na = 0, n = 0; bool jest() const { return n; } };
bool obrazRezerwuj(Obraz &o, uint32_t n, bool duzy);
void obrazZwolnij(Obraz &o);
void obrazZapisz(Obraz &o, uint32_t od, const char *d, uint32_t k);
void obrazCzytaj(uint8_t *cel, const Obraz &o, uint32_t od, uint32_t k);
bool rysujJpg(lgfx::LovyanGFX &g, int x, int y, int bok, const Obraz &o, uint8_t *robocze, size_t ile);     // robocze: co najmniej 19,5 KB
uint32_t kolorJpg(const Obraz &o);        // glowny kolor 0xRRGGBB albo 0 przy zlym pliku
