#!/usr/bin/env python3
"""The time of a pass: fits the constants of src/main.c to logs of the original, and shows
how many frames the original and the model take for the same passes. Run rules.py first."""
import os
import sys

import numpy as np

OUT = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))), 'build', 'test')
FRAME = 69888


def frames(times):
    """As frames_of in src/main.c."""
    phase = n = 0
    for t in times:
        phase += t
        if phase < FRAME:
            phase, n = 0, n + 1
        else:
            n += int(phase // FRAME)
            phase %= FRAME
    return n


def read(name):
    cells = {}
    for line in open(os.path.join(OUT, name + '.cells')):
        a = [int(x) for x in line.split()]
        cells[a[0]] = a[1:]
    out = []
    for line in open(os.path.join(OUT, name + '.log')):
        if line[0] == 'T':
            _, p, t, _ = line.split()
            c = cells.get(int(p))
            if c and not c[2] and int(t) < 400000:      # no other sound and no scroll
                out.append((1, c[0], c[3], c[1], int(t)))
    return np.array(out, float)


logs = {n: read(n) for n in sys.argv[1:] or ['white', 'week3', 'week6', 'shields', 'told2', 'reading', 'demo', 'week2']}
every = np.concatenate(list(logs.values()))
x, y = every[:, :4], every[:, 4]
k = np.linalg.solve(x.T.dot(x), x.T.dot(y))
for _ in range(8):
    w = 1 / np.maximum(np.abs(y - x.dot(k)), 3000)
    k = np.linalg.solve((x.T * w).dot(x), (x.T * w).dot(y))
print('T-states: %.0f + %.0f a cell + %.0f a person in it + %.0f a step sound' % tuple(k))
for name, a in logs.items():
    print(f'{name}: {len(a)} passes, original {frames(a[:, 4])} frames, model {frames(a[:, :4].dot(k))}')
