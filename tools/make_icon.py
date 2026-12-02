#!/usr/bin/env python3
"""Programmsymbol von GeoBounce: roter Ball mit Glanzlicht, daneben ein
goldener Ring, darunter ein Stueck Ziegelboden - auf durchsichtigem Grund.
Gezeichnet Punkt fuer Punkt in den 16 GEOS-Farben.

Erzeugt GeoBounc/bicon.goh (gross 64x40, normal 48x30, klein 32x20,
Werkzeug 15x15 - alle 4 Bit mit Maske), icon/geobounce-64x40.pcx zum
Nachbearbeiten im Icon-Editor und icon/vorschau.png.
Aufruf:  python3 make_icon.py"""
import os
from PIL import Image

here = os.path.dirname(os.path.abspath(__file__))
GEOS = [(0,0,0),(0,0,170),(0,170,0),(0,170,170),(170,0,0),(170,0,170),(170,85,0),
        (170,170,170),(85,85,85),(85,85,255),(85,255,85),(85,255,255),(255,85,85),
        (255,85,85),(255,255,85),(255,255,255)]
GEOS[13] = (255,85,255)
T = -1
BLACK, DRED, BROWN, LGRAY, DGRAY, LRED, YELLOW, WHITE = 0, 4, 6, 7, 8, 12, 14, 15


def disc(img, cx, cy, r, c):
    for y in range(len(img)):
        for x in range(len(img[0])):
            if (x - cx) ** 2 + (y - cy) ** 2 <= r * r:
                img[y][x] = c


def ell(img, cx, cy, rx, ry, c, inner=None):
    for y in range(len(img)):
        for x in range(len(img[0])):
            d = ((x - cx) / rx) ** 2 + ((y - cy) / ry) ** 2
            if d <= 1.0:
                img[y][x] = c
                if inner and ((x - cx) / inner[0]) ** 2 + ((y - cy) / inner[1]) ** 2 <= 1.0:
                    img[y][x] = T


def icon(W, H, tile, k, tool=False):
    """k = Hoehe des Motivs in Punkten"""
    img = [[T] * W for _ in range(H)]
    if tool:
        disc(img, 7, 7, 6.6, DRED)
        disc(img, 6.4, 6.4, 5.4, LRED)
        disc(img, 5, 4.6, 1.3, WHITE)
        return img
    cx = W // 2
    floor = max(2, round(k * 0.16))
    top = (H - k) // 2
    gy = top + k - floor              # Oberkante Boden
    # Ziegelboden
    for y in range(gy, gy + floor):
        for x in range(round(cx - k * 0.85), round(cx + k * 0.85) + 1):
            if 0 <= x < W:
                img[y][x] = LRED
    step = max(3, round(k * 0.28))
    for x in range(round(cx - k * 0.85), round(cx + k * 0.85) + 1, step):
        for y in range(gy, gy + floor):
            if 0 <= x < W:
                img[y][x] = DRED
    for x in range(round(cx - k * 0.85), round(cx + k * 0.85) + 1):
        if 0 <= x < W:
            img[gy][x] = DRED if k < 24 else BROWN
    # Ring rechts
    rh = (gy - top) * 0.46
    ell(img, cx + k * 0.42, gy - rh - 1, max(1.6, k * 0.14), rh, YELLOW,
        inner=(max(0.6, k * 0.06), rh * 0.7))
    if k >= 24:
        for y in range(len(img)):
            for x in range(len(img[0])):
                if img[y][x] == YELLOW:
                    xx, yy = x - (cx + k * 0.42), y - (gy - rh - 1)
                    if (xx / (k * 0.14)) ** 2 + (yy / rh) ** 2 > 0.72:
                        img[y][x] = BROWN
    # Ball links, springt (etwas ueber dem Boden)
    r = k * 0.36
    bcx, bcy = cx - k * 0.18, gy - r - max(1, k * 0.10)
    disc(img, bcx, bcy, r, DRED)
    disc(img, bcx - 0.6, bcy - 0.6, r - max(1, k * 0.06), LRED)
    disc(img, bcx - r * 0.42, bcy - r * 0.45, max(0.8, r * 0.22), WHITE)
    # Bewegungsstriche
    if k >= 24:
        for i, dy in enumerate((-0.4, 0.0, 0.4)):
            y = round(bcy + r * dy)
            for x in range(round(bcx - r - k * 0.30), round(bcx - r - 2 + (i == 1) * 0)):
                if 0 <= x < W and img[y][x] == T:
                    img[y][x] = DGRAY
    return img


