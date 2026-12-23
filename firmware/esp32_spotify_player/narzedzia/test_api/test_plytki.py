# TYLKO TEST, wersja "serwer". python3 test_plytki.py <katalog z jpg> <plik logu>. Uprzedz osobe patrzaca na plytke.
import atexit, serial, subprocess, sys, time, urllib.request, urllib.parse, urllib.error
kat, plik = sys.argv[1:3]; log = open(plik, "w"); s = serial.Serial(); s.port = "/dev/ttyUSB0"; s.baudrate = 115200; s.timeout = .05; s.dtr = False; s.rts = False; s.open(); s.rts = True; time.sleep(.1); s.rts = False
widok1 = False; zle = razem = 0; T0 = time.time()
def linia():
    l = s.readline().decode("utf-8", "replace").strip()
    global widok1
    if l.startswith("USTAWIENIA;"): widok1 = "widok=1" in l
    if l: log.write(f"{time.time()-T0:6.1f} {'IP;(ukryty)' if l.startswith('IP;') else l}\n"); log.flush()
    return l
def czekaj(t):
    k = time.time() + t
    while time.time() < k: linia()
def cmd(c, t=.5, po="TEST;"):
    s.write((c + "\n").encode()); k = time.time() + 6; l = ""
    while time.time() < k and not l.startswith(po): l = linia()
    czekaj(t); return dict(p.split("=", 1) for p in l.split(";") if "=" in p) if po == "TEST;" else l
def ok(b, n):
    global zle, razem; razem += 1; zle += not b; print("OK  " if b else "ZLE ", n, flush=True)
czekaj(8); ip = cmd("i", 0, "IP;").split(";")[1]; S = subprocess.Popen(["/tmp/test-api/serwer_plytka", ip, kat], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, bufsize=1); atexit.register(S.kill)
def srv(c): S.stdin.write(c + "\n"); S.stdin.flush(); return S.stdout.readline().strip()
def http(dane=None, gdzie="setup"):
    try: r = urllib.request.urlopen(urllib.request.Request(f"http://{ip}/{gdzie}", urllib.parse.urlencode(dane).encode() if dane else None), timeout=5); return r.status, r.read().decode()
    except urllib.error.HTTPError as e: return e.code, e.read().decode()
    except Exception as e: return 0, str(type(e).__name__)
