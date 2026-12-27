"""What the painters share: the original's pixels, ramps and saving."""
import os
import sys

sys.dont_write_bytecode = True
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import scene  # noqa: E402,F401
from scene import orig  # noqa: E402,F401
from PIL import Image  # noqa: E402

CLEAR = 227
STEP = (0, 36, 73, 109, 146, 182, 219, 255)


def ramp_of(ramps):
    """ramp(name, step) of a palette: the index, with the step held inside the ramp."""
    def ramp(name, step):
        first, colours = ramps[name]
        return first + max(0, min(len(colours) - 1, int(step)))
    return ramp


def save(path, rows, colours):
    """An 8-bit palette PNG. colours is {index: 0xRGB}."""
    im = Image.new('P', (len(rows[0]), len(rows)))
    im.putpalette([STEP[colours.get(i, 0) >> s & 7] for i in range(256) for s in (8, 4, 0)])
    im.putdata(bytes(v for row in rows for v in row))
    path = os.path.join(ROOT, path)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im.save(path)


def near(a, x, y, value, eight=False):
    """How many neighbours of x, y have the value."""
    n = 0
    for dy in (-1, 0, 1):
        for dx in (-1, 0, 1):
            if (dx or dy) and (eight or not (dx and dy)) and 0 <= y + dy < len(a) and 0 <= x + dx < len(a[0]):
                n += a[y + dy][x + dx] == value
    return n
