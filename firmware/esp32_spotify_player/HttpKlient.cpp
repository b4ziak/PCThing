#include "HttpKlient.h"
#include "AppConfig.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
static const uint32_t CZYTANIE_MS = 8000, CALOSC_MS = 20000, OKNO_MS = 62000;      // 2 s zapasu: serwer liczy chwile odebrania, a nie wyslania
static const int32_t DOMYSLNA_CISZA_S = 60, MAKS_CISZA_S = 7 * 24 * 3600;

int HttpKlient::Okno::ile(uint32_t ms) { int k = 0; while (k < n && ms - t[k] >= OKNO_MS) k++; if (k) { memmove(t, t + k, (n - k) * sizeof *t); n -= k; } return n; }
void HttpKlient::Okno::dodaj(uint32_t ms) { if (n < LIMIT_NA_MINUTE) t[n++] = ms; }

void HttpKlient::start() { blokada = sr.wczytajBlokade(); blokadaOd = sr.ms(); }
bool HttpKlient::zatrzymany() {
  if (blokada) {                                  // cisza zapisana przed restartem: poczekaj na godzine, zeby wiedziec, czy minela
    uint32_t t = sr.sekundy();
    if (!t) { if (sr.ms() - blokadaOd < 60000) return true; blokada = 0; }
    else { if (blokada > t) { stopOd = sr.ms(); uint32_t s = blokada - t; stopNa = (s > (uint32_t)MAKS_CISZA_S ? MAKS_CISZA_S : s) * 1000; } blokada = 0; }
  }
  if (stopNa && sr.ms() - stopOd >= stopNa) { stopNa = 0; sr.log("SPOTIFY;koniec ciszy po 429"); }
  return stopNa != 0;
}
uint32_t HttpKlient::stopSekund() { return zatrzymany() && stopNa ? (stopNa - (sr.ms() - stopOd)) / 1000 + 1 : 0; }
void HttpKlient::stop(int32_t s) {
  s = (s < 0 ? DOMYSLNA_CISZA_S : s > MAKS_CISZA_S ? MAKS_CISZA_S : s) + 1; stopOd = sr.ms(); stopNa = s * 1000;
  if (s > 30 && sr.sekundy()) sr.zapiszBlokade(sr.sekundy() + s);
  char l[80]; snprintf(l, sizeof l, "SPOTIFY;429;cisza=%ld s", (long)s); sr.log(l);
}
void HttpKlient::rozlacz() { if (hostTeraz[0]) sr.zamknij(); hostTeraz[0] = 0; nb = pb = 0; }

