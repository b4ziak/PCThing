# Tworzy ogladanie_lovyangfx/ikona_petli.h: wygladzone maski (0-255) ikony zapetlania, siatka 24x28 -> 32x37 px.
# Uzycie: python generuj_ikony.py <podglad.png>
import math, pathlib, sys
from PIL import Image, ImageDraw
W, H, S, N = 32, 37, 32 / 24, 16       # N: nadprobkowanie

def punkty(sciezka):
    t = sciezka.replace("M", " M ").replace("L", " L ").replace("H", " H ").replace("V", " V ").replace("A", " A ").split()
    p, i, k = [], 0, None
    while i < len(t):
        if t[i].isalpha(): k = t[i]; i += 1
        if k in "ML": p.append((float(t[i]), float(t[i+1]))); i += 2; k = "L"
        elif k == "H": p.append((float(t[i]), p[-1][1])); i += 1
        elif k == "V": p.append((p[-1][0], float(t[i]))); i += 1
        elif k == "A":                  # cwiartki okregu, large=0, sweep=0
            r, (x0, y0), (x1, y1) = float(t[i]), p[-1], (float(t[i+5]), float(t[i+6])); i += 7
            dx, dy = x1 - x0, y1 - y0; d = math.hypot(dx, dy); h = math.sqrt(r*r - d*d/4)
            cx, cy = (x0+x1)/2 + h*dy/d, (y0+y1)/2 - h*dx/d
            a, b = math.atan2(y0-cy, x0-cx), math.atan2(y1-cy, x1-cx)
            if b > a: b -= 2*math.pi    # sweep=0: kat maleje (os y w dol)
            p += [(cx + r*math.cos(a+(b-a)*j/40), cy + r*math.sin(a+(b-a)*j/40)) for j in range(1, 41)]
    return p

def maska(linie, kola, gr=2):
    im = Image.new("L", (W*N, H*N)); d = ImageDraw.Draw(im); s = S*N
    kolo = lambda x, y, r: d.ellipse(((x-r)*s, (y-r)*s, (x+r)*s, (y+r)*s), fill=255)
    for l in linie:
        p = punkty(l)
        for (x, y), (u, v) in zip(p, p[1:]):
            q = math.hypot(u-x, v-y) or 1; nx, ny = -(v-y)/q*gr/2, (u-x)/q*gr/2
            d.polygon([((a)*s, (b)*s) for a, b in ((x+nx, y+ny), (u+nx, v+ny), (u-nx, v-ny), (x-nx, y-ny))], fill=255)
        for x, y in p: kolo(x, y, gr/2)
    for k in kola: kolo(*k)
    return im.resize((W, H), Image.BOX)

DOL = "M9.5 14.5 L6 18 L9.5 21.5"; KROPKA = (12, 25.5, 1.4)
PELNA = ["M18 6 H7 A4 4 0 0 0 3 10 V12.5", "M6 18 H17 A4 4 0 0 0 21 14 V11.5", "M14.5 2.5 L18 6 L14.5 9.5", DOL]
M = {"PETLA_WYL": maska(PELNA, []), "PETLA_ALBUM": maska(PELNA, [KROPKA]),
     "PETLA_UTWOR": maska(["M12 6 H7 A4 4 0 0 0 3 10 V12.5", "M6 18 H17 A4 4 0 0 0 21 14 V13.5", DOL], [(18.5, 6, 4.8), KROPKA]),
     "PETLA_JEDYNKA": maska(["M17.2 4.6 L18.9 3.5 V8.5"], [], 1.5)}
kat = pathlib.Path(__file__).parent.parent
out = f"// Wygenerowane przez narzedzia/generuj_ikony.py\n#pragma once\n#include <Arduino.h>\nstatic const int PETLA_W = {W}, PETLA_H = {H};\n"
for n, m in M.items():
    b = m.tobytes(); out += f"static const uint8_t {n}[] PROGMEM = {{\n" + "\n".join(",".join(map(str, b[i:i+W])) + "," for i in range(0, len(b), W)) + "\n};\n"
(kat / "ogladanie_lovyangfx/ikona_petli.h").write_text(out, encoding="utf-8")

# Podglad: przycisk 48 px na tle ekranu, w skali 1:1 i 6x
pod = Image.new("RGB", (3*56*6, 56*7), (24, 28, 24))
for i, (n, k) in enumerate((("PETLA_WYL", "#B3B3B3"), ("PETLA_ALBUM", "#1ED760"), ("PETLA_UTWOR", "#1ED760"))):
    b = Image.new("RGB", (56*8, 56*8), (24, 28, 24)); ImageDraw.Draw(b).ellipse((32, 32, 416, 416), fill=(74, 73, 74)); b = b.resize((56, 56), Image.BOX)
    b.paste(Image.new("RGB", (W, H), k), (12, 12), M[n])
    if n == "PETLA_UTWOR": b.paste(Image.new("RGB", (W, H), "#121212"), (12, 12), M["PETLA_JEDYNKA"])
    pod.paste(b.resize((336, 336), Image.NEAREST), (i*336, 0)); pod.paste(b, (i*336+140, 336))
pod.save(sys.argv[1])
