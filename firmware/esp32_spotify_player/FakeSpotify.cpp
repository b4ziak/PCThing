// DANE ZMYSLONE. Tytuly, wykonawcy i okladki sa wymyslone, okladki rysuje wzor matematyczny.
#include <LovyanGFX.hpp>
#include <math.h>
#include <stdio.h>
#include "FakeSpotify.h"

struct AlbumF { const char *id, *tytul, *wykonawca; uint32_t kolor, drugi; const char *utwory[13]; };
static const AlbumF A[] = {
  {"alb0", "Zażółć gęślą jaźń", "Żółte Łódki", 0x2E8B6F, 0xF2C14E, {"Pierwszy śnieg nad Wisłą", "Łódką przez mgłę", "Bardzo długi tytuł piosenki, który na pewno nie zmieści się w jednej linii", "Świt", "Ćma", "Nocny tramwaj numer dziewięć", "Źródło", "Pożegnanie lata"}},
  {"alb1", "Neonowe popołudnie", "Kasety z Osiedla", 0xB8336A, 0x4D96FF, {"Winda", "Automat z lemoniadą", "Rolki", "Blok 7", "Sygnał", "Dach"}},
  {"alb2", "Atlas chmur domowych", "Trio Parapet", 0x4467A8, 0xE8E3D3, {"Cumulus", "Czajnik", "Firanka", "Przeciąg", "Paproć", "Okno na wschód", "Kaloryfer", "Kurz w słońcu", "Drzemka", "Herbata stygnie", "Koc", "Cirrus"}},
  {"alb3", "Mapy", "Północny Peron", 0xC2572B, 0xFFE0B5, {"Legenda", "Skala", "Poziomice", "Azymut"}},
  {"alb4", "Album o wyjątkowo długiej nazwie na listę", "Orkiestra Bardzo Kameralna z Dopiskiem", 0x6B4FA0, 0x06D6A0, {"Uwertura", "Interludium", "Finał"}},
  {"alb5", "Szum", "Analogowy Las", 0x3F7D3A, 0xC9E265, {"Mech", "Kora", "Dzięcioł", "Strumień", "Polana"}},
  {"alb6", "Zimowe światła", "Latarnia", 0x2A6F97, 0xFFD166, {"Szron", "Szalik", "Grudzień", "Lód"}},
};
static const int ILE = sizeof(A) / sizeof(A[0]);
static const DeviceInfo U[] = {{"dev0", "Komputer w pokoju", TypUrzadzenia::KOMPUTER, false}, {"dev1", "Telefon", TypUrzadzenia::TELEFON, false}, {"dev2", "Głośnik w kuchni", TypUrzadzenia::GLOSNIK, false}};

static int liczUtwory(int a) { int n = 0; while (n < 13 && A[a].utwory[n]) n++; return n; }
static uint32_t dlugosc(int a, int n) { return (125 + (a * 37 + n * 53) % 150) * 1000; }
static int nrAlbumu(const char *id) { for (int i = 0; i < ILE; i++) if (!strcmp(A[i].id, id)) return i; return -1; }
static void wypelnij(AlbumSummary &c, int i) { KOPIUJ(c.id, A[i].id); KOPIUJ(c.tytul, A[i].tytul); KOPIUJ(c.wykonawca, A[i].wykonawca); snprintf(c.okladka, sizeof c.okladka, "%d", i); KOPIUJ(c.okladkaMala, c.okladka); c.grany = 1797000000u - i * 5000; }

FakeSpotify::FakeSpotify() { s.powtarzanie = Powtarzanie::WYLACZONE; ustaw(0, 0); s.gra = true; s.urzadzenie = 1; s.glosnosc = 45; s.wolnoGlosnosc = true; }

