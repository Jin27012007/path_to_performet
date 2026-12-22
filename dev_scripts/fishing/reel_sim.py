"""Simulates the fishing reel minigame (src/fishing_trade.c) with a player who reacts late.

The "player" holds A when the catch zone (corrected by its speed) is below the Pokémon, but sees
the screen DELAY frames late (10 ~ quick reflexes, 24 ~ slow). Prints, per bait difficulty, how
often the catch succeeds, the mean quality (% of time in the zone) and how often it reaches the
rare-Pokémon thresholds. Keep the constants in sync with fishing_trade.c.
"""
import random

SUB, TRACK_H, FISH_H = 16, 92, 6
PERFECT, GOOD = 80, 65


def run(d, delay, seed):
    rng = random.Random(seed)
    zh = 32 - 3 * d
    max_z, max_f = (TRACK_H - zh) * SUB, (TRACK_H - FISH_H) * SUB
    fish_speed = 6 + 3 * d
    zp, zv, fp = max_z, 0, TRACK_H // 2 * SUB
    ft, retarget, progress, frames, inside, hist = fp, 30, 350, 0, 0, []
    while True:
        hist.append((zp, zv, fp))
        ozp, ozv, ofp = hist[max(0, len(hist) - 1 - delay)]
        hold = (ozp / SUB + zh / 2) - (ofp / SUB + FISH_H / 2) + ozv / SUB * 10 > 0
        zv = max(-32, min(32, zv - 3 if hold else zv + 2))
        zp += zv
        if zp > max_z:
            zp, zv = max_z, -zv // 3
        elif zp < 0:
            zp, zv = 0, 0
        if retarget == 0 or abs(ft - fp) < fish_speed:
            ft, retarget = rng.randint(0, max_f), 20 + rng.randrange(50 - 10 * d)
        retarget -= 1
        speed = fish_speed * (3 if rng.randrange(64) < 2 + 2 * d else 1)
        fp = min(ft, fp + speed) if ft > fp else max(ft, fp - speed)
        fy, zy = fp // SUB, zp // SUB
        frames += 1
        if fy + FISH_H > zy and fy < zy + zh:
            inside += 1
            progress += 6
        else:
            progress -= 2 + d
        if progress >= 1000:
            return True, inside * 100 // frames, frames
        if progress <= 0 or frames >= 1800:
            return False, inside * 100 // frames, frames


def main():
    print('dif atraso  pega  qualidade  >=perfeita >=boa  tempo')
    for d in (0, 1, 2):
        for delay in (10, 16, 24):
            res = [run(d, delay, s) for s in range(300)]
            won = [r for r in res if r[0]]
            n = len(res)
            pct = lambda t: 100 * sum(1 for r in won if r[1] >= t) // n
            print('%3d %6d %4d%% %9d %10d%% %4d%% %5.1fs' % (
                d, delay, 100 * len(won) // n, sum(r[1] for r in won) / max(1, len(won)),
                pct(PERFECT), pct(GOOD), sum(r[2] for r in won) / max(1, len(won)) / 60))


if __name__ == '__main__':
    main()
