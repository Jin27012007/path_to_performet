"""Builds the boot intro picture: a CRT TV on a dark background showing a contest broadcast.

TV: drawn here (draw_tv), centred on a plain dark background. Its screen gets the broadcast: the stage of the title art, a performer (the game's aroma
lady trainer pic) with Skitty, an 'AO VIVO' badge and the band where the ticker text scrolls.
At the bottom, the box where the narration is printed. The text itself is drawn by the game
(src/intro_tv.c); this script only makes the BG.

Outputs (graphics/intro_tv/): intro_tv.png / .bin / .pal (4bpp tiles, 32x32 map, 12 palettes) and
intro_tv_preview.png. It also prints the TV screen rectangle used by intro_tv.c."""
import os, sys
import numpy as np
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.join(HERE, '..', '..')
OUT = os.path.join(REPO, 'graphics', 'intro_tv')
sys.path.insert(0, os.path.join(HERE, '..', 'title_screen'))
import build_title as bt

W, H = 240, 160
BAND_H = 12
BOX = (4, 120, 235, 157)          # narration box

def pic(path, pal_path=None):
    p = Image.open(path).crop((0, 0, 64, 64))
    if pal_path:
        L = open(pal_path).read().split()[3:]
        cols = [tuple(int(v) for v in L[i * 3:i * 3 + 3]) for i in range(16)]
    else:
        pl = p.getpalette(); cols = [tuple(pl[i * 3:i * 3 + 3]) for i in range(16)]
    o = Image.new('RGBA', (64, 64), (0, 0, 0, 0)); op = o.load(); pp = p.load()
    for y in range(64):
        for x in range(64):
            if pp[x, y]: op[x, y] = cols[pp[x, y]] + (255,)
    return o

FONT3x5 = {
    'A': ['010', '101', '111', '101', '101'], 'O': ['111', '101', '101', '101', '111'],
    'V': ['101', '101', '101', '101', '010'], 'I': ['111', '010', '010', '010', '111'], ' ': ['000'] * 5,
}

def tiny(d, x, y, s, c):
    for ch in s:
        g = FONT3x5[ch]
        for yy, row in enumerate(g):
            for xx, v in enumerate(row):
                if v == '1': d.point((x + xx, y + yy), fill=c)
        x += 4

BG = (6, 7, 16)                    # the dark background
# the TV set, drawn here (front view, like the Emerald TVs): body, screen, bottom panel
TV = (28, 8, 211, 116)
SCREEN = (41, 19, 158, 74)         # x, y, w, h: the ticker band (bottom 12 px) starts at y 81
BODY, BODY_HI, BODY_SH, OUTLINE = (52, 62, 96), (92, 106, 150), (30, 36, 60), (8, 9, 20)

