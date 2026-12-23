# Tworzy wspolne/src/dane_testowe.h: czcionki VLW (Ubuntu Sans, polskie litery)
# i sztuczna okladke JPEG 300x300. Uzycie: python generuj_dane.py <UbuntuSans.ttf>
import io, math, random, struct, sys, pathlib
from PIL import Image, ImageDraw, ImageFont, ImageFilter

ZNAKI = sorted(set(map(chr, range(0x21, 0x7F))) | set("ąćęłńóśźżĄĆĘŁŃÓŚŹŻ–…•"))

def vlw(ttf, px, waga):
    f = ImageFont.truetype(ttf, px)
    f.set_variation_by_axes([{b'Weight': waga, b'Width': 100}.get(a['name'], a['default']) for a in f.get_variation_axes()])
    asc = -f.getbbox("d", anchor="ls")[1]; desc = f.getbbox("p", anchor="ls")[3]
    nagl, bity = b"", b""
    for z in ZNAKI:
        l, t, r, b = f.getbbox(z, anchor="ls")
        w, h = r - l, b - t
        im = Image.new("L", (w, h)); ImageDraw.Draw(im).text((-l, -t), z, fill=255, font=f, anchor="ls")
        nagl += struct.pack(">7i", ord(z), h, w, round(f.getlength(z)), -t, l, 0)
        bity += im.tobytes()
    return struct.pack(">6i", len(ZNAKI), 11, px, 0, asc, desc) + nagl + bity

def okladka():
    random.seed(7); im = Image.new("RGB", (300, 300)); p = im.load()
    for y in range(300):
        for x in range(300):
            p[x, y] = (int(120 + 110 * math.sin(x / 70)), int(60 + y * .4), int(170 - y * .3 + 40 * math.sin((x + y) / 50)))
    d = ImageDraw.Draw(im)
    for _ in range(45):
        x, y, r = random.randrange(300), random.randrange(300), random.randrange(8, 45)
        d.ellipse((x-r, y-r, x+r, y+r), fill=tuple(random.randrange(256) for _ in range(3)))
    im = im.filter(ImageFilter.GaussianBlur(1))
    szum = Image.effect_noise((300, 300), 22).convert("RGB")
    im = Image.blend(im, szum, .12)
    d = ImageDraw.Draw(im)
    d.rectangle((0, 0, 299, 299), outline="white", width=3)
    for i, k in enumerate(("red", "lime", "blue", "white", "black")): d.rectangle((20+52*i, 240, 66+52*i, 280), fill=k)
    b = io.BytesIO(); im.save(b, "JPEG", quality=85, subsampling=2, progressive=False); return b.getvalue()

def tab(n, d):
    return f"static const uint8_t {n}[] PROGMEM __attribute__((aligned(4))) = {{\n" + "\n".join(",".join(map(str, d[i:i+32])) + "," for i in range(0, len(d), 32)) + "\n};\n"

out = pathlib.Path(__file__).parent.parent / "wspolne/src/dane_testowe.h"
j = okladka(); a = vlw(sys.argv[1], 28, 700); b = vlw(sys.argv[1], 18, 400)
out.write_text("// Wygenerowane przez narzedzia/generuj_dane.py. Czcionka: Ubuntu Sans (wolna licencja).\n#pragma once\n#include <Arduino.h>\n"
    + tab("CZCIONKA_DUZA", a) + tab("CZCIONKA_MALA", b) + tab("OKLADKA_JPG", j), encoding="utf-8")
print("duza", len(a), "mala", len(b), "jpg", len(j))
