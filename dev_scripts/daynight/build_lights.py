"""Night lights for Lilycove City: lit windows and glowing street lamps.

Renders the city from its tilesets, takes the glass pixels of each kind of window (inside the
box given in WINDOWS, bluish and brighter than the frame), and writes:
  * graphics/object_events/pics/misc/window_light_<kind>.png  (the glass shape in warm colors)
  * graphics/object_events/palettes/window_light.pal
  * src/data/field_effects/map_lights.h  (sprite templates and the list of lights per map)
Every place in the map where the same metatiles repeat gets the same light. The lights are
sprites spawned by TrySpawnLightSprites (src/event_object_movement.c); they show in the
evening and at night and are immune to the night tint.
"""
import os, struct
from PIL import Image

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
D = os.path.join(ROOT, 'data')
MAP_W, MAP_H = 94, 74
MAP_CONST = 'MAP_LILYCOVE_CITY'

# kind: (x0, y0, x1, y1) inclusive box inside the window frame, in map pixels (one example each)
WINDOWS = {
    'house':     (546, 267, 558, 278),  # brown-roof houses
    'blue':      (77, 317, 88, 327),    # blue houses
    'grey':      (418, 310, 427, 319),
    'arch':      (308, 307, 316, 320),  # lavender house
    'arch_sand': (20, 691, 28, 703),
    'pinkroof':  (38, 805, 46, 815),
    'shop':      (204, 497, 211, 501),  # Dept Store side windows
    'shopdoor':  (252, 497, 289, 508),
    'museum':    (96, 129, 101, 147),
    'musdoor':   (144, 133, 175, 150),
}
# street lamps: (x, y) of the lamp head in map pixels (one example; repeats are found)
LAMP = (181, 662)
LAMP_BOX = (176, 656, 186, 668)  # the lamp head, to find the other lamps

# glass shades (lightest first) -> warm light
PAL = [(0, 0, 0), (255, 252, 224), (255, 240, 168), (252, 220, 120), (248, 196, 96), (240, 176, 80)]


def rdpal(p):
    lines = open(p).read().split('\n')[3:19]
    return [tuple(int(v) for v in l.split()) for l in lines]


