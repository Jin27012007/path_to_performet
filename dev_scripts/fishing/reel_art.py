"""Pixel art for the fishing reel minigame: the palette, the Magikarp and a preview of the bar.

Run it to write reel_preview.png (next to this script) and print the C tables used by
src/fishing_trade.c (sReelPalette, sMagikarpPixels). Palette index 0 is transparent.
"""
import os
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))

PAL = [
    (0, 0, 0),         # 0 transparent
    (168, 224, 248),   # 1 water, surface
    (112, 184, 240),   # 2 water
    (72, 136, 216),    # 3 water, deep
    (224, 176, 112),   # 4 wood, light
    (160, 104, 56),    # 5 wood, dark
    (48, 40, 56),      # 6 outline
    (184, 248, 152),   # 7 zone, light
    (104, 208, 96),    # 8 zone
    (40, 144, 72),     # 9 zone, dark
    (240, 112, 64),    # 10 Magikarp body
    (176, 56, 48),     # 11 Magikarp shade
    (248, 216, 88),    # 12 fins, gold
    (255, 255, 255),   # 13 white
    (88, 72, 96),      # 14 meter slot
    (232, 72, 72),     # 15 meter low
]

# Magikarp swimming left, 18 x 12: big eye, open mouth with whiskers, gold crown, tail and
# fins, white belly and a few scales
MAGIKARP = [
    "......C..C..C.....",
    ".....CCCCCCCCC....",
    "....6666666666....",
    "...6AWWWAAAAAAA6CC",
    "..6AW66WABAABAA6CC",
    ".6AAWWWAAAAAAAAACC",
    "6WWAAAAAABAABAA6CC",
    "W66WAAAAAAAAAAA6CC",
    "6WWAWWWWAAABAA6.CC",
    "C6AWWWWWWWAAA6....",
    "C.66666666666.....",
    "....CC.....CC.....",
]
CH = {'.': 0, '6': 6, 'A': 10, 'B': 11, 'C': 12, 'W': 13, 'D': 6}


def art_pixels():
    return [[CH[c] for c in row] for row in MAGIKARP]


def main():
    px = art_pixels()
    print('static const u16 sReelPalette[16] = {')
    print('    ' + ', '.join('RGB(%d, %d, %d)' % (r >> 3, g >> 3, b >> 3) for r, g, b in PAL) + ',')
    print('};')
    print('static const u8 sMagikarpPixels[MAGIKARP_H][MAGIKARP_W] = {')
    for row in px:
        print('    {' + ', '.join('%2d' % v for v in row) + '},')
    print('};')
    im = Image.new('RGB', (18, 12), (112, 184, 240))
    for y, row in enumerate(px):
        for x, v in enumerate(row):
            if v:
                im.putpixel((x, y), PAL[v])
    im.resize((18 * 12, 12 * 12), Image.NEAREST).save(os.path.join(HERE, 'magikarp_preview.png'))


if __name__ == '__main__':
    main()
