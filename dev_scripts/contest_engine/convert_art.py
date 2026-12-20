#!/usr/bin/env python3
"""Converts the SpriteCook art in dev_scripts/contest_engine/generated/ to GBA data.

stage.png  -> graphics/contest_engine/stage_tiles.png (indexed, 4 palettes of 16, tiles in rows of 16)
              graphics/contest_engine/stage.bin       (32x20 tilemap, tiles from 256, palettes 11-14)
judge_*.png -> graphics/contest_engine/judge_*.png    (64x64, 16 colours, desk aligned with the original judge)

Only the part of the stage that is not covered by the interface boxes is converted (18x14 tiles).
"""
import os, random, struct
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
GEN = os.path.join(ROOT, 'dev_scripts/contest_engine/generated')
OUT = os.path.join(ROOT, 'graphics/contest_engine')

STAGE_X0 = 24          # crop of the generated picture (spotlight under the performer)
TW, TH = 18, 14        # visible tiles
FIRST_TILE = 256       # tiles 256-511 of charblock 0 (where the audience was)
FIRST_PAL = 11
NPAL = 4

def gba(c):
    return tuple((v >> 3) << 3 for v in c[:3])

def dist(a, b):
    return (a[0]-b[0])**2*3 + (a[1]-b[1])**2*4 + (a[2]-b[2])**2*2

def median_cut(pixels, n):
    boxes = [list(pixels)]
    while len(boxes) < n:
        boxes.sort(key=lambda b: -len(b))
        best = None
        for i, b in enumerate(boxes):
            if len(set(b)) < 2:
                continue
            rng = [max(p[k] for p in b) - min(p[k] for p in b) for k in range(3)]
            score = max(rng) * len(b)
            if best is None or score > best[0]:
                best = (score, i, rng.index(max(rng)))
        if best is None:
            break
        _, i, k = best
        b = sorted(boxes.pop(i), key=lambda p: p[k])
        boxes += [b[:len(b)//2], b[len(b)//2:]]
    pal = []
    for b in boxes:
        c = gba(tuple(sum(p[k] for p in b)//len(b) for k in range(3)))
        if c not in pal:
            pal.append(c)
    return pal

def nearest(c, pal):
    return min(range(len(pal)), key=lambda i: dist(c, pal[i]))

def convert_stage():
    src = Image.open(os.path.join(GEN, 'stage.png')).convert('RGB')
    img = src.crop((STAGE_X0, 0, STAGE_X0 + TW*8, TH*8))
    px = img.load()
    tiles = [[gba(px[tx*8+x, ty*8+y]) for y in range(8) for x in range(8)] for ty in range(TH) for tx in range(TW)]
    # cluster tiles into palettes: start by vertical bands, then iterate
    assign = [min(NPAL-1, (i // TW) * NPAL // TH) for i in range(len(tiles))]
    for it in range(6):
        pals = []
        for k in range(NPAL):
            pix = [p for i, t in enumerate(tiles) if assign[i] == k for p in t]
            pals.append(median_cut(pix, 15) if pix else [(0, 0, 0)])
        for i, t in enumerate(tiles):
            errs = [sum(min(dist(p, c) for c in pals[k]) for p in set(t)) for k in range(NPAL)]
            assign[i] = errs.index(min(errs))
    # tiles keep only the colour index (0-15); the four palettes go to a JASC file
    sheet = Image.new('P', (16*8, ((len(tiles)+15)//16)*8))
    pal0 = [(0, 0, 0)] + pals[0] + [(0, 0, 0)] * (15 - len(pals[0]))
    sheet.putpalette([v for c in pal0 for v in c])
    with open(os.path.join(OUT, 'stage.pal'), 'w', newline='\r\n') as f:
        f.write('JASC-PAL\n0100\n%d\n' % (16 * NPAL))
        for k in range(NPAL):
            for c in [(0, 0, 0)] + pals[k] + [(0, 0, 0)] * (15 - len(pals[k])):
                f.write('%d %d %d\n' % c)
    sp = sheet.load()
    tilemap = [0] * (32 * 20)
    for i, t in enumerate(tiles):
        k = assign[i]
        for j, p in enumerate(t):
            sp[(i % 16)*8 + j % 8, (i // 16)*8 + j // 8] = 1 + nearest(p, pals[k])
        tilemap[(i // TW) * 32 + i % TW] = (FIRST_TILE + i) | ((FIRST_PAL + k) << 12)
    sheet.save(os.path.join(OUT, 'stage_tiles.png'))
    with open(os.path.join(OUT, 'stage.bin'), 'wb') as f:
        f.write(struct.pack('<%dH' % len(tilemap), *tilemap))
    # preview
    prev = Image.new('RGB', (TW*8, TH*8))
    pp = prev.load()
    for i, t in enumerate(tiles):
        k = assign[i]
        for j, p in enumerate(t):
            pp[(i % TW)*8 + j % 8, (i // TW)*8 + j // 8] = pals[k][nearest(p, pals[k])]
    prev.save(os.path.join(GEN, 'stage_preview.png'))
    print('stage tiles', len(tiles), 'palettes', [len(p) for p in pals])

def convert_judge(name):
    src = Image.open(os.path.join(GEN, name + '.png')).convert('RGBA')
    bbox = src.getbbox()
    src = src.crop(bbox)
    canvas = Image.new('RGBA', (64, 64))
    # the original judge's desk ends at y 52, centred at x 32
    canvas.paste(src, (32 - src.width // 2, 53 - src.height))
    opaque = [gba(p) for p in canvas.get_flattened_data() if p[3] >= 128]
    pal = median_cut(opaque, 15)
    out = Image.new('P', (64, 64))
    out.putpalette([156, 197, 164] + [v for c in pal for v in c] + [0] * (768 - 3 - 3*len(pal)))
    op = out.load(); cp = canvas.load()
    for y in range(64):
        for x in range(64):
            p = cp[x, y]
            op[x, y] = 0 if p[3] < 128 else 1 + nearest(gba(p), pal)
    out.save(os.path.join(OUT, name + '.png'))
    print(name, len(pal), 'colours')

if __name__ == '__main__':
    convert_stage()
    convert_judge('judge_woman')
    convert_judge('judge_young')
