// Jedno miejsce, ktore zmienia glosnosc urzadzenia, na ktorym gra muzyka. Uzywa go suwak na ekranie, a pozniej enkoder.
// Nie wie nic o dotyku ani o pinach: dostaje kroki albo gotowy poziom i pilnuje, zeby nie wysylac zapytania na kazdy ruch.
#pragma once
#include "SpotifySource.h"

class Glosnosc {
public:
  enum class Stan : uint8_t { DZIALA, BRAK_URZADZENIA, NIE_POZWALA, NIEZNANA, PRZERWA };
  static const int KROK = 5;                     // procent na jeden krok
  static const uint32_t ODSTEP_MS = 700;         // w trakcie zmieniania najwyzej jedno polecenie na tyle
  static const uint32_t KONIEC_MS = 300;         // tyle po ostatniej zmianie idzie wartosc koncowa
  explicit Glosnosc(SpotifySource &s) : sp(s) {}
  void tick(uint32_t ms);                        // co obieg petli, po SpotifySource::tick
  bool ustaw(int procent);                       // false: teraz nie wolno, powod w stan()
  bool zmien(int kroki) { return zmienO(kroki * KROK); }
  bool zmienO(int procent) { return poziom() >= 0 && ustaw(poziom() + procent); }
  int poziom() const;                            // co pokazac: 0..100, -1 nieznany
  Stan stan() const;
  bool widoczna() const;                         // false: urzadzenie nie pozwala albo zadne nie gra, wiec ikony nie ma
  const char *powod() const;                     // zdanie dla czlowieka, gdy stan() != DZIALA
  uint32_t odmowy() const { return ileOdmow; }   // rosnie, gdy urzadzenie odrzucilo zmiane
private:
  void wyslij(bool posrednia);
  SpotifySource &sp; uint32_t teraz = 0, zmianaOd = 0, wyslanoOd = 0, dla = 0, ileOdmow = 0;
  int cel = 0; bool zmieniana = false, nowa = false, wyslano = false;      // nowa: cel jeszcze nie poszedl
};
