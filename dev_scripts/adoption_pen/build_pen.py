"""Safari Zone adoption pen (Cercado de Adoção): the clearing right behind the Safari Zone entrance
building, with a stone-fenced pen where the six partner Pokémon walk around in the overworld.

The player comes out of the back door of the same Safari Zone building they entered (as in Emerald,
where the Safari door leads out of that building into the Safari South area), so the building
facade is stamped from Emerald's SafariZone_South, and the map uses its tilesets
(gTileset_General + gTileset_Lilycove). The stone fence pieces (the Route 117 garden fence), the
trees and the red flowers are all primary General metatiles, so they keep Emerald's 3/4 look.

The wall base pieces of Safari South carry the leaf tips of the trees under that wall; here there is
grass below, so ensure_clean_base() appends to the shared gTileset_Lilycove copies of those pieces
without the tips (same tiles, no new tile). It is idempotent:
re-run this script after anything that rebuilds that tileset (dev_scripts/lilycove_redesign/
festival_tiles.py).

Writes data/layouts/SafariZone_AdoptionPen/{map.bin,border.bin}.
"""
import os, struct

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, '..', '..'))
OUT = os.path.join(REPO, 'data', 'layouts', 'SafariZone_AdoptionPen')
def loader(name, w):
    raw = open(os.path.join(REPO, 'data', 'layouts', name, 'map.bin'), 'rb').read()
    return lambda x, y: struct.unpack_from('<H', raw, (y * w + x) * 2)[0]
r117 = loader('Route117', 60)
south = loader('SafariZone_South', 40)

LILY = os.path.join(REPO, 'data', 'tilesets', 'secondary', 'lilycove')
TREE_TIPS = (0xcc, 0xcd)                            # primary tiles: tips of the canopies under the wall
def ensure_clean_base(ids):
    """Returns {metatile id: id of a copy without the tree tips on its top layer}, appending the
    copies that are missing."""
    mt = open(os.path.join(LILY, 'metatiles.bin'), 'rb').read()
    at = open(os.path.join(LILY, 'metatile_attributes.bin'), 'rb').read()
    metas = [list(struct.unpack_from('<8H', mt, i)) for i in range(0, len(mt), 16)]
    attrs = list(struct.unpack('<%dH' % (len(at) // 2), at))
    out = {}
    for mid in ids:
        m = [0 if q >= 4 and (v & 0x3ff) in TREE_TIPS else v for q, v in enumerate(metas[mid - 0x200])]
        if m not in metas:
            metas.append(m); attrs.append(attrs[mid - 0x200])
        out[mid] = 0x200 + metas.index(m)
    assert len(metas) <= 512, 'gTileset_Lilycove is out of metatiles'
    open(os.path.join(LILY, 'metatiles.bin'), 'wb').write(b''.join(struct.pack('<8H', *m) for m in metas))
    open(os.path.join(LILY, 'metatile_attributes.bin'), 'wb').write(struct.pack('<%dH' % len(attrs), *attrs))
    return out

W, H = 24, 21
T = lambda i, col=0, el=3: i | (col << 10) | (el << 12)
GRASS, FLOWER, SIGN = T(0x001), T(0x004), T(0x003, 1, 0)

# open ground: the clearing plus the Safari building, which runs into the east edge (as in Safari South)
# Emerald trees are two metatiles tall: an upper half on even rows (0x1DC/0x1DD, or 0x1CE/0x1CF over
# grass) and a lower half on odd rows (0x1D4/0x1D5, or the trunk 0x1E4/0x1E5 over grass). So the
# clearing starts and ends on even rows, and the border repeats the same parity.
CLEAR = {(x, y) for x in range(2, 22) for y in range(2, 18)}
BX, BY = 14, 13                                     # building: x BX..W-1, rows BY..BY+4; door (BX+2, BY+4)
BUILDING = {(x, y) for x in range(BX, W) for y in range(BY, BY + 5)}
CLEAR |= {(x, BY - 1) for x in range(BX, W)}        # grass strip above the roof: no tree sits on it
OPEN = CLEAR | BUILDING
M = [[GRASS] * W for _ in range(H)]
for y in range(H):
    for x in range(W):
        if (x, y) in OPEN:
            continue
        left = x % 2 == 0
        if y % 2 == 0:                                            # upper half
            assert y + 1 >= H or (x, y + 1) not in OPEN, 'a tree must end on an odd row: %s' % ((x, y),)
            over_grass = (x, y - 1) in OPEN
            t = (0x1ce if left else 0x1cf) if over_grass else (0x1dc if left else 0x1dd)
            M[y][x] = T(t) if over_grass else T(t, 1, 1)
        else:                                                     # lower half
            assert (x, y - 1) not in OPEN, 'a tree must start on an even row: %s' % ((x, y),)
            trunk = (x, y + 1) in OPEN
            t = (0x1e4 if left else 0x1e5) if trunk else (0x1d4 if left else 0x1d5)
            M[y][x] = T(t, 1, 0 if trunk else 1)

# the Safari building, back side (SafariZone_South x30.., rows 29-33; its door is at (32, 33))
CLEAN = ensure_clean_base((0x31b, 0x31c, 0x32f))
for j in range(5):
    for i in range(W - BX):
        v = south(30 + i, 29 + j)
        # Safari South has trees right under this wall, so its base pieces carry their leaf tips;
        # here there is grass below, so use their clean copies
        v = (v & ~0x3ff) | CLEAN.get(v & 0x3ff, v & 0x3ff)
        M[BY + j][BX + i] = v

# the pen: Route 117 garden fence pieces
TL, TOP, TR = r117(7, 3), r117(8, 3), r117(14, 3)
LEFT, RIGHT = r117(7, 4), r117(14, 4)
BL, BR = r117(7, 7), r117(14, 7)
PX0, PX1, PY0, PY1 = 3, 16, 4, 10                  # corners
for x in range(PX0 + 1, PX1):
    M[PY0][x] = TOP; M[PY1][x] = TOP
for y in range(PY0 + 1, PY1):
    M[y][PX0] = LEFT; M[y][PX1] = RIGHT
M[PY0][PX0], M[PY0][PX1], M[PY1][PX0], M[PY1][PX1] = TL, TR, BL, BR
for x in range(8, 12):                             # gate
    M[PY1][x] = GRASS

for x, y in [(4, 5), (5, 5), (4, 6), (15, 5), (14, 5), (15, 6), (4, 9), (15, 9), (9, 7),
             (2, 4), (17, 4), (2, 8), (19, 6), (20, 6), (20, 7), (18, 9), (19, 10), (2, 12), (3, 12), (2, 13),
             (5, 15), (6, 15), (6, 16), (9, 17), (10, 17), (19, 11), (21, 11)]:
    M[y][x] = FLOWER
M[11][7] = SIGN                                     # "CERCADO DE ADOÇÃO" next to the gate

os.makedirs(OUT, exist_ok=True)
with open(os.path.join(OUT, 'map.bin'), 'wb') as f:
    for row in M:
        f.write(struct.pack('<%dH' % W, *row))
with open(os.path.join(OUT, 'border.bin'), 'wb') as f:
    f.write(struct.pack('<4H', T(0x1dc, 1, 1), T(0x1dd, 1, 1), T(0x1d4, 1, 1), T(0x1d5, 1, 1)))   # even row: upper half
print('wrote', OUT, '%dx%d' % (W, H), 'door at', (BX + 2, BY + 4))