SIZES = [
    ('GBLargeIconMoniker', 'large', 'icon', 64, 40, 40, 34),
    ('GBSmallIconMoniker', 'standard', 'icon', 48, 30, 30, 26),
    ('GBTinyIconMoniker', 'tiny', 'icon', 32, 20, 20, 17),
    ('GBMiniIconMoniker', 'tiny', 'tool', 15, 15, 15, 15),
]


def bitmap(img):
    W = len(img[0])
    out = []
    for row in img:
        for x in range(0, W, 8):
            b = 0
            for k in range(8):
                if x + k < W and row[x + k] != T:
                    b |= 0x80 >> k
            out.append(b)
        for x in range(0, W, 2):
            a = max(row[x], 0)
            b = max(row[x + 1], 0) if x + 1 < W else 0
            out.append((a << 4) | b)
    return out


def fmt(d):
    return ',\n'.join('\t\t' + ', '.join('0x%02x' % v for v in d[i:i + 16])
                      for i in range(0, len(d), 16))


def to_image(img, bg):
    W, H = len(img[0]), len(img)
    im = Image.new('RGB', (W, H), bg)
    for y in range(H):
        for x in range(W):
            if img[y][x] != T:
                im.putpixel((x, y), GEOS[img[y][x]])
    return im


parts = ['/* Erzeugt von tools/make_icon.py - GeoBounce-Symbol (roter Ball, Ring, Ziegel) */\n\n']
imgs = []
for name, size, style, W, H, tile, k in SIZES:
    img = icon(W, H, tile, k, tool=(style == 'tool'))
    imgs.append(img)
    d = bitmap(img)
    parts.append('@visMoniker %s = {\n    size = %s;\n    style = %s;\n    aspectRatio = normal;\n'
                 '    color = color4;\n    cachedSize = %d, %d;\n    gstring {\n'
                 '\tGSDrawBitmapAtCP(%d),\n\tBitmap(%d, %d, BMC_UNCOMPACTED, (BMF_4BIT | BMT_MASK)),\n'
                 '%s,\n\tGSEndString()\n    }\n}\n\n' % (name, size, style, W, H, len(d) + 6, W, H, fmt(d)))
with open(os.path.join(here, '..', 'GeoBounc', 'bicon.goh'), 'w') as f:
    f.write(''.join(parts))

pal = Image.new('P', (64, 40))
flat = []
for c in GEOS:
    flat += list(c)
pal.putpalette(flat + [0] * (768 - len(flat)))
pal.putdata([15 if v == T else v for row in imgs[0] for v in row])
pal.save(os.path.join(here, '..', 'icon', 'geobounce-64x40.pcx'))

row = []
for bg in ((255, 255, 255), (170, 170, 170)):
    ims = [to_image(i, bg).resize((len(i[0]) * 4, len(i) * 4), Image.NEAREST) for i in imgs]
    w = sum(i.width for i in ims) + 20 * len(ims)
    canvas = Image.new('RGB', (w, 170), bg)
    x = 10
    for i in ims:
        canvas.paste(i, (x, 5))
        x += i.width + 20
    row.append(canvas)
prev = Image.new('RGB', (row[0].width, 340))
prev.paste(row[0], (0, 0))
prev.paste(row[1], (0, 170))
prev.save(os.path.join(here, '..', 'icon', 'vorschau.png'))
print('bicon.goh, geobounce-64x40.pcx und vorschau.png geschrieben')