def draw_tv(im):
    d = ImageDraw.Draw(im)
    x0, y0, x1, y1 = TV
    for fx in (x0 + 22, x1 - 32):                            # feet
        d.rectangle([fx, y1 - 2, fx + 10, y1 + 2], fill=OUTLINE)
        d.rectangle([fx + 1, y1 - 1, fx + 9, y1 + 1], fill=BODY_SH)
    d.rounded_rectangle([x0, y0, x1, y1 - 2], radius=7, fill=BODY, outline=OUTLINE)
    d.line([x0 + 6, y0 + 1, x1 - 6, y0 + 1], fill=BODY_HI)              # top light
    d.line([x0 + 1, y0 + 6, x0 + 1, y1 - 9], fill=BODY_HI)              # left light
    d.line([x0 + 6, y1 - 3, x1 - 6, y1 - 3], fill=BODY_SH)              # bottom shade
    d.line([x1 - 1, y0 + 6, x1 - 1, y1 - 9], fill=BODY_SH)              # right shade
    sx, sy, sw, sh = SCREEN
    d.rounded_rectangle([sx - 4, sy - 4, sx + sw + 3, sy + sh + 3], radius=4, fill=OUTLINE)
    d.rounded_rectangle([sx - 3, sy - 3, sx + sw + 2, sy + sh + 2], radius=3, fill=(18, 20, 36))
    # bottom panel: knobs and LED on the left, speaker grille on the right
    py = sy + sh + 8
    for kx in (x0 + 12, x0 + 24):
        d.ellipse([kx, py, kx + 7, py + 7], fill=OUTLINE)
        d.ellipse([kx + 1, py + 1, kx + 6, py + 6], fill=BODY_SH)
        d.point((kx + 3, py + 2), fill=BODY_HI)
    d.rectangle([x0 + 36, py + 3, x0 + 38, py + 5], fill=(248, 64, 64))
    d.rounded_rectangle([(x0 + x1) // 2 - 14, py + 2, (x0 + x1) // 2 + 14, py + 6], radius=2, fill=BODY_SH)
    for i in range(7):
        gx = x1 - 50 + i * 6
        d.rectangle([gx, py + 1, gx + 3, py + 7], fill=BODY_SH)
        d.line([gx, py + 1, gx + 3, py + 1], fill=OUTLINE)

def compose():
    im = Image.new('RGBA', (W, H), BG + (255,))
    draw_tv(im)
    x0, y0, sw, sh = SCREEN
    # broadcast: the stage of the title art
    stage = Image.open(os.path.join(REPO, 'graphics', 'title_screen', 'ptp_art_source.png')).convert('RGB')
    stage = stage.crop((28, 6, 488, 222)).resize((sw, sh), Image.LANCZOS).convert('RGBA')
    perf = pic(os.path.join(REPO, 'graphics', 'trainers', 'front_pics', 'aroma_lady.png'))
    perf = perf.crop(perf.getbbox())
    sk = pic(os.path.join(REPO, 'graphics', 'pokemon', 'skitty', 'anim_front_gba.png'),
             os.path.join(REPO, 'graphics', 'pokemon', 'skitty', 'normal_gba.pal'))
    sk = sk.crop(sk.getbbox())
    band_y = sh - BAND_H
    stage.alpha_composite(perf, (sw // 2 - perf.width + 6, band_y - perf.height + 8))
    stage.alpha_composite(sk, (sw // 2 + 6, band_y - sk.height + 2))
    d = ImageDraw.Draw(stage)
    # AO VIVO badge
    d.rectangle([2, 2, 40, 10], fill=(200, 24, 40, 255), outline=(255, 255, 255, 255))
    d.ellipse([4, 4, 8, 8], fill=(255, 255, 255, 255))
    tiny(d, 11, 4, 'AO VIVO', (255, 255, 255, 255))
    # ticker band (the text is the game's, on BG1)
    d.rectangle([0, band_y, sw - 1, sh - 1], fill=(24, 32, 88, 255))
    d.line([0, band_y, sw - 1, band_y], fill=(248, 200, 72, 255))
    # CRT feel: darker every other line, brighter centre
    sp = stage.load()
    for y in range(sh):
        for x in range(sw):
            r, g, b, _ = sp[x, y]
            k = 0.86 if y % 2 else 1.0
            sp[x, y] = (int(r * k), int(g * k), int(b * k), 255)
    im.paste(stage, (int(x0), int(y0)))
    # narration box
    d = ImageDraw.Draw(im)
    d.rounded_rectangle(BOX, radius=4, fill=(14, 16, 40, 255), outline=(120, 136, 200, 255))
    d.line([BOX[0] + 3, BOX[1] + 1, BOX[2] - 3, BOX[1] + 1], fill=(40, 48, 96, 255))
    return im.convert('RGB'), (x0, y0, sw, sh, y0 + band_y)

if __name__ == '__main__':
    im, rect = compose()
    print('screen x y w h, band y:', rect)
    bt.NPAL = 12
    bt.build_from(im, OUT, 'intro_tv')
