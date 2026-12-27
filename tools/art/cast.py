#!/usr/bin/env python3
"""Paints the cast, art/scene/cast.png.

A part of a figure comes from its place in the picture: head, collar, coat, shorts, legs,
socks, shoes. The original's outline stays black. The dark pixels inside a figure take the
dark colour of their part, but not the eyes and the glasses. The places of the colours in
a slice are in palette.py.
"""
from common import CLEAR, orig, save, scene
from palette import cast_table

LINE, EYE, LENS = 0, 0, 15
COAT, SKIN, HAIR, LEGS, SHIRT = (1, 2, 4), (5, 6), (7, 8), (9, 10), (11, 12)
SHOE, TRIM = (13,), (14,)


def boy_head(who, x, y):
    """x and y are those of the standing figure. (part, colour of a dark pixel or None)."""
    if who == 0:                                                # ERIC
        if (x, y) == (10, 11):
            return SKIN, EYE
        if y <= 10 or x >= 12 and y < 13 or x >= 14:
            return HAIR, None
        return SKIN, None
    if who == 16:                                               # EINSTEIN
        if y in (10, 11) and x in (10, 11):
            return SKIN, LINE if x == 10 else LENS
        if (x, y) in ((13, 11), (12, 12)):
            return SKIN, LINE
        return (HAIR, None) if y <= 9 or x >= 14 or y == 10 and x >= 13 else (SKIN, None)
    if who == 32:                                               # ANGELFACE
        if y == 11 and x in (9, 10):
            return SKIN, EYE
        return (HAIR, None) if y <= 10 or x >= 12 and y < 13 or x >= 13 else (SKIN, None)
    if who == 48:                                               # BOY WANDER
        if (x, y) == (10, 12):
            return SKIN, EYE
        return (HAIR, None) if y <= 10 or x >= 13 or x == 8 else (SKIN, None)
    if (x, y) == (10, 13):                                      # a little boy, 3 lines lower
        return SKIN, EYE
    return (HAIR, None) if y <= 12 or x >= 12 and y < 15 or x >= 13 else (SKIN, None)


def boy(who, n, x, y):
    small = who == 64
    top, neck = (11, 16) if small else (8, 14)                  # of the head; the line of the collar
    if n in (1, 3):
        x += 4
    if n == 6:
        dx, dy = (0, -5) if small else (-5, -9)
        if y + dy < neck and (x >= 7 if small else x >= 12):
            return boy_head(who, x + dx, y + dy)
        if small:
            if y >= 29 and x <= 5:
                return SHOE, None
            if x <= 5 or x < 9 and y > 21:
                return (SKIN, None) if y < 28 else (SHIRT, None)
            return (LEGS, None) if y >= 29 else (COAT, None)
        if y == 23 and x >= 15:
            return SHIRT if x < 17 else COAT, None
        if x < 13:
            return SHOE if x < 5 else SHIRT if x < 8 else SKIN, None
        return (LEGS, None) if y >= 30 or y >= 29 and x < 18 else (COAT, None)
    if n == 7:
        if x >= 18:
            return (HAIR, None) if x >= 21 or y <= 25 else (SKIN, EYE if (x, y) == (19, 27) else None)
        if small and x < 18:                                    # he is shorter: his feet are nearer
            x -= 2 if x < 13 else 0
        return (SHOE if x < 3 else SHIRT if x < 5 else SKIN if x < 8 else LEGS if x < 11 else SHIRT if x == 17
                else COAT), None
    if n == 5:
        if y >= 27:
            return SHOE, None
        if y >= (20 if small else 21):
            if x >= 10:
                return LEGS, None
            return (SHIRT, None) if y >= 25 else (SKIN, None)
        if x <= 9 and y >= 19:
            return SKIN, None
    # arms
    if n == 8 and x < 8 and y > 15:
        return SKIN if x <= 5 and y >= 18 else COAT, None
    if n == 9 and 10 < y < 19 and (x < 9 or y in (12, 13) and x < 12):
        return SKIN if x <= 4 else COAT, None
    if n == 10 and 15 < y < 22 and x < 10:
        return SKIN if x <= 5 else COAT, None
    if n == 11 and 12 < y < 19 and x < 9:
        return SKIN if x <= 4 else COAT, None
    if n in (12, 13) and x < 7 and y < 19:
        return SKIN if y < 11 else COAT, None
    if y < neck:
        return boy_head(who, x, y)
    if y == neck and x <= 11:
        return SHIRT, None
    if y == neck + 1 and x in (9, 10):
        return TRIM, None
    if y >= 30:
        return SHOE, None
    if y >= 28:
        return SHIRT, None
    if y >= 26:
        return SKIN, None
    if n < 4 and 21 <= y <= 23 and x <= 7:
        return SKIN, None
    return (LEGS, None) if y >= 23 and (x < 16 or n > 3) else (SKIN, None) if y == 23 and n < 4 else (COAT, None)


def teacher_head(who, x, y):
    if who == 72:                                               # MR CREAK, with a white beard
        if y in (3, 4) and x in (10, 11, 13):
            return SKIN, EYE
        if y <= 2 or x >= 14 or y >= 7 or y == 5 and x >= 10:
            return HAIR, None
        return SKIN, None
    if who == 80:                                               # MR WACKER
        if y == 3 and x in (10, 11):
            return SKIN, EYE
        if y <= 2 or x >= 13 and y < 7:
            return HAIR, None
        return SKIN, HAIR[0] if y == 5 else None
    if who == 88:                                               # MR ROCKITT, with glasses
        if 3 <= y <= 5 and x <= 12:
            return (SKIN, LENS) if y == 4 and x == 11 else (SKIN, LINE)
        return (HAIR, None) if y <= 2 or x >= 14 else (SKIN, None)
    if y == 3 and x <= 15:                                      # MR WITHIT, with dark glasses
        return SKIN, LINE
    if y <= 2 or x >= 15 or y in (5, 7):
        return HAIR, None
    return SKIN, None


