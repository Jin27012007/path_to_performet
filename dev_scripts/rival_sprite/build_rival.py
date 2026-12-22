"""Builds the Sinnoh rival's overworld sprite (the posh girl staying at the Cove Lily Hotel) in
the Emerald NPC (chibi) style.

To keep the exact Emerald proportions and its 9 walk frames, the sprite is painted over the
poses of the Emerald Beauty (graphics/object_events/pics/people/beauty.png), region by region:
  * hair: platinum (white / lavender) instead of green, with a red bow on top and the side
    locks curled into ringlets at the ends;
  * dress: red with a white frilled hem and a white collar;
  * shoes: navy.
Palette: NPC_3 (graphics/object_events/palettes/npc_3.pal), the same as the base, so it costs
no extra sprite palette in Lilycove (the Rich Boy and Man 2 of the district use it too).

Output: graphics/object_events/pics/people/lilycove_sinnoh_rival.png (+ preview.png here).
"""
import os
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, '..', '..'))
PEOPLE = os.path.join(REPO, 'graphics', 'object_events', 'pics', 'people')
BASE = os.path.join(PEOPLE, 'beauty.png')
OUT = os.path.join(PEOPLE, 'lilycove_sinnoh_rival.png')
COMPARE = ['beauty.png', 'lass.png', 'woman_2.png', 'twin.png']

# npc_3 indices: 1 2 3 skin, 4 skin outline, 5 6 lavender, 7 navy, 8 9 a greens, b c reds,
# d dark red, e white, f black
HAIR = {8, 9, 0xa}
DRESS = {5, 6, 7, 0xe}
SKIN = {1, 2, 3, 4}
HAIR_LIGHT = False


def paint(px):
    get = lambda x, y: px[y][x] if 0 <= x < 16 and 0 <= y < 32 else 0
    edge = lambda x, y: any(get(x + dx, y + dy) == 0 for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)))
    near_hair = lambda x, y: any(get(x + dx, y + dy) in HAIR for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)))
    out = [row[:] for row in px]
    # the dress starts at the first row that has dress colours below the face
    rows = [y for y in range(32) if any(px[y][x] in DRESS and not near_hair(x, y) for x in range(16))]
    top = rows[0] if rows else 32
    # legs and shoes: the last three rows of the pose
    legs = max(y for y in range(32) if any(px[y])) - 2
    for y in range(32):
        for x in range(16):
            c = px[y][x]
            if c in HAIR:                                           # platinum hair
                out[y][x] = 7 if (c == 0xa and edge(x, y)) else {8: 0xe, 9: 5, 0xa: 6}[c] if HAIR_LIGHT else {8: 0xe, 9: 5, 0xa: 7}[c]
            elif c in DRESS:
                if near_hair(x, y) and y < top + 1:                 # hair highlight
                    out[y][x] = 0xe
                elif y >= legs:                                     # shoes
                    out[y][x] = 7 if c in (6, 7) else 5
                else:                                               # red dress
                    out[y][x] = 0xd if (c == 7 or edge(x, y)) else {0xe: 0xb, 5: 0xb, 6: 0xc}[c]
    # white collar on the first dress row, white frilled hem on the last one
    hem = max((y for y in range(top, legs) if any(out[y][x] in (0xb, 0xc) for x in range(16))), default=None)
    for x in range(16):
        if out[top][x] == 0xb:
            out[top][x] = 0xe
        if hem is not None and out[hem][x] in (0xb, 0xc):
            out[hem][x] = 0xe
    # ringlets: the lowest pixel of each side lock turns into a curl (light tip over a shade)
    for x in range(16):
        ys = [y for y in range(32) if out[y][x] in (0xe, 5, 6) and px[y][x] in HAIR]
        if ys and (x <= 2 or x >= 13):
            y = ys[-1]
            out[y][x] = 0xe
            if get(x, y + 1) == 0:
                out[y + 1][x] = 7
    # big red bow on top of the head (two loops and a knot)
    y0 = next(y for y in range(32) if any(out[y][x] for x in range(16)))
    xs = [x for x in range(16) if out[y0][x]]
    cx = (xs[0] + xs[-1]) // 2
    for dx, c in ((-3, 0xd), (-2, 0xd), (1, 0xd), (2, 0xd)):
        out[y0 - 2][cx + dx + 1 if dx > 0 else cx + dx] = c
    for dx, c in ((-3, 0xd), (-2, 0xb), (-1, 0xc), (0, 0xd), (1, 0xd), (2, 0xc), (3, 0xb), (4, 0xd)):
        out[y0 - 1][cx + dx] = c
    for dx, c in ((-2, 0xd), (-1, 0xd), (0, 0xc), (1, 0xc), (2, 0xd), (3, 0xd)):
        if out[y0][cx + dx]:
            out[y0][cx + dx] = c
    return out


def main():
    base = Image.open(BASE)
    bp = base.load()
    im = Image.new('P', base.size)
    im.putpalette(base.getpalette())
    p = im.load()
    for f in range(9):
        px = [[bp[f * 16 + x, y] for x in range(16)] for y in range(32)]
        px = paint(px)
        for y in range(32):
            for x in range(16):
                p[f * 16 + x, y] = px[y][x]
    im.save(OUT, transparency=0)
    others = [Image.open(os.path.join(PEOPLE, n)).convert('RGBA').crop((0, 0, 16, 32)) for n in COMPARE
              if os.path.exists(os.path.join(PEOPLE, n))]
    w = im.width + 8 + 18 * len(others)
    pv = Image.new('RGBA', (w, 32), (115, 197, 164, 255))
    pv.alpha_composite(im.convert('RGBA'))
    for i, o in enumerate(others):
        pv.alpha_composite(o, (im.width + 8 + 18 * i, 0))
    pv.resize((w * 5, 32 * 5), Image.NEAREST).save(os.path.join(HERE, 'preview.png'))
    print('wrote', OUT)


if __name__ == '__main__':
    main()