int HttpKlient::wyslij(const Zapytanie &z, Odbior odbior, int *dl) {
  if (zatrzymany() && !z.pogoda) return S_STOP;       // pogoda ma wlasny serwer i wlasny limit
#if TEST_PROBA
  if (strcmp(z.metoda, "GET") && strcmp(z.host, "accounts.spotify.com")) { sr.log("SPOTIFY;ZABLOKOWANE, tylko odczyt"); return S_STOP; }
#endif
  Okno &o = z.okladka ? oOkl : z.pogoda ? oPog : oApi; int maks = z.pogoda ? LIMIT_POGODY : z.okladka ? LIMIT_OKLADEK : z.uzytkownik ? LIMIT_NA_MINUTE : LIMIT_ODPYTYWANIA, s = S_SIEC;
  uint32_t t0 = sr.ms();
  for (int proba = 0; proba < 2; proba++) {
    if (o.ile(sr.ms()) >= maks) { s = S_LIMIT; break; }
    bool stare = !strcmp(hostTeraz, z.host) && sr.otwarte();
    if (!stare) { rozlacz(); if (!sr.polacz(z.host)) { sr.zamknij(); break; } snprintf(hostTeraz, sizeof hostTeraz, "%s", z.host); }
    std::string g; g.reserve(300 + z.sciezka.size() + z.cialo.size() + (z.token ? strlen(z.token) : 0));
    g += z.metoda; g += ' '; g += z.sciezka; g += " HTTP/1.1\r\nHost: "; g += z.host; g += "\r\nUser-Agent: esp32-player\r\nAccept: */*\r\n";
    if (z.token) { g += "Authorization: Bearer "; g += z.token; g += "\r\n"; }
    if (z.typ) { g += "Content-Type: "; g += z.typ; g += "\r\n"; }
    if (strcmp(z.metoda, "GET")) { char c[40]; snprintf(c, sizeof c, "Content-Length: %u\r\n", (unsigned)z.cialo.size()); g += c; }
    g += "\r\n"; g += z.cialo;
    o.dodaj(sr.ms()); licznik++; nb = pb = 0; cokolwiek = false; start0 = sr.ms(); zamknijPo = false;
    s = sr.pisz(g.data(), g.size()) == (int)g.size() ? odbierz(z, odbior, dl) : S_SIEC;
    if (s < 0 || zamknijPo) rozlacz();
    if (s == S_SIEC && stare && !cokolwiek && z.powtarzalne) continue;      // serwer zamknal stare polaczenie: raz sprobuj na nowym
    break;
  }
  char l[140]; snprintf(l, sizeof l, "SPOTIFY;%s;%s;%d;ms=%lu;w minucie=%d;razem=%lu", z.metoda, z.nazwa, s, (unsigned long)(sr.ms() - t0), oApi.ile(sr.ms()), (unsigned long)licznik); sr.log(l);
  return s;
}
int HttpKlient::bajt() {
  if (pb < nb) return (uint8_t)b[pb++];
  if (sr.ms() - start0 > CALOSC_MS) return -1;
  nb = sr.czytaj(b, sizeof b, CZYTANIE_MS); pb = 0; if (nb <= 0) { nb = 0; return -1; }
  cokolwiek = true; return (uint8_t)b[pb++];
}
bool HttpKlient::linia(char *l, size_t n) { size_t k = 0; for (;;) { int c = bajt(); if (c < 0) return false; if (c == '\n') break; if (c != '\r' && k + 1 < n) l[k++] = c; } l[k] = 0; return true; }

int HttpKlient::odbierz(const Zapytanie &z, Odbior &odbior, int *dl) {
  char l[200]; int status; long dlugosc = -1; bool kawalki = false; int32_t cisza = -1;
  do {
    if (!linia(l, sizeof l) || strncmp(l, "HTTP/1.", 7) || strlen(l) < 12) return S_SIEC;
    status = atoi(l + 9); if (l[7] == '0') zamknijPo = true;
    for (;;) {
      if (!linia(l, sizeof l)) return S_SIEC;
      if (!l[0]) break;
      char *w = strchr(l, ':'); if (!w) continue;
      *w++ = 0; while (*w == ' ') w++;
      if (!strcasecmp(l, "content-length")) dlugosc = atol(w);
      else if (!strcasecmp(l, "transfer-encoding")) kawalki = strcasestr(w, "chunked");
      else if (!strcasecmp(l, "connection")) { if (!strcasecmp(w, "close")) zamknijPo = true; }
      else if (!strcasecmp(l, "retry-after")) { char *k; long v = strtol(w, &k, 10); if (k != w && !*k && v >= 0) cisza = v > MAKS_CISZA_S ? MAKS_CISZA_S : v; }
    }
  } while (status >= 100 && status < 200);
  if (status == 429) { if (!z.pogoda) stop(cisza); zamknijPo = true; return status; }        // reszta odpowiedzi niepotrzebna
  if (status == 204 || status == 304) return status;
  if (dl) *dl = dlugosc;
  auto przekaz = [&](long ile) {                                 // ile < 0: do konca polaczenia
    while (ile) {
      if (pb >= nb) { int c = bajt(); if (c < 0) return ile < 0 && sr.ms() - start0 <= CALOSC_MS; pb--; }
      int k = nb - pb; if (ile > 0 && k > ile) k = ile;
      odbior(b + pb, k); pb += k; if (ile > 0) ile -= k;
    }
    return true;
  };
  if (kawalki) for (;;) {
    if (!linia(l, sizeof l)) return S_SIEC;
    char *k; long n = strtol(l, &k, 16); if (k == l || n < 0) return S_SIEC;
    if (!n) { do if (!linia(l, sizeof l)) return S_SIEC; while (l[0]); break; }
    if (!przekaz(n) || !linia(l, sizeof l)) return S_SIEC;
  } else { if (dlugosc < 0) zamknijPo = true; if (dlugosc && !przekaz(dlugosc)) return S_SIEC; }
  return status;
}
