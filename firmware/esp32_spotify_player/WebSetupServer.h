// Wi-Fi i strona konfiguracji w telefonie (WiFiManager). Nie wypisuje nazw sieci ani hasel.
#pragma once
#include "Platforma.h"
class WebSetupServer {
public:
  void start();
  void tick();
  StanWifi stan() const { return s; }
  const char *haslo() const { return hasloAp; }
  // Strona do wklejenia tokena i wyboru miejsca pogody: dziala tylko, gdy ekran jej potrzebuje, i wymaga kodu z ekranu.
  void setupOtworz(class StorageManager &p); void setupZamknij(); StanSetup setupStan() const { return su; }
  const char *setupKod() const { return kod; } const char *adres() const { return ip; }
  bool odbierzNowyToken() { bool t = tokenZapisany; tokenZapisany = false; return t; }      // true raz po zapisie
  bool odbierzNoweMiejsce() { bool t = noweMiejsce; noweMiejsce = false; return t; }
  void konfiguruj(); void anuluj(); void ponow();
private:
  StanWifi s = StanWifi::LACZENIE;
  uint32_t od = 0, limit = 0, proba = 0;
  bool czas = false;
  char hasloAp[9] = "", kod[7] = "", ip[16] = "";
  StanSetup su = StanSetup::ZAMKNIETY; uint32_t suOd = 0, suZapis = 0; int zleKody = 0; bool tokenZapisany = false, zapisTokena = false, noweMiejsce = false; class WebServer *www = nullptr; class StorageManager *pam = nullptr;
  void strona(int status, const char *info, bool formularz); void zapis(); void zapisMiejsca(); bool zlyKod();
};
