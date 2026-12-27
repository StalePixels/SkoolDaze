#!/usr/bin/env python3
"""Paints the whole skool, art/scene/skool.png.

The light comes from the upper left: a side wall that faces right is in shade, one that
faces left is lit. Each pixel of the original is dark, light or part of a chequer. A room
says what these are there; furniture then goes over the room.
"""
from common import near, ramp_of, save, scene
from palette import SKOOL, table

W, H = 768, 168
R = ramp_of(SKOOL)
_, START = scene.skool()
COLOUR = [[START[W * y + x] for x in range(W)] for y in range(H)]
DARK = [[c in (0, 8) for c in row] for row in COLOUR]


def chequers():
    """The pixels of the shaded areas: across a side the other kind, across a corner the same."""
    found = [[False] * W for _ in range(H)]
    for y in range(H):
        for x in range(W):
            d = DARK[y][x]
            sides = near(DARK, x, y, not d)
            corners = near(DARK, x, y, d, True) - near(DARK, x, y, d)
            found[y][x] = sides >= 3 and corners >= 2 if not d else sides >= 3 and corners >= 3
    out = [row[:] for row in found]
    for y in range(H):
        for x in range(W):
            if not found[y][x] and near(found, x, y, True) >= 2:
                out[y][x] = near(DARK, x, y, not DARK[y][x]) >= 3
    return out


CHEQ = chequers()
OUT = [[0] * W for _ in range(H)]


def dark(x, y):
    return not (0 <= x < W and 0 <= y < H) or DARK[y][x] and not CHEQ[y][x]


def light(x, y):
    return 0 <= x < W and 0 <= y < H and not DARK[y][x] and not CHEQ[y][x]


def cheq(x, y):
    return 0 <= x < W and 0 <= y < H and CHEQ[y][x]


def paint(box, f):
    """f(x, y) is an index, or None to leave the pixel. The box has its last column and row."""
    x0, y0, x1, y1 = box
    for y in range(y0, y1 + 1):
        for x in range(x0, x1 + 1):
            v = f(x, y)
            if v is not None:
                OUT[y][x] = v


def run(test, x, y, dx, dy):
    """The number of pixels in a row for which the test is true, both ways."""
    n = 1
    for s in (1, -1):
        k = 1
        while k < 40 and test(x + s * k * dx, y + s * k * dy):
            k += 1
        n += k - 1
    return n


def first(test, x, y, dx, dy):
    """How many steps of that kind come before this one."""
    n = 0
    while n < 60 and test(x + (n + 1) * dx, y + (n + 1) * dy):
        n += 1
    return n


# ---- floors, ceilings and the parts between them

def boards(x, y, lines, start, end):
    """Boards that lie across the view, wider towards the front."""
    if y == start:
        return R('floor', 1)                        # the shadow of the wall
    if y == end - 1:
        return R('floor', 5)                        # the edge of the floor
    if y == end:
        return R('black', 0)
    if y in lines:
        return R('floor', 2)
    board = sum(line < y for line in lines)
    if (x + 23 * board) % 56 == 0:
        return R('floor', 2)
    return R('floor', 3)


def ceiling(y, back):
    """back is the line where it meets the wall."""
    d = back - y
    return R('ceil', 1 if d == 1 else 3 if d <= 4 else 2 if d <= 10 else 1)


def base(x, y):
    """What a dark area is, from its height."""
    if y == 0:
        return R('black', 0)
    if y < 16:
        return ceiling(y, 16)
    if y == 56:
        return R('floor', 5)
    if y == 57:
        return R('black', 0)
    if 58 <= y < 64:
        return ceiling(y, 64)
    if 104 <= y < 112 and x < 647:
        return boards(x, y, (107,), 104, 111)
    if x >= 647 and 64 <= y < 145 or x == W - 1:
        return R('wood', 1)
    if y >= 152 or (y >= 145 and x >= 636):
        return boards(x, y, (147, 150, 154, 158, 163), 145 if x >= 636 else 152, 167)
    return R('wood', 1)


# ---- walls

