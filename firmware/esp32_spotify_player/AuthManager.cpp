#include "AuthManager.h"
#include <ctype.h>
#include <memory>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "JsonStrumien.h"
static void koduj(std::string &g, const char *t) { static const char *H = "0123456789ABCDEF"; for (; *t; t++) { uint8_t c = *t; if (isalnum(c) || strchr("-_.~", c)) g += (char)c; else { g += '%'; g += H[c >> 4]; g += H[c & 15]; } } }

void AuthManager::start() { wazny = false; refresh[0] = kod[0] = 0; if (!sr.wczytajToken(refresh, sizeof refresh)) refresh[0] = 0; sr.wczytajClientId(clientId, sizeof clientId); }
AuthManager::Wynik AuthManager::odswiez() {
  if (!refresh[0]) return BRAK;
  Zapytanie z; z.nazwa = "token"; z.metoda = "POST"; z.host = "accounts.spotify.com"; z.sciezka = "/api/token"; z.typ = "application/x-www-form-urlencoded"; z.uzytkownik = true; z.powtarzalne = false;
  z.cialo.reserve(strlen(refresh) + 140); z.cialo = "grant_type=refresh_token&client_id="; koduj(z.cialo, clientId); z.cialo += "&refresh_token="; koduj(z.cialo, refresh);
  std::unique_ptr<char[]> n(new char[3 * 1024]); char *bufor = n.get(), *nowyD = bufor + 1024, *nowyR = bufor + 2048; nowyD[0] = nowyR[0] = 0; char blad[24] = ""; long sek = 3600; bool uciete = false;
  JsonStrumien *pj; JsonStrumien j(bufor, 1024, [&](const char *s, J t, const char *w) {
    if (t == J::LICZBA && !strcmp(s, "expires_in")) sek = atol(w);
    if (t != J::TEKST) return;
    if (!strcmp(s, "access_token")) { strcpy(nowyD, w); uciete |= pj->uciete; } else if (!strcmp(s, "refresh_token")) { strcpy(nowyR, w); uciete |= pj->uciete; } else if (!strcmp(s, "error")) snprintf(blad, sizeof blad, "%s", w);
  }); pj = &j;
  bool dobry = true; int st = ostatniStatus = http.wyslij(z, [&](const char *d, size_t k) { dobry = dobry && j.karm(d, k); });
  if (st >= 400 && st < 500 && st != 429 && st != 408) { snprintf(kod, sizeof kod, "%s", blad[0] ? blad : "token"); wazny = false; return ODRZUCONY; }
  if (st == 200 && (!dobry || !j.kompletny() || !nowyD[0] || uciete)) st = ostatniStatus = S_JSON;
  if (st != 200) return PONOW;
  if (nowyR[0] && strcmp(nowyR, refresh)) {      // najpierw zapis nowego refresh tokena, dopiero potem uzywanie nowego dostepu
    strcpy(refresh, nowyR); bool z1 = sr.zapiszToken(refresh) || sr.zapiszToken(refresh); sr.log(z1 ? "SPOTIFY;nowy refresh token zapisany" : "SPOTIFY;BLAD zapisu refresh tokena");
  }
  strcpy(dostep, nowyD); if (sek < 120) sek = 120;
  doKiedy = sr.ms() + (sek - (sek > 600 ? 300 : 30)) * 1000; wazny = true; kod[0] = 0; return OK;
}
