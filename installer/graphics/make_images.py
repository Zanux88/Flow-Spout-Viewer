# © 2026 Luca Zanutto x FLOW. Tutti i diritti riservati.
# Questo software e la relativa documentazione sono di proprietà esclusiva del titolare.
# È vietata la riproduzione, distribuzione, modifica o decompilazione non autorizzata.
# Rilasciato sotto Licenza Commerciale Proprietaria.

"""Images of the Flow Spout Viewer setup wizard, drawn like those of Flow's setup
(installer/graphics/make_images.py in Flow): dark background with the soft
glow, faint timeline bars at the bottom, the icon and the "flow spout viewer" wordmark.

    python installer/graphics/make_images.py

Reads resources/flow-spout-viewer-icona.svg and resources/flow-spout-viewer-logo-scuro.svg
(needs Pillow and CairoSVG) and writes the
24-bit BMPs Inno Setup wants, one per screen scale, next to this file.
"""

import io
import random
import re
from pathlib import Path

import cairosvg
from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = Path(__file__).resolve().parents[2]
OUT = Path(__file__).resolve().parent

SIDE = [(164, 314), (205, 392), (246, 471), (287, 549), (328, 628), (410, 785)]
SMALL = [55, 69, 83, 97, 110, 138]

DARK = (13, 17, 23)        # #0D1117
NAVY = (18, 32, 58)
CYAN = (34, 211, 238)      # #22D3EE
VIOLET = (139, 92, 246)    # #8B5CF6
WHITE = (248, 250, 252)


def mix(a, b, t):
    return tuple(round(x + (y - x) * t) for x, y in zip(a, b))


def svg_image(svg, width):
    return Image.open(io.BytesIO(cairosvg.svg2png(bytestring=svg.encode(), output_width=width))).convert("RGBA")


def icon(size):
    return svg_image((ROOT / "resources" / "flow-spout-viewer-icona.svg").read_text(encoding="utf-8"), size)


def letters():
    """The whole dark wordmark ("flow spout viewer"), trimmed."""
    svg = (ROOT / "resources" / "flow-spout-viewer-logo-scuro.svg").read_text(encoding="utf-8")
    # Only the words, right of the icon tile.
    svg = svg.replace('viewBox="-64 -64 1307 640"', 'viewBox="560 -64 683 640"', 1)
    img = svg_image(svg, 1200)
    return img.crop(img.getbbox())


def font(size):
    for name in ("Inter-SemiBold.otf", "/usr/share/fonts/opentype/inter/Inter-SemiBold.otf",
                 "C:/Windows/Fonts/segoeuib.ttf"):
        try:
            return ImageFont.truetype(name, size)
        except OSError:
            pass
    return ImageFont.load_default(size)


def side_picture(size, word):
    w, h = size
    k = w / 164
    img = Image.new("RGB", size, DARK)
    glow = Image.new("L", size, 0)
    d = ImageDraw.Draw(glow)
    cx, cy, r = w / 2, h * 0.36, w * 0.62
    d.ellipse((cx - r, cy - r, cx + r, cy + r), fill=255)
    glow = glow.filter(ImageFilter.GaussianBlur(w * 0.28))
    img = Image.composite(Image.new("RGB", size, NAVY), img, glow)

    bars = Image.new("RGBA", size, (0, 0, 0, 0))
    d = ImageDraw.Draw(bars)
    rnd = random.Random(7)
    row = max(3, round(7 * k))
    y = h - row * 9
    while y < h - row:
        x = rnd.uniform(-20, 4) * k
        while x < w:
            length = rnd.uniform(18, 60) * k
            colour = mix(CYAN, VIOLET, min(1.0, max(0.0, x / w)))
            alpha = round(rnd.uniform(30, 65) * (1 - (h - y) / (row * 10)) + 20)
            d.rounded_rectangle((x, y, x + length, y + row * 0.55), radius=row * 0.27, fill=colour + (alpha,))
            x += length + rnd.uniform(4, 14) * k
        y += row
    img.paste(bars, (0, 0), bars)

    side = round(w * 0.40)
    ic = icon(side)
    top = round(h * 0.36 - side / 2)
    img.paste(ic, (round((w - side) / 2), top), ic)
    lw = round(w * 0.72)
    lh = round(word.height * lw / word.width)
    lt = word.resize((lw, lh), Image.LANCZOS)
    ly = top + side + round(14 * k)
    img.paste(lt, (round((w - lw) / 2), ly), lt)
    return img


def small_picture(n):
    img = Image.new("RGB", (n, n), DARK)
    side = round(n * 0.86)
    ic = icon(side)
    img.paste(ic, ((n - side) // 2, (n - side) // 2), ic)
    return img


def main():
    word = letters()
    for size in SIDE:
        side_picture(size, word).save(OUT / f"wizard-{size[0]}x{size[1]}.bmp")
    for n in SMALL:
        small_picture(n).save(OUT / f"small-{n}.bmp")
    print(OUT)


if __name__ == "__main__":
    main()
