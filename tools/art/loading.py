#!/usr/bin/env python3
"""Paints the loading screen, art/loading/screen.png.

The original's shaded areas are a chequer, which becomes one flat tone. A region gives the
three tones, light, chequer and dark, and the first region of REGIONS that has the pixel is
the one that paints it. Black and dark blue are dark, every other colour is light.
"""
from common import near, orig, ramp_of, save
from palette import LOADING, table

R = ramp_of(LOADING)
W, H = 256, 192


def screen():
    """The original's colours, 0 to 7."""
    data = orig.tape[orig.SCREEN_OFFSET:orig.SCREEN_OFFSET + orig.SCREEN_LENGTH]
    out = []
    for y in range(H):
        line = (y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2
        row = []
        for x in range(W):
            a = data[6144 + (y >> 3) * 32 + (x >> 3)]
            ink = data[line + (x >> 3)] >> (7 - (x & 7)) & 1
            colour = a & 7 if ink else a >> 3 & 7
            row.append(colour)
        out.append(row)
    return out


COLOUR = screen()
DARK = [[c < 2 for c in row] for row in COLOUR]


def kinds():
    """'light', 'dark' or 'cheq' for each pixel."""
    out = []
    for y in range(H):
        row = []
        for x in range(W):
            d = DARK[y][x]
            corners = near(DARK, x, y, not d, True) - near(DARK, x, y, not d)
            sides = near(DARK, x, y, not d)
            whole = 4 - (x in (0, W - 1)) - (y in (0, H - 1))
            row.append('cheq' if sides >= whole - 1 and corners <= 1 else 'dark' if d else 'light')
        out.append(row)
    # the edge of a chequer
    for y in range(H):
        for x in range(W):
            if out[y][x] != 'cheq' and near(DARK, x, y, not DARK[y][x]) >= 3 and near(out, x, y, 'cheq') >= 1:
                out[y][x] = 'edge'
    return [['cheq' if k == 'edge' else k for k in row] for row in out]


KIND = kinds()


def inside(points):
    def test(x, y):
        hit = False
        for (ax, ay), (bx, by) in zip(points, points[1:] + points[:1]):
            if (ay > y) != (by > y) and x < (bx - ax) * (y - ay) / (by - ay) + ax:
                hit = not hit
        return hit
    return test


def board(x, y):
    """The blackboard. Where the light comes from it is a little lighter."""
    if KIND[y][x] != 'dark':
        return R('paper', 5) if COLOUR[y][x] == 7 or y > 100 else R('wood', 5)
    return R('board', 2 if x + y < 110 else 1 if x + y < 190 else 0)


def frame(x, y):
    if KIND[y][x] == 'dark':
        return R('wood', 1)
    return R('wood', 6 if KIND[max(0, y - 2)][x] == 'dark' else 5 if KIND[min(H - 1, y + 3)][x] != 'dark' else 4)


WHITES = [(83, 116, 90, 121), (74, 130, 80, 134), (91, 131, 96, 138)]


def face(x, y):
    if DARK[y][x]:
        return R('skin', 0)
    if any(a <= x <= c and b <= y <= d for a, b, c, d in WHITES):
        return R('grey', 6)
    # the light from the upper left goes round the head
    side = (x - 85) * 0.7 + (y - 124)
    return R('skin', 5 if side < -6 else 4 if side < 14 else 3)


def hand(x, y):
    if DARK[y][x]:
        return R('skin', 0) if near(DARK, x, y, False) >= 1 else R('board', 0)
    return R('skin', 5 if x + y < 200 else 4 if x + y < 212 else 3)


def hair(x, y):
    if not DARK[y][x]:
        return R('hair', 6 if x + y < 172 else 5)
    return R('hair', 4 if x + y < 172 else 3)


def jumper(x, y):
    if not DARK[y][x]:
        return R('gold', 3 if x < 70 or y < 152 else 2) if COLOUR[y][x] == 6 else R('grey', 6 if y < 158 else 5)
    if near(DARK, x, y, False, True) and COLOUR[y][x] == 0 and y < 160:
        return R('red', 0)
    return R('red', 1 if (x - y // 3) % 6 == 0 else 2)


def alone(x, y):
    """A light pixel with no other beside it."""
    return KIND[y][x] == 'light' and near(DARK, x, y, False) == 0


def blazer(x, y):
    k = KIND[y][x]
    if alone(x, y):
        return R('blazer', 2)
    return R('blazer', 5 if k == 'light' else 3 if k == 'cheq' else 1)


def shoe(x, y):
    if not DARK[y][x]:
        return R('wood', 5)
    return R('wood', 2 if y < 112 else 1)


def gown(x, y):
    if COLOUR[y][x] == 2 or KIND[y][x] == 'cheq' and y < 30:
        return suit(x, y)
    if not DARK[y][x]:
        return room(x, y)
    fold = (x * 3 + y // 5) % 23
    return R('dark', 5 if fold == 0 else 4 if fold in (1, 2, 3) else 3 if fold < 12 else 2)


def suit(x, y):
    return R('trouser', {'light': 4, 'cheq': 3, 'dark': 1}[KIND[y][x]])


def trousers(x, y):
    if KIND[y][x] == 'cheq' or alone(x, y):
        return R('trouser', 3)
    return R('trouser', 4 if not DARK[y][x] else 2 if near(KIND, x, y, 'cheq') < 1 else 1)


def skirting(x):
    """The first line of the skirting board, and the first line of the floor."""
    return 135 - max(0, x - 150) * 0.085, 144 - max(0, x - 150) * 0.085


def room(x, y):
    """The corridor behind: two paints with a rail, a skirting board, and a wooden floor."""
    top, low = skirting(x)
    k = KIND[y][x]
    if y >= low:
        if k == 'dark':
            return R('floor', 1)
        return R('floor', 2 if k == 'cheq' else 4)
    if y >= top - 1:
        return R('wood', 1 if k == 'dark' else 2 if k == 'cheq' else 4)
    if y in (48, 49, 50):
        return R('wood', 5 if y == 48 else 3)
    if y < 48:
        return R('paper', 3)
    if x > 165 and k == 'cheq':
        return R('wall', 2)
    return R('wall', 1 if k == 'dark' and y > 92 else 3)


def doorway(x, y):
    if y >= skirting(x)[1]:
        return room(x, y)
    if x < 231:
        return room(x, y)
    if x < 238:
        return R('wood', 1 if DARK[y][x] else 6 if x < 233 else 5)
    m = y % 66
    if x > 243 and m in (6, 62):
        return R('wood', 4 if m == 62 else 1)
    return R('wood', 1 if x == 243 and 6 <= m <= 62 else 2 if x > 243 and 6 < m < 62 else 3)


def shade(x, y):
    """The wall at the back of the board, and the leg of the easel in front of it."""
    if KIND[y][x] == 'cheq' or COLOUR[y][x] in (5, 6, 7) and x > 118:
        edge = KIND[y][max(0, x - 1)] == 'dark' and KIND[y][max(0, x - 2)] == 'dark'
        return R('wood', 5 if edge else 3)
    return frame(x, y) if not DARK[y][x] else R('dark', 4 if x + y < 150 else 3)


REGIONS = [
    # the boy
    (inside([(66, 116), (74, 110), (80, 107), (90, 107), (99, 113), (104, 120), (104, 133), (101, 139), (95, 143), (80, 143),
             (71, 134), (66, 127)]), face),
    (inside([(57, 109), (61, 102), (67, 97), (76, 94), (84, 92), (93, 97), (97, 104), (102, 105), (104, 121), (90, 107),
             (72, 111), (66, 119), (70, 134), (64, 126), (59, 119)]), hair),
    (inside([(27, 153), (40, 153), (44, 151), (49, 151), (52, 164), (46, 177), (36, 174), (27, 169)]), hand),
    (inside([(73, 143), (97, 143), (97, 180), (92, 185), (84, 184), (64, 176), (63, 170)]), jumper),
    (inside([(97, 143), (103, 137), (104, 118), (106, 111), (113, 108), (124, 114), (133, 126), (144, 146), (150, 155),
             (155, 192), (54, 192), (46, 178), (48, 167), (54, 165), (66, 171), (92, 186), (97, 180)]),
     lambda x, y: room(x, y) if x > 140 and COLOUR[y][x] == 5 else blazer(x, y)),
    # the master
    (lambda x, y: COLOUR[y][x] == 7 and y < 22 and 150 < x < 220,
     lambda x, y: R('skin', 4 if (x < 161 or 200 < x < 210) and y < 15 else 3)),
    (lambda x, y: COLOUR[y][x] == 2 and y < 38 and KIND[y][x] == 'light', suit),
    (inside([(165, 107), (182, 104), (185, 107), (184, 116), (172, 127), (166, 124)]), shoe),
    (inside([(190, 106), (204, 104), (210, 121), (205, 125), (198, 123), (190, 114)]), shoe),
    (inside([(161, 22), (178, 24), (186, 18), (196, 20), (208, 38), (204, 107), (166, 108), (164, 48)]), trousers),
    (inside([(144, 0), (227, 0), (227, 32), (216, 46), (214, 91), (204, 83), (166, 88), (154, 84), (149, 66), (149, 48)]), gown),
    # the room
    (lambda x, y: x > 131 + y * 0.095 and not (x < 145 and DARK[y][x]) and KIND[y][x] != 'cheq' or x > 146, doorway),
    # the board
    (inside([(83, 0), (109, 0), (120, 71), (101, 110), (100, 192), (11, 192), (0, 168), (0, 84)]), board),
    (lambda x, y: True, shade),
]


def main():
    rows = [[next(f for test, f in REGIONS if test(x, y))(x, y) for x in range(W)] for y in range(H)]
    save('art/loading/screen.png', rows, table(LOADING))


if __name__ == '__main__':
    main()