def wall(ramp, tone, top, bottom, rail=None, brick=False):
    """A wall with a shadow under the ceiling, a skirting board, and below the rail another paint."""
    def f(x, y):
        t = top(x) if callable(top) else top
        b = bottom(x) if callable(bottom) else bottom
        if y > b - 4:
            return R('wood', tone + 1 if y == b - 3 else tone - 1)
        if y <= t:
            return R(ramp, tone - 2)
        if y <= t + 2:
            return R(ramp, tone - 1)
        if rail is not None:
            r = rail(x) if callable(rail) else rail
            if r <= y < r + 1:
                return R('wood', tone)
            if y >= r + 1:
                return R('dado', tone - 1)
        if brick and (y % 4 == 0 or (x + (4 if y // 4 % 2 else 0)) % 8 == 0):
            return R(ramp, tone - 1)
        return R(ramp, tone)
    return f


def side(box, ramp, tone, rail=None, bottom=None):
    """A side wall: its upper and lower edge are where the original has them. In shade it is
    the chequer, and lit it is the light part."""
    part = light if tone > 3 else cheq
    x0, y0, x1, y1 = box
    edges = {}
    for x in range(x0, x1 + 1):
        ys = [y for y in range(y0, y1 + 1) if part(x, y)]
        edges[x] = (min(ys), max(ys) + 1) if ys else (y0, y1)
    f = wall(ramp, tone, lambda x: edges[x][0], bottom or (lambda x: edges[x][1]), rail)
    paint(box, lambda x, y: f(x, y) if part(x, y) else None)


def back(box, ramp, tone, top, bottom, rail=None, shadow=0, brick=False):
    """A back wall. The side wall at its left throws a shadow on it, some pixels wide."""
    f, s = (wall(ramp, t, top, bottom, rail, brick) for t in (tone, tone - 1))
    paint(box, lambda x, y: (s if x - box[0] < shadow else f)(x, y) if light(x, y) else None)


# ---- things

def bevel(x, y, ramp, lit, shade):
    """A bar of a frame: lit at its left and upper edges."""
    return R(ramp, lit if not dark(x - 1, y) or not dark(x, y - 1) else shade)


def window(box, view=None, frame='white'):
    x0, y0, x1, y1 = box

    def f(x, y):
        if dark(x, y):
            if x in (x0, x1) or y in (y0, y1):
                return R('wood', 2)
            return bevel(x, y, frame, 5, 3)
        if cheq(x, y):
            return R(frame, 5) if DARK[y][x] and any(dark(x + a, y + b) for a, b in ((1, 0), (-1, 0))) else None
        if view:
            return view(x, y)
        d = x - x0 + y - y0
        if d % 19 in (6, 7, 10):
            return R('sky', 5)
        return R('sky', 0 + (y - y0) * 4 // (y1 - y0 + 1))
    paint(box, f)


BOOKS = [('red', 3), ('blue', 4), ('gold', 3), ('moss', 3), ('wood', 4), ('violet', 2), ('teal', 3),
         ('red', 2), ('ochre', 4), ('moss', 4), ('blue', 3), ('wood', 3), ('sage', 4)]


def shelves(box, planks, foot=None):
    """Rows of books between planks. A strip of the original is the lit side of a book, and
    the dark line at its right is the other side of it."""
    x0, y0, x1, y1 = box
    ids, count = {}, 0
    for y in range(y0, y1 + 1):
        for x in range(x0, x1 + 1):
            if DARK[y][x] or (x, y) in ids or y in planks:
                continue
            count += 1
            todo = [(x, y)]
            while todo:
                p = todo.pop()
                if p in ids or not (x0 <= p[0] <= x1 and y0 <= p[1] <= y1) or p[1] in planks or DARK[p[1]][p[0]]:
                    continue
                ids[p] = count
                todo += [(p[0], p[1] + 1), (p[0], p[1] - 1)]

    def book(n, y, lit):
        ramp, tone = BOOKS[(n * 5 + n // 7) % len(BOOKS)]
        return R(ramp, tone - 1 if lit else tone - 2)

    def f(x, y):
        if y in planks:
            return R('wood', 5)
        if y - 1 in planks or y + 1 in planks:
            return R('wood', 2 if y - 1 in planks else 0)
        if (x, y) in ids:
            top = (x, y - 1) not in ids
            if top and run(lambda a, b: (a, b) in ids, x, y, 1, 0) > 6:
                return R('white', 4)
            return book(ids[x, y], y, True)
        if (x - 1, y) in ids:
            return book(ids[x - 1, y], y, False)
        return R('wood', 0)
    paint(box, f)
    if foot:                                        # cupboards under the shelves
        a, b = foot

        def doors(x, y):
            if not light(x, y):
                return R('wood', 1)
            m = (x - x0) % 24
            if y == a or m == 1:
                return R('wood', 5)
            if y == b or m == 0:
                return R('wood', 2)
            if y == (a + b) // 2 and m in (3, 21):
                return R('gold', 5)
            return R('wood', 3 if y > b - 2 else 4)
        paint((x0, a, x1, b), doors)


def blackboard(box):
    x0, y0, x1, y1 = box
    paint(box, lambda x, y: R('board', 0))
    paint((x0 - 1, y0 - 1, x1 + 1, y1 + 1), lambda x, y: None if x0 <= x <= x1 and y0 <= y <= y1
          else R('wood', 5 if y == y0 - 1 or x == x0 - 1 else 4 if y > y1 else 3))


def shield(column, row):
    ramps = {1: 'blue', 2: 'red', 3: 'violet', 4: 'moss'}
    x0, y0 = 8 * column, 8 * row

    def kind(x, y):
        return ramps.get(COLOUR[y][x] & 7) if COLOUR[y][x] & 7 in ramps else None

    def f(x, y):
        k = kind(x, y)
        if k:
            return R(k, 4 if x - x0 < 3 or y == y0 + 1 else 3 if x - x0 < 6 else 2)
        inside = any(kind(i, y) for i in range(x0, x)) and any(kind(i, y) for i in range(x + 1, x0 + 8))
        return R('gold', 5 if x - x0 < 5 else 4) if inside else None
    paint((x0, y0, x0 + 7, y0 + 7), f)


def chairs(box, tube, seat, floor=None):
    """School chairs: the wide dark parts are the seat and the back, the narrow ones tubes."""
    def f(x, y):
        if dark(x, y):
            wide = any(all(dark(x + i, y + j) for i in (a, a + 1, a + 2) for j in (b, b + 1, b + 2))
                       for a in (-2, -1, 0) for b in (-2, -1, 0))
            if wide:
                # below the wall it is the floor, unless it is the seat
                if floor and y >= floor:
                    return None
                return R(seat, 5 if not dark(x, y - 1) or not dark(x, y - 2) else 4 if not dark(x - 1, y) else 3)
            if floor and y >= floor:
                return R('floor', 1)
            return R('wood', 1)
        if not light(x, y) or (y < 104 and not (run(light, x, y, 1, 0) <= 2 or run(light, x, y, 0, 1) <= 1)):
            return None
        return R(tube, 5 if y < 104 or not light(x - 1, y) else 4)
    paint(box, f)


def stairs(box, first_step, way):
    """first_step is the left upper corner of the end of a step, and way is 1 when the stairs
    go down to the right. What is behind the ends is a riser, or the narrow light of a step."""
    sx, sy = first_step

    def behind(x, y):
        return (x - sx >= y - sy - 7) if way > 0 else (sx + 6 - x >= y - sy - 7)

    def f(x, y):
        if COLOUR[y][x] in (7, 15):                 # the end of a step
            left, top = first(light, x, y, -1, 0), first(light, x, y, 0, -1)
            return R('white', 5 if top == 0 or left == 0 else 4 if top < 5 and left < 6 else 3)
        if cheq(x, y) and behind(x, y):
            return R('white', 1 if first(cheq, x, y, 0, -1) == 0 else 2)
        if light(x, y) and behind(x, y) and y < sy + 6 and run(light, x, y, 1, 0) <= 3 and run(light, x, y, 0, 1) <= 3:
            return R('white', 0)
        if light(x, y) and behind(x, y) and run(light, x, y, 0, 1) <= 3 and y >= sy + 3:
            return R('white', 4)
        if dark(x, y) and OUT[y][x] == R('wood', 1):
            return R('white', 0)
        return None
    paint(box, f)


def solid(ramp, lit, line=None, shade=None):
    """A thing with one colour, darker away from its lit edges."""
    def f(x, y):
        if light(x, y):
            return R(ramp, lit if not light(x, y - 1) or not light(x - 1, y) else lit - 1)
        if cheq(x, y):
            return None if shade is None else R(ramp, shade)
        return None if line is None else R(ramp, line)
    return f


def inside(points):
    """A test for a polygon."""
    def test(x, y):
        hit = False
        for (ax, ay), (bx, by) in zip(points, points[1:] + points[:1]):
            if (ay > y) != (by > y) and x < (bx - ax) * (y - ay) / (by - ay) + ax:
                hit = not hit
        return hit
    return test


def within(points, f):
    test = inside(points)
    return lambda x, y: f(x, y) if test(x, y) else None


# ---- the rooms

def top_floor():
    # the study
    side((1, 1, 47, 55), 'teal', 2, bottom=lambda x: 59)
    back((48, 16, 71, 55), 'teal', 4, 16, 56, shadow=3)
    window((11, 19, 34, 40))
    shelves((40, 25, 71, 40), (25, 33, 41))
    paint((40, 41, 71, 41), lambda x, y: R('wood', 2))
    study()
    # a landing
    side((65, 1, 103, 55), 'ochre', 2, 41, bottom=lambda x: 59)
    back((104, 16, 135, 55), 'ochre', 4, 16, 56, 41, 4)
    window((120, 24, 135, 39))
    # the revision library
    side((129, 1, 159, 55), 'ochre', 2, 41, bottom=lambda x: 59)
    back((160, 16, 279, 55), 'ochre', 4, 16, 56, 41)
    back((280, 16, 327, 55), 'ochre', 4, 16, 56, 41)
    for x in range(168, 330, 24):
        window((x, 16, x + 15, 23))
    side((256, 24, 259, 55), 'ochre', 2)
    shelves((153, 24, 255, 48), (25, 33, 41), (49, 55))
    shelves((280, 24, 327, 48), (25, 33, 41), (49, 55))
    # the Reading Room
    back((334, 16, 447, 55), 'ochre', 4, 16, 56, None)
    for x in range(336, 448, 24):
        window((x, 16, x + 15, 23))
    side((325, 1, 333, 55), 'ochre', 2, bottom=lambda x: 59)
    side((449, 1, 461, 55), 'ochre', 5, bottom=lambda x: 58)
    blackboard((336, 24, 399, 47))
    chairs((383, 40, 463, 55), 'gold', 'wood')
    # the Map Room
    back((464, 16, 575, 55), 'green', 4, 16, 56)
    for x0, x1 in ((463, 479), (488, 503), (511, 519), (528, 543), (552, 567)):
        window((x0, 16, x1, 23))
    side((577, 1, 597, 55), 'green', 5, bottom=lambda x: 58)
    side((598, 1, 606, 12), 'green', 5, bottom=lambda x: 58)
    world_map((472, 24, 511, 47))
    chairs((512, 40, 591, 55), 'gold', 'wood')
    # a landing
    back((600, 16, 631, 55), 'ochre', 4, 16, 56, 41)
    window((600, 24, 615, 39))
    side((633, 1, 661, 55), 'ochre', 5, 41, bottom=lambda x: 58)
    side((662, 1, 670, 13), 'ochre', 5, bottom=lambda x: 58)
    outside()


def world_map(box):
    x0, y0, x1, y1 = box

    def f(x, y):
        if not DARK[y][x]:
            return R('sea', 3 if DARK[min(H - 1, y + 1)][x] or DARK[y][x - 1] else 2)
        u, v = x - x0, y - y0
        coast = not DARK[y][x + 1] if x < x1 else False
        if v < 5 and u < 30:
            return R('land', 5 if coast else 6)
        if u < 10:
            return R('land', 3 if coast else 4) if v > 13 else R('land', 0 if coast else 1)
        return R('land', 1 if coast else 2) if v < 14 else R('land', 3 if coast else 4)
    paint(box, f)


def outside():
    clouds = [(700, 10, 13), (709, 7, 9), (717, 10, 12), (745, 22, 12), (753, 19, 8), (761, 22, 11)]

    def sky(x, y):
        tones = [4 if y > cy + 1 else 6 if y < cy else 5 for cx, cy, r in clouds
                 if cy - r // 2 < y <= cy + 3 and abs(x - cx) <= r - (cy - y if y < cy else (y - cy) * 2)]
        if tones:
            return R('sky', max(tones))
        trees = 49 - (0, 1, 2, 2, 3, 3, 2, 1, 1, 0, 0, 1, 2, 1, 0, 0)[x // 2 % 16] - (x // 23 % 3)
        if y >= trees:
            return R('leaf', 3 if y == trees else 2)
        return R('sky', 0 + y // 11)

    def f(x, y):
        c = COLOUR[y][x]
        if x >= 688 and not DARK[y][x] and c != 10:
            return sky(x, y)
        if c == 10:                                  # the roof
            row = y // 3
            return R('roof', 1 if y == 15 else 2 if (y % 3 == 2 or (x + 3 * (row % 2)) % 6 == 0) else 3)
        if x < 664 or c == 14 or x < 673 and y < 16:
            return None
        if c == 13:
            return sky(x, y)
        if not DARK[y][x] and c & 7 == 6:
            return R('brick', 2 if y % 4 == 3 or (x + 4 * (y // 4 % 2)) % 8 == 0 else 3)
        if c == 7:
            return R('white', 5 if y in (24, 31) or x in (664, 672) else 4)
        if 24 <= y < 40 and x < 680:
            return R('sky', 0) if (x + y) % 11 in (3, 4) else R('glass', 0)
        if y == 40:
            return R('iron', 5)
        return R('iron', 2 if x < 688 or y > 40 else 3)
    paint((662, 0, 767, 55), f)


def middle_floor():
    # the staff room
    side((1, 57, 47, 111), 'sage', 2, bottom=lambda x: 104 + (47 - x) * 7 // 46)
    back((48, 58, 95, 103), 'sage', 4, 64, 104, shadow=3)
    window((7, 70, 39, 88))
    window((56, 72, 79, 87))
    window((88, 72, 95, 87))
    staff_room()
    # stairs
    side((89, 57, 121, 111), 'ochre', 2, 86, lambda x: 104 + (121 - x) // 4)
    back((104, 59, 183, 103), 'ochre', 4, 60, 104, 86)
    paint((122, 104, 160, 110), lambda x, y: R('ochre', 2) if light(x, y) else None)
    window((160, 72, 183, 87))
    # the White Room
    side((176, 57, 199, 111), 'white', 2, bottom=lambda x: 104 + (199 - x) // 3)
    back((200, 64, 311, 103), 'white', 4, 64, 104, shadow=3)
    blackboard((208, 72, 271, 95))
    chairs((232, 95, 311, 109), 'white', 'wood', 104)
    # the Exam Room
    side((314, 57, 322, 111), 'ochre', 2)
    back((323, 64, 551, 103), 'ochre', 4, 64, 104)
    blackboard((328, 72, 391, 95))
    side((553, 57, 566, 109), 'ochre', 5)
    side((567, 57, 574, 70), 'ochre', 5, bottom=lambda x: 90)
    chairs((344, 95, 440, 109), 'gold', 'wood', 104)
    chairs((478, 95, 559, 109), 'gold', 'wood', 104)
    # stairs
    back((568, 59, 617, 103), 'ochre', 4, 60, 104, 86)
    side((616, 61, 646, 110), 'ochre', 5, 86, lambda x: 104 + (x - 616) * 7 // 30)
    paint((592, 104, 623, 110), lambda x, y: R('ochre', 2) if light(x, y) else None)
    window((567, 71, 575, 87))
    stairs((112, 60, 159, 110), (112, 65), 1)
    stairs((576, 60, 624, 110), (617, 65), -1)


def staff_room():
    # the sofa
    leather = solid('red', 3, 0, 1)

    def sofa(x, y):
        return None if light(x, y) and (x > 82 or y > 103) else leather(x, y)
    paint((57, 88, 86, 104), sofa)
    # the safe, a plain box with a dial
    paint((80, 72, 87, 79), lambda x, y: (R('iron', 1) if x in (80, 87) or y in (72, 79) else R('iron', 3))
          if DARK[y][x] else R('iron', 6 if y == 73 or x == 81 else 5))
    # armchairs in front, and wooden chairs with a low table
    def easy(x, y):
        if cheq(x, y):
            return R('gold', 1) if (6 < x < 18 and 91 < y < 104) or (22 < x < 25 and 88 < y < 98) else None
        if light(x, y):
            return R('gold', 4 if not light(x, y - 1) else 3)
        return R('gold', 0) if y < 104 or near(DARK, x, y, False) and y < 109 else None

    def plain(x, y):
        if cheq(x, y):
            return R('wood', 3) if (27 < x < 36 or 37 < x < 44) and y < 98 else None
        if light(x, y):
            return R('wood', 5) if y > 96 or x < 45 else None
        return R('wood', 1) if y < 104 else None
    paint((3, 88, 29, 110), easy)
    paint((26, 88, 56, 109), plain)
    paint((83, 98, 95, 109), lambda x, y: R('gold', 4 if y == 103 or x > 93 else 3)
          if light(x, y) and (y > 102 or x > 93) else R('gold', 0) if dark(x, y) and near(DARK, x, y, False) else None)


def study():
    def chair(x, y):
        if cheq(x, y):
            return R('red', 1) if 21 < x < 29 and 43 < y < 49 else None
        if light(x, y):
            return R('red', 3 if not light(x, y - 1) or not light(x - 1, y) else 2)
        return R('red', 0)
    paint((17, 42, 29, 55), chair)
    paint((30, 49, 39, 55), lambda x, y: R('wood', 5) if light(x, y) else R('wood', 1) if dark(x, y) else None)

    def desk(x, y):
        if y == 44:
            return R('wood', 5)
        if dark(x, y):
            return R('wood', 1)
        if x > 50:
            return R('wood', 2 if y % 4 else 1)
        if y in (48, 52):
            return R('wood', 2)
        if x == 45 and y in (46, 50, 54):
            return R('gold', 5)
        return R('wood', 4 if y in (45, 49, 53) or x == 41 else 3)
    paint((40, 44, 60, 55), lambda x, y: desk(x, y) if x < 53 or y > 44 else None)


def bottom_floor():
    # the big window
    def view(x, y):
        d = x + y
        hill = 141 + (x // 9 % 2) - x // 12
        if y >= hill + 6:
            return R('leaf', 4 if (y - hill) // 4 % 2 else 3)
        if y >= hill:
            return R('leaf', 1 if y > hill + 1 else 2)
        if d % 47 in (8, 9, 10, 14):
            return R('sky', 6)
        return R('sky', (y - 112) // 6)
    window((0, 112, 47, 166), view, 'iron')
    slope = [max([y for y in range(112, 167) if light(x, y)], default=0) for x in range(48)]
    slope = [max(s, slope[min(47, x + 3)]) for x, s in enumerate(slope)]
    paint((0, 150, 47, 167), lambda x, y: base(x, y) if y > slope[x] + 2 else R('iron', 5) if y > slope[x] else None)
    back((48, 112, 95, 151), 'ochre', 4, 110, 152, 134, 4)
    back((97, 112, 199, 151), 'ochre', 4, 110, 152, 134)
    # the near side of the stairs
    paint((97, 112, 142, 159), lambda x, y: wall('ochre', 5, 110, 160)(x, y) if light(x, y) else None)
    side((176, 112, 199, 162), 'ochre', 2, lambda x: 134 + max(0, 200 - x) // 3,
         lambda x: 152 + (199 - x) * 3 // 4)
    back((200, 112, 254, 151), 'ochre', 4, 110, 152, 134, 4)
    dinner_hall()
    back((512, 112, 551, 151), 'ochre', 4, 110, 152, 134)
    back((568, 112, 638, 151), 'ochre', 4, 110, 152, 134)
    paint((597, 112, 638, 159), lambda x, y: wall('ochre', 5, 110, 160)(x, y) if light(x, y) else None)
    side((553, 112, 566, 160), 'ochre', 5, lambda x: 134 + max(0, x - 552) // 3)
    side((567, 112, 574, 128), 'ochre', 5, bottom=lambda x: 180)
    stairs((103, 112, 167, 160), (104, 113), 1)
    stairs((568, 112, 632, 160), (625, 113), -1)
    gym()


def dinner_hall():
    def floor(x, y):
        return boards(x, y, (131, 134, 138, 142, 147, 154, 158, 163), 129, 167)

    def f(x, y):
        if y >= 129 and x < 512 and not cheq(x, y):
            if x > 488 + (y - 129) - 1 and y < 152:
                return wall('ochre', 5, 110, 129 + x - 488, )(x, y) if light(x, y) else R('wood', 1)
            return floor(x, y)
        if y == 128:
            return R('wood', 2)
        if x in (280, 288, 303, 304, 487) or DARK[y][x] and x < 300 and not cheq(x, y):
            return R('wood', 1)
        if COLOUR[y][x] & 7 == 3:                    # boarding, painted
            if y in (112, 113, 126, 127):
                return R('plum', 4 if y in (113, 126) else 1)
            return R('plum', 2 if x % 8 == 0 else 4 if x % 8 == 1 else 3)
        if 288 < x < 303:
            return R('ochre', 2 if x - 288 < 128 - y else 4)
        if x > 487:
            return R('ochre', 5)
        return None
    paint((257, 112, 510, 166), f)
    side((256, 112, 280, 151), 'ochre', 2)
    paint((257, 112, 280, 151), lambda x, y: floor(x, y) if light(x, y) else None)
    paint((255, 112, 256, 151), lambda x, y: R('wood', 1))
    # the long table and its bench
    paint((294, 146, 383, 166), lambda x, y: R('wood', 6 if y == 147 else 5 if y < 153 else 3 if y == 153 else 4 if y < 158
          else 3) if light(x, y) else R('wood', 1) if y <= 159 and run(dark, x, y, 0, 1) <= 2 else None)
    # a table, and a bench with a back
    top = inside([(443, 131), (461, 131), (471, 152), (448, 152)])
    rest = inside([(474, 131), (486, 146), (486, 153), (474, 139)])
    seat = inside([(465, 138), (474, 138), (486, 153), (486, 154), (472, 154)])

    def table_(x, y):
        if light(x, y):
            if y >= 152:
                return R('wood', 4) if y > 153 or x > 471 or run(light, x, y, 0, 1) > 3 or x < 471 else None
            return R('wood', 5) if top(x, y) else R('wood', 3) if rest(x, y) else R('wood', 4) if seat(x, y) else None
        return R('wood', 1) if y < 152 and x < 488 and near(DARK, x, y, True, True) < 7 else None
    paint((442, 130, 486, 165), table_)


def gym():
    back((647, 73, 679, 145), 'gym', 3, 72, 146)
    f = wall('gym', 4, 71, 151, brick=True)
    paint((680, 72, 709, 151), lambda x, y: f(x, y) if light(x, y) else None)
    side((720, 57, 766, 166), 'gym', 4)

    def bars(x, y):
        if light(x, y):
            post = x in (654, 679)
            return R('wood', 5 if post else 4 if y < 140 else 3)
        if y > 144:
            return None
        return R('gym', 1) if near(DARK, x, y, False) and y > 88 else R('wood', 1)
    paint((639, 89, 680, 146), lambda x, y: None if x < 648 and y < 112 else bars(x, y))
    # the frame that goes over the room
    paint((648, 61, 719, 71), lambda x, y: R('wood', 5 if y in (62, 64, 65) else 4) if light(x, y)
          else R('wood', 1))
    paint((710, 64, 719, 151), lambda x, y: R('wood', 6 if x == 710 else 5 if x < 713 else 4) if light(x, y)
          else R('wood', 1))
    # the box: a leather top, wooden sides
    body = inside([(685, 133), (701, 133), (702, 142), (703, 152), (682, 152)])

    def box(x, y):
        if dark(x, y) and y <= 151 and near(DARK, x, y, False, True) or y <= 135 and dark(x, y):
            return R('red', 3 if y == 132 else 2) if y <= 135 and 685 <= x <= 701 else R('wood', 1)
        if light(x, y) and body(x, y):
            left = x < 692 - (y - 134) // 5
            return R('wood', (3 if left else 5) - (y in (140, 146)))
        return None
    paint((681, 132, 704, 151), box)
    # the ropes, tied at a hook

    def ropes(x, y):
        if dark(x, y):
            if y > 137 and 738 <= x <= 745:
                return R('rope', 1 if x > 742 else 2 if y % 3 else 3)
            return R('gym', 1) if y < 65 and x < 729 else R('rope', 1)
        if light(x, y) and y > 60 and (run(light, x, y, 1, 0) <= 2 or y > 100 and run(light, x, y, 0, 1) <= 2):
            return R('rope', 4)
        return None
    paint((720, 61, 747, 157), ropes)


SHIELDS = [(6, 2), (8, 2), (47, 2), (50, 2), (78, 2), (45, 8), (50, 8), (55, 8), (60, 8), (65, 8),
           (26, 14), (28, 14), (30, 14), (65, 14), (67, 14)]


def main():
    paint((0, 0, W - 1, H - 1), base)
    top_floor()
    middle_floor()
    bottom_floor()
    for y in (2, 8, 14):
        for x in range(96):
            if any(COLOUR[8 * y + j][8 * x + i] & 7 in (1, 2, 3, 4) and COLOUR[8 * y + j][8 * x + i] < 8
                   for i in range(1, 7) for j in (1,)) and (x, y) in SHIELDS:
                shield(x, y)
    save('art/scene/skool.png', OUT, table(SKOOL))


if __name__ == '__main__':
    main()
