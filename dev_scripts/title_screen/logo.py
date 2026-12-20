"""The 'Path to Performer' logo, drawn in pixel art over the title screen art."""
from PIL import Image, ImageDraw, ImageFont, ImageFilter

FONT_BIG = '/usr/share/fonts/opentype/inter/InterDisplay-Black.otf'
FONT_SMALL = '/usr/share/fonts/opentype/inter/InterDisplay-Black.otf'

OUTLINE = (56, 16, 40)
OUTER = (248, 248, 248)
FILL = [(255, 248, 160), (255, 224, 72), (255, 184, 32), (232, 128, 24)]   # top -> bottom
SHADOW = (120, 40, 64)
RIBBON = [(200, 32, 56), (240, 72, 88), (120, 16, 40)]

def text_mask(text, font, px, track=0, scale=4):
    """A 1-bit mask of the text, rendered big and reduced (crisp pixels)."""
    f = ImageFont.truetype(font, px * scale)
    w = sum(f.getlength(c) for c in text) + track * scale * (len(text) - 1)
    im = Image.new('L', (int(w) + 8 * scale, px * scale * 2), 0); d = ImageDraw.Draw(im)
    x = 4 * scale
    for c in text:
        d.text((x, 0), c, font=f, fill=255)
        x += f.getlength(c) + track * scale
    im = im.crop(im.getbbox())
    im = im.resize((max(1, im.width // scale), max(1, im.height // scale)), Image.BOX)
    return im.point(lambda v: 255 if v >= 110 else 0)

def grow(mask, n):
    for _ in range(n):
        mask = mask.filter(ImageFilter.MaxFilter(3))
    return mask

def word(text, px, track, fill, outline, outer):
    m = text_mask(text, FONT_BIG, px, track)
    pad = 4
    W, H = m.width + pad * 2, m.height + pad * 2 + 2
    base = Image.new('L', (W, H), 0); base.paste(m, (pad, pad))
    im = Image.new('RGBA', (W, H), (0, 0, 0, 0))
    o2 = grow(base, 2); o1 = grow(base, 1)
    sh = Image.new('L', (W, H), 0); sh.paste(o2, (0, 2))
    im.paste(SHADOW + (255,), (0, 0), sh)                       # drop shadow
    im.paste(outer + (255,), (0, 0), o2)                        # white outer rim
    im.paste(outline + (255,), (0, 0), o1)                      # dark outline
    # vertical gradient fill
    top, bot = m.getbbox()[1] + pad, m.getbbox()[3] + pad
    grad = Image.new('RGBA', (W, H))
    gp = grad.load()
    for y in range(H):
        t = (y - top) / max(1, bot - top - 1)
        k = 0 if t < 0.22 else 1 if t < 0.5 else 2 if t < 0.78 else 3
        for x in range(W):
            gp[x, y] = fill[k] + (255,)
    im.paste(grad, (0, 0), base)
    # a highlight pixel row on the top edge of every letter
    bp = base.load(); ip = im.load()
    for y in range(1, H):
        for x in range(W):
            if bp[x, y] and not bp[x, y - 1]:
                ip[x, y] = (255, 255, 236, 255)
    return im

REPO = __import__('os').path.join(__import__('os').path.dirname(__import__('os').path.abspath(__file__)), '..', '..')

def pokemon_logo():
    """The game's own 'POKéMON' logo (graphics/title_screen/pokemon_logo.png), without the TM mark."""
    p = Image.open(REPO + '/graphics/title_screen/pokemon_logo.png')
    im = p.convert('RGBA'); px = im.load(); pp = p.load()
    for y in range(p.height):
        for x in range(p.width):
            if pp[x, y] == 0: px[x, y] = (0, 0, 0, 0)
    im = im.crop((3, 3, 169, 59))
    im.paste(Image.new('RGBA', (11, 7), (0, 0, 0, 0)), (156, 50))   # the TM mark beside the N
    return im.crop(im.getbbox())

def subtitle():
    """'PATH TO PERFORMER' on a red ribbon, under the Pokemon logo (like Emerald's version banner)."""
    t = word('PATH TO PERFORMER', 15, 1, FILL, OUTLINE, OUTER)
    rw, rh = t.width + 18, t.height - 4
    W, H = rw + 18, t.height + 2
    im = Image.new('RGBA', (W, H), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    rx, ry = 9, 3
    d.polygon([(rx - 8, ry + 3), (rx + 5, ry + 3), (rx + 5, ry + rh + 1), (rx - 8, ry + rh + 1), (rx - 3, ry + rh // 2 + 2)], fill=RIBBON[2], outline=OUTLINE)
    d.polygon([(rx + rw + 7, ry + 3), (rx + rw - 6, ry + 3), (rx + rw - 6, ry + rh + 1), (rx + rw + 7, ry + rh + 1), (rx + rw + 2, ry + rh // 2 + 2)], fill=RIBBON[2], outline=OUTLINE)
    d.rectangle([rx, ry, rx + rw - 1, ry + rh - 2], fill=RIBBON[0], outline=OUTLINE)
    d.line([rx + 1, ry + 1, rx + rw - 2, ry + 1], fill=RIBBON[1])
    im.alpha_composite(t, ((W - t.width) // 2, 0))
    return im

def logo():
    pk = pokemon_logo(); sub = subtitle()
    W = max(pk.width, sub.width)
    im = Image.new('RGBA', (W, pk.height + sub.height - 4), (0, 0, 0, 0))
    im.alpha_composite(pk, ((W - pk.width) // 2, 0))
    im.alpha_composite(sub, ((W - sub.width) // 2, pk.height - 4))
    return im

if __name__ == '__main__':
    import sys
    l = logo(); print(l.size)
    bg = Image.new('RGBA', l.size, (80, 48, 112, 255)); bg.alpha_composite(l)
    bg.resize((l.width * 4, l.height * 4), Image.NEAREST).save(sys.argv[1])
