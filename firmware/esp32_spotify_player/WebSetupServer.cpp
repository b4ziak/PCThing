#include "WebSetupServer.h"
#include <WiFi.h>
#include <WiFiManager.h>
#include <ESPmDNS.h>
#include <WebServer.h>
#include "AppConfig.h"
#include "StorageManager.h"
static WiFiManager wm;

void WebSetupServer::start() {
  WiFi.mode(WIFI_STA);
  wm.setDebugOutput(false);                       // inaczej biblioteka wypisuje nazwy sieci na port
  wm.setConfigPortalBlocking(false); wm.setConnectTimeout(15); wm.setSaveConnectTimeout(15);
  wm.setTitle("Spotify Player"); wm.setShowInfoErase(false); wm.setShowInfoUpdate(false);
  static const char *menu[] = {"wifi", "exit"}; wm.setMenu(menu, 2);
  if (wm.getWiFiIsSaved()) ponow(); else konfiguruj();
}
void WebSetupServer::ponow() { WiFi.mode(WIFI_STA); WiFi.setAutoReconnect(true); WiFi.begin(); s = StanWifi::LACZENIE; od = proba = millis(); limit = WIFI_LACZENIE_MS; }
void WebSetupServer::konfiguruj() {
  setupZamknij();
  snprintf(hasloAp, sizeof hasloAp, "%08u", (unsigned)(esp_random() % 100000000u));   // zeby haslo domowej sieci nie szlo otwartym Wi-Fi
  s = StanWifi::KONFIGURACJA; wm.startConfigPortal(SIEC_KONFIGURACJI, hasloAp);
}
void WebSetupServer::anuluj() {
  if (wm.getConfigPortalActive()) wm.stopConfigPortal();
  if (wm.getWiFiIsSaved()) ponow(); else { WiFi.mode(WIFI_STA); s = StanWifi::BRAK; }
}
void WebSetupServer::tick() {
  if (www) { www->handleClient(); if (suZapis && millis() - suZapis > 1500) { setupZamknij(); su = StanSetup::ZAPISANO; } else if (millis() - suOd > SETUP_MAKS_MS || zleKody >= 5) setupZamknij(); }
  if (s == StanWifi::KONFIGURACJA) { wm.process(); if (!wm.getConfigPortalActive()) anuluj(); return; }
  uint32_t t = millis();
  if (WiFi.status() == WL_CONNECTED) {
    s = StanWifi::POLACZONE; od = t; limit = WIFI_ZANIK_MS;
    if (!czas) { czas = true; configTzTime(STREFA, "pl.pool.ntp.org", "pool.ntp.org", "time.google.com"); }
    return;
  }
  if (t - od > limit) s = StanWifi::BRAK; else if (s == StanWifi::POLACZONE && t - od > 1000) s = StanWifi::LACZENIE;
  if (s == StanWifi::BRAK && t - proba > 30000) { proba = t; if (wm.getWiFiIsSaved()) WiFi.reconnect(); }
}

// ---------- strona do wklejenia tokena ----------
void WebSetupServer::setupOtworz(StorageManager &p) {
  setupZamknij(); pam = &p; zleKody = 0; suZapis = 0; zapisTokena = false; suOd = millis();
  snprintf(kod, sizeof kod, "%06u", (unsigned)(esp_random() % 1000000u)); snprintf(ip, sizeof ip, "%s", WiFi.localIP().toString().c_str());
  if (MDNS.begin(NAZWA_W_SIECI)) MDNS.addService("http", "tcp", 80);
  www = new WebServer(80);
  www->on("/setup", HTTP_GET, [this] { strona(200, "", true); });
  www->on("/setup", HTTP_POST, [this] { zapis(); });
  www->on("/miejsce", HTTP_POST, [this] { zapisMiejsca(); });
  www->onNotFound([this] { www->send(404, "text/plain", "404"); });
  www->begin(); su = StanSetup::OTWARTY; Serial.println("SETUP;strona otwarta");
}
void WebSetupServer::setupZamknij() { su = StanSetup::ZAMKNIETY; if (!www) return; www->stop(); delete www; www = nullptr; MDNS.end(); kod[0] = 0; if (suZapis && zapisTokena) tokenZapisany = true; suZapis = 0;      // dopiero teraz, bo strona i szyfrowane polaczenie naraz zajmuja duzo pamieci
  Serial.println("SETUP;strona zamknieta"); }
