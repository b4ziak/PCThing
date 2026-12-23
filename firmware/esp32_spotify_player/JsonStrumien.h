// Maly parser JSON czytajacy odpowiedz po kawalku. Nie trzyma calosci w pamieci: dla kazdej wartosci wola funkcje
// ze sciezka, np. "item.artists[].name". Koniec kazdego obiektu tez jest zglaszany, np. "items[]".
#pragma once
#include <functional>
#include <stddef.h>
#include <stdint.h>
enum class J : uint8_t { TEKST, LICZBA, PRAWDA, FALSZ, PUSTE, KONIEC_OBIEKTU };

class JsonStrumien {
public:
  using Odbiorca = std::function<void(const char *sciezka, J typ, const char *wartosc)>;
  JsonStrumien(char *bufor, size_t n, Odbiorca f) : b(bufor), nb(n), f(f) {}
  bool karm(const char *d, size_t n);           // false: zepsuty JSON
  bool kompletny() const { return st == KONIEC; }
  bool uciete = false;                          // ostatni zgloszony tekst nie zmiescil sie w buforze
private:
  enum Stan : uint8_t { WART, WART_LUB_KON, KLUCZ_LUB_KON, KLUCZ, DWUKR, PRZEC, TEKST, ESC, UNI, GOLE, KONIEC, ZLE };
  bool znak(char c); void dopisz(char c); void dopiszUtf(uint32_t u); void doSciezki(const char *t); void zglos(J t); void poWartosci(); bool zamknij(char c);
  char *b; size_t nb, n = 0; Odbiorca f;
  Stan st = WART; bool klucz = false; uint8_t ile = 0; uint16_t uni = 0, wysoki = 0;
  static const int GLEB = 20; struct { bool tab; uint8_t baza; } stos[GLEB]; int d = 0;
  char s[160] = ""; uint8_t ds = 0;
};
