// Udawane Spotify do testow. Prawdziwe gniazda, zero internetu.
#pragma once
#include <arpa/inet.h>
#include <atomic>
#include <functional>
#include <map>
#include <mutex>
#include <netdb.h>
#include <poll.h>
#include <string.h>
#include <string>
#include <strings.h>
#include <sys/socket.h>
#include <unistd.h>
#include <vector>
struct Zapis { uint32_t ms; std::string metoda, sciezka, cialo, auth, host; bool dlugosc; };
enum class Aw { STATUS, CISZA, ZEPSUTY, ZERWANE, POLOWA };
struct Awaria { Aw typ; int ile, status; std::string retry, cialo, filtr; };

class Serwer {
public:
  std::function<uint32_t()> zegar; std::recursive_mutex m; std::vector<Zapis> z; std::vector<Awaria> awarie; std::string jpg300, jpg64;
  int album = 0, utwor = 0; bool gra = true, urzadzenie = true, polubiony = false; std::string powt = "off", tryb = "track", disallow; uint32_t postep = 60000; bool zlyGrant = false, rotuj = true;
  int nrTokena = 0; std::string wazny; std::atomic<int> polaczen{0}, maksPolaczen{0}, podwojnePowtorki{0}; int utworow = 12; int glosnosc = 45, moze = 1; std::string urz = "d0";      // glosnosc -1: null; moze 0: supports_volume false
  void awaria(Aw t, int ile, int status = 0, std::string retry = "", std::string cialo = "", std::string filtr = "") { std::lock_guard<std::recursive_mutex> g(m); awarie.push_back({t, ile, status, retry, cialo, filtr}); }
  int ile(const std::string &co = "", uint32_t od = 0) { std::lock_guard<std::recursive_mutex> g(m); int n = 0; for (auto &x : z) if (x.ms >= od && (x.metoda + " " + x.sciezka).find(co) != std::string::npos) n++; return n; }
  int maksWMinucie(bool okladki) { std::lock_guard<std::recursive_mutex> g(m); int M = 0; std::vector<uint32_t> t; for (auto &x : z) if (x.host.find("open-meteo") == std::string::npos && (x.host.find("scdn") != std::string::npos) == okladki) { t.push_back(x.ms); int n = 0; for (auto k : t) if (x.ms - k < 60000) n++; if (n > M) M = n; } return M; }

