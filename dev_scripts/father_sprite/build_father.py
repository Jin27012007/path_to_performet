"""Builds the protagonist's father overworld sprite in the Emerald NPC (chibi) style.

To keep the exact Emerald proportions (big round head, short body, stubby legs) and its 9 walk
frames, the sprite is painted over the poses of an Emerald adult NPC with no hat (the Devon
employee, graphics/object_events/pics/people/devon_employee.png), region by region:
  * hair: from near black to dark brown;
  * face: eyebrows and stubble along the jaw and chin;
  * suit: red plaid flannel shirt; the tie becomes the white undershirt;
  * waist: leather belt with a brass buckle (front and back views);
  * legs: brown work trousers and boots.
Palette: NPC_2 (graphics/object_events/palettes/npc_2.pal), the same as the base, so it costs no
extra sprite palette in Lilycove.

Output: graphics/object_events/pics/people/lilycove_father.png (+ preview.png next to this script).
"""
import os
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, '..', '..'))
PEOPLE = os.path.join(REPO, 'graphics', 'object_events', 'pics', 'people')
BASE = os.path.join(PEOPLE, 'devon_employee.png')
OUT = os.path.join(PEOPLE, 'lilycove_father.png')
COMPARE = ['fisherman.png', 'devon_employee.png', 'man_1.png', 'hiker.png']

# npc_2 indices: 1 2 3 skin, 4 skin outline, 5 6 brass, 7 boots, 8 9 a reds, b c browns,
# d dark outline, e white, f black
SKIN = {1, 2, 3}
SUIT = {8, 9, 0xa}

# frame: (eye row or None for back views, torso top, belt row or None, first leg row, front view)
FRAMES = {
    0: (18, 21, 27, 28, True),
    1: (None, 20, 27, 28, False),
    2: (18, 22, None, 28, False),
    3: (19, 22, 28, 29, True),
    4: (19, 22, 28, 29, True),
    5: (None, 21, 28, 29, False),
    6: (None, 21, 28, 29, False),
    7: (19, 23, None, 27, False),
    8: (19, 23, None, 27, False),
}


def paint(f, px):
    eye, top, belt, legs, front = FRAMES[f]
    get = lambda x, y: px[y][x] if 0 <= x < 16 and 0 <= y < 32 else 0
    edge = lambda x, y: any(get(x + dx, y + dy) == 0 for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)))
    out = [row[:] for row in px]
    for y in range(32):
        for x in range(16):
            c = px[y][x]
            if not c:
                continue
            if y < top:
                # hair: near black -> dark brown, keeping the outline
                if c in (0xd, 0xc) and not edge(x, y):
                    out[y][x] = {0xd: 0xc, 0xc: 0xb}[c]
            elif y < legs and (belt is None or y < belt):
                if c in SUIT:                                   # plaid flannel
                    if edge(x, y):
                        out[y][x] = 0xa
                    else:
                        v, h = (x % 4 == 1), (y % 3 == 0)
                        out[y][x] = 0xa if (v and h) else (0x8 if (v or h) else 0x9)
                elif c in (6, 7):                               # tie -> white undershirt
                    out[y][x] = 0xe
            elif y == belt:
                if c in SUIT:
                    out[y][x] = 0xd if edge(x, y) else 0xc
            else:                                               # trousers and boots
                if c in (8, 9, 0xa, 0xc, 0xd, 0xf):
                    out[y][x] = {8: 0xb, 9: 0xb, 0xa: 0xc, 0xc: 7, 0xd: 7, 0xf: 0xd}[c]
    if front and belt is not None:                              # brass buckle
        out[belt][7], out[belt][8] = 5, 6
    if eye is not None:
        for x in range(16):
            # eyebrows just above the eyes
            if px[eye][x] == 0xf and px[eye - 1][x] in SKIN:
                out[eye - 1][x] = 0xc
            # stubble: shaded jaw and the chin
            for y in (eye + 1, eye + 2):
                if px[y][x] == 3:
                    out[y][x] = 0xb
            if px[eye + 2][x] == 2:
                out[eye + 2][x] = 3
    return out


def main():
    base = Image.open(BASE)
    bp = base.load()
    im = Image.new('P', base.size)
    im.putpalette(base.getpalette())
    p = im.load()
    for f in range(9):
        px = [[bp[f * 16 + x, y] for x in range(16)] for y in range(32)]
        px = paint(f, px)
        for y in range(32):
            for x in range(16):
                p[f * 16 + x, y] = px[y][x]
    im.save(OUT, transparency=0)

    # preview: the father's 9 frames, then the front frame of some Emerald NPCs for comparison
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
