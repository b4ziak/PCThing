#include "SpotifyClient.h"
#include "OkladkaJpg.h"
#include <stdio.h>
#include <stdlib.h>
static const uint32_t MAKS_OKLADKA = 60 * 1024;
static bool r(const char *a, const char *b) { return !strcmp(a, b); }
static void dolacz(char *cel, size_t n, const char *t) { size_t k = strlen(cel); if (k && k + 3 < n) { strcpy(cel + k, ", "); k += 2; } if (k < n - 1) kopiuj(cel + k, n - k, t); while (*cel) { size_t d = strlen(cel); uint8_t c = cel[d - 1]; if (c < 0x80) break; size_t p = d - 1; while (p && ((uint8_t)cel[p] & 0xC0) == 0x80) p--; uint8_t g = cel[p]; size_t trzeba = g >= 0xF0 ? 4 : g >= 0xE0 ? 3 : 2; if (d - p >= trzeba) break; cel[p] = 0; } }
static void tekst(char *cel, size_t n, const char *t) { cel[0] = 0; dolacz(cel, n, t); }
#define TEKST(cel, z) tekst(cel, sizeof(cel), z)

// Wybiera z images[] obrazek okolo 300 px i okolo 64 px.
struct Obrazki {
  char url[84] = ""; long h = 0; long rD = 1000000, rM = 1000000;
  void pole(const char *p, J t, const char *w) { if (r(p, "url") && t == J::TEKST) { if (strlen(w) < sizeof url) strcpy(url, w); else url[0] = 0; } else if (r(p, "height") && t == J::LICZBA) h = atol(w); }
  void koniec(char *duza, char *mala) {
    if (url[0]) { long d = h ? labs(h - 300) : 5000, m = h ? (h < 60 ? 2000 : h - 60) : 5000; if (d < rD) { rD = d; strcpy(duza, url); } if (m < rM) { rM = m; strcpy(mala, url); } }
    url[0] = 0; h = 0;
  }
};
static bool pod(const char *s, const char *poczatek, const char *&reszta) { size_t n = strlen(poczatek); if (strncmp(s, poczatek, n)) return false; reszta = s + n; return true; }