  std::string album_json(int a) {
    std::string i = std::to_string(a); return "{\"album_type\":\"album\",\"available_markets\":[\"PL\",\"DE\",\"US\"],\"id\":\"album" + i + "\",\"name\":\"Udawany album " + i + "\",\"artists\":[{\"id\":\"x\",\"name\":\"Zesp\\u00f3\\u0142 " + i + "\"}],\"images\":[{\"url\":\"https://i.scdn.co/image/640_" + i + "\",\"height\":640,\"width\":640},{\"url\":\"https://i.scdn.co/image/300_" + i + "\",\"height\":300,\"width\":300},{\"height\":64,\"width\":64,\"url\":\"https://i.scdn.co/image/64_" + i + "\"}]}";
  }
  std::string stan() {
    std::string item;
    if (tryb == "track") item = "{\"album\":" + album_json(album) + ",\"artists\":[{\"name\":\"Za\\u017c\\u00f3\\u0142\\u0107\"},{\"name\":\"Drugi \\\"cudzys\\u0142\\u00f3w\\\"\"}],\"duration_ms\":200000,\"id\":\"utwor" + std::to_string(album) + "_" + std::to_string(utwor) + "\",\"is_local\":false,\"name\":\"Utw\xC3\xB3r " + std::to_string(utwor) + " \\ud83d\\ude00\",\"uri\":\"x\"}";
    else if (tryb == "episode") item = "{\"id\":\"odc1\",\"name\":\"Odcinek\",\"duration_ms\":3000000,\"images\":[{\"url\":\"https://i.scdn.co/image/300_9\",\"height\":300}],\"show\":{\"name\":\"Podcast\",\"images\":[{\"url\":\"https://i.scdn.co/image/zla\",\"height\":300}]}}";
    else if (tryb == "local") item = "{\"id\":null,\"is_local\":true,\"name\":\"Plik z dysku\",\"duration_ms\":100000,\"artists\":[{\"name\":\"Ktos\"}],\"album\":{\"id\":null,\"name\":\"\",\"images\":[],\"artists\":[]}}";
    else item = "null";
    std::string typ = tryb == "ad" ? "ad" : tryb == "episode" ? "episode" : tryb == "null" ? "unknown" : "track";
    return "{\"device\":{\"id\":\"" + urz + "\",\"is_active\":true,\"name\":\"PC\",\"type\":\"Computer\",\"volume_percent\":" + (glosnosc < 0 ? "null" : std::to_string(glosnosc)) + ",\"supports_volume\":" + (moze ? "true" : "false") + "},\"repeat_state\":\"" + powt + "\",\"context\":null,\"progress_ms\":" + (tryb == "null" ? "null" : std::to_string(postep)) + ",\"item\":" + item + ",\"currently_playing_type\":\"" + typ + "\",\"actions\":{\"disallows\":{" + disallow + "}},\"is_playing\":" + (gra ? "true" : "false") + "}";
  }
  struct Odp { int s; std::string c, typ = "application/json", nag; };
  static std::string param(const std::string &t, const std::string &k) { size_t p = t.find(k + "="); if (p == std::string::npos) return ""; p += k.size() + 1; return t.substr(p, t.find('&', p) - p); }
  Odp odpowiedz(const Zapis &r) {
    std::string mp = r.metoda + " " + r.sciezka; auto zaczyna = [&](const char *t) { return mp.rfind(t, 0) == 0; };
    if (r.host.find("accounts") != std::string::npos) {
      if (zlyGrant) return {400, "{\"error\":\"invalid_grant\",\"error_description\":\"Refresh token revoked\"}"};
      nrTokena++; wazny = "Bearer dostep-" + std::to_string(nrTokena); return {200, "{\"access_token\":\"dostep-" + std::to_string(nrTokena) + "\",\"token_type\":\"Bearer\",\"expires_in\":3600" + (rotuj ? ",\"refresh_token\":\"udawany-refresh-" + std::to_string(nrTokena) + "\"" : "") + ",\"scope\":\"a b\"}"};
    }
    if (r.host.find("scdn") != std::string::npos) { bool m = r.sciezka.find("/64_") != std::string::npos; if (r.sciezka.find("zla") != std::string::npos) return {404, "nie ma"}; return {200, m ? jpg64 : jpg300, "image/jpeg"}; }
    if (r.host.find("open-meteo") != std::string::npos) return {200, "{\"latitude\":52.1,\"longitude\":19.0,\"generationtime_ms\":0.05,\"elevation\":120.0,\"current_units\":{\"time\":\"iso8601\",\"temperature_2m\":\"\u00b0C\",\"weather_code\":\"wmo code\"},\"current\":{\"time\":\"2026-12-22T23:45\",\"interval\":900,\"temperature_2m\":-3.4,\"weather_code\":73,\"cloud_cover\":88,\"wind_speed_10m\":12.6}}"};
    if (r.auth != wazny) return {401, "{\"error\":{\"status\":401,\"message\":\"The access token expired\"}}"};
    Odp brak{404, "{\"error\":{\"status\":404,\"message\":\"Player command failed: No active device found\",\"reason\":\"NO_ACTIVE_DEVICE\"}}"};
    if (zaczyna("GET /v1/me/player/devices")) return {200, "{\"devices\":[{\"id\":\"d0\",\"is_active\":true,\"is_restricted\":false,\"name\":\"Komputer\",\"type\":\"Computer\"},{\"id\":\"dx\",\"is_active\":false,\"is_restricted\":true,\"name\":\"Zakazane\",\"type\":\"TV\"},{\"id\":\"d1\",\"is_active\":false,\"is_restricted\":false,\"name\":\"Telefon\",\"type\":\"Smartphone\"}]}"};
    if (zaczyna("GET /v1/me/player/recently-played")) { std::string t = "{\"items\":["; for (int i = 0; i < 50; i++) { char d[40]; snprintf(d, 40, "2026-12-22T%02d:%02d:00.123Z", 21 - i / 20, 59 - i % 20); t += std::string(i ? "," : "") + "{\"track\":{\"album\":" + album_json(i / 2) + ",\"name\":\"t\",\"id\":\"q\"},\"played_at\":\"" + d + "\",\"context\":null}"; } return {200, t + "],\"next\":null,\"limit\":50}"}; }
    if (zaczyna("GET /v1/me/player")) return urzadzenie ? Odp{200, stan()} : Odp{204, ""};
    if (zaczyna("GET /v1/albums/")) { int od = atoi(param(r.sciezka, "offset").c_str()), li = atoi(param(r.sciezka, "limit").c_str()); std::string a = r.sciezka.substr(16, r.sciezka.find('/', 16) - 16), t = "{\"items\":["; for (int i = od; i < utworow && i < od + li; i++) t += std::string(i > od ? "," : "") + "{\"artists\":[{\"name\":\"A\"}],\"id\":\"utwor" + a + "_" + std::to_string(i) + "\",\"name\":\"Piosenka " + std::to_string(i + 1) + "\",\"duration_ms\":180000}"; return {200, t + "],\"total\":" + std::to_string(utworow) + "}"}; }
    if (zaczyna("GET /v1/me/library/contains")) return {200, polubiony ? "[true]" : "[ false ]"};
    if (zaczyna("PUT /v1/me/library")) { polubiony = true; return {200, ""}; }
    if (zaczyna("DELETE /v1/me/library")) { polubiony = false; return {200, ""}; }
    if (r.sciezka == "/v1/me/player") { urzadzenie = true; return {204, ""}; }
    if (r.sciezka.find("device_id=") != std::string::npos) urzadzenie = true;
    if (!urzadzenie) return brak;
    if (zaczyna("PUT /v1/me/player/play")) { gra = true; size_t p = r.cialo.find("spotify:album:"); if (p != std::string::npos) { album = atoi(r.cialo.c_str() + p + 19); utwor = 0; size_t q = r.cialo.rfind("_"); if (r.cialo.find("offset") != std::string::npos && q != std::string::npos) utwor = atoi(r.cialo.c_str() + q + 1); postep = 0; } return {204, ""}; }
    if (zaczyna("PUT /v1/me/player/pause")) { gra = false; return {204, ""}; }
    if (zaczyna("POST /v1/me/player/next")) { utwor++; postep = 0; return {204, ""}; }
    if (zaczyna("POST /v1/me/player/previous")) { if (utwor) utwor--; postep = 0; return {204, ""}; }
    if (zaczyna("PUT /v1/me/player/seek")) { postep = 0; return {204, ""}; }
    if (zaczyna("PUT /v1/me/player/volume")) { if (!moze) return {403, "{\"error\":{\"status\":403,\"message\":\"Player command failed: Cannot control device volume\",\"reason\":\"VOLUME_CONTROL_DISALLOW\"}}"}; glosnosc = atoi(param(r.sciezka, "volume_percent").c_str()); return {204, ""}; }
    if (zaczyna("PUT /v1/me/player/repeat")) { powt = param(r.sciezka, "state"); return {204, ""}; }
    return {404, "{\"error\":{\"status\":404,\"message\":\"Service not found\"}}"};
  }
  bool pisz(int fd, const std::string &t) { size_t p = 0; while (p < t.size()) { ssize_t k = send(fd, t.data() + p, t.size() - p, MSG_NOSIGNAL); if (k <= 0) return false; p += k; } return true; }
  void obsluz(int fd) {
    if (++polaczen > maksPolaczen) maksPolaczen = polaczen.load();
    std::string b; char t[4096]; bool dalej = true;
    while (dalej) {
      size_t k; while ((k = b.find("\r\n\r\n")) == std::string::npos) { ssize_t n = recv(fd, t, sizeof t, 0); if (n <= 0) { dalej = false; break; } b.append(t, n); }
      if (!dalej) break;
      Zapis r; std::string nag = b.substr(0, k); r.ms = zegar(); size_t s1 = nag.find(' '), s2 = nag.find(' ', s1 + 1); r.metoda = nag.substr(0, s1); r.sciezka = nag.substr(s1 + 1, s2 - s1 - 1);
      auto pole = [&](const char *n) { for (size_t p = nag.find("\r\n"); p != std::string::npos; p = nag.find("\r\n", p + 2)) if (!strncasecmp(nag.c_str() + p + 2, n, strlen(n))) { size_t q = p + 2 + strlen(n) + 2; return nag.substr(q, nag.find("\r\n", q) - q); } return std::string(); };
      std::string d = pole("content-length"); r.dlugosc = !d.empty(); r.auth = pole("authorization"); r.host = pole("host"); size_t dl = atoi(d.c_str()); b.erase(0, k + 4);
      while (b.size() < dl) { ssize_t n = recv(fd, t, sizeof t, 0); if (n <= 0) break; b.append(t, n); } r.cialo = b.substr(0, dl); b.erase(0, dl);
      Odp o; Aw typ = Aw::STATUS; bool aw = false;
      { std::lock_guard<std::recursive_mutex> g(m); z.push_back(r);
        for (auto &x : awarie) if (x.ile && (x.filtr.empty() || (r.metoda + " " + r.sciezka).find(x.filtr) != std::string::npos)) { x.ile--; aw = true; typ = x.typ; o = {x.status, x.cialo}; if (!x.retry.empty()) o.nag = "Retry-After: " + x.retry + "\r\n"; break; }
        if (!aw || typ == Aw::ZEPSUTY || typ == Aw::POLOWA) { o = odpowiedz(r); if (aw && typ == Aw::ZEPSUTY) o.c = o.c.substr(0, o.c.size() / 2) + "}}]"; } }
      if (aw && typ == Aw::CISZA) { recv(fd, t, sizeof t, 0); break; }
      if (aw && typ == Aw::ZERWANE) break;
      std::string h = "HTTP/1.1 " + std::to_string(o.s) + " X\r\nContent-Type: " + o.typ + "\r\n" + o.nag; bool kaw = o.typ == "application/json" && o.c.size() > 200;      // duze JSON-y w kawalkach, jak prawdziwy serwer
      if (o.s == 204) { if (!pisz(fd, h + "\r\n")) break; continue; }
      if (kaw) { h += "Transfer-Encoding: chunked\r\n\r\n"; size_t p = 0; while (p < o.c.size()) { size_t n = std::min<size_t>(777, o.c.size() - p); snprintf(t, 20, "%zx\r\n", n); h += t + o.c.substr(p, n) + "\r\n"; p += n; } h += "0\r\n\r\n"; }
      else h += "Content-Length: " + std::to_string(o.c.size()) + "\r\n\r\n" + o.c;
      if (aw && typ == Aw::POLOWA) { pisz(fd, h.substr(0, h.size() / 2)); break; }
      if (!pisz(fd, h)) break;
    }
    close(fd); polaczen--;
  }
  static std::string plik(const std::string &n) { std::string s; FILE *f = fopen(n.c_str(), "rb"); if (!f) return s; char b[4096]; size_t k; while ((k = fread(b, 1, sizeof b, f)) > 0) s.append(b, k); fclose(f); return s; }
};
