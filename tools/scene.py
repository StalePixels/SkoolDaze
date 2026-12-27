#!/usr/bin/env python3
"""The pictures that gfx/pictures.json cannot describe: the skool, the cast and the panel.

usage: tools/scene.py png [NAME ...] [--force]    art/scene/*.png, from the masks
       tools/scene.py make                        gfx/scene/*.msk, from the PNGs
       tools/scene.py check                       compares every PNG with its mask

The original has these pictures in cells of 8 x 8 pixels that lie apart in memory. This
program and the game put them together in the same way, and a mask lies over the result.
With no mask, png writes the original in its own colours, as a start.

skool.png    768 x 168. The whole skool.
panel.png    256 x 24. The bottom of the screen: the logo, the lesson box, the scores.
cast.png     312 x 256. 13 columns by 8 rows of 24 x 32, one for each picture of cast_states().
             All face left. The game mirrors them.

A pixel of skool.png and panel.png is an index of the set `skool`, 0 to 223.
A pixel of cast.png is 16 x slice + colour, in the set `sprites`. The slice is that of
SLICES, the colour 0 to 15 but 3. Index 227 is a pixel with no sprite. Those are fixed:
they are where the original shows the ground.

The masks: skool.msk and panel.msk have one byte for each pixel, index XOR (0xFF where the
original has ink). skool.msk has three parts of 256 x 168. cast.msk has 512 bytes for each
picture: four patterns of 16 x 16, left to right and then down, two pixels a byte with the
left one high. A half byte is colour XOR (15 where the original has ink), and 0 where it
shows the ground. stage.msk is gfx/stage.png as it is. The Makefile puts the four in the NEX,
in the order skool, panel, cast, stage (src/main.c, load).
"""
import os
import sys

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, 'map'))
import orig  # noqa: E402
from PIL import Image  # noqa: E402

ART, OUT = os.path.join(orig.ROOT, 'art', 'scene'), os.path.join(orig.ROOT, 'gfx', 'scene')
NONE, INDEXES = 227, 224
COLUMNS = 13

# Slices of the sprite palette. The eleven little boys share their pictures, in the slice
# 8; the game gives some of them the slices 9 to 12, which must have the same parts in the
# same places.
SLICES = {0: 0, 16: 1, 32: 2, 48: 3, 64: 8, 72: 4, 80: 5, 88: 6, 96: 7, 127: 13}
NAMES = {0: 'ERIC', 16: 'EINSTEIN', 32: 'ANGELFACE', 48: 'BOY WANDER', 64: 'little boys',
         72: 'MR CREAK', 80: 'MR WACKER', 88: 'MR ROCKITT', 96: 'MR WITHIT', 127: 'pellet'}


def cast_states():
    """The animatory states that the game shows, facing left, in the order of cast.png."""
    walk = (0, 1, 2, 3)
    boys = (*walk, 5, 6, 7)
    out = [*boys, *range(8, 14)]
    out += [16 + n for n in boys] + [32 + n for n in (*boys, 10, 11)]
    out += [48 + n for n in (*boys, 8, 9, 12, 13)] + [64 + n for n in boys]
    for teacher in (72, 80, 88, 96):
        out += [teacher + n for n in (*walk, 5, 7)]
    return out + [127]


def base(state):
    return max(b for b in SLICES if b <= state)


def zx_colour(ink, attribute):
    """An index of the start: the Spectrum's colours are 0 to 15."""
    return (attribute & 7 if ink else attribute >> 3 & 7) + (8 if attribute & 64 else 0)


def skool():
    """(ink, start colour) for each pixel, by rows of 768."""
    ink, start = bytearray(768 * 168), bytearray(768 * 168)
    for y in range(orig.ROWS):
        for x in range(orig.WIDTH):
            attribute = orig.skool_tile(x, y)[1]
            for line, byte in enumerate(orig.skool_bits(x, y)):
                for bit in range(8):
                    at = (8 * y + line) * 768 + 8 * x + bit
                    ink[at] = byte >> (7 - bit) & 1
                    start[at] = zx_colour(ink[at], attribute)
    return ink, start


