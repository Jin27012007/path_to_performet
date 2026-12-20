"""Background of the new Contest screen (240x160, one 16-colour palette).

Left: the stage seen in Emerald's 3/4 view - back wall, curtains, the judges' booth and a wooden
floor with a spotlight. Right: four participant cards. Bottom: room for the message box.
Writes graphics/contest_engine/stage.png (unique tiles), stage.pal and stage.bin (tilemap, palette 1)."""
import math, os, struct
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, '..', '..', 'graphics', 'contest_engine')
PAL = [(0, 0, 0), (24, 24, 48), (40, 40, 80), (64, 56, 112), (96, 88, 152), (112, 24, 40), (176, 48, 64),
       (224, 104, 104), (240, 200, 80), (168, 120, 40), (112, 72, 40), (160, 104, 56), (208, 152, 96),
       (248, 232, 184), (248, 248, 240), (136, 128, 176)]
OUTL, NAVY, WALL, WALLL, CRD, CR, CRL, GOLD, GOLDD, WDD, WD, WDL, SPOT, CARD, CARDB = range(1, 16)
W, H = 240, 160
STAGE_W = 136
img = Image.new('P', (W, H), NAVY)
img.putpalette([c for rgb in PAL for c in rgb] + [0] * (768 - 48))
px = img.load()

def rect(x0, y0, x1, y1, c):
    for y in range(max(0, y0), min(H, y1)):
        for x in range(max(0, x0), min(W, x1)):
            px[x, y] = c

# header band
rect(0, 0, W, 16, OUTL)
rect(0, 15, W, 16, GOLDD)

# back wall with soft vertical panels
rect(0, 16, STAGE_W, 72, WALL)
for x in range(4, STAGE_W, 16):
    rect(x, 20, x + 1, 64, WALLL)
rect(0, 64, STAGE_W, 66, OUTL)

# judges' booth: three judges behind a long desk
JUDGES = [(34, CRL, GOLD), (68, GOLD, CR), (102, WALLL, NAVY)]   # x centre, hair, coat
for cx, hair, coat in JUDGES:
    # body / coat
    for y in range(36, 46):
        half = 7 + (y - 36) // 3
        rect(cx - half, y, cx + half, y + 1, coat)
    # head
    for y in range(22, 36):
        for x in range(cx - 6, cx + 6):
            if (x - cx + 0.5) ** 2 / 36 + (y - 29) ** 2 / 49 <= 1:
                px[x, y] = WDL
    # hair cap
    for y in range(20, 28):
        for x in range(cx - 7, cx + 7):
            if (x - cx + 0.5) ** 2 / 49 + (y - 26) ** 2 / 36 <= 1 and y < 27:
                px[x, y] = hair
    # eyes
    px[cx - 3, 30] = OUTL; px[cx + 2, 30] = OUTL
    px[cx - 3, 31] = OUTL; px[cx + 2, 31] = OUTL
# desk in 3/4: top face then front face
rect(10, 44, 126, 48, GOLD)
rect(10, 44, 126, 45, SPOT)
rect(10, 48, 126, 56, CRD)
rect(10, 48, 126, 49, CR)
for x in range(18, 126, 24):
    rect(x, 50, x + 8, 54, CR)
rect(9, 44, 10, 56, OUTL); rect(126, 44, 127, 56, OUTL); rect(10, 56, 126, 57, OUTL)

# curtains at both sides, with folds
def curtain(x0, x1, mirror):
    for x in range(x0, x1):
        k = (x - x0) if not mirror else (x1 - 1 - x)
        c = CRL if k % 6 in (1, 2) else (CRD if k % 6 == 5 else CR)
        bottom = 108 - (0 if k > 3 else (4 - k) * 2)
        rect(x, 16, x + 1, bottom, c)
    rect(x0, 16, x1, 20, GOLDD)
    rect(x0, 19, x1, 20, GOLD)
