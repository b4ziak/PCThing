// Logowanie PKCE: z refresh tokena robi krotki access token. Bez Client Secret. Tokenow nigdzie nie wypisuje.
#pragma once
#include "HttpKlient.h"
class AuthManager {
public:
  enum Wynik : uint8_t { OK, BRAK, ODRZUCONY, PONOW };          // ODRZUCONY: potrzebny nowy token od uzytkownika
  AuthManager(Srodowisko &s, HttpKlient &h) : sr(s), http(h) {}
  void start(); void niewazny() { wazny = false; }
  bool jestRefresh() const { return refresh[0]; }
  bool gotowy() { return wazny && (int32_t)(doKiedy - sr.ms()) > 0; }
  Wynik odswiez(); const char *access() const { return dostep; }
  int ostatniStatus = 0; char kod[24] = "";
private:
  Srodowisko &sr; HttpKlient &http; bool wazny = false; uint32_t doKiedy = 0; char refresh[1024] = "", dostep[1024] = "", clientId[48] = "";
};
