"""Builds the 'Path to Performer' title screen background.

Source art: graphics/title_screen/ptp_art_source.png (generated with SpriteCook), cropped to 3:2
and reduced to 240x160, with the logo from logo.py drawn over it. The picture is turned into a
4bpp tiled BG: every 8x8 tile takes one of up to 15 palettes of 15 colours, found by alternating
'give each tile the palette that draws it best' and 'k-means each palette over its tiles'.

Outputs (graphics/title_screen/): ptp_title.png (tiles), ptp_title.bin (32x32 tilemap),
ptp_title.pal (16 palettes, JASC), and ptp_title_preview.png (what the GBA shows)."""
import os, struct
import numpy as np
from PIL import Image, ImageDraw
import logo as logo_mod

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, '..', '..', 'graphics', 'title_screen')
W, H, NPAL, NCOL = 240, 160, 15, 15
LOGO_Y = 3
# The generated creatures are covered by the game's own front sprites (Emerald/GBA style):
# (species folder, x, y of the 64x64 frame, mirrored)
AUDIENCE = ['pikachu', 'clefairy', 'eevee', 'marill', 'meowth', 'plusle']
PERFORMERS = [('skitty', 62, 70, False), ('azurill', 114, 72, True), ('pikachu', 88, 66, False)]

def compose():
    src = Image.open(os.path.join(OUT, 'ptp_art_source.png')).convert('RGB')
    cw = src.height * 3 // 2; x0 = (src.width - cw) // 2
    im = src.crop((x0, 0, x0 + cw, src.height)).resize((W, H), Image.LANCZOS).convert('RGBA')
    clean_stage(im)
    audience(im)
    for name, x, y, flip in PERFORMERS:
        spr = _mon(name, False)
        if flip: spr = spr.transpose(Image.FLIP_LEFT_RIGHT)
        im.alpha_composite(spr, (x, y))
    lg = logo_mod.logo()
    im.alpha_composite(lg, ((W - lg.width) // 2, LOGO_Y))
    return im.convert('RGB')

def _mon(name, back):
    """A front/back GBA sprite of the game as RGBA."""
    d = os.path.join(OUT, '..', 'pokemon', name)
    p = Image.open(os.path.join(d, 'back_gba.png' if back else 'anim_front_gba.png')).crop((0, 0, 64, 64))
    pal = open(os.path.join(d, 'normal_gba.pal')).read().split()[3:]
    cols = [tuple(int(v) for v in pal[i * 3:i * 3 + 3]) for i in range(16)]
    spr = Image.new('RGBA', (64, 64), (0, 0, 0, 0)); sp = spr.load(); pp = p.load()
    for yy in range(64):
        for xx in range(64):
            if pp[xx, yy]: sp[xx, yy] = cols[pp[xx, yy]] + (255,)
    return spr

def clean_stage(im):
    """Erase the generated creatures: fill their box by diffusion from its border, then repaint
    the spotlight pool on the floor."""
    a = np.asarray(im.convert('RGB'), dtype=np.float64).copy()
    x0, x1, y0, y1 = 66, 174, 74, 124
    m = np.zeros(a.shape[:2], bool); m[y0:y1, x0:x1] = True
    for _ in range(600):
        b = (np.roll(a, 1, 0) + np.roll(a, -1, 0) + np.roll(a, 1, 1) + np.roll(a, -1, 1)) / 4
        a[m] = b[m]
    out = Image.fromarray(a.astype(np.uint8)).convert('RGBA'); d = ImageDraw.Draw(out)
    for (rx, ry, c) in [(54, 9, (196, 120, 48)), (46, 7, (228, 160, 64)), (34, 5, (248, 200, 96)), (20, 3, (255, 232, 144))]:
        d.ellipse([120 - rx, 116 - ry, 120 + rx, 116 + ry], fill=c + (255,))
    im.paste(out, (0, 0))

def audience(im):
    """The front row: silhouettes of Pokemon seen from behind (the game's back sprites), lit only
    on their top edge by the stage, sitting behind a row of theatre seats."""
    d = ImageDraw.Draw(im)
    for y in range(125, H):
        t = (y - 125) / (H - 125)
        d.line([0, y, W - 1, y], fill=(int(140 - 90 * t), int(76 - 50 * t), int(72 - 36 * t), 255))
    d.line([0, 125, W - 1, 125], fill=(96, 52, 40, 255))
    BODY, SHADE, RIM = (26, 12, 34), (34, 18, 44), (210, 140, 96)
    for i, name in enumerate(AUDIENCE):
        spr = _mon(name, True); spr = spr.crop(spr.getbbox())
        sil = Image.new('RGBA', spr.size, (0, 0, 0, 0)); sp = sil.load(); pp = spr.load()
        for y in range(spr.height):
            for x in range(spr.width):
                c = pp[x, y]
                if c[3]:
                    l = (c[0] * 3 + c[1] * 6 + c[2]) / 10
                    sp[x, y] = (SHADE if i % 2 else BODY) + (255,)
                    if y == 0 or not pp[x, y - 1][3]: sp[x, y] = RIM + (255,)
        cx = 20 + i * 40
        top = 128 + (i * 3) % 4
        im.alpha_composite(sil, (cx - sil.width // 2, top))
    # seat backs in front of them
    SEAT, SEAT_L, SEAT_D = (136, 24, 40), (176, 48, 56), (72, 12, 28)
    for i in range(9):
        x = -12 + i * 30
        d.rounded_rectangle([x, 150, x + 25, 165], radius=5, fill=SEAT + (255,), outline=SEAT_D + (255,))
        d.line([x + 4, 151, x + 21, 151], fill=SEAT_L + (255,))
        d.line([x + 2, 155, x + 23, 155], fill=SEAT_D + (255,))

def to555(a):
    return (np.round(a / 255 * 31) * 255 / 31).astype(np.float64)

def kmeans(px, k, w=None, it=12, seed=0):
    rng = np.random.default_rng(seed)
    uniq, inv, cnt = np.unique(px, axis=0, return_inverse=True, return_counts=True)
    if len(uniq) <= k:
        return uniq.astype(np.float64)
    # k-means++ seeding on the unique colours, weighted by count
    c = [uniq[rng.choice(len(uniq), p=cnt / cnt.sum())]]
    for _ in range(k - 1):
        d = np.min(((uniq[:, None, :] - np.array(c)[None]) ** 2).sum(-1), 1) * cnt
        c.append(uniq[rng.choice(len(uniq), p=d / d.sum())] if d.sum() > 0 else uniq[0])
    c = np.array(c, dtype=np.float64)
    for _ in range(it):
        lab = np.argmin(((uniq[:, None, :] - c[None]) ** 2).sum(-1), 1)
        for j in range(k):
            m = lab == j
            if m.any():
                c[j] = (uniq[m] * cnt[m, None]).sum(0) / cnt[m].sum()
    return c

def build():
    build_from(compose(), OUT, 'ptp_title')

def build_from(im, out, name):
    a = to555(np.asarray(im, dtype=np.float64))
    tiles = a.reshape(H // 8, 8, W // 8, 8, 3).transpose(0, 2, 1, 3, 4).reshape(-1, 64, 3)
    nt = len(tiles)
    # initial groups: k-means of the tiles' mean colour + spread
    feat = np.concatenate([tiles.mean(1), tiles.std(1)], 1)
    rng = np.random.default_rng(1)
    cent = feat[rng.choice(nt, NPAL, replace=False)]
    for _ in range(15):
        g = np.argmin(((feat[:, None] - cent[None]) ** 2).sum(-1), 1)
        for j in range(NPAL):
            if (g == j).any(): cent[j] = feat[g == j].mean(0)
    pals = None; best = None
    for rnd in range(16):
        pals = []
        for j in range(NPAL):
            px = tiles[g == j].reshape(-1, 3) if (g == j).any() else tiles[rng.integers(nt)].reshape(-1, 3)
            p = to555(kmeans(px, NCOL, seed=rnd))
            p = np.unique(p, axis=0)
            if len(p) < NCOL: p = np.concatenate([p, np.repeat(p[:1], NCOL - len(p), 0)])
            pals.append(p)
        pals = np.array(pals)                                   # NPAL x NCOL x 3
        d = ((tiles[:, :, None, None, :] - pals[None, None]) ** 2).sum(-1)   # nt x 64 x NPAL x NCOL
        err = d.min(-1).sum(1)                                  # nt x NPAL
        g = np.argmin(err, 1)
        e = err[np.arange(nt), g].sum()
        if best is None or e < best[0]: best = (e, g.copy(), pals.copy())
    e, g, pals = best
    print('error', int(e))
    # encode
    d = ((tiles[:, :, None, :] - pals[g][:, None, :, :]) ** 2).sum(-1)    # nt x 64 x NCOL
    idx = np.argmin(d, -1) + 1                                  # colour 0 stays transparent
    uniq = {}; sheet = []; tmap = [0] * (32 * 32)
    for t in range(nt):
        key = (int(g[t]), tuple(idx[t]))
        rows = np.array(idx[t]).reshape(8, 8)
        found = None
        for hf in (0, 1):
            for vf in (0, 1):
                r = rows[:, ::-1] if hf else rows
                r = r[::-1] if vf else r
                k2 = tuple(r.reshape(-1))
                if k2 in uniq: found = (uniq[k2], hf, vf); break
            if found: break
        if not found:
            uniq[tuple(idx[t])] = len(sheet); sheet.append(rows); found = (len(sheet) - 1, 0, 0)
        n, hf, vf = found
        ty, tx = divmod(t, W // 8)
        tmap[ty * 32 + tx] = n | hf << 10 | vf << 11 | int(g[t]) << 12
    print('tiles', len(sheet))
    # tiles png (16 tiles per row), indexed
    rows_ = (len(sheet) + 15) // 16
    tp = Image.new('P', (128, rows_ * 8), 0)
    gray = []
    for i in range(16): gray += [i * 17] * 3
    tp.putpalette(gray * 16)
    pp = tp.load()
    for n, r in enumerate(sheet):
        for y in range(8):
            for x in range(8):
                pp[(n % 16) * 8 + x, (n // 16) * 8 + y] = int(r[y, x])
    tp.save(os.path.join(out, name + '.png'))
    with open(os.path.join(out, name + '.bin'), 'wb') as f:
        f.write(struct.pack('<%dH' % len(tmap), *tmap))
    allc = []
    for j in range(16):
        p = pals[j] if j < NPAL else np.zeros((NCOL, 3))
        allc.append((0, 0, 0)); allc += [tuple(int(v) for v in c) for c in p]
    with open(os.path.join(out, name + '.pal'), 'w', newline='\r\n') as f:
        f.write('JASC-PAL\n0100\n%d\n' % len(allc))
        for c in allc: f.write('%d %d %d\n' % c)
    # preview
    pv = Image.new('RGB', (W, H)); vp = pv.load()
    for t in range(nt):
        ty, tx = divmod(t, W // 8)
        for k in range(64):
            c = pals[g[t]][idx[t][k] - 1]
            vp[tx * 8 + k % 8, ty * 8 + k // 8] = tuple(int(v) for v in c)
    pv.save(os.path.join(out, name + '_preview.png'))

if __name__ == '__main__':
    build()
