"""Contest Hall stage (the room where the MC presents the entries and announces the results).
Emerald's oblique 3/4 view: a wooden stage at the top, a closed red curtain behind it under a
gold-fringed valance, side drapes tied at the dark wings, footlights on the stage lip; in the middle
the judges' table with the three judges seen from behind; a large audience on tiered seats around
it, with carpet aisles. Paints the whole 15x11-block room (240x176 px): `paint(category)`.

Colours are grouped so every 8x8 tile fits one of the 7 BG palettes of a secondary tileset:
curtains/aisles, wood/emblem, two audience palettes (alternate tiers), one per judge."""
import os
from PIL import Image, ImageDraw

W, H = 240, 176

OUT = (40, 24, 40)
CUR = [(72, 16, 32), (120, 24, 40), (168, 40, 48), (208, 64, 64), (240, 120, 104)]
GOLD = [(136, 88, 24), (200, 144, 40), (240, 200, 72), (248, 240, 160)]
WOOD = [(72, 40, 24), (112, 64, 40), (152, 96, 56), (184, 128, 80), (216, 168, 112)]
BACK = [(24, 16, 40), (40, 32, 64), (64, 48, 96), (96, 80, 136)]
CARPET = [(104, 24, 48), (144, 40, 64), (176, 64, 88)]
SKIN = [(248, 208, 168), (208, 152, 112)]
CLOTH_T, WHITE = (232, 232, 216), (248, 248, 248)
EMBLEM = {0: (232, 64, 48), 1: (64, 112, 232), 2: (240, 120, 176), 3: (72, 176, 80), 4: (232, 224, 56)}
# the two audience palettes: (hair colours, clothes colours)
CROWD = [
    ([(48, 40, 48), (120, 72, 40), (216, 168, 64)], [(80, 112, 200), (80, 160, 96), (224, 128, 160)]),
    ([(184, 72, 48), (104, 104, 120), (152, 96, 56)], [(224, 224, 224), (152, 104, 192), (232, 160, 64)]),
]
JUDGES = [   # hair, hair light, coat, coat dark, collar, style (Lis, Otavio, Teo, as on the stage screen)
    ((136, 72, 168), (176, 112, 208), (224, 104, 144), (176, 64, 104), (248, 208, 216), 'long'),
    ((168, 168, 176), (208, 208, 216), (64, 136, 72), (40, 96, 48), WHITE, 'bald'),
    ((208, 112, 48), (240, 160, 80), (48, 152, 160), (32, 104, 112), WHITE, 'short'),
]

FLOOR_X0, FLOOR_X1 = 64, 176        # visible floor between the drapes (columns 4..10)
WING_X0, WING_X1 = 48, 192          # the stage, wings included (columns 3..11)
FLOOR_Y0, LIP_Y = 32, 96            # rows 2..5, lip at the top of row 6
TABLE_X0, TABLE_X1 = 72, 168

SPR = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'sprites')

def _quant(cells, n):
    """Reduce the opaque colours of some RGBA cells to n shared colours (near-black -> OUT)."""
    cols = []
    for c in cells:
        for p in c.get_flattened_data():
            if p[3] >= 128 and max(p[:3]) > 24:
                cols.append(p[:3])
    strip = Image.new('RGB', (len(cols), 1)); strip.putdata(cols)
    q = strip.quantize(colors=n, method=Image.Quantize.MAXCOVERAGE)
    pal = q.getpalette()[:n * 3]; m = dict(zip(cols, (tuple(pal[i * 3:i * 3 + 3]) for i in q.get_flattened_data())))
    out = []
    for c in cells:
        o = Image.new('RGBA', c.size, (0, 0, 0, 0)); po = o.load(); pc = c.load()
        for y in range(c.height):
            for x in range(c.width):
                p = pc[x, y]
                if p[3] >= 128:
                    po[x, y] = (OUT if max(p[:3]) <= 24 else m[p[:3]]) + (255,)
        out.append(o)
    return out

