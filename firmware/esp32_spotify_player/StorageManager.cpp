#include "StorageManager.h"
#include <Preferences.h>
static const char *NVS = "spotify";
#include "AppConfig.h"
#include "TabelaUstawien.h"
#if ZRODLO_TESTOWE || TEST_SERWER        // zmyslone dane trzymane osobno, zeby nie zmieszaly sie z prawdziwymi
static const char *K_ALBUMY = "albumy_test", *K_TOKEN = "refresh_test", *K_CLIENT = "client_test", *K_BLOK = "cisza_test", *K_MIEJSCE = "miejsce_test", *K_WIDOK = "widok_test", *K_GALKA = "galka_zb_test", *K_JASNOSC = "jasnosc_test", *PRZED = "t_";
#else
static const char *K_ALBUMY = "albumy", *K_TOKEN = "sp_refresh", *K_CLIENT = "sp_client", *K_BLOK = "sp_cisza", *K_MIEJSCE = "miejsce", *K_WIDOK = "widok", *K_GALKA = "galka_zb", *K_JASNOSC = "jasnosc", *PRZED = "";      // "widok" ma od poczatku 0 i 1, takie same jak numery w tabeli WIDOKI
#endif
static bool czytajT(const char *k, char *t, size_t n) { t[0] = 0; Preferences p; if (!p.begin(NVS, true)) return false; bool ok = p.isKey(k) && p.getString(k, t, n) > 0; p.end(); return ok && t[0]; }
static bool zapiszT(const char *k, const char *t) { Preferences p; if (!p.begin(NVS, false)) return false; bool ok = p.putString(k, t) == strlen(t); p.end(); return ok; }
bool StorageManager::wczytajToken(char *t, size_t n) { return czytajT(K_TOKEN, t, n); }
bool StorageManager::zapiszToken(const char *t) { return zapiszT(K_TOKEN, t); }
void StorageManager::wczytajClientId(char *t, size_t n) { if (!czytajT(K_CLIENT, t, n)) kopiuj(t, n, CLIENT_ID); }
bool StorageManager::zapiszClientId(const char *t) { return zapiszT(K_CLIENT, t); }
void StorageManager::wczytajMiejsce(Miejsce &m) {
  KOPIUJ(m.nazwa, MIEJSCE_NAZWA); m.szer = MIEJSCE_SZER; m.dl = MIEJSCE_DL; Preferences p; if (!p.begin(NVS, true)) return;
  Miejsce n; if (p.isKey(K_MIEJSCE) && p.getBytes(K_MIEJSCE, &n, sizeof n) == sizeof n) { m = n; m.nazwa[sizeof m.nazwa - 1] = 0; } p.end();
}
bool StorageManager::zapiszMiejsce(const Miejsce &m) { Preferences p; if (!p.begin(NVS, false)) return false; bool ok = p.putBytes(K_MIEJSCE, &m, sizeof m) == sizeof m; p.end(); return ok; }
uint32_t StorageManager::wczytajBlokade() { Preferences p; if (!p.begin(NVS, true)) return 0; uint32_t v = p.getUInt(K_BLOK, 0); p.end(); return v; }
void StorageManager::zapiszBlokade(uint32_t v) { Preferences p; if (!p.begin(NVS, false)) return; p.putUInt(K_BLOK, v); p.end(); }

void StorageManager::wczytaj(Ustawienia &u) {
  Preferences p; if (!p.begin(NVS, true)) return; u.jasnosc = p.getUChar(K_JASNOSC, u.jasnosc); u.widok = p.getUChar(K_WIDOK, u.widok);
  char k[16]; for (int i = 0; i < ileUstawien(); i++) { auto &w = ustawienieNr(i); snprintf(k, sizeof k, "%s%s", PRZED, w.klucz); if (p.isKey(k)) w.ustaw(u, p.getUChar(k, w.daj(u)) != 0); }      // brak zapisu: zostaje wartosc domyslna
  u.galkaZboczy = p.getUChar(K_GALKA, u.galkaZboczy) == 2 ? 2 : 4; p.end();
}
void StorageManager::zapisz(const Ustawienia &u) {
  Preferences p; p.begin(NVS, false);
  if (p.getUChar(K_JASNOSC, 0) != u.jasnosc) p.putUChar(K_JASNOSC, u.jasnosc);
  if (p.getUChar(K_WIDOK, 255) != u.widok) p.putUChar(K_WIDOK, u.widok);
  if (p.getUChar(K_GALKA, 4) != u.galkaZboczy) p.putUChar(K_GALKA, u.galkaZboczy);
  char k[16]; for (int i = 0; i < ileUstawien(); i++) { auto &w = ustawienieNr(i); snprintf(k, sizeof k, "%s%s", PRZED, w.klucz); if (p.getUChar(k, 255) != w.daj(u)) p.putUChar(k, w.daj(u)); }
  p.end();
}
int StorageManager::wczytajAlbumy(AlbumSummary *a, int maks) {
  Preferences p; if (!p.begin(NVS, true)) return 0;
  size_t n = p.getBytesLength(K_ALBUMY); int ile = 0;
  if (n && n % sizeof(AlbumSummary) == 0 && n <= maks * sizeof(AlbumSummary) && p.getBytes(K_ALBUMY, a, n) == n) ile = n / sizeof(AlbumSummary);
  p.end(); return ile;
}
void StorageManager::zapiszAlbumy(const AlbumSummary *a, int ile) { Preferences p; p.begin(NVS, false); p.putBytes(K_ALBUMY, a, ile * sizeof *a); p.end(); }
static bool dotykZ(const char *przestrzen, float *w) {
  Preferences p; if (!p.begin(przestrzen, true)) return false;
  bool ok = p.getBytesLength("dotyk6") == 24 && p.getBytes("dotyk6", w, 24) == 24; p.end(); return ok;
}
bool StorageManager::wczytajDotyk(float w[6]) { return dotykZ(NVS, w) || dotykZ("testy", w); }
void StorageManager::zapiszDotyk(const float w[6]) { Preferences p; p.begin(NVS, false); p.putBytes("dotyk6", w, 24); p.end(); }
