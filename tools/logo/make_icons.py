# © 2026 Luca Zanutto x FLOW. Tutti i diritti riservati.
# Questo software e la relativa documentazione sono di proprietà esclusiva del titolare.
# È vietata la riproduzione, distribuzione, modifica o decompilazione non autorizzata.
# Rilasciato sotto Licenza Commerciale Proprietaria.

"""The icon and logo files of Flow Spout Viewer, from the SVGs in resources/:

    python tools/logo/make_icons.py

resources/flow-spout-viewer.ico (16 to 256 px), resources/png/flow-spout-viewer-icona-<n>.png
and the logos as PNG (dark and light background). Needs Pillow and CairoSVG.
"""

import io
from pathlib import Path

import cairosvg
from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
RES = ROOT / "resources"


def render(svg, width):
    return Image.open(io.BytesIO(cairosvg.svg2png(url=str(svg), output_width=width))).convert("RGBA")


def main():
    png = RES / "png"
    png.mkdir(exist_ok=True)
    icon = RES / "flow-spout-viewer-icona.svg"
    sizes = [16, 24, 32, 48, 64, 128, 256, 512, 1024]
    images = {n: render(icon, n) for n in sizes}
    for n, img in images.items():
        img.save(png / f"flow-spout-viewer-icona-{n}.png")
    images[256].save(RES / "flow-spout-viewer.ico", sizes=[(n, n) for n in (16, 24, 32, 48, 64, 128, 256)],
                     append_images=[images[n] for n in (16, 24, 32, 48, 64, 128)])
    for name in ("flow-spout-viewer-logo-scuro", "flow-spout-viewer-logo-chiaro"):
        render(RES / f"{name}.svg", 1400).save(png / f"{name}.png")
    print(RES)


if __name__ == "__main__":
    main()