czekaj(4)
def widok(i): cmd("d 390 28", .3); cmd(f"d {300 if i % 2 else 60} {90 + i // 2 * 80}")      # wybor kafelka w menu
if widok1: widok(0)        # test zaklada widok z okladka
czekaj(6); d = cmd("s"); ok(d["utwor"] == "utwor0_0" and d["gra"] == "1" and d["blad"] == "0", f"stan z serwera {d['utwor']}"); ok(srv("ile GET /image/300") == "1", "okladka pobrana raz")
cmd("d 334 252", 3); d = cmd("s"); ok(d["utwor"] == "utwor0_1", "nastepny"); cmd("d 240 252", 2.5); d = cmd("s"); ok(d["gra"] == "0" and srv("ile /pause") == "1", "pauza"); cmd("d 240 252", 2)
cmd("d 246 28", 7); ok(srv("ile recently") == "1" and int(srv("ile GET /image/64")) >= 5, "ostatnie albumy z okladkami: " + srv("ile GET /image/64")); cmd("d 350 90", 2.5); cmd("d 100 120", 4); d = cmd("s"); ok(d["ekran"] == "1" and d["utwor"].endswith("_1") and d["gra"] == "1", "utwor z albumu: " + d["utwor"])
for i in range(25): cmd("d 334 252", 0)
czekaj(2); srv("status 1 429 5 /me/player?"); k = time.time() + 70
while time.time() < k and cmd("s", 0)["blad"] != "1": czekaj(.5)      # zapytanie moze czekac na miejsce w limicie
a = int(srv("ile")); cmd("d 334 252", 2); ok(int(srv("ile")) == a, "429: cisza mimo stukania"); k = time.time() + 60
while time.time() < k and int(srv("ile")) == a: czekaj(1)      # odpytywanie czeka tez na miejsce w limicie 24/min
ok(int(srv("ile")) > a, "429: wraca po czasie"); ok(int(srv("maks")) <= 30, "najwyzej " + srv("maks") + " na minute")
srv("grant 1"); srv("status 1 401 - /me/player?"); k = time.time() + 70; d = cmd("s")
while time.time() < k and d["ekran"] != "7": czekaj(1); d = cmd("s")      # odpytywanie moze czekac na miejsce w limicie
ok(d["ekran"] == "7" and d["blad"] == "4", "invalid_grant: ekran logowania"); a = srv("ile"); ok(http()[0] == 0, "strona zamknieta, dopoki nikt nie prosi")
d = cmd("d 100 236", 1.5); d = cmd("s"); kod = d["kod"]; st, tr = http(); ok(d["ekran"] == "10" and len(kod) == 6 and st == 200 and "nowy-token" not in tr and "udawany" not in tr and kod not in tr, "strona dziala, nie pokazuje tokena ani kodu")
import json; st, tr = http({"kod": "000000" if kod != "000000" else "111111", "token": "x" * 40, "client": "a" * 32}); ok(st == 403, "zly kod odrzucony"); ok(http({"kod": kod, "token": "krotki", "client": "a" * 32})[0] == 400, "zly token odrzucony"); ok(srv("ile") == a, "w tym czasie zadnych zapytan")
srv("grant 0"); st, tr = http({"kod": kod, "token": " nowy-token-od-strony-1234567890\n", "client": "0123456789abcdef0123456789abcdef"}); ok(st == 200 and "nowy-token" not in tr, "token przyjety"); czekaj(6); d = cmd("s"); ok(d["ekran"] == "1" and d["blad"] == "0" and srv("ostatni") == "1", "dziala dalej z nowym tokenem"); ok(http()[0] == 0, "strona zamknieta po zapisie")
# miejsce pogody: jasnosc -> "Miejsce pogody"
cmd("d 342 28", 1); cmd("d 355 240", 2); d = cmd("s"); kod = d["kod"]; st, tr = http(); ok(d["ekran"] == "10" and st == 200 and "Miejsce pogody" in tr and tr.rstrip().endswith("</script>") and kod not in tr, f"strona miejsca kompletna ({len(tr)} znakow)")
m = {"nazwa": "Test <b>'x' & Łąka", "szer": "50,126", "dl": "21.5"}
ok(http({**m, "kod": "000000" if kod != "000000" else "111111"}, "miejsce")[0] == 403, "miejsce: zly kod odrzucony"); ok(http({**m, "kod": kod, "szer": "95"}, "miejsce")[0] == 400 and http({**m, "kod": kod, "dl": "abc"}, "miejsce")[0] == 400 and http({**m, "kod": kod, "nazwa": " "}, "miejsce")[0] == 400, "miejsce: zle dane odrzucone")
st, tr = http({**m, "kod": kod}, "miejsce"); ok(st == 200 and "50.13, 21.50" in tr and "&lt;b>&#39;x&#39; &amp; Łąka" in tr and "<b>'x'" not in tr, "miejsce zapisane i bezpiecznie wypisane"); czekaj(4); d = cmd("s"); ok(d["blad"] == "0" and http()[0] == 0, "po zapisie strona zamknieta, ekran " + d["ekran"])
# zegar i samoczynne gaszenie, skrocone czasy. Ekran jest sciemniony do zera przez caly test, wiec sprawdzany jest stan, nie swiatlo.
def do(war, ile):
    k = time.time() + ile; d = cmd("s")
    while time.time() < k and not war(d): czekaj(1); d = cmd("s")
    return war(d), d
