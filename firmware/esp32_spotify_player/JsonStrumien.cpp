#include "JsonStrumien.h"
#include <string.h>
bool JsonStrumien::karm(const char *x, size_t k) { for (size_t i = 0; i < k && st != ZLE; i++) if (!znak(x[i])) st = ZLE; return st != ZLE; }
void JsonStrumien::dopisz(char c) { if (n + 1 < nb) b[n++] = c; else uciete = true; }
void JsonStrumien::dopiszUtf(uint32_t u) {
  int k = u < 0x80 ? 1 : u < 0x800 ? 2 : u < 0x10000 ? 3 : 4; if (n + k >= nb) { uciete = true; return; }
  if (k == 1) dopisz(u); else { static const uint8_t P[] = {0, 0, 0xC0, 0xE0, 0xF0}; dopisz(P[k] | (u >> (6 * (k - 1)))); for (int i = k - 2; i >= 0; i--) dopisz(0x80 | ((u >> (6 * i)) & 63)); }
}
void JsonStrumien::doSciezki(const char *t) { while (*t && ds < sizeof s - 1) s[ds++] = *t++; s[ds] = 0; }
void JsonStrumien::zglos(J t) {
  if (uciete) while (n && ((uint8_t)b[n - 1] & 0xC0) == 0x80) n--;            // nie zostawiaj polowy litery
  if (uciete && n && (uint8_t)b[n - 1] >= 0xC0) n--;
  b[n] = 0; f(s, t, b); n = 0; uciete = false;
}
void JsonStrumien::poWartosci() { st = d ? PRZEC : KONIEC; }
bool JsonStrumien::zamknij(char c) {
  if (!d || stos[d - 1].tab != (c == ']')) return false;
  d--; ds = stos[d].baza; s[ds] = 0; n = 0; uciete = false; if (c == '}') zglos(J::KONIEC_OBIEKTU);
  poWartosci(); return true;
}
bool JsonStrumien::znak(char c) {
  bool biale = c == ' ' || c == '\n' || c == '\r' || c == '\t';
  switch (st) {
    case WART_LUB_KON: if (c == ']') return zamknij(c); // fallthrough
    case WART:
      if (biale) return true;
      n = 0; uciete = false;
      if (c == '"') { klucz = false; st = TEKST; return true; }
      if (c == '{' || c == '[') {
        if (d >= GLEB) return false;
        stos[d++] = {c == '[', ds}; if (c == '[') { doSciezki("[]"); st = WART_LUB_KON; } else st = KLUCZ_LUB_KON;
        return true;
      }
      if (!strchr("-0123456789tfn", c)) return false;
      dopisz(c); st = GOLE; return true;
    case KLUCZ_LUB_KON: if (c == '}') return zamknij(c); // fallthrough
    case KLUCZ: if (biale) return true; if (c != '"') return false; klucz = true; n = 0; uciete = false; st = TEKST; return true;
    case DWUKR: if (biale) return true; if (c != ':') return false; st = WART; return true;
    case PRZEC:
      if (biale) return true;
      if (c == ',') { if (stos[d - 1].tab) st = WART; else st = KLUCZ; return true; }
      return zamknij(c);
    case TEKST:
      if (c == '\\') { st = ESC; return true; }
      if (c != '"') { dopisz(c); return true; }
      if (klucz) { b[n] = 0; ds = stos[d - 1].baza; if (ds) doSciezki("."); doSciezki(b); n = 0; uciete = false; st = DWUKR; }
      else { zglos(J::TEKST); poWartosci(); }
      return true;
    case ESC: {
      if (c == 'u') { ile = 0; uni = 0; st = UNI; return true; }
      if (!c || !strchr("\"\\/bfnrt", c)) return false;
      dopisz(strchr("\"\\/", c) ? c : ' '); st = TEKST; return true;
    }
    case UNI: {
      int v = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; if (v < 0) return false;
      uni = uni << 4 | v; if (++ile < 4) return true;
      st = TEKST;
      if (uni >= 0xD800 && uni < 0xDC00) wysoki = uni;
      else if (uni >= 0xDC00 && uni < 0xE000) { if (wysoki) dopiszUtf(0x10000 + ((uint32_t)(wysoki - 0xD800) << 10) + (uni - 0xDC00)); wysoki = 0; }
      else { wysoki = 0; dopiszUtf(uni); }
      return true;
    }
    case GOLE:
      if (c != ',' && c != ']' && c != '}' && !biale) { dopisz(c); return !uciete; }
      b[n] = 0;
      if (!strcmp(b, "true")) zglos(J::PRAWDA); else if (!strcmp(b, "false")) zglos(J::FALSZ); else if (!strcmp(b, "null")) zglos(J::PUSTE);
      else if (b[0] == '-' || (b[0] >= '0' && b[0] <= '9')) zglos(J::LICZBA); else return false;
      poWartosci(); return znak(c);
    case KONIEC: return biale;
    default: return false;
  }
}