void FakeSpotify::ustaw(int a, int n) {
  album = a; nr = n; s.jestUtwor = true; s.podcast = false;
  snprintf(s.utworId, sizeof s.utworId, "t%d_%d", a, n);
  KOPIUJ(s.tytul, A[a].utwory[n]); KOPIUJ(s.wykonawca, A[a].wykonawca); wypelnij(s.album, a);
  s.postepMs = 0; s.dlugoscMs = dlugosc(a, n); s.polubiony = (polubione >> ((a * 5 + n) % 32)) & 1;
  s.wolnoPrev = s.wolnoNext = s.wolnoPowtarzac = s.wolnoPolubic = true;
}
void FakeSpotify::testPodcast() {
  ustaw(3, 0); s.podcast = true; KOPIUJ(s.utworId, "pod0"); KOPIUJ(s.tytul, "Odcinek 12: Jak działa cisza"); KOPIUJ(s.wykonawca, "Podcast o niczym");
  s.dlugoscMs = 2712000; s.postepMs = 754000; s.polubiony = false; s.gra = true;
  s.wolnoPrev = s.wolnoNext = s.wolnoPowtarzac = s.wolnoPolubic = false;
}

void FakeSpotify::tick(uint32_t ms) {
  teraz = ms;
  if (grajOd && ms >= grajOd) { grajOd = 0; testGraj(true); }
  if (s.gra && aktywne >= 0) {
    s.postepMs += ms - ostatni;
    if (s.postepMs >= s.dlugoscMs) {
      if (s.powtarzanie == Powtarzanie::UTWOR || s.podcast) s.postepMs = 0;
      else if (nr + 1 < liczUtwory(album)) ustaw(album, nr + 1);
      else { ustaw(album, 0); if (s.powtarzanie == Powtarzanie::WYLACZONE) s.gra = false; }
    }
  }
  ostatni = ms;
  if (bladDrobny(b) && ms - bladOd > 5000) b = Blad::BRAK;       // samo przechodzi
  if (ponowOd && ms - ponowOd > 1000) { ponowOd = 0; if (b != Blad::BRAK_URZADZENIA) b = Blad::BRAK; }
}

void FakeSpotify::send(const SpotifyCommand &k) {
  switch (k.typ) {
    case CommandType::TOGGLE_PLAY_PAUSE: if (aktywne < 0) { b = Blad::BRAK_URZADZENIA; break; } s.gra = !s.gra; break;
    case CommandType::NEXT_TRACK: if (!s.podcast) { bool g = s.gra; ustaw(album, (nr + 1) % liczUtwory(album)); s.gra = g; } break;
    case CommandType::PREV_TRACK: if (!s.podcast) { bool g = s.gra; ustaw(album, nr ? nr - 1 : 0); s.gra = g; } break;
    case CommandType::SEEK_ZERO: s.postepMs = 0; break;
    case CommandType::SET_REPEAT: s.powtarzanie = (Powtarzanie)k.wartosc; break;
    case CommandType::SET_LIKED: { uint32_t m = 1u << ((album * 5 + nr) % 32); polubione = k.wartosc ? polubione | m : polubione & ~m; s.polubiony = k.wartosc; break; }
    case CommandType::PLAY_ALBUM:
    case CommandType::PLAY_ALBUM_TRACK: {
      int a = nrAlbumu(k.id), n = 0; if (a < 0) break;
      if (k.typ == CommandType::PLAY_ALBUM_TRACK) sscanf(k.id2, "t%*d_%d", &n);
      ustaw(a, n); if (aktywne < 0) b = Blad::BRAK_URZADZENIA; else s.gra = true; break;
    }
    case CommandType::FETCH_ALBUM_TRACKS: listaAlbum = nrAlbumu(k.id); listaOd = teraz + 400; break;   // udaje czas sieci
    case CommandType::SET_VOLUME: if (aktywne >= 0 && s.wolnoGlosnosc) { s.glosnosc = ostatniaGlosnosc = k.wartosc; ileGlosnosci++; } break;
    case CommandType::FETCH_RECENT: break;
    case CommandType::FETCH_DEVICES: urzadzeniaOd = teraz + 400; break;
    case CommandType::TRANSFER_DEVICE: for (int i = 0; i < 3; i++) if (!strcmp(U[i].id, k.id)) { aktywne = i; static const int8_t G[3] = {45, 70, 30}; s.urzadzenie = i + 1; s.glosnosc = G[i]; s.wolnoGlosnosc = i != 1; } if (b == Blad::BRAK_URZADZENIA) b = Blad::BRAK; break;
    case CommandType::RETRY: ponowOd = teraz ? teraz : 1; break;
  }
}
int FakeSpotify::ostatnieAlbumy(AlbumSummary *c, int m) { int n = 0; for (int i = 0; i < ILE - 1 && n < m; i++) wypelnij(c[n++], i); return n; }
bool FakeSpotify::utworyGotowe(const char *id) const { return listaAlbum >= 0 && !strcmp(A[listaAlbum].id, id) && teraz >= listaOd; }
int FakeSpotify::ileUtworow() const { return listaAlbum < 0 ? 0 : liczUtwory(listaAlbum); }
bool FakeSpotify::utwor(int n, TrackSummary &c) const {
  if (n < 0 || n >= ileUtworow()) return false;
  snprintf(c.id, sizeof c.id, "t%d_%d", listaAlbum, n); KOPIUJ(c.tytul, A[listaAlbum].utwory[n]); c.dlugoscMs = dlugosc(listaAlbum, n); return true;
}
int FakeSpotify::urzadzenia(DeviceInfo *c, int m) const { int n = 0; for (; n < 3 && n < m; n++) { c[n] = U[n]; c[n].aktywne = n == aktywne; } return n; }

