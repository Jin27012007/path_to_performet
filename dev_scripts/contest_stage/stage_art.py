"""Contest Hall stage (the room where the MC presents the entries and announces the results).
Emerald's oblique 3/4 view: a wooden stage at the top, a closed red curtain behind it under a
gold-fringed valance, side drapes tied at the dark wings, footlights on the stage lip; in the middle
the judges' table with the three judges seen from behind; a large audience on tiered seats around
it, with carpet aisles. Paints the whole 15x11-block room (240x176 px): `paint(category)`.

The audience and the judges are Emerald's own overworld NPCs seen from behind, one NPC palette
group per tier. Colours are grouped so every 8x8 tile fits one of the 7 BG palettes of a secondary tileset:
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

PEOPLE = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'graphics', 'object_events', 'pics', 'people')
# Emerald's own overworld NPCs, seen from behind (frame 1 of each sheet), grouped by the NPC palette they use:
# each seat (one 16x16 cell) takes one group, so the crowd keeps the game's own colours and shading.
GROUPS = [
    'boy_1 girl_2 man_1 man_2 woman_2 old_woman beauty picnicker camper rich_boy gentleman black_belt',
    'boy_2 woman_1 woman_4 fat_man youngster sailor hiker school_kid_m bug_catcher',
    'boy_3 man_4 expert_m expert_f maniac psychic_m reporter_f reporter_m hex_maniac artist',
    'girl_1 girl_3 man_3 woman_3 woman_5 pokefan_m pokefan_f twin fisherman',
]
JUDGE_NPCS = [('lass', 2), ('old_man', 2), ('reporter_m', 2)]   # Lis, Otavio, Teo
# The judges and their table share one BG palette: the judges all come from NPC group 2 and the table is
# painted with that group's own colours (white cloth, grey shading, pink skirt), so these colours are kept.
JUDGE_GROUP = 2
FORCE_KEEP = {2: [1, 2, 3, 4, 8, 9, 10, 11, 12, 13, 14, 15]}
CROWD_ROWS = (10, 26)      # the part of the back frame a seated person shows (head and shoulders)
JUDGE_ROWS = (10, 27)       # head and torso: seated, the legs are under the chair
NPC_COLOURS = 12           # per group, with 3 tier colours: one 15-colour BG palette

def _frame(name, frame, rows):
    p = Image.open(os.path.join(PEOPLE, name + '.png'))
    return p.crop((frame * 16, rows[0], frame * 16 + 16, rows[1]))

_groups_cache = {}
def _groups():
    """Per NPC palette group: {'back': [...], 'side': [...] (facing left), 'judges': {name: crop}},
    RGBA crops with the group's colours reduced to NPC_COLOURS."""
    if _groups_cache: return _groups_cache['g']
    out = []
    for g, names in enumerate(GROUPS):
        names = names.split()
        back = [_frame(n, 1, CROWD_ROWS) for n in names]
        side = [_frame(n, 2, CROWD_ROWS) for n in names]
        jcrops = {n: _frame(n, 1, JUDGE_ROWS) for n, jg in JUDGE_NPCS if jg == g}
        pal = back[0].getpalette()[:48]; col = [tuple(pal[i * 3:i * 3 + 3]) for i in range(16)]
        use = [0] * 16
        for c in back + side + list(jcrops.values()):
            for v in c.get_flattened_data(): use[v] += 1
        used = [i for i in range(1, 16) if use[i]]
        keep = FORCE_KEEP.get(g) or sorted(used, key=lambda i: -use[i])[:NPC_COLOURS]
        remap = {i: (i if i in keep else min(keep, key=lambda k: sum((x - y) ** 2 for x, y in zip(col[i], col[k])))) for i in range(1, 16)}
        def rgba(c):
            o = Image.new('RGBA', c.size, (0, 0, 0, 0)); po = o.load(); pc = c.load()
            for y in range(c.height):
                for x in range(c.width):
                    if pc[x, y]: po[x, y] = col[remap[pc[x, y]]] + (255,)
            return o
        out.append({'back': [rgba(c) for c in back], 'side': [rgba(c) for c in side],
                    'judges': {n: rgba(c) for n, c in jcrops.items()}, 'col': col})
    _groups_cache['g'] = out
    return out

def _rand(*k):
    h = 2166136261
    for v in k:
        h = ((h ^ (v & 0xFFFFFFFF)) * 16777619) & 0xFFFFFFFF
    return h

def bench(d, x0, x1, y):
    """One 16 px row of seats: the seat backs people sit against."""
    d.rectangle([x0, y, x1 - 1, y + 15], fill=BACK[1])
    d.line([x0, y, x1 - 1, y], fill=BACK[2])
    d.rectangle([x0, y + 12, x1 - 1, y + 14], fill=BACK[2])
    d.line([x0, y + 15, x1 - 1, y + 15], fill=BACK[0])

def seat(im, x, y, view, key, empty=0):
    """A seated NPC in one 16x16 cell (a single palette group): 'back', 'left' or 'right' facing."""
    r = _rand(*key)
    if r % 100 < empty: return
    grp = _groups()[(r >> 8) % len(GROUPS)]
    pool = grp['back'] if view == 'back' else grp['side']
    spr = pool[(r >> 16) % len(pool)]
    if view == 'right': spr = spr.transpose(Image.FLIP_LEFT_RIGHT)
    im.paste(spr, (x, y), spr)