def _audience():
    """The 16 people of sprites/audience_back.png (16x16 cells, 2 rows): one colour group per row."""
    im = Image.open(os.path.join(SPR, 'audience_back.png')).convert('RGBA')
    rows = [[im.crop((i * 16, r * 16, i * 16 + 16, r * 16 + 16)) for i in range(8)] for r in range(2)]
    return [_quant(rows[0], AUD_COLOURS), _quant(rows[1], AUD_COLOURS)]

def _judges():
    """The three judges of sprites/judges_back.png, cut from the generated wall and chairs."""
    im = Image.open(os.path.join(SPR, 'judges_back.png')).convert('RGBA'); p = im.load()
    BG = {(165, 151, 128), (43, 42, 56), (88, 86, 101), (64, 72, 86), (54, 46, 50), (88, 75, 69)}
    out = []
    for j in range(3):
        x0 = j * 32; H = 27
        def kind(x, y):
            c = p[x0 + x, y]
            if c[3] < 128 or c[:3] in BG: return 'bg'
            return 'line' if max(c[:3]) <= 24 else 'fig'
        fig = {(x, y) for x in range(32) for y in range(2, H) if kind(x, y) == 'fig'}
        line = {(x, y) for x in range(32) for y in range(2, H) if kind(x, y) == 'line'
                and any((x + dx, y + dy) in fig for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)))}
        keep = fig | line
        # holes inside the figure stay: flood the outside from the cell border
        seen = set(); st = [(x, y) for x in range(32) for y in (0, H - 1)] + [(x, y) for x in (0, 31) for y in range(H)]
        while st:
            q = st.pop()
            if q in seen or q in keep or not (0 <= q[0] < 32 and 0 <= q[1] < H): continue
            seen.add(q); x, y = q; st += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
        c = Image.new('RGBA', (32, H), (0, 0, 0, 0)); pc = c.load()
        for y in range(H):
            for x in range(32):
                if (x, y) not in seen and (x, y) not in keep and y < 2: continue
                if (x, y) not in seen: pc[x, y] = p[x0 + x, y]
        out.append(_quant([c], JUDGE_COLOURS)[0])
    return out

AUD_COLOURS, JUDGE_COLOURS = 10, 7

def crowd_block(w, h, phase):
    """Tiers of people seen from behind, 16 px each, alternating the two audience colour groups."""
    people = _audience()
    im = Image.new('RGB', (w + 32, h), BACK[0]); d = ImageDraw.Draw(im)
    y = 0; t = 0
    while y < h:
        grp = (t + phase) % 2
        d.rectangle([0, y, w + 31, y + 15], fill=BACK[1]); d.line([0, y, w + 31, y], fill=BACK[2])
        d.rectangle([0, y + 13, w + 31, y + 15], fill=BACK[2])
        d.line([0, y + 13, w + 31, y + 13], fill=BACK[3]); d.line([0, y + 15, w + 31, y + 15], fill=BACK[0])
        x = ((t + phase) % 2) * 7 - 1; k = t * 5 + phase * 3
        while x < w + 32:
            spr = people[grp][(k * 3) % 8]
            im.paste(spr, (x, y), spr)
            x += 15 if k % 3 else 14; k += 1
        y += 16; t += 1
    return im.crop((16, 0, 16 + w, h))