srv("gra 0"); do(lambda d: d["gra"] == "0", 40); cmd("n"); cmd("o 4000 8000"); cmd("d 100 310"); w, d = do(lambda d: d["ekran"] == "6", 15); ok(w and d["zgaszony"] == "0" and int(d["pwm"]) > 0, "zegar swieci, pwm " + d["pwm"])
w, d = do(lambda d: d["zgaszony"] == "1", 15); ok(w and d["ekran"] == "6" and d["pwm"] == "0" and d["spi"] == "1", "zegar zgasl, panel wylaczony, pwm " + d["pwm"]); a = int(srv("ile")); b = int(srv("ile /pause")) + int(srv("ile /play ")); czekaj(45); ok(1 <= int(srv("ile")) - a <= 5, "zgaszony: zapytan przez 45 s " + str(int(srv("ile")) - a))
cmd("d 240 252", 1); d = cmd("s"); ok(d["ekran"] == "1" and d["zgaszony"] == "0" and d["spi"] == "0" and int(d["pwm"]) > 0 and int(srv("ile /pause")) + int(srv("ile /play ")) == b, "dotyk tylko budzi")
w, d = do(lambda d: d["zgaszony"] == "1", 25); ok(w, "zgasl drugi raz"); srv("gra 1"); w, d = do(lambda d: d["zgaszony"] == "0", 45); ok(w and d["ekran"] == "1" and d["gra"] == "1" and d["spi"] == "0" and int(d["pwm"]) > 0, "muzyka budzi")
czekaj(16); d = cmd("s"); ok(d["ekran"] == "1" and d["zgaszony"] == "0", "gdy gra, nie gasnie")
srv("gra 0"); do(lambda d: d["gra"] == "0", 30); cmd("d 100 310"); cmd("d 342 28", .5); cmd("d 125 240", .5); d = cmd("s"); ok(d["zgaszony"] == "1" and d["ekran"] == "1" and d["spi"] == "1", "zgaszony recznie, panel wylaczony"); srv("gra 1"); w, d = do(lambda d: d["gra"] == "1", 45); czekaj(2); d = cmd("s"); ok(w and d["zgaszony"] == "1" and d["pwm"] == "0", "  muzyka go nie budzi"); cmd("d 100 310", 1); d = cmd("s"); ok(d["zgaszony"] == "0" and d["spi"] == "0" and int(d["pwm"]) > 0, "  a dotyk budzi")
cmd("u 6000 300000 300000"); w, d = do(lambda d: d["spokoj"] == "1", 15); ok(w and d["ekran"] == "1", "odtwarzanie bez dotyku szarzeje"); cmd("d 100 280", 1); d = cmd("s"); ok(d["spokoj"] == "0", "  dotyk przywraca kolory"); do(lambda d: d["spokoj"] == "1", 15); cmd("d 334 252", 3); d = cmd("s"); ok(d["spokoj"] == "0", "  nowy utwor tez"); 
# spokojny widok bez przyciskow: 3 s szarzenie, 6 s bez przyciskow, uklad co 5 s
for nr in range(2):
    cmd("u 3000 6000 5000"); cmd("d 100 290"); w, d = do(lambda d: d["uklad"] != "-1", 15); ok(w and d["ekran"] == "1", f"widok {nr + 1}: spokojny, wolne {d['wolne']}"); a = int(srv("ile GET /image")); ukl = set(); wol = []
    for i in range(14): czekaj(1.5); d = cmd("s"); ukl.add(d["uklad"]); wol.append(int(d["wolne"]))
    ok(len(ukl) == (4 if nr else 2) and "-1" not in ukl, "  uklady " + str(sorted(ukl))); ok(int(srv("ile GET /image")) == a, "  bez ponownego pobierania okladki"); ok(max(wol) - min(wol) < 6000, f"  wolna pamiec {min(wol)}-{max(wol)}")
    b = int(srv("ile /pause")) + int(srv("ile /play ")); x = "d 240 134" if nr else "d 240 252"; cmd("u 3000 60000 5000"); cmd(x, 1.5); d = cmd("s"); ok(d["uklad"] == "-1" and int(srv("ile /pause")) + int(srv("ile /play ")) == b, "  pierwszy dotyk tylko przywraca przyciski"); cmd(x, 2.5); ok(int(srv("ile /pause")) + int(srv("ile /play ")) == b + 1, "  drugi dziala"); cmd(x, 2.5)
    widok(1 - nr); czekaj(1)
