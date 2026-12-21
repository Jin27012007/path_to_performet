"""Safari Zone adoption pen (Cercado de Adoção): a small clearing in the Safari forest with a
stone-fenced pen, where the six partner Pokémon walk around in the overworld, and the
caretaker's house (the Emerald generic house, as at the Route 117 Day Care) whose door leads back
to the Safari Zone entrance.

Everything is stamped from Emerald's own Route 117 (gTileset_General + gTileset_Mauville): the
fence pieces of its flower gardens, the Day Care house, the trees and the red flowers, so the map
keeps Emerald's 3/4 look.

Writes data/layouts/SafariZone_AdoptionPen/{map.bin,border.bin}.
"""
import os, struct

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, '..', '..'))
OUT = os.path.join(REPO, 'data', 'layouts', 'SafariZone_AdoptionPen')
SRC = open(os.path.join(REPO, 'data', 'layouts', 'Route117', 'map.bin'), 'rb').read()
SW = 60
src = lambda x, y: struct.unpack_from('<H', SRC, (y * SW + x) * 2)[0]

W, H = 22, 20
T = lambda i, col=0, el=3: i | (col << 10) | (el << 12)
GRASS, FLOWER, SIGN = T(0x001), T(0x004), T(0x003, 1, 0)
M = [[GRASS] * W for _ in range(H)]

# clearing inside the forest
CX0, CX1, CY0, CY1 = 2, 20, 3, 18          # x in [CX0, CX1), y in [CY0, CY1)
inside = lambda x, y: CX0 <= x < CX1 and CY0 <= y < CY1
for y in range(H):
    for x in range(W):
        if inside(x, y):
            continue
        left = x % 2 == 0
        if y == CY0 - 1 and CX0 <= x < CX1:                    # trunks right above the clearing
            t = 0x1e4 if left else 0x1e5; M[y][x] = T(t, 1, 0)
        elif y == CY1 and CX0 <= x < CX1:                      # canopy tops over the grass below it
            M[y][x] = T(0x1ce if left else 0x1cf)
        else:
            t = (0x1d4 if left else 0x1d5) if y % 2 else (0x1dc if left else 0x1dd)
            M[y][x] = T(t, 1, 1)

# the pen: Route 117 garden fence pieces
TL, TOP, TR = src(7, 3), src(8, 3), src(14, 3)
LEFT, RIGHT = src(7, 4), src(14, 4)
BL, BR = src(7, 7), src(14, 7)
PX0, PX1, PY0, PY1 = 4, 17, 4, 10           # corners
for x in range(PX0 + 1, PX1):
    M[PY0][x] = TOP; M[PY1][x] = TOP
for y in range(PY0 + 1, PY1):
    M[y][PX0] = LEFT; M[y][PX1] = RIGHT
M[PY0][PX0], M[PY0][PX1], M[PY1][PX0], M[PY1][PX1] = TL, TR, BL, BR
GATE = range(9, 13)
for x in GATE:
    M[PY1][x] = GRASS

# red flowers: corners of the pen and along the house
for x, y in [(5, 5), (6, 5), (5, 6), (16, 5), (15, 5), (16, 6), (5, 9), (16, 9), (10, 7), (11, 7),
             (3, 12), (3, 13), (4, 13), (18, 12), (18, 13), (17, 13), (7, 16), (8, 16), (13, 16), (14, 16),
             (3, 4), (18, 4), (2, 8), (19, 8)]:
    M[y][x] = FLOWER

# caretaker's house: the Route 117 Day Care house (door at (HX + 1, HY + 3))
HX, HY = 9, 12
for j in range(4):
    for i in range(4):
        M[HY + j][HX + i] = src(50 + i, 2 + j)
M[11][14] = SIGN                             # "CERCADO DE ADOÇÃO" next to the gate

os.makedirs(OUT, exist_ok=True)
with open(os.path.join(OUT, 'map.bin'), 'wb') as f:
    for row in M:
        f.write(struct.pack('<%dH' % W, *row))
with open(os.path.join(OUT, 'border.bin'), 'wb') as f:
    f.write(struct.pack('<4H', T(0x1d4, 1, 1), T(0x1d5, 1, 1), T(0x1dc, 1, 1), T(0x1dd, 1, 1)))
print('wrote', OUT, '%dx%d' % (W, H), 'door at', (HX + 1, HY + 3))
