# Zamienia zrzuty PPM na PNG i sklada arkusze po 8. Uzycie: python arkusz.py <katalog>
import pathlib, sys
from PIL import Image, ImageDraw
k = pathlib.Path(sys.argv[1]); p = sorted(k.glob("*.ppm"))
for nr in range(0, len(p), 8):
    a = Image.new("RGB", (4 * 488, 2 * 344), (90, 90, 90)); d = ImageDraw.Draw(a)
    for i, f in enumerate(p[nr:nr + 8]):
        im = Image.open(f); im.save(f.with_suffix(".png")); x, y = i % 4 * 488 + 4, i // 4 * 344 + 20; a.paste(im, (x, y)); d.text((x, y - 14), f.stem, fill="white")
    a.save(k / f"arkusz{nr // 8}.png")
