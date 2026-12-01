#!/usr/bin/env python3
"""Genere src/police.h : caracteres ASCII 32-126 en 6 x 8 points (colonnes, bit 0 en haut) pour l'OLED SSD1306,
a partir de la police pixel unscii-8 fournie avec LVGL (domaine public). Usage : police.py <unscii-8.ttf> > src/police.h"""
import sys
from PIL import Image, ImageDraw, ImageFont
f = ImageFont.truetype(sys.argv[1], 8)
print("/* Police 6 x 8 (unscii-8, domaine public), generee par outils/police.py : ASCII 32 a 126, 6 colonnes par caractere. */")
print("#pragma once\n#include <stdint.h>\nstatic const uint8_t POLICE[95][6] = {")
for c in range(32, 127):
    im = Image.new("1", (8, 8), 0); ImageDraw.Draw(im).text((0, 0), chr(c), font=f, fill=1)
    cols = []
    for x in range(8):
        v = 0
        for y in range(8):
            if im.getpixel((x, y)): v |= 1 << y
        cols.append(v)
    # 8 colonnes -> 6 : on retire les colonnes vides de bord (unscii laisse 1 colonne a droite) ou on garde 1..6
    g = cols[0:6] if not any(cols[6:8]) else cols[1:7]
    print("\t{ " + ", ".join(f"0x{v:02x}" for v in g) + " },  /* " + (chr(c) if c not in (92,) else "antislash") + " */")
print("};")