def paint(category=0):
    im = Image.new('RGB', (W, H), BACK[0]); d = ImageDraw.Draw(im); px = im.load()

    # ---- audience: side stands (columns 0-1, 13-14) and the front stands ----
    # side stands (columns 0-1 and 13-14): two seats per row, people in profile facing the stage
    for y in range(32, H, 16):
        bench(d, 0, 32, y); bench(d, 208, 240, y)
        for c in range(2):
            seat(im, c * 16, y, 'right', (1, c, y), 15)
            seat(im, 208 + c * 16, y, 'left', (2, c, y), 15)
    # the boxes beside the judges and the front stands: people seen from behind, one per seat
    for y in (104, 120):
        bench(d, 48, 72, y); bench(d, 168, 192, y)
        seat(im, 52, y, 'back', (3, y)); seat(im, 172, y, 'back', (4, y))
    for y in (136, 152, 168):
        bench(d, 48, 192, y)
        for x in range(48, 192, 16):
            seat(im, x, y, 'back', (5, x, y), 10)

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

    # ---- judges' table (row 6 under the lip) and the judges seated at it, from behind ----
    # 3/4 view: the cloth-covered top, the pleated skirt facing the camera, and the judges in front of it
    # (heads and shoulders over the top), the chair backs covering their lower backs.
    groups = _groups(); C = groups[JUDGE_GROUP]['col']
    WHT, LG, MG, DG = C[14], C[11], C[12], C[13]
    PK, PKD, PKK, BLK = C[8], C[9], C[10], C[15]
    X0, X1 = TABLE_X0, TABLE_X1 - 1
    d.rectangle([X0, 104, X1, 135], fill=BACK[0])
    d.rectangle([X0, 128, X1, 135], fill=BACK[1]); d.line([X0, 128, X1, 128], fill=BACK[2])
    d.line([X0, 134, X1, 134], fill=BACK[2]); d.line([X0, 135, X1, 135], fill=BACK[0])
    # top: white cloth, grey far edge and shading toward the near edge
    d.rectangle([X0, 104, X1, 115], fill=WHT)
    d.line([X0, 104, X1, 104], fill=DG); d.line([X0, 105, X1, 105], fill=LG)
    d.line([X0, 114, X1, 114], fill=LG); d.line([X0, 115, X1, 115], fill=MG)
    d.line([X0, 104, X0, 115], fill=DG); d.line([X1, 104, X1, 115], fill=DG)
    # papers and a score panel between the seats (in front of each judge the top is hidden by them)
    for j in range(2):
        gx = X0 + 24 + j * 32                     # the gap between judge j and judge j + 1
        d.rectangle([gx + 1, 107, gx + 7, 112], fill=WHT, outline=LG)
        d.line([gx + 2, 109, gx + 6, 109], fill=MG); d.line([gx + 2, 111, gx + 5, 111], fill=MG)
        d.rectangle([gx + 9, 106, gx + 15, 110], fill=PKK, outline=BLK)
        d.point((gx + 11, 108), fill=PK); d.point((gx + 13, 108), fill=WHT)
    for gx in (X0 + 1, X1 - 6):                 # a bell at each end of the table
        d.ellipse([gx, 107, gx + 5, 111], fill=LG, outline=DG); d.point((gx + 2, 106), fill=DG)
    # the pleated pink skirt
    d.rectangle([X0, 116, X1, 127], fill=PKD)
    d.line([X0, 116, X1, 116], fill=PK); d.line([X0, 117, X1, 117], fill=PK)
    for x in range(X0 + 3, X1, 6):
        d.line([x, 118, x, 126], fill=PKK); d.line([x + 1, 118, x + 1, 125], fill=PK)
    for x in range(X0, X1 + 1):
        if (x - X0) % 6 in (2, 3): d.point((x, 127), fill=PKK)
    d.line([X0, 127, X1, 127], fill=PKK); d.line([X0, 116, X0, 127], fill=BLK); d.line([X1, 116, X1, 127], fill=BLK)
    # judges and their chairs
    for j, (name, g) in enumerate(JUDGE_NPCS):
        spr = groups[g]['judges'][name]; jx = X0 + 8 + j * 32
        im.paste(spr, (jx, 101), spr)
        # chair: the backrest covers the judge's waist, the seat shows at its sides, legs to the floor
        d.rectangle([jx - 1, 125, jx + 16, 128], fill=DG, outline=BLK)            # seat
        d.line([jx, 125, jx + 15, 125], fill=MG)
        d.rectangle([jx + 1, 119, jx + 14, 129], fill=MG, outline=BLK)            # backrest
        d.line([jx + 2, 120, jx + 13, 120], fill=LG); d.line([jx + 2, 121, jx + 2, 128], fill=LG)
        d.line([jx + 2, 128, jx + 13, 128], fill=DG); d.line([jx + 13, 121, jx + 13, 127], fill=DG)
        d.rectangle([jx + 4, 122, jx + 11, 126], fill=PKD); d.line([jx + 4, 122, jx + 11, 122], fill=PK)
        for lx in (jx, jx + 15):
            d.line([lx, 129, lx, 133], fill=BLK)
        d.line([jx + 3, 130, jx + 3, 133], fill=BLK); d.line([jx + 12, 130, jx + 12, 133], fill=BLK)
    return im

if __name__ == '__main__':
    import sys
    paint(int(sys.argv[1]) if len(sys.argv) > 1 else 0).resize((W * 3, H * 3), Image.NEAREST).save(sys.argv[2] if len(sys.argv) > 2 else 'stage.png')