cmd("u 120000 300000 300000")
for i in range(12): cmd("d 342 28", .3); cmd("d 125 240", .05); cmd("d 100 310", .05)
czekaj(2); d = cmd("s"); ok(d["zgaszony"] == "0" and d["spi"] == "0" and int(d["pwm"]) > 0, "12 szybkich zgaszen i wybudzen")
# menu ekranow
def pam(): d = cmd("s", 0); return int(d["wolne"]), int(d["blok"])
czekaj(3); p0 = pam(); cmd("d 390 28"); d = cmd("s"); ok(d["ekran"] == "11", f"menu otwarte, wolne/blok przed {p0}, w menu {pam()}"); cmd("d 28 24"); d = cmd("s"); ok(d["ekran"] == "1" and d["widok"] == "0", "wstecz nic nie zmienia")
widok(1); d = cmd("s"); ok(d["ekran"] == "1" and d["widok"] == "1", "wybrane Przyciski"); cmd("e 7 4000"); cmd("d 390 28"); w, d = do(lambda d: d["ekran"] == "1", 12); ok(w and d["widok"] == "1", "zostawione menu samo wraca")
cmd("e 7 60000"); p1 = pam(); widok(2); d = cmd("s"); ok(d["widok"] == "200", f"trzeci ekran, wolne/blok {p1} -> {pam()}"); cmd("d 390 28"); cmd("d 448 220"); cmd("d 300 90"); d = cmd("s"); ok(d["widok"] == "205", "wybor z 2. strony")
for i in range(20): cmd("d 390 28", 0); cmd("d 448 100", 0); cmd(f"d {300 if i % 2 else 60} {90 if i % 3 else 170}", 0)
widok(0); cmd("d 448 100", 0) if cmd("s", 0)["ekran"] == "11" else None; cmd("d 60 90"); czekaj(3)
d = cmd("s"); ok(d["ekran"] == "1", f"20 szybkich zmian ekranu, wolne/blok {pam()}")
# glosnosc: suwak, limity, odmowy
def glos(ile=8):
    k = time.time() + ile
    while time.time() < k and int(cmd("s", 0)["glos"]) != int(srv("jaka")): czekaj(.3)
    d = cmd("s", 0); return int(d["glos"]), int(srv("jaka"))
