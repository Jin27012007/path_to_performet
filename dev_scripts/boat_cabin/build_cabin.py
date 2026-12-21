"""Builds the opening's boat cabin (OpeningBoat_Cabin): the room layout and its TV.

The cabin uses the SS Tidal room metatiles (gTileset_InsideShip). This script:
  * draws a CRT TV on a low wooden cabinet, in the Emerald 3/4 view, against the top wall
    (2 x 3 metatiles at x 6-7, y 1-3). Two variants: TV on (the season broadcast: the stage
    with red curtains and the performer, like the intro) and TV off;
  * appends their tiles / metatiles / attributes to gTileset_InsideShip, using the tileset's
    free palette 12 (the TV is composited over the wall and carpet, so it needs one palette);
  * writes the cabin layout (data/layouts/OpeningBoat_Cabin/map.bin).

Re-runnable: the tileset is cut back to its original size (BASE_TILES / BASE_METATILES) first.
Prints the tile count for src/data/tilesets/graphics.h (-num_tiles) and the metatile ids
(METATILE_InsideShip_CabinTv* in include/constants/metatile_labels.h)."""
import os, sys, struct
import numpy as np
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, '..', '..'))
sys.path.insert(0, os.path.join(HERE, '..', 'lilycove_redesign'))
import render as r

TS = os.path.join(REPO, 'data', 'tilesets', 'secondary', 'inside_ship')
LAYOUT = os.path.join(REPO, 'data', 'layouts', 'OpeningBoat_Cabin', 'map.bin')
BASE_TILES, BASE_METATILES = 342, 252
PAL = 12
TV_X, TV_Y = 6, 1                 # top-left metatile of the TV (2 x 3)

W, H = 9, 9
WALL, FLOOR = 0x400, 0x3000       # collision / elevation bits of the map entries
_ = None                          # placeholder for the TV metatiles
ROOM = [
    # wall with the door (x 3-5) and the bed's headboard shelf (x 2)
    [0x236, 0x240, 0x26b, 0x295, 0x263, 0x296, 0x26c, 0x245, 0x201],
    [0x23e, 0x248, 0x273, 0x29d, 0x297, 0x29e, _,     _,     0x201],
    [0x23e, 0x250, 0x251, 0x23a, 0x23b, 0x23b, _,     _,     0x201],
    [0x23e, 0x258, 0x259, 0x23d, 0x238, 0x238, _,     _,     0x201],
    [0x23e, 0x23a, 0x23b, 0x23c, 0x238, 0x238, 0x238, 0x238, 0x201],
    [0x23e, 0x23d, 0x238, 0x238, 0x238, 0x238, 0x238, 0x238, 0x201],
    # table with a chair on each side, bin in the corner
    [0x23e, 0x23d, 0x238, 0x256, 0x257, 0x238, 0x238, 0x238, 0x201],
    [0x23e, 0x23d, 0x260, 0x25e, 0x25f, 0x261, 0x238, 0x262, 0x201],
    [0x201] * 9,
]
# what lies behind the TV (for compositing): wall bottom, carpet under the wall's shadow, carpet
BEHIND = [[0x274, 0x24d], [0x23b, 0x23b], [0x238, 0x238]]
PASSABLE = {0x238, 0x23a, 0x23b, 0x23c, 0x23d}

OUTLINE = (74, 74, 98)                                                   # the tileset's outline
BODY = [(106, 106, 115), (139, 139, 164), (139, 139, 164), (205, 205, 197)]  # dark .. light
WOOD = [(123, 82, 49), (148, 106, 57), (189, 139, 57), (213, 189, 131)]


