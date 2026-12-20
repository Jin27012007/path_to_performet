"""Builds gTileset_ContestStage (data/tilesets/secondary/contest_stage) and the six Contest Hall
layouts from stage_art.paint(): one layout per category (only the valance emblem changes), plus the
generic ContestHall layout (Cool's). Tiles are deduplicated with flips; each 8x8 tile takes the
palette (slots 6..12) that covers its colours."""
import os, struct
from PIL import Image
import stage_art

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, '..', '..'))
TS = os.path.join(REPO, 'data/tilesets/secondary/contest_stage')
LAYOUTS = {'ContestHall': 0, 'ContestHallCool': 0, 'ContestHallBeauty': 1, 'ContestHallCute': 2,
           'ContestHallSmart': 3, 'ContestHallTough': 4}
MW, MH = 15, 11
FIRST_SLOT, NUM_SLOTS = 6, 7

def walkable(mx, my):
    if 3 <= mx <= 11 and 2 <= my <= 5:      # stage floor
        return True
    return mx in (2, 12)                    # aisles

def tiles_of(im):
    px = im.load(); out = {}
    for ty in range(MH * 2):
        for tx in range(MW * 2):
            out[tx, ty] = tuple(px[tx * 8 + x, ty * 8 + y] for y in range(8) for x in range(8))
    return out

def dist(a, b):
    return sum((x - y) ** 2 for x, y in zip(a, b))

def main():
    imgs = {c: stage_art.paint(c) for c in range(5)}
    per = {c: tiles_of(imgs[c]) for c in imgs}
    # ---- palettes: pack the colour sets of the tiles, biggest first ----
    # merge the colour sets two by two (smallest union first) until they fit in the palette slots
    sets = {frozenset(t) for c in per for t in per[c].values()}
    pals = [set(x) for x in sets if not any(x < y for y in sets)]
    while True:
        pals = [p for i, p in enumerate(pals) if not any(p <= q and (p != q or j < i) for j, q in enumerate(pals) if j != i)]
        if len(pals) <= NUM_SLOTS and all(len(p) <= 15 for p in pals):
            break
        best = None
        for i in range(len(pals)):
            for j in range(i + 1, len(pals)):
                u = len(pals[i] | pals[j])
                if u <= 15:
                    k = (u - max(len(pals[i]), len(pals[j])), u)
                    if best is None or k < best[0]:
                        best = (k, i, j)
        if best is None:
            raise SystemExit('colours do not fit: %d sets left' % len(pals))
        _, i, j = best
        pals[i] |= pals[j]; del pals[j]
    pals = [sorted(p) for p in pals]
    print('palettes', len(pals), [len(p) for p in pals])

    def encode(t):
        # palette with the least error, then the indices
        best = None
        for i, p in enumerate(pals):
            err = 0; idx = []
            for c in t:
                k = min(range(len(p)), key=lambda k: dist(p[k], c)); err += dist(p[k], c); idx.append(k + 1)
            if best is None or err < best[0]:
                best = (err, i, tuple(idx))
        return best[1], best[2]

    tiles = [tuple([0] * 64)]       # tile 0 of the secondary set stays empty
    lookup = {tiles[0]: (0, 0, 0)}
    def add(idx):
        rows = [idx[y * 8:(y + 1) * 8] for y in range(8)]
        vars_ = {(0, 0): rows, (1, 0): [r[::-1] for r in rows], (0, 1): rows[::-1], (1, 1): [r[::-1] for r in rows[::-1]]}
        for (h, v), rr in vars_.items():
            key = tuple(x for r in rr for x in r)
            if key in lookup:
                n, h0, v0 = lookup[key]
                return n, h ^ h0, v ^ v0
        tiles.append(idx); lookup[idx] = (len(tiles) - 1, 0, 0)
        return len(tiles) - 1, 0, 0

    metatiles = []; mt_lookup = {}
    layouts = {}
    for name, cat in LAYOUTS.items():
        T = per[cat]; blocks = []
        for my in range(MH):
            for mx in range(MW):
                entry = []
                for q in range(4):
                    tx, ty = mx * 2 + q % 2, my * 2 + q // 2
                    pal, idx = encode(T[tx, ty])
                    n, h, v = add(idx)
                    entry.append((512 + n) | (h << 10) | (v << 11) | ((FIRST_SLOT + pal) << 12))
                entry += [0, 0, 0, 0]       # nothing above the sprites
                key = tuple(entry)
                if key not in mt_lookup:
                    mt_lookup[key] = len(metatiles); metatiles.append(key)
                m = 512 + mt_lookup[key]
                blocks.append(m | (0 if walkable(mx, my) else 1 << 10) | ((3 if walkable(mx, my) else 0) << 12))
        layouts[name] = blocks
    print('tiles', len(tiles), 'metatiles', len(metatiles))
    assert len(tiles) <= 512 and len(metatiles) <= 512

    os.makedirs(os.path.join(TS, 'palettes'), exist_ok=True)
    # tiles.png: 16 tiles per row, indexed, grey ramp palette
    rows = (len(tiles) + 15) // 16
    im = Image.new('P', (128, rows * 8), 0)
    im.putpalette([v for i in range(16) for v in (i * 17, i * 17, i * 17)] + [0] * (240 * 3))
    px = im.load()
    for n, t in enumerate(tiles):
        for y in range(8):
            for x in range(8):
                px[(n % 16) * 8 + x, (n // 16) * 8 + y] = t[y * 8 + x]
    im.save(os.path.join(TS, 'tiles.png'))
    for s in range(16):
        cols = [(0, 0, 0)] * 16
        if FIRST_SLOT <= s < FIRST_SLOT + len(pals):
            p = pals[s - FIRST_SLOT]; cols = [(0, 0, 0)] + p + [(0, 0, 0)] * (15 - len(p))
        with open(os.path.join(TS, 'palettes', '%02d.pal' % s), 'w', newline='\r\n') as f:
            f.write('JASC-PAL\n0100\n16\n' + ''.join('%d %d %d\n' % c for c in cols))
    with open(os.path.join(TS, 'metatiles.bin'), 'wb') as f:
        for m in metatiles:
            f.write(struct.pack('<8H', *m))
    with open(os.path.join(TS, 'metatile_attributes.bin'), 'wb') as f:
        for m in metatiles:
            f.write(struct.pack('<H', 0))    # MB_NORMAL, layer type normal
    for name, blocks in layouts.items():
        with open(os.path.join(REPO, 'data/layouts', name, 'map.bin'), 'wb') as f:
            f.write(struct.pack('<%dH' % len(blocks), *blocks))
    print('num_tiles', len(tiles))

if __name__ == '__main__':
    main()
