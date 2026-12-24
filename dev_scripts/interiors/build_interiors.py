#!/usr/bin/env python3
"""Builds the Lilycove hotel lobby and the Café Litoral interior.

Both rooms are made only of Emerald's own interior metatiles, so they keep the game's
3/4 view and look:
* Hotel Cove Lily lobby: the Pokémon Center / Pokémon League lobby tileset (orange walls,
  reception counters, sofas, glass tables, potted palms, escalator), laid out as a hotel.
* Café Litoral: the Pretty Petal flower shop tileset (the café outside is the flower shop
  building), with a wooden counter and stools; the round tables with red chairs are the same
  sprites as on the terrace outside (OBJ_EVENT_GFX_LC_TABLE_SET).

Writes data/layouts/<name>/{map.bin,border.bin}. With --preview DIR, also writes a PNG of
each room (sprites included) to DIR.
"""
import os, shutil, struct, sys
HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, '..', '..'))

# ---------------------------------------------------------------- hotel lobby (19 x 12)
# Base: the Pokémon League lobby (EverGrandeCity_PokemonLeague_1F), turned into a hotel lobby:
# the healing machine leaves the reception counter, the Poké Ball rug goes, the dark passage at
# the back is the corridor to the rooms (a bellhop stands in it) and the escalator is blocked.
def hotel():
    src = open(os.path.join(REPO, 'data/layouts/EverGrandeCity_PokemonLeague_1F/map.bin'), 'rb').read()
    W, H = 19, 12
    M = [[struct.unpack_from('<H', src, (y * W + x) * 2)[0] for x in range(W)] for y in range(H)]
    def put(x, y, m, solid=None):
        v = M[y][x]
        if m is not None: v = (v & ~0x3ff) | m
        if solid is not None: v = (v & ~0xC00) | (0xC00 if solid else 0)
        M[y][x] = v
    # reception: the healing machine becomes plain wall and counter
    put(1, 1, 0x213); put(2, 1, 0x213)
    put(1, 2, 0x27d); put(2, 2, 0x27d)
    # the Poké Ball rug in the middle of the floor: plain floor
    for y in range(4, 11):
        for x in range(7, 13):
            if (M[y][x] & 0x3ff) in (0x230, 0x233, 0x238, 0x23b, 0x276, 0x277, 0x27b, 0x27c, 0x27e,
                                     0x27f, 0x286, 0x287, 0x28e, 0x28f, 0x241, 0x242):
                put(x, y, 0x240)
    # potted palms flanking the entrance
    for x in (7, 12): put(x, 10, 0x25e, True); put(x, 11, 0x266, True)
    # the corridor to the rooms: only the bellhop's tile matters, the rest is blocked
    for x in (8, 9, 10, 11): put(x, 2, None, True)
    for x in (9, 10): put(x, 1, None, True)
    # the escalator to the upper floors: guests only
    for y in (6, 7, 8):
        for x in (0, 1): put(x, y, None, True)
    return 'LilycoveCity_Hotel_Lobby', W, H, M, ('primary/building', 'secondary/pokemon_center'), [], 'EverGrandeCity_PokemonLeague_1F'

