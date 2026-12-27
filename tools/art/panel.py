#!/usr/bin/env python3
"""Paints the bottom of the screen, art/scene/panel.png: the logo, the lesson box and the
scores on dark blue, and between them the stripes of a school tie."""
from common import ramp_of, save, scene
from palette import SKOOL, table

R = ramp_of(SKOOL)
W, H = 256, 24


def main():
    ink, start = scene.panel()
    lit = [[start[W * y + x] not in (0, 2, 8) for x in range(W)] for y in range(H)]
    rows = []
    for y in range(H):
        row = []
        for x in range(W):
            tie = 64 <= x < 96 or 160 <= x < 192
            if tie:
                edge = {64: 1, 95: 4, 160: 1, 191: 4}.get(x)
                k = (x + y) % 16
                v = R('panel', edge) if edge is not None else R('gold', 2) if k in (0, 5) else R('red', 1 if k < 5 else 0)
            elif lit[y][x]:
                # the logo is lighter at the top of its letters; the words are plain
                v = R('logo', 4 if x >= 192 else 3 - (y - 4) // 7)
            elif x < 64 and x and y and lit[y - 1][x - 1]:
                v = R('black', 0)                               # the shadow of the logo
            else:
                v = R('panel', 1)
            row.append(v)
        rows.append(row)
    save('art/scene/panel.png', rows, table(SKOOL))


if __name__ == '__main__':
    main()