def render():
    gt = Image.open(D + '/tilesets/primary/general/tiles.png')
    gm = open(D + '/tilesets/primary/general/metatiles.bin', 'rb').read()
    st = Image.open(D + '/tilesets/secondary/lilycove_city/tiles.png')
    sm = open(D + '/tilesets/secondary/lilycove_city/metatiles.bin', 'rb').read()
    ga = open(D + '/tilesets/primary/general/metatile_attributes.bin', 'rb').read()
    sa = open(D + '/tilesets/secondary/lilycove_city/metatile_attributes.bin', 'rb').read()
    pals = {i: rdpal(D + '/tilesets/primary/general/palettes/%02d.pal' % i) for i in range(6)}
    pals.update({i: rdpal(D + '/tilesets/secondary/lilycove_city/palettes/%02d.pal' % i) for i in range(6, 13)})
    blk = open(D + '/layouts/LilycoveCity/map.bin', 'rb').read()
    mts = [[struct.unpack_from('<H', blk, (y * MAP_W + x) * 2)[0] & 0x3ff for x in range(MAP_W)] for y in range(MAP_H)]
    cache = {}

    def tile(idx):
        t, i = (gt, idx) if idx < 512 else (st, idx - 512)
        w = t.width // 8
        return t.crop(((i % w) * 8, (i // w) * 8, (i % w) * 8 + 8, (i // w) * 8 + 8))

    def metatile(m):
        if m in cache:
            return cache[m]
        md, mi, ma = (gm, m, ga) if m < 512 else (sm, m - 512, sa)
        # top-layer tiles go to BG1 (over the objects) unless the metatile is COVERED
        top_bg1 = (struct.unpack_from('<H', ma, mi * 2)[0] >> 12) != 1
        im = Image.new('RGB', (16, 16))
        over = set()
        for layer in range(2):
            for k in range(4):
                e = struct.unpack_from('<H', md, mi * 16 + (layer * 4 + k) * 2)[0]
                t = tile(e & 0x3ff)
                if e >> 10 & 1:
                    t = t.transpose(Image.FLIP_LEFT_RIGHT)
                if e >> 11 & 1:
                    t = t.transpose(Image.FLIP_TOP_BOTTOM)
                pal = pals.get(e >> 12, [(255, 0, 255)] * 16)
                for y in range(8):
                    for x in range(8):
                        ci = t.getpixel((x, y))
                        if ci or layer == 0:
                            im.putpixel(((k % 2) * 8 + x, (k // 2) * 8 + y), pal[ci])
                            if layer == 1 and ci and top_bg1:
                                over.add(((k % 2) * 8 + x, (k // 2) * 8 + y))
                            elif layer == 1:
                                over.discard(((k % 2) * 8 + x, (k // 2) * 8 + y))
        cache[m] = (im, over)
        return cache[m]

    city = Image.new('RGB', (MAP_W * 16, MAP_H * 16))
    bg1 = set()  # pixels drawn on the top bg layer
    for y in range(MAP_H):
        for x in range(MAP_W):
            im, over = metatile(mts[y][x])
            city.paste(im, (x * 16, y * 16))
            bg1.update((x * 16 + i, y * 16 + j) for i, j in over)
    return city, bg1


def lum(c):
    return c[0] * 3 + c[1] * 6 + c[2]


def is_glass(c):
    # glass is bluish (red <= green <= blue) and brighter than the frames; walls are not
    r, g, b = c
    return r <= g <= b and b - r >= 12 and lum(c) > 1300


def glass_mask(city, box):
    x0, y0, x1, y1 = box
    px = {}
    for x in range(x0, x1 + 1):
        for y in range(y0, y1 + 1):
            c = city.getpixel((x, y))
            if is_glass(c):
                px[(x, y)] = c
    return px


def repeats(city, box):
    """Every pixel offset where the whole box (glass and mullions) repeats exactly."""
    import numpy as np
    arr = np.asarray(city).astype(np.int32)
    key = (arr[:, :, 0] << 16) | (arr[:, :, 1] << 8) | arr[:, :, 2]
    x0, y0, x1, y1 = box
    pat = key[y0:y1 + 1, x0:x1 + 1]
    h, w = pat.shape
    H, W = key.shape
    ok = np.ones((H - h + 1, W - w + 1), bool)
    for j in range(h):
        for i in range(w):
            ok &= key[j:H - h + 1 + j, i:W - w + 1 + i] == pat[j, i]
            if not ok.any():
                return []
    ys, xs = np.nonzero(ok)
    return [(int(x) - x0, int(y) - y0) for x, y in zip(xs, ys)]


def oam_size(w, h):
    for ow, oh, name in [(8, 8, '8x8'), (16, 8, '16x8'), (8, 16, '8x16'), (16, 16, '16x16'), (32, 16, '32x16'), (8, 32, '8x32'), (16, 32, '16x32'), (32, 32, '32x32')]:
        if w <= ow and h <= oh:
            return ow, oh, name
    raise ValueError((w, h))


def main():
    city, bg1 = render()
    pics = os.path.join(ROOT, 'graphics/object_events/pics/misc')
    kinds, lights = [], []
    for kind, box in WINDOWS.items():
        px = glass_mask(city, box)
        shades = sorted(set(px.values()), key=lum, reverse=True)
        # split windows wider than 32 px into chunks
        x0 = min(p[0] for p in px)
        x1 = max(p[0] for p in px)
        chunks = []
        cx = x0
        while cx <= x1:
            chunks.append((cx, min(cx + 31, x1)))
            cx += 32
        for ci, (a, b) in enumerate(chunks):
            part = {p: c for p, c in px.items() if a <= p[0] <= b}
            ys = [p[1] for p in part]
            bx0, by0 = a, min(ys)
            w, h = b - a + 1, max(ys) - by0 + 1
            ow, oh, oname = oam_size(w, h)
            name = kind if len(chunks) == 1 else '%s_%d' % (kind, ci)
            im = Image.new('P', (ow, oh), 0)
            im.putpalette([v for c in PAL + [(0, 0, 0)] * (16 - len(PAL)) for v in c])
            for (x, y), c in part.items():
                rank = shades.index(c) * (len(PAL) - 2) // max(1, len(shades) - 1)
                im.putpixel((x - bx0, y - by0), 1 + rank)
            im.save(os.path.join(pics, 'window_light_%s.png' % name))
            # over the objects (oam priority 1) when the glass is on the top bg layer
            prio = 1 if sum(p in bg1 for p in part) * 2 > len(part) else 2
            kinds.append((name, oname, ow, oh, prio))
            for dx, dy in repeats(city, box):
                cx_, cy_ = bx0 + dx + ow // 2, by0 + dy + oh // 2
                lights.append((cx_ // 16, cy_ // 16, cx_ % 16, cy_ % 16, 'WINDOW_LIGHT_' + name.upper()))
    for dx, dy in repeats(city, LAMP_BOX):
        x, y = LAMP[0] + dx, LAMP[1] + dy
        lights.append((x // 16, y // 16, x % 16, y % 16, 'LIGHT_LAMP'))
    with open(os.path.join(ROOT, 'graphics/object_events/palettes/window_light.pal'), 'w') as f:
        f.write('JASC-PAL\r\n0100\r\n16\r\n')
        for c in PAL + [(0, 0, 0)] * (16 - len(PAL)):
            f.write('%d %d %d\r\n' % c)
    h = ['// Generated by dev_scripts/daynight/build_lights.py; do not edit.', '']
    h.append('enum {')
    h.append('    LIGHT_LAMP,')
    for name, *_ in kinds:
        h.append('    WINDOW_LIGHT_%s,' % name.upper())
    h.append('};')
    h.append('')
    h.append('const u16 gObjectEventPaletteWindowLight[] = INCGFX_U16("graphics/object_events/palettes/window_light.pal", ".gbapal");')
    for name, oname, ow, oh, prio in kinds:
        h.append('static const u32 sWindowLightPic_%s[] = INCGFX_U32("graphics/object_events/pics/misc/window_light_%s.png", ".4bpp");' % (name, name))
        h.append('static const struct SpriteFrameImage sWindowLightImages_%s[] = { {sWindowLightPic_%s, sizeof(sWindowLightPic_%s)} };' % (name, name, name))
    h.append('')
    for oname in sorted(set(k[1] for k in kinds)):
        ow, oh = map(int, oname.split('x'))
        shape = 'SQUARE' if ow == oh else ('H_RECTANGLE' if ow > oh else 'V_RECTANGLE')
        h.append('static const struct OamData sWindowLightOam_%s = {.shape = SPRITE_SHAPE(%s), .size = SPRITE_SIZE(%s), .priority = 2};' % (oname, oname, oname))
    h.append('')
    h.append('// index: the WINDOW_LIGHT_ value - 1')
    h.append('static const struct WindowLightKind sWindowLightKinds[] = {')
    for name, oname, ow, oh, prio in kinds:
        h.append('    {sWindowLightImages_%s, &sWindowLightOam_%s, %d, %d, %d},' % (name, oname, ow, oh, prio))
    h.append('};')
    h.append('')
    h.append('// tile x, tile y, pixel x and y of the light center inside that tile, kind')
    h.append('static const struct MapLight sMapLights_LilycoveCity[] = {')
    for l in sorted(set(lights)):
        h.append('    {%d, %d, %d, %d, %s},' % l)
    h.append('};')
    h.append('')
    h.append('static const struct MapLights sMapLights[] = {')
    h.append('    {%s, sMapLights_LilycoveCity, ARRAY_COUNT(sMapLights_LilycoveCity)},' % MAP_CONST)
    h.append('};')
    open(os.path.join(ROOT, 'src/data/field_effects/map_lights.h'), 'w').write('\n'.join(h) + '\n')
    print(len(kinds), 'kinds,', len(set(lights)), 'lights')
    # preview: the lights painted on the city render
    prev = city.copy()
    for tx, ty, ox, oy, k in set(lights):
        if k == 'LIGHT_LAMP':
            for i in range(-3, 4):
                prev.putpixel((tx * 16 + ox + i, ty * 16 + oy), (255, 0, 0))
            continue
        name, oname, ow, oh, prio = kinds[[('WINDOW_LIGHT_' + n.upper()) for n, *_ in kinds].index(k)]
        im = Image.open(os.path.join(pics, 'window_light_%s.png' % name)).convert('RGBA')
        idx = Image.open(os.path.join(pics, 'window_light_%s.png' % name))
        mask = Image.new('L', idx.size)
        mask.putdata([255 if v else 0 for v in idx.getdata()])
        prev.paste(im.convert('RGB'), (tx * 16 + ox - ow // 2, ty * 16 + oy - oh // 2), mask)
    prev.save(os.path.join(os.environ.get("PREVIEW_DIR", "/tmp"), "lights_preview.png"))


if __name__ == '__main__':
    main()
