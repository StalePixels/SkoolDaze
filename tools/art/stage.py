#!/usr/bin/env python3
"""Paints the stage of the cast of characters, gfx/stage.png. It is drawn from nothing.

The feet of a character are at line 128. The lines 16 to 23, 40 to 47, 136 to 143 and 168
to 175 have text, and only dark colours are there.
"""
from math import hypot

from common import ramp_of, save
from palette import STAGE, table

R = ramp_of(STAGE)
W, H = 256, 192
FLOOR, FRONT = 110, 132                     # the first line of the boards, and of the stage's front
FOLD = (1, 2, 3, 4, 3, 3, 2, 2, 1, 0)       # the light on a fold of a curtain


def valance(x, y):
    """The curtain along the top: scallops with a gold fringe. None is below it."""
    m = (x + 16) % 32 - 15.5
    low = 14 - (m * m) / 60
    if y > low + 1:
        return None
    if y > low - 1:
        return R('gold', 5 if x % 2 else 3)
    if y > low - 2.4:
        return R('gold', 2)
    return R('velvet', FOLD[int(abs(m) * 0.62)] + (1 if y < 3 else 0))


def wing(x, y):
    """A side curtain, drawn back with a cord. None is outside it."""
    d = min(x, W - 1 - x)                   # from the side of the screen
    cord = 86
    pull = 1 - min(1, abs(y - cord) / (62 if y < cord else 40)) ** 1.6
    edge = 45 - 19 * pull
    if d > edge or y >= 127:
        return None
    if cord - 1 <= y <= cord + 2:
        return R('gold', (3, 5, 4, 2)[y - cord + 1])
    if d > edge - 1.2:
        return R('gold', 3)
    t = d / edge * 3.6
    fold = FOLD[int(t % 1 * 10)]
    if y > 124:
        fold -= 1
    return R('velvet', max(0, fold - (1 if y in (cord + 3, cord + 4) else 0)))


def backcloth(x, y):
    fold = (0, 1, 2, 2, 1, 1, 0, 0)[(x + 4) % 16 // 2]
    beam = abs(x - 127.5) < 14 + (y - 12) * 0.34
    return R('back', fold + (2 if beam else 0))


def boards(x, y):
    # the joints run to a point behind the stage
    depth = (y - 60) / (FRONT - 60)
    across = (x - 127.5) / depth
    joint = abs(across % 16 - 8) < 0.5 / depth
    pool = hypot((x - 127.5) / 46, (y - 124) / 8)
    tone = 5 if pool < 0.8 else 4 if pool < 1.05 else 2
    if y == FLOOR:
        return R('boards', 0)
    return R('boards', tone - 1 if joint else tone)


def front(x, y):
    if y == FRONT:
        return R('boards', 5)
    if y == FRONT + 1:
        return R('boards', 3)
    if y == FRONT + 2:
        return R('black', 0)
    if y >= 176:                            # the heads of the front row
        for k in range(-1, 9):
            cx = 32 * k + 14 + (k * 7 % 5)
            top = 180 + (k * 5 % 4)
            r = hypot(x - cx, (y - top - 7) * 0.9)
            if r < 8:
                return R('black', 0) if r < 6.8 or y > top + 5 else R('grey', 2)
            if y > top + 11 and abs(x - cx) < 13:
                return R('black', 0)
        return R('wood', 0)
    # panels, with a lamp in each between the two bands of text
    m = (x + 16) % 32
    if y in (147, 163):
        return R('wood', 1)
    if 148 <= y < 163:
        if m in (4, 27):
            return R('wood', 1)
        if 4 < m < 27:
            d = hypot(m - 15.5, y - 155)
            if d < 2.2:
                return R('lamp', 4 if d < 1.2 else 2)
            if d < 4.2:
                return R('gold', 1)
            return R('wood', 2 if y == 148 else 1 if d < 7 else 0)
    return R('wood', 0)


def main():
    rows = []
    for y in range(H):
        row = []
        for x in range(W):
            v = valance(x, y)
            if v is None:
                v = wing(x, y)
            if v is None:
                v = backcloth(x, y) if y < FLOOR else boards(x, y) if y < FRONT else front(x, y)
            row.append(v)
        rows.append(row)
    save('gfx/stage.png', rows, table(STAGE))


if __name__ == '__main__':
    main()
