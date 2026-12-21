"""Draws the protagonist's father: an original overworld sprite in the Emerald NPC format.

16x32 frames, 9 per sheet (sAnimTable_Standard order): down, up, left standing; down walk x2,
up walk x2, left walk x2 (right is the left frames mirrored by the game).

Design: a harbour worker in his forties: short dark hair, stubble, red plaid flannel shirt with
rolled sleeves over a white undershirt, leather belt with a brass buckle, brown work trousers and
boots. Uses the NPC_2 palette (graphics/object_events/palettes/npc_2.pal), the same as the
fisherman it replaces, so it costs no extra sprite palette in Lilycove.

Output: graphics/object_events/pics/people/lilycove_father.png (+ a 4x preview next to this script).
"""
import os
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, '..', '..'))
OUT = os.path.join(REPO, 'graphics', 'object_events', 'pics', 'people', 'lilycove_father.png')
PAL = os.path.join(REPO, 'graphics', 'object_events', 'palettes', 'npc_2.pal')

# palette indices (npc_2):  1 2 3 skin light/mid/shade, 4 skin outline, 5 6 brass, 7 boots,
# 8 9 a plaid light/red/dark, b c trousers / hair, d outline, e white, f black
TOP = 7

FRONT = [
    "....dddddddd....",
    "...dcbbbbcccd...",
    "..dcbbcccccccd..",
    "..dccc1111cccd..",
    "..dc211111112d..",
    "..d2cc1111cc2d..",
    ".d321f1111f123d.",
    ".d421113311124d.",
    "..db21111112bd..",
    "...db214412bd...",
    "....dbbbbbbd....",
    "....dde33edd....",
    "..dd9ae22ea9dd..",
    ".d989a9ee9a989d.",
    ".d9a989aa989a9d.",
    ".d898a9889a898d.",
    ".43d9a8998a9d34.",
    ".42dccc56cccd24.",
    ".44dbbbbbbbbd44.",
]
FRONT_LEGS = [
    "...dbbbccbbbd...",
    "...dbbcddcbbd...",
    "...d777dd777d...",
    "....ddd..ddd....",
]
FRONT_STEP = [
    "...dbbbccbbbd...",
    "...dbbbddcbbd...",
    "...dbbbd.d77d...",
    "...d777d..dd....",
    "....ddd.........",
]

BACK = [
    "....dddddddd....",
    "...dcbbbbcccd...",
    "..dcbbcccccccd..",
    "..dccccbcccccd..",
    "..dccccccccccd..",
    "..dcccbcccbccd..",
    ".d3cccccccccc3d.",
    ".d4cccccccccc4d.",
    "..dccccccccccd..",
    "...dccccccccd...",
    "....d322223d....",
    "....dda99add....",
    "..dd9a9889a9dd..",
    ".d989a9889a989d.",
    ".d9a989aa989a9d.",
    ".d898a9889a898d.",
    ".43d9a8998a9d34.",
    ".42dccccccccd24.",
    ".44dbbbbbbbbd44.",
]
BACK_LEGS = FRONT_LEGS
BACK_STEP = FRONT_STEP

SIDE = [
    ".....ddddddd....",
    "....dcbbbbccd...",
    "...dcbbccccccd..",
    "..dccccccccccd..",
    "..dc11cccccccd..",
    ".d11cc1cccccd...",
    ".d1f1113ccccd...",
    "d21111133cccd...",
    ".d1111b3cccd....",
    ".d4bb1bbccd.....",
    "..dbbbbbcd......",
    "...dd3333dd.....",
    "...de9a999dd....",
    "..d9898a989d....",
    "..d9a3399a9d....",
    "..d89422898d....",
    "..d9a4429a9d....",
    "..dcc5ccccd.....",
    "..dbbbbbbbd.....",
]
SIDE_LEGS = [
    "...dbbbbbd......",
    "...dbbcbbd......",
    "..d7777777d.....",
    "...ddddddd......",
]
SIDE_STEP_A = [
    "..dbbbdbbbd.....",
    ".dbbd..dccd.....",
    "d777d..d777d....",
    ".ddd....ddd.....",
]
SIDE_STEP_B = [
    "..dcccdbbbd.....",
    ".dccd..dbbd.....",
    "d777d..d777d....",
    ".ddd....ddd.....",
]


def frame(body, legs, bob=0, flip_legs=False):
    rows = body + [r[::-1] if flip_legs else r for r in legs]
    px = [[0] * 16 for _ in range(32)]
    for i, r in enumerate(rows):
        y = TOP + bob + i
        if y >= 32:
            break
        assert len(r) == 16, (i, r)
        for x, ch in enumerate(r):
            if ch != '.':
                px[y][x] = int(ch, 16)
    return px


def main():
    frames = [
        frame(FRONT, FRONT_LEGS),                       # 0 down
        frame(BACK, BACK_LEGS),                         # 1 up
        frame(SIDE, SIDE_LEGS),                         # 2 left
        frame(FRONT, FRONT_STEP, 1),                    # 3 down walk
        frame(FRONT, FRONT_STEP, 1, True),              # 4 down walk (other leg)
        frame(BACK, BACK_STEP, 1),                      # 5 up walk
        frame(BACK, BACK_STEP, 1, True),                # 6 up walk
        frame(SIDE, SIDE_STEP_A, 1),                    # 7 left walk
        frame(SIDE, SIDE_STEP_B, 1),                    # 8 left walk
    ]
    L = open(PAL).read().split()[3:]
    pal = [int(v) for v in L[:48]]
    im = Image.new('P', (16 * len(frames), 32))
    im.putpalette(pal + [0] * (768 - 48))
    p = im.load()
    for k, f in enumerate(frames):
        for y in range(32):
            for x in range(16):
                p[k * 16 + x, y] = f[y][x]
    im.save(OUT, transparency=0)
    pv = im.convert('RGBA')
    bg = Image.new('RGBA', pv.size, (115, 197, 164, 255)); bg.alpha_composite(pv)
    bg.resize((pv.width * 4, pv.height * 4), Image.NEAREST).save(os.path.join(HERE, 'preview.png'))
    print('wrote', OUT)


if __name__ == '__main__':
    main()
