#include "Glosnosc.h"

Glosnosc::Stan Glosnosc::stan() const {
  const PlayerState &s = sp.stan();
  if (sp.ciszaSekund()) return Stan::PRZERWA;
  if (!s.urzadzenie || sp.blad() == Blad::BRAK_URZADZENIA) return Stan::BRAK_URZADZENIA;
  if (!s.wolnoGlosnosc) return Stan::NIE_POZWALA;
  return s.glosnosc < 0 ? Stan::NIEZNANA : Stan::DZIALA;
}
bool Glosnosc::widoczna() const { const PlayerState &s = sp.stan(); return s.urzadzenie && s.wolnoGlosnosc && sp.blad() != Blad::BRAK_URZADZENIA; }
const char *Glosnosc::powod() const {
  switch (stan()) {
    case Stan::NIE_POZWALA: return "To urządzenie nie pozwala zmieniać głośności";
    case Stan::BRAK_URZADZENIA: return "Żadne urządzenie teraz nie gra";
    case Stan::NIEZNANA: return "Nie znam jeszcze głośności tego urządzenia";
    case Stan::PRZERWA: return "Za dużo zapytań, spróbuj za chwilę";
    default: return "";
  }
}
int Glosnosc::poziom() const { return zmieniana ? cel : stan() == Stan::BRAK_URZADZENIA ? -1 : sp.stan().glosnosc; }
bool Glosnosc::ustaw(int p) {
  if (stan() != Stan::DZIALA) return false;
  p = p < 0 ? 0 : p > 100 ? 100 : p; if (p == poziom()) return true;
  cel = p; zmieniana = nowa = true; zmianaOd = teraz; dla = sp.stan().urzadzenie; return true;
}
void Glosnosc::wyslij(bool posrednia) {
  SpotifyCommand k{}; k.typ = CommandType::SET_VOLUME; k.wartosc = cel; k.posrednia = posrednia; sp.send(k);
  nowa = false; wyslano = true; wyslanoOd = teraz;
}
void Glosnosc::tick(uint32_t ms) {
  teraz = ms; const PlayerState &s = sp.stan();
  if (s.odmowyGlosnosci != ileOdmow) { ileOdmow = s.odmowyGlosnosci; zmieniana = false; }
  if (!zmieniana) return;
  if (stan() != Stan::DZIALA || s.urzadzenie != dla) { zmieniana = false; return; }      // poziom z innego urzadzenia nic tu nie znaczy
  if (ms - zmianaOd >= KONIEC_MS) { wyslij(false); zmieniana = false; }
  else if (nowa && (!wyslano || ms - wyslanoOd >= ODSTEP_MS)) wyslij(true);
}