def paint(category=0):
    im = Image.new('RGB', (W, H), BACK[0]); d = ImageDraw.Draw(im); px = im.load()

    # ---- audience: side stands (columns 0-1, 13-14) and the front stands ----
    im.paste(crowd_block(32, H - 24, 0), (0, 24))
    im.paste(crowd_block(32, H - 24, 1), (208, 24))
    im.paste(crowd_block(24, 32, 0), (48, 104))
    im.paste(crowd_block(24, 32, 1), (168, 104))
    im.paste(crowd_block(144, 40, 1), (48, 136))

    # ---- aisles (columns 2 and 12): stepped carpet with gold borders ----
    for ax in (32, 192):
        d.rectangle([ax, 0, ax + 15, H - 1], fill=CARPET[1])
        d.line([ax, 0, ax, H - 1], fill=GOLD[1]); d.line([ax + 15, 0, ax + 15, H - 1], fill=GOLD[1])
        d.line([ax + 1, 0, ax + 1, H - 1], fill=CARPET[0]); d.line([ax + 14, 0, ax + 14, H - 1], fill=CARPET[0])
        for y in range(8, H, 16):
            d.line([ax + 2, y, ax + 13, y], fill=CARPET[2]); d.line([ax + 2, y + 15, ax + 13, y + 15], fill=CARPET[0])
            d.point((ax + 7, y + 8), fill=GOLD[0]); d.point((ax + 8, y + 8), fill=GOLD[0])

    # ---- the stage: dark wings, closed rear curtain, wooden floor ----
    d.rectangle([WING_X0, 0, WING_X1 - 1, LIP_Y - 1], fill=BACK[0])
    for x in range(FLOOR_X0, FLOOR_X1):
        f = (x - FLOOR_X0) % 12
        c = {0: CUR[0], 1: CUR[1], 2: CUR[2], 3: CUR[2], 4: CUR[3], 5: CUR[3], 6: CUR[4], 7: CUR[3], 8: CUR[3], 9: CUR[2], 10: CUR[2], 11: CUR[1]}[f]
        d.line([x, 0, x, FLOOR_Y0 - 1], fill=c)
    cx, cy = (FLOOR_X0 + FLOOR_X1) / 2, 66
    for y in range(FLOOR_Y0, LIP_Y):
        for x in range(FLOOR_X0, FLOOR_X1):
            col = (x - FLOOR_X0) // 8
            seam = (x - FLOOR_X0) % 8 == 7
            joint = (y - FLOOR_Y0 + col * 13) % 40 == 0
            c = WOOD[1] if seam else WOOD[2] if (joint or (x - FLOOR_X0) % 8 == 0) else WOOD[3]
            e = ((x - cx) / 50) ** 2 + ((y - cy) / 26) ** 2       # spotlight
            if e < 1:
                c = WOOD[2] if c == WOOD[1] else WOOD[3] if c == WOOD[2] else WOOD[4]
                if e < 0.4 and c == WOOD[4]: c = GOLD[3]
            px[x, y] = c
    d.line([FLOOR_X0, FLOOR_Y0, FLOOR_X1 - 1, FLOOR_Y0], fill=WOOD[1])
    d.line([FLOOR_X0, FLOOR_Y0 + 1, FLOOR_X1 - 1, FLOOR_Y0 + 1], fill=WOOD[2])

    # ---- side drapes, a full block wide, tied back with a gold rope ----
    def drape(x0, mirror):
        for y in range(0, LIP_Y):
            w = (16 - y // 6) if y < 50 else (8 + (y - 50) // 5)
            w = max(7, min(16, w))
            for i in range(w):
                xx = x0 + i if not mirror else x0 + 15 - i
                f = i % 5
                c = CUR[3] if f in (1, 2) else CUR[2] if f == 3 else CUR[1]
                if i == w - 1: c = CUR[0]
                if f == 1 and y % 9 == 0: c = CUR[4]
                px[xx, y] = c
        a, b = (x0, x0 + 11) if not mirror else (x0 + 4, x0 + 15)
        d.rectangle([a, 48, b, 51], fill=GOLD[1]); d.line([a, 48, b, 48], fill=GOLD[3]); d.line([a, 51, b, 51], fill=GOLD[0])
        tx = b - 2 if not mirror else a
        d.rectangle([tx, 51, tx + 2, 58], fill=GOLD[2]); d.point((tx + 1, 59), fill=GOLD[0])
    drape(WING_X0, False); drape(WING_X1 - 16, True)

    # ---- stage lip (top of row 6): gold edge, dark front, footlights ----
    d.rectangle([WING_X0, LIP_Y, WING_X1 - 1, LIP_Y + 7], fill=WOOD[1])
    d.line([WING_X0, LIP_Y, WING_X1 - 1, LIP_Y], fill=GOLD[3]); d.line([WING_X0, LIP_Y + 1, WING_X1 - 1, LIP_Y + 1], fill=GOLD[1])
    d.line([WING_X0, LIP_Y + 6, WING_X1 - 1, LIP_Y + 6], fill=WOOD[0]); d.line([WING_X0, LIP_Y + 7, WING_X1 - 1, LIP_Y + 7], fill=OUT)
    for x in range(FLOOR_X0 + 8, FLOOR_X1, 16):
        d.rectangle([x - 2, LIP_Y - 2, x + 1, LIP_Y - 1], fill=GOLD[0]); d.line([x - 1, LIP_Y - 2, x, LIP_Y - 2], fill=GOLD[3])
    for x in range(WING_X0 + 4, WING_X1, 16):
        d.rectangle([x, LIP_Y + 3, x + 7, LIP_Y + 4], fill=WOOD[0])

    # ---- valance across the top ----
    for x in range(W):
        f = x % 16
        c = CUR[4] if f == 4 else CUR[3] if 3 <= f <= 6 else CUR[1] if f in (0, 15) else CUR[2]
        d.line([x, 3, x, 12], fill=c)
    for x in range(0, W, 16):
        d.pieslice([x - 1, 4, x + 16, 20], 0, 180, fill=CUR[2]); d.arc([x - 1, 4, x + 16, 20], 0, 180, fill=CUR[0])
        for i in range(2, 15, 2):
            yy = 12 + int(7 * (1 - ((i - 8) / 8.5) ** 2))
            d.line([x + i, yy, x + i, yy + 2], fill=GOLD[2]); d.point((x + i, yy + 3), fill=GOLD[0])
    d.line([0, 0, W - 1, 0], fill=GOLD[0]); d.line([0, 1, W - 1, 1], fill=GOLD[2]); d.line([0, 2, W - 1, 2], fill=GOLD[1])
    # the category emblem: a gold plaque filling block (7, 0)
    ex = 112
    d.rectangle([ex, 0, ex + 15, 15], fill=GOLD[1], outline=GOLD[0])
    d.line([ex + 1, 1, ex + 14, 1], fill=GOLD[3])
    d.ellipse([ex + 3, 3, ex + 12, 12], fill=EMBLEM[category], outline=OUT)
    d.point((ex + 6, 5), fill=GOLD[3])

    # ---- judges' table (row 6 under the lip) and the judges, from behind ----
    d.rectangle([TABLE_X0, 104, TABLE_X1 - 1, 135], fill=BACK[0])
    d.rectangle([TABLE_X0, 104, TABLE_X1 - 1, 111], fill=CLOTH_T, outline=OUT)
    d.line([TABLE_X0 + 1, 105, TABLE_X1 - 2, 105], fill=WHITE)
    d.rectangle([TABLE_X0, 112, TABLE_X1 - 1, 118], fill=CUR[1], outline=OUT)
    d.line([TABLE_X0 + 1, 112, TABLE_X1 - 2, 112], fill=CUR[2])
    for j, spr in enumerate(_judges()):
        jx = TABLE_X0 + j * 32
        d.rectangle([jx + 7, 124, jx + 24, 134], fill=CUR[1], outline=OUT)      # chair back
        d.line([jx + 8, 125, jx + 23, 125], fill=CUR[3])
        im.paste(spr, (jx, 104), spr)
    return im

if __name__ == '__main__':
    import sys
    paint(int(sys.argv[1]) if len(sys.argv) > 1 else 0).resize((W * 3, H * 3), Image.NEAREST).save(sys.argv[2] if len(sys.argv) > 2 else 'stage.png')
