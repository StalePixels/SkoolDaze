"""The original game in memory: the bytes of original/skooldaze.tap at their addresses.

The tape has the loading screen at 0x4000 and the game at 0x6000 to 0xFFFF.
Nothing is packed or moved, so each byte of the game has a place in the file.
"""
import os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
TAPE = os.path.join(ROOT, 'original', 'skooldaze.tap')
FIRST, GAME_OFFSET, GAME_LENGTH = 0x6000, 7010, 40960
SCREEN_OFFSET, SCREEN_LENGTH = 76, 6912

WIDTH, TOP, ROWS = 96, 152, 21          # the skool in cells; its first row is in page 152
SPRITE_PAGE = 173                       # tile numbers: 3 columns of 4 pages, by state
BOYS, TEACHERS = 185, 201               # pages of the tiles of the two kinds of sprite

with open(TAPE, 'rb') as _f:
    tape = _f.read()
memory = bytearray(FIRST) + tape[GAME_OFFSET:GAME_OFFSET + GAME_LENGTH]


def offset(address):
    """The place in the file of an address of the running game."""
    if not FIRST <= address <= 0xFFFF:
        raise ValueError(hex(address))
    return GAME_OFFSET + address - FIRST


def skool_tile(x, y):
    """(address of the first byte of the tile, attribute) of a cell. The 8 bytes are 256 apart."""
    page = 128 + 8 * (x >> 5)
    row = 256 * (TOP + y)
    return page * 256 + memory[row + x], memory[row + 128 + x]


def skool_bits(x, y):
    """The 8 bytes of a cell of the skool. A set bit is ink."""
    at, _ = skool_tile(x, y)
    return [memory[at + 256 * n] for n in range(8)]


def sprite_tile(state, column, row, teacher):
    """The address of a tile of an animatory state, or None when it is empty."""
    ref = memory[256 * (SPRITE_PAGE + 4 * column + row) + state]
    return ref and 256 * (TEACHERS if teacher else BOYS) + ref


def sprite_pixels(state, teacher=None):
    """24 x 32 values: 0 shows the ground, 1 is paper (the ground's light), 2 is ink.

    The game draws (ground | first byte) & second byte for each line.
    """
    if teacher is None:
        teacher = 72 <= (state & 127) < 104
    out = [[0] * 24 for _ in range(32)]
    for column in range(3):
        for row in range(4):
            at = sprite_tile(state, column, row, teacher)
            if not at:
                continue
            for line in range(8):
                set_, keep = memory[at + 512 * line], memory[at + 512 * line + 256]
                for bit in range(8):
                    m = 128 >> bit
                    out[8 * row + line][8 * column + bit] = 2 if not keep & m else 1 if set_ & m else 0
    return out


STATES = [s for s in range(256) if (s & 127) < 104 or (s & 127) == 127]
