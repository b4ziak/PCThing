// Udawane Spotify dla plytki z wersja "serwer": laczy sie z plytka na port 9000 i odpowiada zamiast Spotify.
// Polecenia na stdin: grant 0|1, gra 0|1, status N kod retry(-) filtr, ile filtr
#include <iostream>
#include <signal.h>
#include <sstream>
#include <thread>
#include <time.h>
#include "serwer.h"
int main(int, char **v) {
  signal(SIGPIPE, SIG_IGN); Serwer S; S.zegar = [] { timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (uint32_t)(t.tv_sec * 1000 + t.tv_nsec / 1000000); }; std::string k = v[2]; S.jpg300 = S.plik(k + "/300.jpg"); S.jpg64 = S.plik(k + "/64.jpg");
  std::thread([&] { for (;;) { int f = socket(AF_INET, SOCK_STREAM, 0); sockaddr_in a{}; a.sin_family = AF_INET; a.sin_port = htons(9000); inet_pton(AF_INET, v[1], &a.sin_addr); if (connect(f, (sockaddr *)&a, sizeof a) == 0) S.obsluz(f); else { close(f); usleep(20000); } } }).detach();
  std::string l; while (std::getline(std::cin, l)) {
    std::istringstream s(l); std::string p; s >> p;
    if (p == "gra") { int x; s >> x; std::lock_guard<std::recursive_mutex> g(S.m); S.gra = x; } else if (p == "grant") { int x; s >> x; S.zlyGrant = x; } else if (p == "status") { int n, c; std::string r, f; s >> n >> c >> r >> f; S.awaria(Aw::STATUS, n, c, r == "-" ? "" : r, "", f); } else if (p == "ile") { std::string f; std::getline(s, f); std::cout << S.ile(f.size() > 1 ? f.substr(1) : "") << std::endl; continue; } else if (p == "maks") { std::cout << S.maksWMinucie(false) << std::endl; continue; }
    else if (p == "glosnosc") { int g, x; std::string u; s >> g >> x >> u; std::lock_guard<std::recursive_mutex> l(S.m); S.glosnosc = g; S.moze = x; S.urz = u; }
    else if (p == "jaka") { std::lock_guard<std::recursive_mutex> l(S.m); std::cout << S.glosnosc << std::endl; continue; }
    else if (p == "ostatni") { std::lock_guard<std::recursive_mutex> g(S.m); std::string c; for (auto &x : S.z) if (x.sciezka == "/api/token") c = x.cialo; std::cout << (c.find("nowy-token-od-strony") != std::string::npos) << std::endl; continue; }
    std::cout << "ok" << std::endl;
  }
}