# ---------------------------------------------------------------- Café Litoral (15 x 9)
# Base: the Pretty Petal flower shop (Route104_PrettyPetalFlowerShop). The counter with the
# cash register stays on the left (the barista stands behind it), the flower planters in the
# middle of the floor make way for round tables with chairs, and stools stand at the counter.
CAFE_TABLES = ((6, 4), (10, 4), (6, 6), (10, 6))       # object centre of each table set (3 x 1 tiles)
def cafe():
    src = open(os.path.join(REPO, 'data/layouts/Route104_PrettyPetalFlowerShop/map.bin'), 'rb').read()
    W, H = 15, 9
    M = [[struct.unpack_from('<H', src, (y * W + x) * 2)[0] for x in range(W)] for y in range(H)]
    def put(x, y, m, solid=None):
        v = M[y][x]
        if m is not None: v = (v & ~0x3ff) | m
        if solid is not None: v = (v & ~0xC00) | (0xC00 if solid else 0)
        M[y][x] = v
    FLOOR = 0x201
    # clear the planters and stools on the shop floor (keep the counter, the shelves at the back
    # and the flower boxes along the right wall)
    for y in range(3, 9):
        for x in range(3, 12):
            if (x, y) != (3, 8): put(x, y, FLOOR, False)        # (3, 8): the door mat
    for (x, y) in ((6, 3), (10, 3)): put(x, y, FLOOR, False)
    for y in range(3, 5): put(11, y, FLOOR, False)
    put(11, 3, FLOOR, False); put(12, 3, FLOOR, False); put(13, 3, FLOOR, False); put(14, 3, FLOOR, False)
    put(12, 4, FLOOR, False); put(13, 4, FLOOR, False); put(14, 4, FLOOR, False)
    # the shadows the shelves at the back cast on the floor
    put(7, 3, 0x22a); put(8, 3, 0x203); put(9, 3, 0x208)
    # stools at the counter
    for y in (3, 5): put(2, y, 0x23d, False)
    # tables: the sprite covers three tiles, all solid
    for (cx, cy) in CAFE_TABLES:
        for x in (cx - 1, cx, cx + 1): put(x, cy, None, True)
    sprites = [('lc_table_set', cx, cy) for (cx, cy) in CAFE_TABLES]
    return 'LilycoveCity_Cafe', W, H, M, ('primary/building', 'secondary/pretty_petal_flower_shop'), sprites, 'Route104_PrettyPetalFlowerShop'

ROOMS = (hotel, cafe)

def sprite_image(name):
    """Decodes a decor sprite: 8x8 tiles stacked in a column, a 32x16 block then a 16x16 one."""
    from PIL import Image
    src = Image.open(os.path.join(REPO, 'graphics/object_events/pics/misc/%s.png' % name))
    im = src.convert('RGBA')
    if src.mode == 'P':                                          # palette index 0 is transparent
        px, ip = im.load(), src.load()
        for y in range(src.height):
            for x in range(src.width):
                if ip[x, y] == 0: px[x, y] = (0, 0, 0, 0)
    out = Image.new('RGBA', (48, 16), (0, 0, 0, 0))
    tiles = [im.crop((0, i * 8, 8, i * 8 + 8)) for i in range(im.height // 8)]
    for i in range(8): out.paste(tiles[i], ((i % 4) * 8, (i // 4) * 8))
    for i in range(4): out.paste(tiles[8 + i], (32 + (i % 2) * 8, (i // 2) * 8))
    return out

def main():
    preview = sys.argv[sys.argv.index('--preview') + 1] if '--preview' in sys.argv else None
    for room in ROOMS:
        name, W, H, M, (prim, sec), sprites, border = room()
        d = os.path.join(REPO, 'data/layouts', name)
        os.makedirs(d, exist_ok=True)
        open(os.path.join(d, 'map.bin'), 'wb').write(b''.join(struct.pack('<H', v) for r in M for v in r))
        shutil.copy(os.path.join(REPO, 'data/layouts', border, 'border.bin'), os.path.join(d, 'border.bin'))   # the base room's border
        print('wrote', name, W, 'x', H)
        if preview:
            sys.path.insert(0, os.path.join(REPO, 'dev_scripts/lilycove_redesign'))
            import render
            from PIL import Image
            mimg, _ = render.build(prim, sec)
            im = Image.new('RGB', (W * 16, H * 16))
            for y in range(H):
                for x in range(W): im.paste(mimg(M[y][x] & 0x3ff), (x * 16, y * 16))
            for (n, cx, cy) in sprites:
                s = sprite_image(n); im.paste(s, (cx * 16 - 16, cy * 16), s)
            im.save(os.path.join(preview, name + '.png'))

if __name__ == '__main__':
    main()