# A box of the panel: its column, and its address: 24 attributes, then 24 lines of 8 bytes.
BOXES = ((0, 61184), (12, 60672), (24, 60928))


def panel():
    ink, start = bytearray(256 * 24), bytearray(b'\x02' * (256 * 24))
    for column, address in BOXES:
        for y in range(24):
            for x in range(64):
                byte = orig.memory[address + 24 + 8 * y + x // 8]
                at = 256 * y + 8 * column + x
                # the lesson box is empty until the game writes in it
                ink[at] = 0 if address == 60672 else byte >> (7 - x % 8) & 1
                start[at] = zx_colour(ink[at], orig.memory[address + 8 * (y // 8) + x // 8])
    return ink, start


START = [(0, 0, 0), (0, 0, 182), (182, 0, 0), (182, 0, 182), (0, 182, 0), (0, 182, 182), (182, 182, 0),
         (182, 182, 182), (0, 0, 0), (0, 0, 255), (255, 0, 0), (255, 0, 255), (0, 255, 0), (0, 255, 255),
         (255, 255, 0), (255, 255, 255)]


def palette_of(name):
    """The colours of a set, from its file or the start."""
    path = os.path.join(orig.ROOT, 'gfx', 'palettes', name + '.nxp')
    if os.path.exists(path):
        with open(path, 'rb') as f:
            data = f.read()
        colours = [(data[n], data[n + 1]) for n in range(0, len(data), 2)]
        step = [0, 36, 73, 109, 146, 182, 219, 255]
        rgb = [(step[a >> 5], step[a >> 2 & 7], step[(a & 3) << 1 | b & 1]) for a, b in colours]
    elif name == 'sprites':
        rgb = [(0, 0, 0) if n % 16 == 0 else (255, 255, 255) for n in range(256)]
    else:
        rgb = list(START)
    rgb += [(0, 0, 0)] * (256 - len(rgb))
    rgb[NONE] = (255, 0, 255)
    return [v for colour in rgb for v in colour]


def read(path):
    with open(path, 'rb') as f:
        return f.read()


def image(size, pixels, palette):
    im = Image.new('P', size)
    im.putpalette(palette_of(palette))
    im.putdata(bytes(pixels))
    return im


def pixels_of(name, size):
    im = Image.open(os.path.join(ART, name + '.png'))
    if im.mode != 'P' or im.size != size:
        sys.exit(f'{name}.png must be a palette PNG of {size[0]} x {size[1]}')
    return im.tobytes()


def flat_mask(name, size, ink):
    out = bytearray()
    for n, (v, i) in enumerate(zip(pixels_of(name, size), ink)):
        if v >= INDEXES:
            sys.exit(f'{name}.png: index {v} at {n % size[0]},{n // size[0]} is not 0 to {INDEXES - 1}')
        out.append(v ^ (255 if i else 0))
    return bytes(out)


def thirds(data):
    """Rows of 768 as three pictures of 256."""
    return b''.join(data[768 * y + 256 * k:768 * y + 256 * k + 256] for k in range(3) for y in range(168))


def rows(data):
    return b''.join(data[43008 * k + 256 * y:43008 * k + 256 * y + 256] for y in range(168) for k in range(3))


def cast_mask():
    states = cast_states()
    size = (24 * COLUMNS, 32 * (-(-len(states) // COLUMNS)))
    data, out = pixels_of('cast', size), bytearray()
    for n, state in enumerate(states):
        original, slice_ = orig.sprite_pixels(state), SLICES[base(state)]
        cell = [[0] * 32 for _ in range(32)]
        for y in range(32):
            for x in range(24):
                v = data[(n // COLUMNS * 32 + y) * size[0] + n % COLUMNS * 24 + x]
                o = original[y][x]
                where = f'cast.png: state {state} at {x},{y}'
                if (o == 0) != (v == NONE):
                    sys.exit(f'{where}: index {v}, but the original {"shows" if o == 0 else "hides"} the ground')
                if o:
                    if v >> 4 != slice_ or v & 15 == 3:
                        sys.exit(f'{where}: index {v} is not a colour of slice {slice_}')
                    cell[y][x] = v & 15 ^ (15 if o == 2 else 0)
        for top in (0, 16):
            for left in (0, 16):
                for y in range(16):
                    for x in range(0, 16, 2):
                        out.append(cell[top + y][left + x] << 4 | cell[top + y][left + x + 1])
    return bytes(out)


def cast_png():
    states = cast_states()
    width, height = 24 * COLUMNS, 32 * (-(-len(states) // COLUMNS))
    path, out = os.path.join(OUT, 'cast.msk'), bytearray(bytes([NONE]) * (width * height))
    mask = read(path) if os.path.exists(path) else None
    for n, state in enumerate(states):
        slice_ = SLICES[base(state)]
        for y, line in enumerate(orig.sprite_pixels(state)):
            for x, o in enumerate(line):
                if not o:
                    continue
                v = 0 if o == 2 else 15
                if mask:
                    byte = mask[512 * n + 256 * (y // 16) + 128 * (x // 16) + 8 * (y % 16) + x % 16 // 2]
                    v = (byte >> 4 if x % 2 == 0 else byte & 15) ^ (15 if o == 2 else 0)
                out[(n // COLUMNS * 32 + y) * width + n % COLUMNS * 24 + x] = 16 * slice_ + v
    return image((width, height), out, 'sprites')


def flat_png(name, size, ink, start):
    path = os.path.join(OUT, name + '.msk')
    if os.path.exists(path):
        mask = read(path)
        if name == 'skool':
            mask = rows(mask)
        start = bytes(m ^ (255 if i else 0) for m, i in zip(mask, ink))
    return image(size, start, 'skool')


def stage():
    """gfx/stage.png is wholly the game's own: its indexes, with no mask."""
    im = Image.open(os.path.join(orig.ROOT, 'gfx', 'stage.png'))
    if im.mode != 'P' or im.size != (256, 192) or max(im.tobytes()) >= INDEXES:
        sys.exit(f'gfx/stage.png must be a palette PNG of 256 x 192 with the indexes 0 to {INDEXES - 1}')
    return im.tobytes()


def masks():
    return {'stage': stage(), 'skool': thirds(flat_mask('skool', (768, 168), skool()[0])),
            'panel': flat_mask('panel', (256, 24), panel()[0]), 'cast': cast_mask()}


def main(argv):
    if not argv or argv[0] not in ('png', 'make', 'check'):
        sys.exit(__doc__)
    if argv[0] == 'png':
        names = [a for a in argv[1:] if a != '--force'] or ['skool', 'panel', 'cast']
        os.makedirs(ART, exist_ok=True)
        for name in names:
            path = os.path.join(ART, name + '.png')
            if os.path.exists(path) and '--force' not in argv:
                print(f'{name}.png is there already')
                continue
            im = (cast_png() if name == 'cast' else flat_png('skool', (768, 168), *skool()) if name == 'skool'
                  else flat_png('panel', (256, 24), *panel()))
            im.save(path)
    elif argv[0] == 'make':
        os.makedirs(OUT, exist_ok=True)
        for name, data in masks().items():
            with open(os.path.join(OUT, name + '.msk'), 'wb') as f:
                f.write(data)
    else:
        wrong = [n for n, data in masks().items() if read(os.path.join(OUT, n + '.msk')) != data]
        sys.exit(f'not the same: {", ".join(wrong)}' if wrong else 0)


if __name__ == '__main__':
    main(sys.argv[1:])