def teacher(who, n, x, y):
    if n in (1, 3):
        x += 4
    if n == 7:
        return teacher_down(who, x, y)
    up = n == 5 and x < 10 and 5 < y < 17
    if up:                                                      # a hand up
        return SKIN if y < 10 and x < 8 or x < 6 else COAT, None
    if y < 8 and (x < 17 or who == 96) and not (who == 72 and y > 4 and x > 15):
        return teacher_head(who, x, y)
    if y >= 30:
        return (COAT, None) if who == 72 and x >= 17 else (SHOE, None)
    if who == 72:
        if y == 8 and x < 14:
            return HAIR, None
        if x >= 15 or y < 11 and x > 13:
            return COAT, None
        if y >= 28:
            return SHOE, None
        if x <= 9 and 14 < y < 18:
            return SKIN, None
        return (LEGS, None)
    if who == 80:
        if 12 <= x <= 14 and 8 <= y < 14:
            return (TRIM, None) if x == 13 and y > 8 else (SHIRT, None)
        if y == 8 and x < 12:
            return SKIN, None
        if 16 <= y <= 18 and x <= 7 or 17 <= y <= 19 and x >= 20:
            return SKIN, None
        if 11 <= x <= 14 and y < 20:
            return LEGS, None
        if y >= 20 and x < 18:
            return LEGS, None
        return COAT, None
    if who == 88:
        if 12 <= x <= 15 and 8 <= y < 13:
            return (TRIM, None) if x == 13 and y > 8 else (SHIRT, None)
        if y >= 22:
            return LEGS, None
        if x <= 10 and 17 <= y <= 18 or x >= 18 and 19 <= y <= 21:
            return SKIN, None
        return COAT, None
    if 14 <= x <= 17 and 8 <= y < 14:
        return (TRIM, None) if x == 15 and y > 9 else (SHIRT, None)
    if x <= 9 and y >= 17 and y < 21 or x >= 20 and 17 < y < 20:
        return SKIN, None
    if y >= 18 and 9 < x < 20 or y > 21:
        return LEGS, None
    return COAT, None


def teacher_down(who, x, y):
    """On the floor, with the legs to the left."""
    if who == 72:
        if x < 7 and y < 18:                                    # the cane, and the hand that has it
            return (TRIM, None) if y < 16 and x < 5 else (SKIN, None)
        if x < 11 and y < 23:
            return SKIN if x < 8 else COAT, None
        if y < 20 and x < 20:
            return teacher_head(72, x - 4, y - 12)
    elif y < 20 and x < 19:
        first = {80: 12, 88: 13, 96: 13}[who]
        if y <= first or x >= 15 or y == 18 and who != 88:
            return HAIR, None
        if who == 88 and y in (14, 15, 16) and x > 10:
            return SKIN, LENS if (x, y) in ((11, 15), (13, 15)) else LINE
        if y == 15 and x in (10, 11, 12, 13):
            return SKIN, EYE
        return SKIN, None
    if y >= 25 and x < 4:
        return SHOE, None
    if y >= 25 and x < 15:
        return LEGS, None
    if y >= 29 and x < 19:
        return LEGS, None
    if x >= 21 and y > 28:
        return SKIN, None
    return COAT, None


def picture(state):
    base = scene.base(state)
    o = orig.sprite_pixels(state)

    def at(x, y):
        return o[y][x] if 0 <= x < 24 and 0 <= y < 32 else 0

    def part(x, y):
        if base == 127:
            return SHIRT, None
        return (boy if base < 72 else teacher)(base, state - base, x, y)

    rows = []
    for y in range(32):
        row = []
        for x in range(24):
            if not o[y][x]:
                row.append(CLEAR)
                continue
            p, special = part(x, y)
            edge = any(not at(x + a, y + b) for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1))) and y < 31
            if o[y][x] == 2:                                    # a line of the original
                if edge or y == 31:
                    c = LINE
                elif special is not None:
                    c = special
                elif p in (LEGS, SHOE) or base < 72 and p in (SHIRT, TRIM):
                    c = LINE
                else:
                    c = p[0]
            else:
                left = 0                                        # how far the part goes to each side
                while at(x - left - 1, y) == 1 and part(x - left - 1, y)[0] is p:
                    left += 1
                right = 0
                while at(x + right + 1, y) == 1 and part(x + right + 1, y)[0] is p:
                    right += 1
                wide = left + right + 1
                if len(p) == 3:
                    c = p[2] if left < max(1, wide // 4) else p[0] if wide > 3 and right < wide // 4 else p[1]
                elif len(p) == 2:
                    c = p[0] if wide > 2 and right < wide // 3 else p[1]
                else:
                    c = p[0]
            row.append(16 * scene.SLICES[base] + c)
        rows.append(row)
    return rows


def main():
    states = scene.cast_states()
    height = 32 * -(-len(states) // scene.COLUMNS)
    out = [[CLEAR] * (24 * scene.COLUMNS) for _ in range(height)]
    for n, state in enumerate(states):
        x0, y0 = n % scene.COLUMNS * 24, n // scene.COLUMNS * 32
        for y, row in enumerate(picture(state)):
            out[y0 + y][x0:x0 + 24] = row
    save('art/scene/cast.png', out, cast_table())


if __name__ == '__main__':
    main()
