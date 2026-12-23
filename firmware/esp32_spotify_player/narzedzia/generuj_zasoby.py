# Tworzy Zasoby.h: czcionki VLW (Ubuntu Sans) i wygladzone maski ikon.
# Uzycie: python generuj_zasoby.py <UbuntuSans.ttf> [podglad.png]
import math, pathlib, struct, sys
from PIL import Image, ImageDraw, ImageFont, ImageChops
kat = pathlib.Path(__file__).parent.parent
ZNAKI = sorted(set(map(chr, range(0x21, 0x7F))) | set(map(chr, range(0xA1, 0x180))) - {"\xad"} | set("–—‘’“”„•…€"))

def vlw(px, waga):
    f = ImageFont.truetype(sys.argv[1], px)
    f.set_variation_by_axes([{b'Weight': waga, b'Width': 100}.get(a['name'], a['default']) for a in f.get_variation_axes()])
    nagl, bity = b"", b""
    for z in ZNAKI:
        l, t, r, b = f.getbbox(z, anchor="ls"); w, h = max(1, r - l), max(1, b - t)
        im = Image.new("L", (w, h)); ImageDraw.Draw(im).text((-l, -t), z, fill=255, font=f, anchor="ls")
        nagl += struct.pack(">7i", ord(z), h, w, round(f.getlength(z)), -t, l, 0); bity += im.tobytes()
    return struct.pack(">6i", len(ZNAKI), 11, px, 0, -f.getbbox("d", anchor="ls")[1], f.getbbox("p", anchor="ls")[3]) + nagl + bity

N = 12
class R:                                   # rysuje w siatce 24 x wys, z nadprobkowaniem
    def __init__(s, px, wys=24): s.px, s.h, s.s = px, round(px * wys / 24), px / 24 * N; s.im = Image.new("L", (px * N, s.h * N)); s.d = ImageDraw.Draw(s.im)
    def kolo(s, x, y, r, f=255): s.d.ellipse([v * s.s for v in (x-r, y-r, x+r, y+r)], fill=f); return s
    def linia(s, *p, g=2, f=255):
        for (x, y), (u, v) in zip(p, p[1:]):
            q = math.hypot(u-x, v-y) or 1; a, b = -(v-y)/q*g/2, (u-x)/q*g/2
            s.d.polygon([(m * s.s, n * s.s) for m, n in ((x+a, y+b), (u+a, v+b), (u-a, v-b), (x-a, y-b))], fill=f)
        for x, y in p: s.kolo(x, y, g/2, f)
        return s
    def wiel(s, *p, f=255): s.d.polygon([(x * s.s, y * s.s) for x, y in p], fill=f); return s
    def okrag(s, x, y, r, g=2): return s.linia(*luk(x, y, r, 0, 360), g=g)
    def ramka(s, x0, y0, x1, y1, r=2, g=2):
        return s.linia(*luk(x0+r, y0+r, r, 180, 270), *luk(x1-r, y0+r, r, 270, 360), *luk(x1-r, y1-r, r, 0, 90), *luk(x0+r, y1-r, r, 90, 180), (x0, y0+r), g=g)
    def gotowe(s): return s.im.resize((s.px, s.h), Image.BOX)
def luk(x, y, r, a, b, n=48): return [(x + r*math.cos(math.radians(a+(b-a)*i/n)), y + r*math.sin(math.radians(a+(b-a)*i/n))) for i in range(n+1)]
def serce(): return [(12 + 10*(math.sin(t)**3), 11.6 - .62*(13*math.cos(t) - 5*math.cos(2*t) - 2*math.cos(3*t) - math.cos(4*t))) for t in (i*math.pi/60 for i in range(121))]
def petla(px, stan):
    r = R(px, 28)
    if stan < 2: r.linia((18, 6), *luk(7, 10, 4, 270, 180), (3, 12.5)).linia((14.5, 2.5), (18, 6), (14.5, 9.5))
    else: r.linia((12, 6), *luk(7, 10, 4, 270, 180), (3, 12.5)).kolo(18.5, 6, 4.8)
    r.linia((6, 18), *luk(17, 14, 4, 90, 0), (21, 13.5 if stan == 2 else 11.5)).linia((9.5, 14.5), (6, 18), (9.5, 21.5))
    if stan: r.kolo(12, 25.5, 1.4)
    return r.gotowe()
I = {}
for lit, p in (("M", 32), ("D", 46)):
    I["SERCE_PELNE_" + lit] = R(p).wiel(*serce()).gotowe()
    I["SERCE_" + lit] = R(p).linia(*[(12+(x-12)*.92, 12+(y-12)*.92) for x, y in serce()], g=1.9).gotowe()
    for i, n in enumerate(("WYL", "ALBUM", "UTWOR")): I[f"PETLA_{n}_{lit}"] = petla(p, i)
    I["PETLA_JEDEN_" + lit] = R(p, 28).linia((17.2, 4.6), (18.9, 3.5), (18.9, 8.5), g=1.5).gotowe()
    I["PREV_" + lit] = R(p).wiel((19, 4.5), (19, 19.5), (7.5, 12)).linia((6, 5.5), (6, 18.5), g=2.4).gotowe()
    I["NEXT_" + lit] = R(p).wiel((5, 4.5), (5, 19.5), (16.5, 12)).linia((18, 5.5), (18, 18.5), g=2.4).gotowe()
    I["PLAY_" + lit] = R(p).wiel((7.5, 3.8), (7.5, 20.2), (21, 12)).gotowe()
    I["PAUZA_" + lit] = R(p).linia((8, 5.6), (8, 18.4), g=3.8).linia((16, 5.6), (16, 18.4), g=3.8).gotowe()