def draw_tv(on):
    im = Image.new('RGBA', (32, 48), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    # cabinet: top face (3/4 view), front with two doors, little feet and floor shadow
    d.rectangle([1, 46, 30, 47], fill=(189, 90, 65, 255))                 # shadow on the carpet
    d.rectangle([0, 31, 31, 45], fill=OUTLINE + (255,))
    d.rectangle([1, 32, 30, 35], fill=WOOD[3] + (255,))
    d.rectangle([1, 36, 30, 44], fill=WOOD[1] + (255,))
    d.line([1, 36, 30, 36], fill=WOOD[0] + (255,))
    for x0 in (3, 17):
        d.rectangle([x0, 38, x0 + 11, 43], fill=WOOD[2] + (255,), outline=WOOD[0] + (255,))
        d.point((x0 + (9 if x0 == 3 else 2), 40), fill=WOOD[3] + (255,))
    for fx in (2, 27):
        d.rectangle([fx, 45, fx + 2, 46], fill=OUTLINE + (255,))
    # TV body standing on the cabinet
    d.rounded_rectangle([3, 9, 28, 33], radius=3, fill=OUTLINE + (255,))
    d.rounded_rectangle([4, 10, 27, 32], radius=2, fill=BODY[1] + (255,))
    d.rectangle([5, 10, 26, 12], fill=BODY[3] + (255,))                   # top face
    d.line([5, 13, 26, 13], fill=BODY[2] + (255,))
    d.line([4, 32, 27, 32], fill=BODY[0] + (255,))
    # screen
    d.rounded_rectangle([6, 14, 25, 28], radius=2, fill=OUTLINE + (255,))
    if on:
        d.rectangle([7, 15, 24, 27], fill=(255, 255, 255, 255))           # glow
        d.rectangle([8, 16, 23, 25], fill=(74, 74, 98, 255))              # dark stage
        d.polygon([(13, 16), (18, 16), (21, 25), (10, 25)], fill=(213, 189, 131, 255))  # spotlight
        d.rectangle([8, 16, 23, 17], fill=(189, 139, 57, 255))            # valance
        for x in (8, 21):                                                 # curtains
            d.rectangle([x, 16, x + 2, 25], fill=(189, 90, 65, 255))
        d.rectangle([8, 25, 23, 26], fill=(222, 164, 98, 255))            # stage floor
        d.rectangle([13, 20, 15, 24], fill=(222, 123, 82, 255))           # performer
        d.rectangle([13, 18, 14, 19], fill=(123, 82, 49, 255))            # her hair
        d.rectangle([16, 22, 18, 24], fill=(255, 180, 65, 255))           # partner
    else:
        d.rectangle([7, 15, 24, 27], fill=(74, 74, 98, 255))
        d.line([9, 17, 13, 17], fill=BODY[1] + (255,))                    # glint
        d.line([9, 18, 10, 18], fill=BODY[1] + (255,))
    # knobs and the power light
    d.point((24, 30), fill=BODY[3] + (255,)); d.point((21, 30), fill=BODY[3] + (255,))
    d.point((7, 30), fill=((255, 180, 65) if on else (106, 106, 115)) + (255,))
    return im


def background(mimg):
    bg = Image.new('RGB', (32, 48))
    for y, row in enumerate(BEHIND):
        for x, m in enumerate(row):
            bg.paste(mimg(m), (x * 16, y * 16))
    return bg


def main():
    mimg, _mts = r.build('primary/general', 'secondary/inside_ship')
    bg = background(mimg)
    variants, masks = [], []
    for on in (False, True):
        tv = draw_tv(on)
        im = bg.convert('RGBA'); im.alpha_composite(tv); variants.append(im.convert('RGB'))
        masks.append(np.asarray(tv)[:, :, 3] > 0)
    def mixed(k, ox, oy):
        return masks[k][oy:oy + 8, ox:ox + 8].any()
    cols = set()
    for k, v in enumerate(variants):
        a = v.load()
        for ty in range(6):
            for tx in range(4):
                if mixed(k, tx * 8, ty * 8):
                    cols |= {a[tx * 8 + x, ty * 8 + y] for y in range(8) for x in range(8)}
    cols = sorted(cols)
    if len(cols) > 15:
        raise SystemExit('too many colours: %d %s' % (len(cols), cols))
    pal = [(0, 0, 0)] + cols + [(0, 0, 0)] * (15 - len(cols))
    idx = {c: i + 1 for i, c in enumerate(cols)}

    # tiles
    tim = Image.open(os.path.join(TS, 'tiles.png'))
    tp = tim.load()
    tiles = []
    for t in range(BASE_TILES):
        tiles.append(tuple(tp[(t % 16) * 8 + x, (t // 16) * 8 + y] for y in range(8) for x in range(8)))
    lookup = {}
    def add_tile(px):
        if px not in lookup:
            lookup[px] = BASE_TILES + len(tiles) - BASE_TILES
            tiles.append(px)
            lookup[px] = len(tiles) - 1
        return lookup[px]
    mt = bytearray(open(os.path.join(TS, 'metatiles.bin'), 'rb').read()[:BASE_METATILES * 16])
    at = bytearray(open(os.path.join(TS, 'metatile_attributes.bin'), 'rb').read()[:BASE_METATILES * 2])
    ids = []
    for k, v in enumerate(variants):
        a = v.load(); vid = []
        for my in range(3):
            for mx in range(2):
                orig = _mts[BEHIND[my][mx]]
                bot, top = [], []
                for q in range(4):
                    ox, oy = mx * 16 + (q % 2) * 8, my * 16 + (q // 2) * 8
                    if not mixed(k, ox, oy):                              # untouched: original tile
                        bot.append(orig[q]); top.append(orig[4 + q]); continue
                    px = tuple(idx[a[ox + x, oy + y]] for y in range(8) for x in range(8))
                    bot.append((PAL << 12) | (512 + add_tile(px))); top.append(0x1000)
                ent = bot + top
                mt += struct.pack('<8H', *ent)
                at += struct.pack('<H', 0x1000)                           # covered, normal behaviour
                vid.append(0x200 + BASE_METATILES + len(ids) * 6 + len(vid))
        ids.append(vid)
    # write tileset
    n = len(tiles)
    out = Image.new('P', (128, ((n + 15) // 16) * 8))
    out.putpalette(tim.getpalette())
    op = out.load()
    for t, px in enumerate(tiles):
        for k, c in enumerate(px):
            op[(t % 16) * 8 + k % 8, (t // 16) * 8 + k // 8] = c
    out.save(os.path.join(TS, 'tiles.png'))
    open(os.path.join(TS, 'metatiles.bin'), 'wb').write(mt)
    open(os.path.join(TS, 'metatile_attributes.bin'), 'wb').write(at)
    with open(os.path.join(TS, 'palettes', '%02d.pal' % PAL), 'w', newline='\r\n') as f:
        f.write('JASC-PAL\n0100\n16\n' + ''.join('%d %d %d\n' % c for c in pal))
    # layout: the TV starts off (the cabin script turns it on during the opening)
    off = ids[0]
    data = bytearray()
    for y in range(H):
        for x in range(W):
            m = ROOM[y][x]
            if m is None:
                m = off[(y - TV_Y) * 2 + (x - TV_X)]
            data += struct.pack('<H', m | (FLOOR if m in PASSABLE else WALL))
    open(LAYOUT, 'wb').write(data)
    print('colours', len(cols), 'tiles', n, 'metatiles', len(mt) // 16)
    print('TV off', [hex(i) for i in ids[0]])
    print('TV on ', [hex(i) for i in ids[1]])
    # preview
    mimg2, _ = r.build('primary/general', 'secondary/inside_ship')
    pv = Image.new('RGB', (W * 16 * 2, H * 16))
    for k, vid in enumerate(ids):
        for y in range(H):
            for x in range(W):
                m = ROOM[y][x]
                if m is None: m = vid[(y - TV_Y) * 2 + (x - TV_X)]
                pv.paste(mimg2(m), (k * W * 16 + x * 16, y * 16))
    pv.save(os.path.join(HERE, 'cabin_preview.png'))


if __name__ == '__main__':
    main()
