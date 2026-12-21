"""Safari Zone adoption pen (Cercado de Adoção): the clearing right behind the Safari Zone entrance
building, with a stone-fenced pen where the six partner Pokémon walk around in the overworld.

The player comes out of the back door of the same Safari Zone building they entered (as in Emerald,
where the Safari door leads out of that building into the Safari South area), so the building
facade is stamped from Emerald's SafariZone_South, and the map uses its tilesets
(gTileset_General + gTileset_Lilycove). The stone fence pieces (the Route 117 garden fence), the
trees and the red flowers are all primary General metatiles, so they keep Emerald's 3/4 look.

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

W, H = 24, 21
T = lambda i, col=0, el=3: i | (col << 10) | (el << 12)
GRASS, FLOWER, SIGN = T(0x001), T(0x004), T(0x003, 1, 0)

# open ground: the clearing plus the Safari building, which runs into the east edge (as in Safari South)
CLEAR = {(x, y) for x in range(2, 22) for y in range(3, 19)}
BX, BY = 14, 13                                     # building: x BX..W-1, rows BY..BY+4; door (BX+2, BY+4)
BUILDING = {(x, y) for x in range(BX, W) for y in range(BY, BY + 5)}
OPEN = CLEAR | BUILDING
M = [[GRASS] * W for _ in range(H)]
for y in range(H):
    for x in range(W):
        if (x, y) in OPEN:
            continue
        left = x % 2 == 0
        if (x, y + 1) in OPEN:                                     # trunks above open ground
            M[y][x] = T(0x1e4 if left else 0x1e5, 1, 0)
        elif (x, y - 1) in CLEAR:                                  # canopy tops over the grass
            M[y][x] = T(0x1ce if left else 0x1cf)
        else:
            t = (0x1d4 if left else 0x1d5) if y % 2 else (0x1dc if left else 0x1dd)
            M[y][x] = T(t, 1, 1)

# the Safari building, back side (SafariZone_South x30.., rows 29-33; its door is at (32, 33))
for j in range(5):
    for i in range(W - BX):
        M[BY + j][BX + i] = south(30 + i, 29 + j)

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
    f.write(struct.pack('<4H', T(0x1d4, 1, 1), T(0x1d5, 1, 1), T(0x1dc, 1, 1), T(0x1dd, 1, 1)))
print('wrote', OUT, '%dx%d' % (W, H), 'door at', (BX + 2, BY + 4))