I["PLAY_S"] = R(24).wiel((7.5, 3.8), (7.5, 20.2), (21, 12)).gotowe()
m = 28
I["ALBUMY"] = R(m).okrag(12, 12, 9.5).okrag(12, 12, 2.6).gotowe()
I["URZADZENIA"] = R(m).ramka(1.5, 5, 14, 14).linia((4.5, 18), (11, 18)).ramka(16.5, 3.5, 22.5, 20.5).kolo(19.5, 15.5, 1.7).gotowe()
sl = R(m).okrag(12, 12, 4.2)
for k in range(8): a = k*math.pi/4; sl.linia((12+7.6*math.cos(a), 12+7.6*math.sin(a)), (12+10.4*math.cos(a), 12+10.4*math.sin(a)))
I["SLONCE"] = sl.gotowe()
I["WIDOK_PRZYCISKI"] = R(m).kolo(4, 12, 2.6).kolo(12, 12, 4.4).kolo(20, 12, 2.6).gotowe()
I["WIDOK_OKLADKA"] = R(m).ramka(3, 4, 21, 20).linia((5, 18), (10, 11.5), (14, 16), (16.5, 13.5), (19.5, 17.5)).kolo(15.8, 8.8, 1.6).gotowe()
I["WSTECZ"] = R(m).linia((15.5, 4), (7.5, 12), (15.5, 20), g=2.4).gotowe()
I["GORA"] = R(36).linia((4, 15.5), (12, 7.5), (20, 15.5), g=2.4).gotowe()
I["DOL"] = R(36).linia((4, 8.5), (12, 16.5), (20, 8.5), g=2.4).gotowe()
I["ZASILANIE"] = R(m).linia(*luk(12, 13, 8.5, -55, 235)).linia((12, 2.5), (12, 11.5)).gotowe()
I["KOMPUTER"] = R(m).ramka(3, 4, 21, 16).linia((8, 20), (16, 20)).gotowe()
I["TELEFON"] = R(m).ramka(6.5, 2, 17.5, 22).linia((11, 18.7), (13, 18.7), g=1.6).gotowe()
I["GLOSNIK"] = R(m).ramka(5.5, 2, 18.5, 22).okrag(12, 14.5, 3.6).kolo(12, 6.8, 1.6).gotowe()
for i in range(3):                          # wyciszone, cicho, glosno
    gl = R(m).wiel((2.5, 9), (6, 9), (11.5, 4.5), (11.5, 19.5), (6, 15), (2.5, 15)).linia((2.5, 9), (6, 9), (11.5, 4.5), (11.5, 19.5), (6, 15), (2.5, 15), (2.5, 9), g=1.4)
    if not i: gl.linia((15.5, 9), (21.5, 15)).linia((21.5, 9), (15.5, 15))
    else: gl.linia(*luk(11, 12, 5, -42, 42), g=1.9)
    if i == 2: gl.linia(*luk(11, 12, 9.4, -46, 46), g=1.9)
    I[f"GLOS_{i}"] = gl.gotowe()
I["WIFI"] = R(56).linia(*luk(12, 19, 14, 225, 315)).linia(*luk(12, 19, 9.3, 225, 315)).linia(*luk(12, 19, 4.7, 225, 315)).kolo(12, 19, 1.6).gotowe()
I["UWAGA"] = R(56).okrag(12, 12, 10, 1.8).linia((12, 6.8), (12, 13), g=2.2).kolo(12, 16.8, 1.4).gotowe()

def tab(n, d): return f"static const uint8_t {n}[] = {{\n" + "\n".join(",".join(map(str, d[i:i+40])) + "," for i in range(0, len(d), 40)) + "\n};\n"
o = "// Wygenerowane przez narzedzia/generuj_zasoby.py. Czcionka: Ubuntu Sans (wolna licencja). Nie edytowac recznie.\n// Dolaczac tylko w Rysowanie.cpp.\n#pragma once\n#include <stdint.h>\n"
for n, px, w in (("CZ_TYTUL", 28, 700), ("CZ_NAGLOWEK", 22, 600), ("CZ_TEKST", 18, 500), ("CZ_MALA", 15, 400)): o += tab(n, vlw(px, w))
for n, i in I.items(): o += tab("M_" + n, i.tobytes())
(kat / "Zasoby.h").write_text(o, encoding="utf-8")
(kat / "Ikony.h").write_text("// Wygenerowane przez narzedzia/generuj_zasoby.py. Nie edytowac recznie.\n#pragma once\n#include <stdint.h>\nstruct Ikona { uint8_t w, h; const uint8_t *maska; };\n" + "".join(f"extern const Ikona IK_{n};\n" for n in I), encoding="utf-8")
with open(kat / "Zasoby.h", "a", encoding="utf-8") as f:
    f.write('#include "Ikony.h"\n' + "".join(f"const Ikona IK_{n} = {{{i.width}, {i.height}, M_{n}}};\n" for n, i in I.items()))
print("ikony", len(I), "bajtow", sum(i.width*i.height for i in I.values()))
if len(sys.argv) > 2:
    p = Image.new("RGB", (960, 420), (24, 24, 24)); x = y = 8
    for n, i in I.items():
        if x + 2*i.width > 950: x, y = 8, y + 112
        p.paste(Image.new("RGB", (i.width*2, i.height*2), "white"), (x, y), i.resize((i.width*2, i.height*2), Image.NEAREST)); x += i.width*2 + 12
    p.save(sys.argv[2])
