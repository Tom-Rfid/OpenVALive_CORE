#!/usr/bin/env python3
"""OpenVALive KIDS: its boot picture, 240 x 240 -> profiles/kids/splash.png (then tools/make_splash_picture.py).

    python3 profiles/kids/draw_splash.py --space-grotesk SpaceGrotesk-600.ttf --archivo Archivo-800.ttf \
        --lilita LilitaOne-Regular.ttf

The design validated on 3 December 2026: the orange ground and "OpenVALive" as on every OpenVALive screen (Space
Grotesk 600: "Open" white, "VA" mint, "Live" violet, the i's dot mint), "VIRTUAL ANALOG" in white, then K I D S on
four toy blocks (red, yellow, blue, green; white edge, a soft shadow, each a little turned) and five coloured dots.
The firmware writes the version under it. Fonts: SIL Open Font Licence (Google Fonts, or @fontsource on npm).
"""
import argparse
import pathlib

from PIL import Image, ImageDraw, ImageFont

ap = argparse.ArgumentParser()
ap.add_argument("--space-grotesk", required=True, help="Space Grotesk at weight 600 (static, or the variable font)")
ap.add_argument("--archivo", required=True, help="Archivo at weight 800")
ap.add_argument("--lilita", required=True, help="Lilita One")
ap.add_argument("--out", default=str(pathlib.Path(__file__).resolve().parent / "splash.png"))
a = ap.parse_args()

SS = 4                                          # drawn 4 times bigger, then scaled down: smooth edges
W = 240 * SS
BG, VIO, MINT, WHITE = (238, 90, 36), (58, 28, 140), (90, 200, 160), (255, 255, 255)
BLOCKS = [((230, 57, 70), "K", -7), ((255, 190, 11), "I", 4), ((58, 134, 255), "D", -4), ((43, 178, 76), "S", 7)]
DOTS = [(28, 186, 5, (255, 190, 11)), (212, 182, 6, (58, 134, 255)), (60, 200, 3.5, (43, 178, 76)),
        (186, 204, 4, (230, 57, 70)), (120, 196, 3, WHITE)]


def font(path, px, weight=None):
    f = ImageFont.truetype(path, round(px))
    if weight is not None:
        try:
            f.set_variation_by_axes([weight])   # a variable font: its weight; a static one is already right
        except (OSError, ValueError):
            pass
    return f


def wordmark(im):
    """'OpenVALive' centred, its glyphs' top at y 22; the i's dot mint on a dotless i; 'VIRTUAL ANALOG' under it"""
    d = ImageDraw.Draw(im)
    big = font(a.space_grotesk, 38 * SS, 600)
    parts = [("Open", WHITE), ("VA", MINT), ("L", VIO), ("ı", VIO), ("ve", VIO)]
    width = sum(big.getlength(t) for t, _ in parts)
    x = (W - width) / 2
    top = big.getbbox("OpenVALive")[1]
    y = 22 * SS - top
    for t, c in parts:
        if t == "ı":
            stem = d.textbbox((x, y), t, font=big)
            r = 38 * SS * 0.095
            cx = (stem[0] + stem[2]) / 2
            ltop = d.textbbox((x, y), "L", font=big)[1]
            d.ellipse((cx - r, ltop, cx + r, ltop + 2 * r), fill=MINT)
        d.text((x, y), t, font=big, fill=c)
        x += big.getlength(t)
    sub = font(a.archivo, 13.5 * SS, 800)
    text = "VIRTUAL ANALOG"
    spacing = 3.1 * SS
    sw = sum(sub.getlength(ch) for ch in text) + spacing * (len(text) - 1)
    x = (W - sw) / 2
    for ch in text:
        d.text((x, 71 * SS), ch, font=sub, fill=WHITE, anchor="ls")
        x += sub.getlength(ch) + spacing


def block(colour, letter, angle):
    """one toy block (44 x 50, white edge 3) with its letter, on a transparent tile, turned"""
    lil = font(a.lilita, 40 * SS)
    tile = Image.new("RGBA", (80 * SS, 80 * SS), (0, 0, 0, 0))
    d = ImageDraw.Draw(tile)
    x0, y0 = 18 * SS, 15 * SS
    d.rounded_rectangle((x0, y0 + 5 * SS, x0 + 44 * SS, y0 + 55 * SS), 9 * SS, fill=(0, 0, 0, 51))     # shadow
    d.rounded_rectangle((x0, y0, x0 + 44 * SS, y0 + 50 * SS), 9 * SS, fill=colour, outline=WHITE, width=3 * SS)
    d.text((x0 + 22 * SS, y0 + 40 * SS), letter, font=lil, fill=WHITE, anchor="ms", stroke_width=SS,
           stroke_fill=(90, 40, 20))
    return tile.rotate(-angle, resample=Image.BICUBIC, center=(x0 + 21 * SS, y0 + 24 * SS))


im = Image.new("RGBA", (W, W), BG + (255,))
wordmark(im)
for i, (colour, letter, angle) in enumerate(BLOCKS):
    x = 30 + i * 46
    y = 112 if i % 2 == 0 else 104
    im.alpha_composite(block(colour, letter, angle), ((x - 18) * SS, (y - 15) * SS))
d = ImageDraw.Draw(im)
for x, y, r, c in DOTS:
    d.ellipse(((x - r) * SS, (y - r) * SS, (x + r) * SS, (y + r) * SS), fill=c)
im.convert("RGB").resize((240, 240), Image.LANCZOS).save(a.out)
print(a.out)
