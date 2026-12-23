# TYLKO TEST: klika po ekranach przez port szeregowy i sprawdza stan. Uzycie w WSL: python3 test_plytki.py <1|2>. Uprzedz osobe patrzaca na plytke: ekrany zmieniaja sie same
import serial, sys, time
# Haslo sieci konfiguracji nie jest wypisywane.
s = serial.Serial(); s.port = "/dev/ttyUSB0"; s.baudrate = 115200; s.timeout = .1; s.dtr = False; s.rts = False; s.open()
zle = 0; stany = []; starty = 0
def linia():
    global starty
    l = s.readline().decode("utf-8", "replace").strip()
    if l: print("   ", l, flush=True)
    if l.startswith("START"): starty += 1
    if l.startswith("USTAW"): stany.append(l)
    return l
def czekaj(t):
    k = time.time() + t
    while time.time() < k: linia()
def restart(): s.rts = True; time.sleep(.1); s.rts = False
def cmd(c, t=.3, **ocz):
    global zle
    s.write((c + "\n").encode()); k = time.time() + 3; l = ""
    while time.time() < k and not l.startswith("TEST;" + c + ";"): l = linia()
    d = dict(p.split("=", 1) for p in l.split(";") if "=" in p)
    for a, b in ocz.items():
        if d.get(a) != str(b): zle += 1; print(f"ZLE {c}: {a}={d.get(a)}, oczekiwane {b}")
    czekaj(t); return d
START, GRA, ALB, UTW, URZ, JAS, ZEG, BL, WIFI, TST = range(10)
CZ = sys.argv[1]            # "1": ekrany i bledy, "2": zegar, portal, pamiec
restart(); czekaj(6 if CZ == "1" else 11)
def widok(i): cmd("d 390 28"); cmd("d 300 90" if i else "d 60 90", ekran=1)
if "widok=1" in stany[-1]: widok(0)      # zawsze zaczynamy od widoku z okladka
if CZ == "1":
  cmd("d 246 28", ekran=ALB); cmd("d 100 170", .7, ekran=UTW); cmd("d 448 220", ekran=UTW); cmd("d 100 70", ekran=GRA, gra=1)
  cmd("d 294 28", .7, ekran=URZ); cmd("d 28 24", ekran=GRA); cmd("d 428 252", petla=1); cmd("d 428 252", petla=2); cmd("d 428 252", petla=0)
  cmd("d 342 28", ekran=JAS); cmd("r 440 130 140", ekran=JAS); d = cmd("d 0 200"); pwm = d["pwm"]; cmd("d 240 240", 1, zgaszony=1, pwm=0); cmd("d 240 252", zgaszony=0, pwm=pwm, gra=1, ekran=GRA)
  widok(1); widok(0)
  for i in (2, 3, 4, 5): cmd(f"a {i}", .4, ekran=GRA); cmd("d 5 300", ekran=BL); cmd("d 100 236" if i == 4 else "d 350 236" if i == 2 else "d 240 236", 1.6); i == 4 and cmd("d 100 70", .3)
  cmd("d 1 300", ekran=GRA, blad=0); cmd("a 0", 1, ekran=GRA, blad=1); cmd("a 9", 1, ekran=ZEG); cmd("d 1 1", ekran=GRA); cmd("a 9", 10, ekran=ZEG); cmd("d 1 300", ekran=GRA, gra=1)
else:
  cmd("d 342 28"); cmd("d 129 140"); cmd("d 28 24"); widok(1)
  cmd("a 7", ekran=TST); cmd("d 28 24"); cmd("a 6"); cmd("d 240 134", 11, gra=0); cmd("s", ekran=ZEG, pwm=51); cmd("d 1 300", ekran=GRA)
  print("--- portal: otwarcie i anulowanie"); cmd("a 2", .4); cmd("d 100 236", 6); cmd("s", ekran=WIFI); czekaj(4); cmd("d 240 280", 9); cmd("s", ekran=GRA)
  print("--- restart, czy pamieta"); n = starty; restart(); u = ""; k = time.time() + 5
  while time.time() < k and not u.startswith("USTAW"): u = linia()
  if "widok=1" not in u or "albumy=6" not in u: zle += 1; print("ZLE pamiec", u)
  czekaj(3); widok(0); cmd("d 342 28", ekran=JAS); cmd("d 351 140"); cmd("d 28 24", ekran=GRA); czekaj(8)
print("RESTARTY nieplanowane:", starty - (1 if CZ == "1" else 2), "ZLE:", zle)
