#!/usr/bin/env python3
"""OpenVALive's logo as a picture, at any size (the boot screen's logo 5C, tools/make_splash.py, without the version).

    python3 tools/render_logo.py --space-grotesk SpaceGrotesk[wght].ttf --archivo Archivo[wdth,wght].ttf --size 2048 out.png

The same layout as the 240 x 240 screen, every length times size / 240. Fonts: github.com/google/fonts (ofl/spacegrotesk,
ofl/archivo), SIL Open Font Licence. --clear: a transparent ground in place of the orange one."""
import argparse, math
from PIL import Image, ImageDraw, ImageFont

ap = argparse.ArgumentParser()
ap.add_argument("--space-grotesk", required=True)
ap.add_argument("--archivo", required=True)
ap.add_argument("--size", type=int, default=1024)
ap.add_argument("--clear", action="store_true")
ap.add_argument("out")
a = ap.parse_args()
SS = 3                                       # drawn 3 times bigger, then scaled down: smooth edges
S = a.size * SS / 240.0
BG, VIO, MINT, WHITE = (238, 90, 36), (58, 28, 140), (90, 200, 160), (255, 255, 255)

def font(path, px, axes):
    f = ImageFont.truetype(path, max(1, round(px)))
    f.set_variation_by_axes(axes)
    return f

big_px = 48
while True:
    BIG = font(a.space_grotesk, big_px * S, [600])
    if BIG.getlength("OpenVALive") <= 212 * S or big_px <= 30:
        break
    big_px -= 1
SUB = font(a.archivo, 15 * S, [800, 125])
TITLE_TOP, SUB_GAP, INSET, VERSION_TOP, MARK = 52 * S, 9 * S, 3 * S, 212 * S, 98 * S
W = a.size * SS

im = Image.new("RGBA", (W, W), (0, 0, 0, 0) if a.clear else BG + (255,))
d = ImageDraw.Draw(im)
probe = Image.new("L", (round(400 * S), round(120 * S)), 0)
ImageDraw.Draw(probe).text((0, 0), "OpenVALıve", font=BIG, fill=255)
bx0, by0, bx1, by1 = probe.getbbox()
w_open, w_va = BIG.getlength("Open"), BIG.getlength("VA")
tx, ty = (W - (bx1 - bx0)) / 2 - bx0, TITLE_TOP - by0
title_l, title_r, title_b = tx + bx0, tx + bx1, TITLE_TOP + (by1 - by0)
d.text((tx, ty), "Open", font=BIG, fill=WHITE)
d.text((tx + w_open, ty), "VA", font=BIG, fill=MINT)
d.text((tx + w_open + w_va, ty), "Lıve", font=BIG, fill=VIO)
live_top = ImageDraw.Draw(Image.new("L", (W, W))).textbbox((tx + w_open + w_va, ty), "Lıve", font=BIG)[1]
xi = tx + w_open + w_va + BIG.getlength("L") + BIG.getlength("ı") / 2
r = big_px * S * 0.095
d.ellipse((xi - r, live_top, xi + r, live_top + 2 * r), fill=MINT)

letters = "VIRTUAL ANALOG"
widths = [SUB.getlength(c) for c in letters]
gap = (title_r - title_l - INSET - sum(widths)) / (len(letters) - 1)
x = title_l + INSET
for c, w in zip(letters, widths):
    d.text((x, title_b + SUB_GAP), c, font=SUB, fill=MINT, anchor="la")
    x += w + gap
sub_b = d.textbbox((title_l, title_b + SUB_GAP), letters, font=SUB, anchor="la")[3]

mx = (W - MARK) / 2
my = sub_b + (VERSION_TOP - sub_b - MARK) / 2
k = MARK / 120.0
def bez(p0, p1, p2, p3, n=48):
    return [tuple((1 - t) ** 3 * q0 + 3 * (1 - t) ** 2 * t * q1 + 3 * (1 - t) * t ** 2 * q2 + t ** 3 * q3
                  for q0, q1, q2, q3 in zip(p0, p1, p2, p3)) for t in (i / n for i in range(n + 1))]
curve = [(12, 64), (46, 64)] + bez((46, 64), (58, 64), (60, 30), (70, 30))[1:] + bez((70, 30), (80, 30), (84, 72), (108, 102))[1:]
wave, x = [], 12.0
while x <= 108.0:
    t = (x - 12.0) / 96.0
    amp = 20.0 * (0.62 + 0.38 * math.sin(2 * math.pi * (t * 1.3 + 0.15)))
    wave.append((x, 66.0 - amp * math.sin(2 * math.pi * t * 2.6) + 1.6 * math.sin(x * 91.7) * math.cos(x * 37.3 + 1.1)))
    x += 1.5
split = next(i for i, (x, _) in enumerate(wave) if x >= 76)
P = lambda pts: [(mx + x * k, my + y * k) for x, y in pts]

def line(pts, half, col):
    pts = P(pts)
    d.line(pts, fill=col, width=round(2 * half))
    for x, y in pts:                            # round joins and ends
        d.ellipse((x - half, y - half, x + half, y + half), fill=col)

line(wave[:split + 1], 3.0 * k, MINT)
line(curve, 4.5 * k, VIO)
line(wave[split:], 3.0 * k, MINT)
cx, cy, cr = mx + 70 * k, my + 30 * k, 9.5 * k
d.ellipse((cx - cr, cy - cr, cx + cr, cy + cr), fill=WHITE)
im = im.resize((a.size, a.size), Image.LANCZOS)
im.save(a.out, optimize=True)
print(a.out, a.size)