static String html(const char *t) { String s; for (; *t; t++) if (*t == '<') s += "&lt;"; else if (*t == '&') s += "&amp;"; else if (*t == '\'') s += "&#39;"; else if (*t == '"') s += "&quot;"; else s += *t; return s; }
// Szukanie miejscowosci wykonuje przegladarka. Nazwy ze zrodla trafiaja na strone tylko jako tekst (textContent).
static const char SKRYPT[] PROGMEM = R"JS(
const $=i=>document.getElementById(i);
$('szukaj').onclick=async()=>{const w=$('wyniki');w.textContent='Szukam…';try{
const o=await fetch('https://geocoding-api.open-meteo.com/v1/search?count=100&language=pl&name='+encodeURIComponent($('fraza').value.trim()));
const d=(await o.json()).results||[];w.textContent=d.length?'':'Nic nie znaleziono. Możesz wpisać współrzędne ręcznie.';
for(const m of d){const b=document.createElement('button');b.type='button';b.className='w';
b.textContent=[m.name,m.admin3,m.admin2,m.admin1,m.country_code].filter(Boolean).join(', ')+(m.elevation!=null?' ('+Math.round(m.elevation)+' m n.p.m.)':'');
b.onclick=()=>{$('nazwa').value=m.name;$('szer').value=m.latitude.toFixed(2);$('dl').value=m.longitude.toFixed(2);$('wybor').textContent='Wybrane: '+b.textContent;for(const x of w.children)x.classList.toggle('t',x===b)};w.append(b)}
}catch(e){w.textContent='Wyszukiwarka nie odpowiada. Możesz wpisać współrzędne ręcznie.'}};
$('fraza').onkeydown=e=>{if(e.key==='Enter'){e.preventDefault();$('szukaj').click()}};
)JS";
void WebSetupServer::strona(int status, const char *info, bool f) {
  char non[17]; snprintf(non, sizeof non, "%08lx%08lx", (unsigned long)esp_random(), (unsigned long)esp_random());
  String h; h.reserve(5200);
  h = "<!DOCTYPE html><html lang=pl><meta charset=utf-8><meta name=viewport content='width=device-width'><title>Spotify Player</title><style>body{background:#121212;color:#fff;font:17px sans-serif;max-width:520px;margin:40px auto;padding:0 16px}input,textarea{box-sizing:border-box;width:100%;margin:6px 0 18px;padding:10px;background:#242424;color:#fff;border:1px solid #535353;border-radius:6px;font:16px monospace}button{background:#1ed760;border:0;border-radius:24px;padding:14px 32px;font:bold 17px sans-serif}button.w{display:block;width:100%;margin:6px 0;padding:10px 14px;border-radius:6px;background:#242424;color:#fff;font:16px sans-serif;text-align:left}button.t{outline:2px solid #1ed760}form{border-top:1px solid #333;padding-top:8px;margin-top:28px}b{color:#ffd166}a{color:#1ed760}</style><h1>Spotify Player</h1>";
  if (info[0]) { h += "<p><b>"; h += info; h += "</b></p>"; }
  if (f) {
    char id[48], b[24]; pam->wczytajClientId(id, sizeof id); Miejsce m; pam->wczytajMiejsce(m); const char *KOD = "<label>Kod z ekranu płytki<input name=kod inputmode=numeric maxlength=6 required></label>";
    h += "<form method=post action=/miejsce autocomplete=off><h2>Miejsce pogody</h2><p>Teraz: "; h += html(m.nazwa); h += "</p><label>Miejscowość<input id=fraza></label><button type=button id=szukaj>Szukaj</button><div id=wyniki></div><p id=wybor></p><label>Nazwa<input name=nazwa id=nazwa maxlength=30 required value='"; h += html(m.nazwa);
    snprintf(b, sizeof b, "%.2f", m.szer); h += "'></label><label>Szerokość geograficzna<input name=szer id=szer required value='"; h += b; snprintf(b, sizeof b, "%.2f", m.dl); h += "'></label><label>Długość geograficzna<input name=dl id=dl required value='"; h += b; h += "'></label>"; h += KOD;
    h += "<button>Zapisz miejsce</button><p>Pogoda i wyszukiwarka: <a href=https://open-meteo.com/>Open-Meteo.com</a></p></form><form method=post action=/setup autocomplete=off><h2>Token Spotify</h2>"; h += KOD;
    h += "<label>Refresh token<textarea name=token rows=5 required spellcheck=false></textarea></label><label>Client ID (zwykle bez zmian)<input name=client value='"; h += html(id); h += "'></label><button>Zapisz token</button></form><script nonce="; h += non; h += ">"; h += FPSTR(SKRYPT); h += "</script>";
  }
  String c = "default-src 'none'; style-src 'unsafe-inline'; form-action 'self'; connect-src https://geocoding-api.open-meteo.com; script-src 'nonce-"; c += non; c += "'";
  www->sendHeader("Cache-Control", "no-store"); www->sendHeader("Referrer-Policy", "no-referrer"); www->sendHeader("X-Frame-Options", "DENY"); www->sendHeader("Content-Security-Policy", c);
  www->send(status, "text/html; charset=utf-8", h);
}
bool WebSetupServer::zlyKod() {
  if (kod[0] && www->arg("kod") == kod) return false;
  zleKody++; delay(300); strona(403, zleKody >= 5 ? "Zły kod po raz piąty. Otwórz stronę od nowa na płytce." : "Zły kod. Sprawdź go na ekranie płytki.", zleKody < 5); return true;
}
static bool liczba(String t, float maks, float &w) { t.trim(); t.replace(',', '.'); char *k; w = strtof(t.c_str(), &k); if (!t.length() || *k || !(fabsf(w) <= maks)) return false; w = roundf(w * 100) / 100; return true; }
void WebSetupServer::zapisMiejsca() {
  if (suZapis) { strona(200, "Już zapisane.", false); return; }
  if (zlyKod()) return;
  Miejsce m{}; String n = www->arg("nazwa"); n.trim(); bool ok = n.length() && n.length() < sizeof m.nazwa; for (unsigned i = 0; i < n.length(); i++) if ((uint8_t)n[i] < 32) ok = false;
  if (!ok || !liczba(www->arg("szer"), 90, m.szer) || !liczba(www->arg("dl"), 180, m.dl)) { strona(400, "Sprawdź nazwę i współrzędne, na przykład 52.23 i 21.01.", true); return; }
  KOPIUJ(m.nazwa, n.c_str()); if (!pam->zapiszMiejsce(m)) { strona(500, "Nie udało się zapisać. Spróbuj jeszcze raz.", true); return; }
  suZapis = millis() | 1; noweMiejsce = true; Serial.println("SETUP;miejsce zapisane"); char b[40]; snprintf(b, sizeof b, " (%.2f, %.2f)", m.szer, m.dl);
  String i = "Zapisane miejsce pogody: "; i += html(m.nazwa); i += b; i += ". Możesz zamknąć tę kartę."; strona(200, i.c_str(), false);
}
void WebSetupServer::zapis() {
  if (suZapis) { strona(200, "Już zapisane.", false); return; }
  if (zlyKod()) return;
  String t = www->arg("token"), c = www->arg("client"); t.trim(); c.trim();
  bool ok = t.length() >= 20 && t.length() <= 1000, okC = c.length() == 32;
  for (unsigned i = 0; i < t.length(); i++) if (!isalnum((uint8_t)t[i]) && !strchr("-_.~+/=", t[i])) ok = false;
  for (unsigned i = 0; i < c.length(); i++) if (!isalnum((uint8_t)c[i])) okC = false;
  if (!ok) { strona(400, "To nie wygląda na refresh token. Skopiuj całą zawartość pliku.", true); return; }
  if (!okC) { strona(400, "Client ID musi mieć 32 znaki.", true); return; }
  if (!pam->zapiszClientId(c.c_str()) || !pam->zapiszToken(t.c_str())) { strona(500, "Nie udało się zapisać. Spróbuj jeszcze raz.", true); return; }
  zapisTokena = true; suZapis = millis() | 1; Serial.println("SETUP;token zapisany"); strona(200, "Zapisane. Zamknij tę kartę i spójrz na płytkę.", false);
}
