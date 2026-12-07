#!/usr/bin/env python3
"""Convierte assets/icons/*.png (32x32, PixelLab) en ui/icons_data.c.

Para cada icono genera dos tablas ARGB8888: la de color (tema Platinum) y la
de 1 bit (tema 1984): <nombre>_1bit.png si existe (PixelLab con paleta B/N),
si no, un tramado ordenado hecho aqui (queda peor). El firmware las pre-escala una vez
al arrancar con vecino mas cercano.

    python3 tools/icons2c.py            # escribe ui/icons_data.c
    python3 tools/icons2c.py --preview out.png
"""
import sys
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
NAMES = ["apple", "printer", "pomodoro", "weather", "settings",
         "wx_clear", "wx_cloudy", "wx_fog", "wx_rain", "wx_snow", "wx_storm"]
BAYER = [[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]


def mono(im):
    out = Image.new("RGBA", im.size, (0, 0, 0, 0))
    for y in range(im.height):
        for x in range(im.width):
            r, g, b, a = im.getpixel((x, y))
            if a < 128:
                continue
            lum = 0.299 * r + 0.587 * g + 0.114 * b
            if lum < 70:                       # contornos y sombras duras
                c = 0
            elif lum > 200:                    # brillos y rellenos claros
                c = 255
            else:                              # tonos medios: tramado 4x4
                t = (BAYER[y % 4][x % 4] + 0.5) / 16
                c = 255 if (lum - 70) / 130 > t else 0
            out.putpixel((x, y), (c, c, c, 255))
    return out


def carray(name, im):
    px = []
    for y in range(im.height):
        for x in range(im.width):
            r, g, b, a = im.getpixel((x, y))
            a = 255 if a >= 128 else 0         # alfa binaria: bordes nitidos
            px.append(f"0x{a:02X}{r:02X}{g:02X}{b:02X}" if a else "0")
    rows = ",\n".join("    " + ", ".join(px[i:i + 8]) for i in range(0, len(px), 8))
    return f"static const uint32_t {name}[32 * 32] = {{\n{rows}\n}};\n"


def main():
    icons = {n: Image.open(ROOT / "assets/icons" / f"{n}.png").convert("RGBA") for n in NAMES}
    if "--preview" in sys.argv:
        out = sys.argv[sys.argv.index("--preview") + 1]
        W = Image.new("RGB", (len(NAMES) * 200 + 20, 420), (255, 255, 255))
        for i, n in enumerate(NAMES):
            W.paste(icons[n].resize((192, 192), Image.NEAREST), (10 + i * 200, 10), icons[n].resize((192, 192), Image.NEAREST))
            m = mono(icons[n]).resize((192, 192), Image.NEAREST)
            W.paste(m, (10 + i * 200, 215), m)
        W.save(out)
        return
    parts = ["// GENERADO por tools/icons2c.py desde assets/icons/*.png (PixelLab). No editar.\n",
             "#include <stdint.h>\n\n"]
    for n in NAMES:
        parts.append(carray(f"ICON_{n.upper()}_COLOR", icons[n]))
        one = ROOT / "assets/icons" / f"{n}_1bit.png"
        m = Image.open(one).convert("RGBA") if one.exists() else mono(icons[n])
        parts.append(carray(f"ICON_{n.upper()}_MONO", m))
    parts.append(f"\nconst uint32_t *const ICON_DATA[{len(NAMES)}][2] = {{\n")
    for n in NAMES:
        parts.append(f"    {{ICON_{n.upper()}_MONO, ICON_{n.upper()}_COLOR}},\n")
    parts.append("};\n")
    (ROOT / "ui/icons_data.c").write_text("".join(parts))
    print("ui/icons_data.c escrito")


if __name__ == "__main__":
    main()