V = "ile /volume"; srv("glosnosc 45 1 d0"); srv("gra 1"); do(lambda d: d["glos"] == "45" and d["gra"] == "1", 40)
for nr in range(2):
    ik, sy = ("d 230 240", 172) if nr else ("d 250 180", 252); cmd("d 1 290"); a = int(srv(V)); p0 = pam(); cmd(ik, .3); d = cmd("s", 0); ok(d["suwak"] == "1" and int(srv(V)) == a, f"[widok {nr}] ikona otwiera suwak, wolne/blok {p0} -> {pam()}"); czekaj(5); ok(cmd("s", 0)["suwak"] == "0", "  sam sie zamyka")
    cmd(ik, .2); cmd(f"d 444 {sy}", 0); cmd(f"d 444 {sy}", 0); d = cmd("s", 0); czekaj(1.5); g = glos(); ok(g[0] == g[1] and int(d["suwak"]) == 1, f"  dwa razy plus: {g}"); a = int(srv(V)); cmd(f"r 100 330 {sy}", 0); g = glos(); czekaj(1); ok(g[0] == g[1] == (330 - 88) * 100 // 252 and int(srv(V)) - a <= 3, f"  przeciagniecie: {g}, polecen {int(srv(V)) - a}")
    b = int(srv("ile /pause")); a = int(srv(V)); cmd("d 246 28", .3); d = cmd("s", 0); ok(d["suwak"] == "0" and d["ekran"] == "1" and int(srv("ile /pause")) == b and int(srv(V)) == a, "  dotkniecie obok tylko zamyka"); czekaj(8)
    if nr == 0: widok(1); czekaj(1)
widok(0); cmd("d 250 180", .2); T = time.time(); a = int(srv(V)); m = []
while time.time() - T < 60: cmd("r 100 330 252", 0); cmd("r 330 100 252", 0); m.append(pam())
n = int(srv("ile POST")); cmd("v -1", .1); cmd("d 1 290", .1); cmd("d 334 252", 2.5); ok(int(srv("ile POST")) == n + 1, "60 s przeciagania: nastepny dziala od razu"); g = glos(30); ok(g[0] == g[1], f"  koncowa doszla {g}, polecen {int(srv(V)) - a}, najwiecej na minute {srv('maks')}"); ok(int(srv("maks")) <= 30, "  limit zachowany"); ok(min(x[0] for x in m) > 25000, f"  wolna pamiec {min(x[0] for x in m)}-{max(x[0] for x in m)}, najmniejszy blok {min(x[1] for x in m)}")
czekaj(30); a = int(srv(V))
for i in range(20): cmd("v 1" if i % 4 else "v -2", .05)
g = glos(15); ok(g[0] == g[1], f"kroki jak z enkodera: {g}, polecen {int(srv(V)) - a}")
czekaj(20); srv("glosnosc -1 1 d0"); w, d = do(lambda d: d["gstan"] == "3", 40); ok(w and d["glos"] == "-1", "null: nieznana"); srv("glosnosc 60 0 d0"); w, d = do(lambda d: d["gstan"] == "2", 40); a = int(srv(V)); cmd("d 250 180", .5); cmd("v 1", 1); d = cmd("s", 0); ok(w and d["glos"] == "60" and d["suwak"] == "0" and int(srv(V)) == a, "supports_volume false: ikona nie otwiera i nic nie wysyla")
srv("glosnosc 60 1 d0"); do(lambda d: d["gstan"] == "0", 40); srv("status 1 403 - /volume"); cmd("v 2", 3); d = cmd("s", 0); ok(d["glos"] == "60" and d["gstan"] == "2" and d["blad"] == "0", "403: wraca prawdziwy poziom"); srv("glosnosc 30 1 d5"); w, d = do(lambda d: d["glos"] == "30" and d["gstan"] == "0", 40); ok(w, "  inne urzadzenie dziala")
srv("status 1 429 8 /volume"); cmd("v 2", 3); a = int(srv("ile")); cmd("v 2", 1); d = cmd("s", 0); ok(d["blad"] == "1" and d["glos"] == "30" and int(srv("ile")) == a, "429: cisza"); w, d = do(lambda d: d["blad"] == "0", 40); ok(w and d["gstan"] == "0" and srv("jaka") == "30", "  wraca i nic zaleglego nie idzie"); srv("glosnosc 45 1 d0")
# galka: watek plytki sam zwiera piny 32, 33 i 27, licznik impulsow widzi to jak prawdziwa galke. NIE uruchamiac, gdy galka stoi w pozycji zwierajacej
def galka(z, zb, ms, dr=0, po=.4): d = cmd("s", 0); T = time.time(); cmd(f"g {z} {zb} {ms} {dr}", 0, "UDAJE;"); czekaj(max(0, po)); return int(cmd("s", 0)["zabkow"]) - int(d["zabkow"]), time.time() - T
czekaj(20); srv("glosnosc 40 1 d0"); srv("gra 1"); do(lambda d: d["glos"] == "40" and d["gstan"] == "0" and d["gra"] == "1", 60); cmd("d 1 290"); d = cmd("s", 0); ok(d["zabkow"] == "0" and d["naciskow"] == "0", "bez ruchu: licznik stoi")
for dr in (0, 1):
    a = int(srv(V)); n = galka(10, 4, 50, dr)[0]; d = cmd("s", 0); g = glos(); ok(n == 10 and g == (60, 60) and d["suwak"] == "1", f"10 zabkow{' z drganiami' if dr else ''}: {n}, glosnosc {g}, polecen {int(srv(V)) - a}"); n = galka(-10, 4, 50, dr)[0]; g = glos(); ok(n == 10 and g == (40, 40), f"  i z powrotem: {n}, {g}"); czekaj(15)
czekaj(20); a = int(srv(V)); n = galka(-20, 4, 6, 1)[0]; g = glos(15); ok(n == 20 and g == (0, 0), f"szybko w lewo, do zera: {n}, {g}, polecen {int(srv(V)) - a}"); n = galka(12, 4, 6, 1)[0]; g = glos(15); ok(n == 12 and g[0] == g[1] and 50 <= g[0] <= 72, f"szybko w prawo: {n}, {g}")
czekaj(30); a = int(srv(V)); T = time.time(); r = 0; m = []
while time.time() - T < 60: r += galka(25, 4, 6, 1, 0)[0] + galka(-25, 4, 6, 1, 0)[0]; m.append(pam())
czekaj(.5); g = glos(30); ok(r % 50 == 0 and g[0] == g[1], f"60 s szybkiego krecenia: zabkow {r}, koncowa {g}, polecen {int(srv(V)) - a}, najwiecej na minute {srv('maks')}, wolne {min(x[0] for x in m)}"); ok(int(srv("maks")) <= 30, "  limit zachowany")
czekaj(40); n = int(srv("ile /pause")); cmd("p 120", 0, "UDAJE;"); czekaj(2.5); d = cmd("s", 0); ok(int(srv("ile /pause")) == n + 1 and d["gra"] == "0" and d["naciskow"] == "1", "nacisniecie z drganiami: jedna pauza"); n = int(srv("ile POST")) + int(srv("ile PUT")); cmd("p 1500", 0, "UDAJE;"); czekaj(2); d = cmd("s", 0); ok(int(srv("ile POST")) + int(srv("ile PUT")) == n and d["gra"] == "0" and d["naciskow"] == "2", "  dlugie: nic"); n = int(srv("ile /play")); cmd("p 100", 0, "UDAJE;"); czekaj(2.5); ok(cmd("s", 0)["gra"] == "1", "  drugie krotkie: gra")
cmd("d 342 28", .5); cmd("d 120 240", 1); z = cmd("s", 0)["zgaszony"]; a = int(srv(V)); galka(3, 4, 30); d = cmd("s", 0); ok(z == "1" and d["zgaszony"] == "0" and int(srv(V)) == a, "zgaszony: obrot tylko budzi"); czekaj(5)
for i in range(8): galka(1, 2, 20, 1, .3)
d = cmd("s", 0); z = int(d["zabkow"]); n = galka(10, 2, 60, 1)[0]; ok(d["zboczy"] == "2" and n == 10, f"galka z 2 zboczami rozpoznana: {d['zboczy']}, potem {n}")
for i in range(10): galka(1, 4, 20, 1, .2)
czekaj(1); ok(cmd("s", 0)["zboczy"] == "4", "  i z powrotem 4"); srv("glosnosc 45 1 d0")
# ikona znika, gdy urzadzenie nie pozwala; galka tylko mowi dlaczego
srv("glosnosc 40 1 d0"); srv("gra 1"); w, d = do(lambda d: d["gstan"] == "0" and d["glos"] == "40", 60); ok(w, "urzadzenie pozwala"); cmd("d 1 290"); cmd("d 250 180", .4); o = cmd("s", 0)["suwak"]; srv("glosnosc 40 0 d0"); T = time.time(); w = False
while time.time() - T < 30 and not w: cmd("d 200 252", .3); d = cmd("s", 0); w = d["gstan"] == "2"
czekaj(.5); d = cmd("s", 0); ok(o == "1" and w and d["suwak"] == "0", "zgoda znika przy otwartym suwaku: zamyka sie"); czekaj(4); a = int(srv(V)); cmd("d 250 180", .5); cmd("g 10 4 30 0", 0, "UDAJE;"); czekaj(1); d = cmd("s", 0); ok(d["suwak"] == "0" and int(srv(V)) == a and d["ekran"] == "1", "  dotyk i galka nic nie wysylaja")
srv("glosnosc 55 1 d3"); w, d = do(lambda d: d["gstan"] == "0" and d["glos"] == "55", 40); cmd("d 250 180", .4); ok(w and cmd("s", 0)["suwak"] == "1", "inne urzadzenie: ikona wraca i dziala"); czekaj(6)
srv("status 1 403 - /volume"); cmd("v 2", 3); d = cmd("s", 0); czekaj(75); d2 = cmd("s", 0); ok(d["gstan"] == d2["gstan"] == "2", "403: po minucie nadal ukryta"); srv("glosnosc 45 1 d0"); w, d = do(lambda d: d["gstan"] == "0", 40); ok(w, "  na innym urzadzeniu wraca")
# galka i palec na ekranie jasnosci, zapis po restarcie
srv("glosnosc 40 1 d0"); srv("gra 1"); do(lambda d: d["glos"] == "40" and d["gra"] == "1", 60); czekaj(1); cmd("d 1 290"); cmd("d 342 28", .5); cmd("d 240 140", .5); a = int(srv(V)); p = int(cmd("s", 0)["jasn"]); cmd("g 5 4 50 1", 0, "UDAJE;"); czekaj(.3); q = int(cmd("s", 0)["jasn"]); ok(q == p + 10, f"galka rozjasnia: {p} -> {q}"); cmd("g -5 4 50 1", 0, "UDAJE;"); czekaj(.3); ok(int(cmd("s", 0)["jasn"]) == p, "  i z powrotem"); cmd("g -40 4 6 1", 0, "UDAJE;"); czekaj(.3); lo = int(cmd("s", 0)["jasn"]); cmd("g 40 4 6 1", 0, "UDAJE;"); czekaj(.3); hi = int(cmd("s", 0)["jasn"]); d = cmd("s", 0); ok((lo, hi) == (10, 100) and d["ekran"] == "5" and d["glos"] == "40" and int(srv(V)) == a, f"  granice: {lo} i {hi}, zadnej zmiany glosnosci")
cmd("r 440 240 140", .5); ok(int(cmd("s", 0)["jasn"]) == p, "palec na suwaku nadal dziala"); cmd("d 28 24", .6); cmd("g 5 4 50 0", 0, "UDAJE;"); g = glos(); ok(g == (50, 50) and int(cmd("s", 0)["jasn"]) == p, f"po wyjsciu galka znowu zmienia glosnosc: {g}")
czekaj(5); cmd("d 342 28", .5); cmd("g -5 4 50 0", 0, "UDAJE;"); czekaj(1.5)
cmd("d 28 24", .5)
# ustawienia: wygaszacz i przesuwanie
def ustaw(wyg, ruch):
    cmd("d 1 310", .1); cmd("d 390 28", .1); cmd("d 376 24", .1); d = cmd("s", 0); jest = d["ekran"] == "12"
    if d["wyg"] != str(wyg): cmd("d 430 78", .1)
    if d["ruch"] != str(ruch): cmd("d 60 138", .1)
    p = pam(); cmd("d 28 24", .1); cmd("d 28 24", .1); d = cmd("s"); return jest and d["ekran"] == "1" and d["wyg"] == str(wyg) and d["ruch"] == str(ruch), p
cmd("e 0 4000"); cmd("d 390 28"); cmd("d 376 24"); d = cmd("s"); w, d = do(lambda d: d["ekran"] == "1", 12); ok(w, "zostawione ustawienia same wracaja"); cmd("e 0 60000")
srv("gra 0"); do(lambda d: d["gra"] == "0", 40)
for wyg in (1, 0):
    for ruch in (1, 0):
        cmd("o 600000 600000"); cmd("u 3000 6000 4000"); b, p = ustaw(wyg, ruch); ok(b, f"[wygaszacz {wyg}, ruch {ruch}] ustawione, wolne/blok w ustawieniach {p}"); cmd("o 9000 9000" if wyg else "o 9000 22000"); cmd("d 100 310", 0); ekr = set(); ukl = set(); chow = set(); T = time.time(); d = cmd("s", 0)
        while time.time() < T + 40 and d["zgaszony"] == "0": ekr.add(d["ekran"]); ukl.add(d["uklad"]); chow.add(d["chow"]); czekaj(.7); d = cmd("s", 0)
        t = time.time() - T; dobrze = d["zgaszony"] == "1" and d["pwm"] == "0" and d["spi"] == "1" and ("6" in ekr if wyg else ekr == {"1"} and 19 < t < 27 and chow == {"0", "1"} and (ukl > {"-1", "0"} if ruch else ukl == {"-1"})); ok(dobrze, f"  pauza: zgasl po {t:.0f} s, ekrany {sorted(ekr)}, uklady {sorted(ukl)}")
        if wyg == ruch: cmd("d 240 252", 1); d = cmd("s"); ok(d["zgaszony"] == "0" and d["ekran"] == "1" and d["gra"] == "0" and int(d["pwm"]) > 0, "  dotyk tylko budzi")
        else: srv("gra 1"); w, d = do(lambda d: d["zgaszony"] == "0", 50); ok(w and d["ekran"] == "1" and d["gra"] == "1" and int(d["pwm"]) > 0, "  muzyka budzi"); srv("gra 0"); do(lambda d: d["gra"] == "0", 40)
cmd("o 600000 600000"); cmd("u 120000 300000 300000"); srv("gra 1"); do(lambda d: d["gra"] == "1", 50)
def restart():
    global ust; ust = ""; s.rts = True; time.sleep(.1); s.rts = False; k = time.time() + 15
    while time.time() < k and not ust: ust = next((l for l in [linia()] if l.startswith("USTAWIENIA;")), "")
    czekaj(7); return ust, cmd("s")["widok"]
for zap, jest in ((1, "1"), (77, "0"), (200, "0"), (0, "0")): cmd(f"w {zap}"); u, d = restart(); ok(f"widok={zap};" in u and d == jest, f"po restarcie zapisane {zap}, wybrany ekran {d}")
widok(1); ustaw(0, 1); u, d = restart(); ok("widok=1;" in u and d == "1" and "wygaszacz=0;ruch=1" in u, "wybor z menu i ustawienia przetrwaly restart"); ustaw(1, 0); u, d = restart(); ok("wygaszacz=1;ruch=0" in u, "  drugie ustawienie tez"); ustaw(1, 1); u, d = restart(); ok("wygaszacz=1;ruch=1" in u, "  i z powrotem"); widok(0)
czekaj(8); print(f"RAZEM {razem}, ZLE {zle}"); S.kill()