curtain(0, 10, False)
curtain(STAGE_W - 10, STAGE_W, True)
# valance across the top
for x in range(0, STAGE_W):
    d = 20 + int(2 * abs(math.sin(x / 7.0)))
    rect(x, 16, x + 1, d, CR)
    px[x, d] = CRD
rect(0, 16, STAGE_W, 17, GOLD)

# floor: wooden planks seen from above at an angle (3/4), lines converge slightly to the back
for y in range(66, 112):
    t = (y - 66) / 46.0
    for x in range(10, STAGE_W - 10):
        u = x - STAGE_W / 2                              # 3/4 view: parallel boards, no vanishing point
        board = int((u + 200) // 12)
        c = WD if board % 2 else WDL
        if int(u + 200) % 12 == 0:
            c = WDD
        px[x, y] = c
for y in range(66, 112, 9):
    rect(10, y, STAGE_W - 10, y + 1, WDD)
# spotlight ellipse under the performer
for y in range(78, 112):
    for x in range(10, STAGE_W - 10):
        e = ((x - 68) / 44.0) ** 2 + ((y - 100) / 12.0) ** 2
        if e <= 1:
            px[x, y] = SPOT if e < 0.55 or px[x, y] != WDD else WDL
# stage front edge
rect(0, 108, STAGE_W, 112, GOLDD)
rect(0, 108, STAGE_W, 109, GOLD)

# right panel: four participant cards
rect(STAGE_W, 16, W, 112, OUTL)
for i in range(4):
    y0 = 16 + i * 24
    rect(STAGE_W + 1, y0 + 1, W - 1, y0 + 23, CARDB)
    rect(STAGE_W + 2, y0 + 2, W - 2, y0 + 22, CARD)
    rect(STAGE_W + 2, y0 + 2, STAGE_W + 28, y0 + 22, SPOT)     # icon slot

# bottom: dark floor under the message box
rect(0, 112, W, H, OUTL)

os.makedirs(OUT, exist_ok=True)
# unique tiles (with flips) and the tilemap
tiles, index, tmap = [], {}, []
for ty in range(H // 8):
    for tx in range(W // 8):
        t = tuple(tuple(px[tx * 8 + x, ty * 8 + y] for x in range(8)) for y in range(8))
        found = None
        for hf in (0, 1):
            for vf in (0, 1):
                v = t
                if hf: v = tuple(r[::-1] for r in v)
                if vf: v = v[::-1]
                if v in index:
                    found = (index[v], hf, vf); break
            if found: break
        if not found:
            index[t] = len(tiles); tiles.append(t); found = (index[t], 0, 0)
        n, hf, vf = found
        tmap.append(n | (hf << 10) | (vf << 11) | (1 << 12))
cols = 16
rows = (len(tiles) + cols - 1) // cols
sheet = Image.new('P', (cols * 8, rows * 8), 0)
sheet.putpalette(img.getpalette())
sp = sheet.load()
for i, t in enumerate(tiles):
    for y in range(8):
        for x in range(8):
            sp[(i % cols) * 8 + x, (i // cols) * 8 + y] = t[y][x]
sheet.save(os.path.join(OUT, 'stage.png'))
with open(os.path.join(OUT, 'stage.bin'), 'wb') as f:
    rows_ = [tmap[r * (W // 8):(r + 1) * (W // 8)] + [0x1000] * 2 for r in range(H // 8)]   # GBA maps are 32 wide
    f.write(b''.join(struct.pack('<H', v) for row in rows_ for v in row))
with open(os.path.join(OUT, 'stage.pal'), 'w') as f:
    f.write('JASC-PAL\r\n0100\r\n16\r\n' + ''.join('%d %d %d\r\n' % c for c in PAL))
img.convert('RGB').resize((W * 2, H * 2), Image.NEAREST).save(os.path.join(HERE, 'stage_preview.png'))
print('tiles', len(tiles))