int SpotifyClient::api(Zapytanie &z, JsonStrumien::Odbiorca f) {
  z.host = "api.spotify.com";
  for (int proba = 0;; proba++) {
    if (!auth.gotowy()) { auto w = auth.odswiez(); if (w != AuthManager::OK) return w == AuthManager::PONOW ? auth.ostatniStatus : 401; }
    z.token = auth.access(); powod[0] = 0; char mes[64] = ""; bool dobry = true, dane = false;
    JsonStrumien j(b, sizeof b, [&](const char *s, J t, const char *w) { if (t == J::TEKST) { if (r(s, "error.reason")) KOPIUJ(powod, w); else if (r(s, "error.message")) KOPIUJ(mes, w); } if (f) f(s, t, w); });
    int s = http.wyslij(z, [&](const char *d, size_t k) { dane = true; dobry = dobry && j.karm(d, k); });
    if (!powod[0] || r(powod, "UNKNOWN")) KOPIUJ(powod, mes);
    if (s == 401) { auth.niewazny(); if (!proba) continue; }
    if (s == 200 && f && (!dobry || !dane || !j.kompletny())) return S_JSON;
    return s;
  }
}
int SpotifyClient::stan(PlayerState &s) {
  memset(&s, 0, sizeof s); bool itemPusty = false, lokalny = false; char typ[16] = "", powt[12] = "", show[64] = ""; s.glosnosc = -1; s.wolnoGlosnosc = true; bool zakaz[7] = {}; Obrazki o;
  static const char *const Z[7] = {"skipping_prev", "skipping_next", "seeking", "toggling_repeat_context", "toggling_repeat_track", "pausing", "resuming"};
  Zapytanie z; z.nazwa = "stan"; z.metoda = "GET"; z.sciezka = "/v1/me/player?market=PL&additional_types=episode";
  int st = api(z, [&](const char *p, J t, const char *w) {
    const char *x;
    if (pod(p, "item.album.images[]", x) || pod(p, "item.images[]", x) || pod(p, "item.show.images[]", x)) {
      if (p[5] == 's' && s.album.okladka[0] && !o.url[0] && t == J::KONIEC_OBIEKTU) return;
      if (t == J::KONIEC_OBIEKTU) o.koniec(s.album.okladka, s.album.okladkaMala); else if (*x == '.') o.pole(x + 1, t, w);
      return;
    }
    if (pod(p, "actions.disallows.", x)) { for (int i = 0; i < 7; i++) if (r(x, Z[i])) zakaz[i] = t == J::PRAWDA; return; }
    if (pod(p, "device.", x)) {
      if (r(x, "id") || (r(x, "name") && !s.urzadzenie)) { uint32_t h = 2166136261u; if (t == J::TEKST) { for (const char *c = w; *c; c++) h = (h ^ (uint8_t)*c) * 16777619u; s.urzadzenie = h ? h : 1; } }
      else if (r(x, "volume_percent") && t == J::LICZBA) { int v = atoi(w); s.glosnosc = v < 0 ? 0 : v > 100 ? 100 : v; }
      else if (r(x, "supports_volume") && t == J::FALSZ) s.wolnoGlosnosc = false;
      return;
    }
    if (r(p, "is_playing")) s.gra = t == J::PRAWDA;
    else if (r(p, "progress_ms") && t == J::LICZBA) s.postepMs = strtoul(w, nullptr, 10);
    else if (r(p, "item") && t == J::PUSTE) itemPusty = true;
    else if (r(p, "item.duration_ms") && t == J::LICZBA) s.dlugoscMs = strtoul(w, nullptr, 10);
    else if (r(p, "item.is_local")) lokalny = t == J::PRAWDA;
    else if (t != J::TEKST) return;
    else if (r(p, "currently_playing_type")) KOPIUJ(typ, w);
    else if (r(p, "repeat_state")) KOPIUJ(powt, w);
    else if (r(p, "item.id")) KOPIUJ(s.utworId, w);
    else if (r(p, "item.name")) TEKST(s.tytul, w);
    else if (r(p, "item.artists[].name")) dolacz(s.wykonawca, sizeof s.wykonawca, w);
    else if (r(p, "item.show.name")) TEKST(show, w);
    else if (r(p, "item.album.id")) KOPIUJ(s.album.id, w);
    else if (r(p, "item.album.name")) TEKST(s.album.tytul, w);
    else if (r(p, "item.album.artists[].name")) dolacz(s.album.wykonawca, sizeof s.album.wykonawca, w);
  });
  if (st != 200) return st;
  s.powtarzanie = r(powt, "track") ? Powtarzanie::UTWOR : r(powt, "context") ? Powtarzanie::ALBUM : Powtarzanie::WYLACZONE;
  s.jestUtwor = s.tytul[0]; bool utwor = r(typ, "track") || (!typ[0] && s.album.id[0]);
  if (!utwor) { s.podcast = true; s.album.id[0] = 0; if (show[0]) KOPIUJ(s.wykonawca, show); }
  if (r(typ, "ad")) { s.jestUtwor = true; KOPIUJ(s.tytul, "Reklama"); KOPIUJ(s.wykonawca, "Spotify"); KOPIUJ(s.utworId, "reklama"); s.dlugoscMs = 0; }
  else if (itemPusty || !s.jestUtwor) s.jestUtwor = false;
  if (lokalny || !s.utworId[0]) { if (s.jestUtwor && !s.utworId[0]) kopiuj(s.utworId, sizeof s.utworId, s.tytul); s.album.id[0] = 0; }
  if (!s.wykonawca[0] && s.album.wykonawca[0]) KOPIUJ(s.wykonawca, s.album.wykonawca);
  s.wolnoPrev = !zakaz[0] || !zakaz[2]; s.wolnoNext = !zakaz[1]; s.wolnoPowtarzac = !(zakaz[3] && zakaz[4]) && utwor; s.wolnoPolubic = utwor && !lokalny && s.jestUtwor && s.utworId[0];
  return st;
}
int SpotifyClient::urzadzenia(DeviceInfo *d, int maks, int &ile) {
  ile = 0; DeviceInfo n{}; bool ogr = false; Zapytanie z; z.nazwa = "urzadzenia"; z.metoda = "GET"; z.sciezka = "/v1/me/player/devices"; z.uzytkownik = true;
  return api(z, [&](const char *p, J t, const char *w) {
    if (r(p, "devices[]") && t == J::KONIEC_OBIEKTU) { if (!ogr && n.id[0] && ile < maks) d[ile++] = n; n = {}; ogr = false; }
    else if (r(p, "devices[].id") && t == J::TEKST) KOPIUJ(n.id, w);
    else if (r(p, "devices[].name") && t == J::TEKST) TEKST(n.nazwa, w);
    else if (r(p, "devices[].is_active")) n.aktywne = t == J::PRAWDA;
    else if (r(p, "devices[].is_restricted")) ogr = t == J::PRAWDA;
    else if (r(p, "devices[].type") && t == J::TEKST) n.typ = r(w, "Computer") ? TypUrzadzenia::KOMPUTER : r(w, "Smartphone") || r(w, "Tablet") ? TypUrzadzenia::TELEFON : TypUrzadzenia::GLOSNIK;
  });
}
static uint32_t czasIso(const char *t) {
  int R, M, D, g, m, s; if (sscanf(t, "%d-%d-%dT%d:%d:%d", &R, &M, &D, &g, &m, &s) != 6) return 0;
  if (M <= 2) { R--; M += 12; } long dni = 365L * R + R / 4 - R / 100 + R / 400 + (153 * (M - 3) + 2) / 5 + D - 719469; return dni * 86400 + g * 3600 + m * 60 + s;
}
int SpotifyClient::ostatnie(AlbumSummary *a, int maks, int &ile) {
  ile = 0; static AlbumSummary n; n = {}; Obrazki o; Zapytanie z; z.nazwa = "ostatnie"; z.metoda = "GET"; z.sciezka = "/v1/me/player/recently-played?limit=50"; z.uzytkownik = true;
  return api(z, [&](const char *p, J t, const char *w) {
    const char *x;
    if (pod(p, "items[].track.album.images[]", x)) { if (t == J::KONIEC_OBIEKTU) o.koniec(n.okladka, n.okladkaMala); else if (*x == '.') o.pole(x + 1, t, w); return; }
    if (r(p, "items[]") && t == J::KONIEC_OBIEKTU) {
      bool jest = !n.id[0]; for (int i = 0; i < ile && !jest; i++) jest = r(a[i].id, n.id);
      if (!jest && ile < maks) a[ile++] = n;
      n = {}; o = Obrazki(); return;
    }
    if (t != J::TEKST) return;
    if (r(p, "items[].played_at")) n.grany = czasIso(w);
    else if (r(p, "items[].track.album.id")) KOPIUJ(n.id, w);
    else if (r(p, "items[].track.album.name")) TEKST(n.tytul, w);
    else if (r(p, "items[].track.album.artists[].name")) dolacz(n.wykonawca, sizeof n.wykonawca, w);
  });
}
int SpotifyClient::utwory(const char *album, TrackSummary *t0, int maks, int od, int &ile, int &razem) {
  ile = razem = 0; TrackSummary n{}; char q[120]; snprintf(q, sizeof q, "/v1/albums/%s/tracks?market=PL&limit=%d&offset=%d", album, maks < 50 ? maks : 50, od);
  Zapytanie z; z.nazwa = "utwory"; z.metoda = "GET"; z.sciezka = q; z.uzytkownik = true;
  return api(z, [&](const char *p, J t, const char *w) {
    if (r(p, "items[]") && t == J::KONIEC_OBIEKTU) { if (n.id[0] && ile < maks) t0[ile++] = n; n = {}; }
    else if (r(p, "items[].id") && t == J::TEKST) KOPIUJ(n.id, w);
    else if (r(p, "items[].name") && t == J::TEKST) TEKST(n.tytul, w);
    else if (r(p, "items[].duration_ms") && t == J::LICZBA) n.dlugoscMs = strtoul(w, nullptr, 10);
    else if (r(p, "total") && t == J::LICZBA) razem = atoi(w);
  });
}
int SpotifyClient::polubiony(const char *u, bool &tak) {
  Zapytanie z; z.nazwa = "czy polubiony"; z.metoda = "GET"; z.sciezka = std::string("/v1/me/library/contains?uris=spotify%3Atrack%3A") + u;
  return api(z, [&](const char *p, J t, const char *) { if (r(p, "[]")) tak = t == J::PRAWDA; });
}
int SpotifyClient::polecenie(const char *n, const char *m, const std::string &s, const std::string &c, bool p) {
  Zapytanie z; z.nazwa = n; z.metoda = m; z.sciezka = s; z.cialo = c; z.uzytkownik = true; z.powtarzalne = p; if (!c.empty()) z.typ = "application/json"; return api(z, nullptr);
}
int SpotifyClient::okladka(const char *url, bool duza, Obraz &o) {
  obrazZwolnij(o); uint32_t n = 0; const char *h = url + 8, *s; if (strncmp(url, "https://", 8) || !(s = strchr(h, '/'))) return 400;
  std::string host(h, s - h); auto konczy = [&](const char *k) { size_t d = strlen(k); return host.size() > d && !host.compare(host.size() - d, d, k); };
  if (!konczy(".scdn.co") && !konczy(".spotifycdn.com")) return 400;                 // okladki tylko z serwerow Spotify
  Zapytanie z; z.nazwa = "okladka"; z.metoda = "GET"; z.host = host.c_str(); z.sciezka = s; z.okladka = true; int dl = -1; bool zle = false;
  int st = http.wyslij(z, [&](const char *d, size_t k) {
    if (!o.jest() && !zle) zle = dl <= 0 || (uint32_t)dl > MAKS_OKLADKA || !obrazRezerwuj(o, dl, duza);
    if (!zle && n + k <= (uint32_t)dl) { obrazZapisz(o, n, d, k); n += k; }
  }, &dl);
  if (st != 200 || zle || n != (uint32_t)dl) { obrazZwolnij(o); if (st == 200) { char l[60]; snprintf(l, sizeof l, "OKLADKA;pominieta;bajtow=%d", dl); http.log(l); } return st == 200 ? 413 : st; }
  return st;
}
