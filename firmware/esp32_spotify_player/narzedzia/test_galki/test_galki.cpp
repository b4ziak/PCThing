// Odczyt galki na komputerze: styki -> licznik jak w PCNT -> EnkoderLogika. g++ -std=c++17 test_galki.cpp && ./a.out
#include <stdio.h>
#include <string>
#include <vector>
#include "../../EnkoderLogika.h"
static int zle = 0, razem = 0; static void ok(bool b, const std::string &n) { razem++; zle += !b; printf("%s %s\n", b ? "OK  " : "ZLE ", n.c_str()); }
struct Galka {
  EnkoderLogika l; uint32_t t = 1000, petlaOd = 1000; int licz = 0, czyt = 0, faza = 0, suma = 0, wywolan = 0; bool a = true, b = true; uint32_t petla = 5, los = 1; std::vector<int> kroki;
  // PCNT: kazde zbocze jednego styku liczone wedlug poziomu drugiego
  void ustaw(bool A, bool B) { if (A != a) { a = A; licz += (A == B) ? -1 : 1; } if (B != b) { b = B; licz += (A == B) ? 1 : -1; } }
  void czekaj(uint32_t ms) { for (uint32_t k = t + ms; t < k;) { t++; if (t - petlaOd >= petla) { petlaOd = t; int d = licz - czyt; czyt = licz; int p = l.krok(t, d, a, b); if (p) { suma += p; wywolan++; kroki.push_back(p); } } } }
  uint32_t losuj() { return los = los * 1103515245u + 12345, los >> 16 & 0x7fff; }
  void zbocze(int kier, bool drga) { static const bool A[4] = {1, 0, 0, 1}, B[4] = {1, 1, 0, 0}; int n = (faza + (kier > 0 ? 1 : 3)) & 3, s = faza; if (drga) for (int i = 0, k = losuj() % 8; i < k; i++) { ustaw(A[n], B[n]); if (losuj() % 2) czekaj(1); ustaw(A[s], B[s]); if (losuj() % 2) czekaj(1); } ustaw(A[n], B[n]); faza = n; }
  void zabek(int kier, int zboczy, uint32_t ms, bool drga = false) { for (int i = 0; i < zboczy; i++) { zbocze(kier, drga); czekaj(i + 1 < zboczy ? 3 : ms > 3u * zboczy ? ms - 3 * (zboczy - 1) : 3); } }
};
int main() {
  { Galka g; g.czekaj(600000); ok(!g.suma && !g.l.ruchow, "10 minut spokoju: nic"); for (int i = 0; i < 500; i++) { g.ustaw(false, true); g.czekaj(1); g.ustaw(true, true); g.czekaj(20); } ok(!g.suma, "zaklocenia na jednym pinie: nic"); for (int i = 0; i < 500; i++) { g.ustaw(false, false); g.ustaw(true, true); g.czekaj(7); } ok(!g.suma, "zaklocenia na obu naraz: nic"); }
  for (int drga = 0; drga < 2; drga++) for (int kier : {1, -1}) { Galka g; for (int i = 0; i < 100; i++) g.zabek(kier, 4, 200, drga); g.czekaj(300); ok(g.suma == kier * 200 && g.wywolan == 100, std::string(drga ? "drgajace styki" : "czysto") + (kier > 0 ? " w prawo" : " w lewo") + ": 100 zabkow = 100 krokow po 2%"); }
  { Galka g; for (int r = 0; r < 200; r++) { g.zabek(1, 4, 150, true); g.zabek(-1, 4, 150, true); } g.czekaj(300); ok(!g.suma && g.wywolan == 400, "tam i z powrotem 200 razy: bez przesuniecia"); }
  { Galka g; for (int i = 0; i < 50; i++) { g.zbocze(1, true); g.zbocze(1, true); g.czekaj(60); g.zbocze(-1, true); g.zbocze(-1, true); g.czekaj(200); } ok(!g.suma, "pol zabka i cofniecie: nic"); }
  { Galka g; for (int i = 0; i < 20; i++) { g.zbocze(1, true); g.czekaj(150); g.zbocze(-1, true); g.czekaj(150); } ok(!g.suma && g.l.zboczy == 4, "cwierc zabka: nic"); }
  for (int kier : {1, -1}) for (int drga = 0; drga < 2; drga++) { Galka g; for (int i = 0; i < 8; i++) g.zabek(kier, 2, 250, drga); int po = g.l.zboczy; g.suma = g.wywolan = 0; for (int i = 0; i < 100; i++) g.zabek(kier, 2, 200, drga); g.czekaj(300); ok(po == 2 && g.wywolan == 100 && g.suma == kier * 200, "galka z 2 zboczami rozpoznana po kilku zabkach, potem 1 zabek = 1 krok"); }
  { Galka g; g.l.ustawZboczy(2); for (int i = 0; i < 60; i++) g.zabek(1, 4, 200); ok(g.l.zboczy == 4, "zle zapamietany rodzaj sam sie poprawia"); Galka h; for (int i = 0; i < 300; i++) { h.zabek(i % 3 ? 1 : -1, 4, 130, true); if (i % 40 == 0) { h.zbocze(1, false); h.zbocze(1, false); h.czekaj(200); h.zbocze(1, false); h.zbocze(1, false); h.czekaj(150); } } ok(h.l.zboczy == 4, "czasem zatrzymana w polowie: rodzaj bez zmian"); }
  { Galka g; for (int i = 0; i < 20; i++) g.zabek(1, 4, 90); int s = g.suma; Galka h; for (int i = 0; i < 20; i++) h.zabek(1, 4, 40); int naj = 0; for (int k : h.kroki) naj = k > naj ? k : naj; printf("     20 zabkow: co 90 ms %d%%, co 40 ms %d%%, najwiekszy krok %d%%\n", s, h.suma, naj); ok(s > 70 && s <= 80 && h.suma > 100 && h.suma <= 120, "szybciej: wieksze kroki, najwyzej 6% na zabek"); }
  { Galka g; g.petla = 400; for (int i = 0; i < 30; i++) g.zabek(1, 4, 40); g.czekaj(900); ok(g.l.zabkow == 30 && g.suma <= 180, "program stoi po 400 ms: zaden zabek nie ginie"); Galka h; h.petla = 400; for (int i = 0; i < 10; i++) h.zabek(1, 4, 900); h.czekaj(500); ok(h.suma == 20, "  a wolne krecenie zostaje wolne"); }
  { Galka g; for (int i = 0; i < 20; i++) g.zabek(1, 4, 40); g.kroki.clear(); g.zabek(-1, 4, 200); ok(g.kroki.size() == 1 && g.kroki[0] == -2, "zmiana kierunku zaczyna od 2%"); }
  // przycisk
  auto seria = [](std::vector<std::pair<bool, int>> s) { PrzyciskLogika p; std::string w; uint32_t t = 0; for (auto &x : s) for (int i = 0; i < x.second; i++) { auto z = p.krok(t++, x.first); if (z) w += z == PrzyciskLogika::NACISK ? 'N' : z == PrzyciskLogika::KROTKO ? 'K' : 'D'; } return w; };
  ok(seria({{false, 600000}}) == "", "przycisk: cisza"); ok(seria({{false, 100}, {true, 3}, {false, 2}, {true, 5}, {false, 1}, {true, 120}, {false, 2}, {true, 4}, {false, 200}}) == "NK", "drgania: jedno nacisniecie, dziala przy puszczeniu"); ok(seria({{false, 100}, {true, 10}, {false, 200}}) == "", "za krotkie zaklocenie: nic"); ok(seria({{false, 100}, {true, 1500}, {false, 100}}) == "ND", "dlugie: zarezerwowane"); ok(seria({{true, 5000}, {false, 100}}) == "", "zwarty od wlaczenia: nic"); ok(seria({{false, 100}, {true, 80}, {false, 80}, {true, 80}, {false, 80}}) == "NKNK", "dwa szybkie nacisniecia");
  printf("RAZEM %d, ZLE %d\n", razem, zle); return zle != 0;
}