uint32_t FakeSpotify::kolorOkladki(const char *o) { int i = 0; sscanf(o, "%d", &i); return A[i % ILE].kolor; }
void FakeSpotify::rysujOkladke(lgfx::LovyanGFX &g, int x0, int y0, int bok, const char *o) {
  int i = 0; sscanf(o, "%d", &i); i %= ILE; uint16_t w[200]; if (bok > 200) bok = 200;
  auto kan = [](uint32_t c, int s) { return (float)((c >> s) & 255); };
  g.startWrite();
  for (int y = 0; y < bok; y++) {
    for (int x = 0; x < bok; x++) {
      float u = (float)x / bok, v = (float)y / bok, t = v * 0.35f, dx = u - 0.5f, dy = v - 0.55f;
      if (i % 3 == 0) { float r = sqrtf(dx * dx + dy * dy); if (r < 0.32f) t = 1 - r; else if (fmodf(r * 9, 1) < 0.3f) t += 0.3f; }
      else if (i % 3 == 1) { if (v > 0.55f + 0.13f * sinf(u * 7 + i)) t = 0.9f; else if (v > 0.38f + 0.1f * sinf(u * 9 + 2)) t = 0.5f; }
      else { if (fabsf(dx) + fabsf(dy) < 0.3f) t = 1; else if (((int)(u * 6) + (int)(v * 6)) & 1) t += 0.18f; }
      if (t > 1) t = 1;
      uint32_t a = A[i].kolor, b2 = A[i].drugi;
      int R = kan(a, 16) + (kan(b2, 16) - kan(a, 16)) * t, G = kan(a, 8) + (kan(b2, 8) - kan(a, 8)) * t, B = kan(a, 0) + (kan(b2, 0) - kan(a, 0)) * t;
      w[x] = ((R & 0xF8) << 8) | ((G & 0xFC) << 3) | (B >> 3);
    }
    g.pushImage(x0, y0 + y, bok, 1, (const lgfx::rgb565_t *)w);
  }
  g.endWrite();
}

static const struct { const char *n; Pogoda p; } POGODY[] = {{"brak", {}}, {"bezchmurnie", {0, 3, 0, 5}}, {"trochę chmur", {2, 7, 45, 12}}, {"pochmurno", {3, 4, 100, 10}}, {"mgła", {45, 1, 60, 2}}, {"mżawka", {53, 6, 90, 6}}, {"słaby deszcz", {61, 8, 95, 10}}, {"ulewa", {65, 9, 100, 25}}, {"śnieg", {73, -2, 100, 8}}, {"burza", {95, 17, 100, 20}}};
const char *FakeSpotify::nazwaPogody(int i) { return POGODY[i].n; }
bool FakeSpotify::pogoda(Pogoda &p) const { p = POGODY[nrPogody].p; return nrPogody > 0; }
