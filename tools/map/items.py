#!/usr/bin/env python3
"""Writes map.json: what each byte of the tape is. docs/map.md has the same in words.

Addresses are those of the running game. orig.py turns them into places in the file.
"""
import json
import os
import sys

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import orig  # noqa: E402

# The first address of each routine. It goes on to the next item.
CODE = [
    24576, 24731, 24832, 24843, 24972, 24993, 25008, 25108, 25126, 25248, 25266, 25303, 25367, 25374,
    25404, 25484, 25488, 25534, 25695, 25700, 25750, 25810, 25820, 25830, 25856, 25916, 25956, 25962,
    25983, 26084, 26184, 26194, 26282, 26342, 26422, 26426, 26450, 26471, 26584, 26784, 26880, 27008,
    27026, 27090, 27111, 27126, 27196, 27206, 27246, 27266, 27303, 27351, 27353, 27387, 27406, 27442,
    27453, 27476, 27480, 27517, 27543, 27632, 27733, 27748, 27772, 27808, 27823, 27888, 27914, 27932,
    28102, 28143, 28211, 28220, 28304, 28327, 28416, 28446, 28544, 28558, 28569, 28642, 28655, 28665,
    28672, 28716, 28733, 28744, 28775, 28786, 28799, 28807, 28882, 28968, 28994, 29148, 29160, 29284,
    29394, 29442, 29518, 29706, 29735, 29746, 29871, 29977, 30042, 30097, 30132, 30156, 30208, 30258,
    30278, 30408, 30432, 30457, 30464, 30636, 30890, 31040, 31110, 31130, 31162, 31178, 31188, 31229,
    31282, 31452, 31638, 31648, 31739, 31768, 31807, 31815, 31834, 31854, 31895, 31904, 31919, 31944,
    31952, 31968, 31985, 31996, 32048, 32132, 32158, 32167, 32178, 32216, 32234, 32242, 32250, 32279,
    32390, 32400, 32406, 32418, 32470, 32484, 32497, 44520, 44776, 44919, 45032, 45170, 45288, 45429,
    45544, 45682, 45800, 45937, 46056, 46070, 46202, 46312, 46568, 46824, 47080, 47208, 47336, 58604,
    60128, 60139, 60896, 61152, 61408, 62208, 62464, 62495, 62574, 62610, 62617, 62628, 62674, 62705,
    62714, 62750, 62771, 62905, 62938, 63056, 63146, 63191, 63231, 63242, 63270, 63352, 63374, 63456,
    63488, 63573, 63668, 63734, 63749, 63768, 63779, 63829, 63909, 63931, 63964, 63973, 63990, 64004,
    64016, 64035, 64042, 64073, 65088, 65106, 65111, 65141]

# Bytes that nothing uses: first address and length.
UNUSED = [
    (24699, 32), (24825, 7), (24963, 9), (25106, 2), (25373, 1), (25402, 2), (25480, 4), (25532, 2),
    (25691, 4), (25749, 1), (25802, 8), (25853, 3), (25952, 4), (25981, 2), (26075, 9), (26175, 9),
    (26276, 6), (26336, 6), (26572, 12), (26621, 3), (26654, 1), (27007, 1), (27125, 1), (27191, 5),
    (27262, 4), (27297, 6), (27451, 2), (27512, 5), (27542, 1), (27621, 11), (27726, 7), (27798, 10),
    (27822, 1), (27886, 2), (27909, 5), (28101, 1), (28303, 1), (28380, 36), (28442, 4), (28533, 11),
    (28658, 7), (28713, 3), (28802, 5), (28960, 8), (29137, 11), (29153, 7), (29278, 6), (29385, 9),
    (29441, 1), (29513, 5), (29696, 10), (29732, 3), (29868, 3), (29972, 5), (30039, 3), (30093, 4),
    (30203, 5), (30251, 7), (30276, 2), (30406, 2), (30603, 5), (30888, 2), (31034, 6), (31108, 2),
    (31152, 10), (31255, 1), (31447, 5), (31637, 1), (31831, 3), (31852, 2), (31903, 1), (32131, 1),
    (32212, 4), (32256, 7), (32387, 3), (32469, 1), (32497, 15), (44411, 4), (44539, 4), (45053, 2),
    (45169, 1), (46201, 1), (46460, 3), (46590, 1), (46718, 1), (46842, 5), (46971, 4), (47358, 1),
    (55839, 1), (55947, 5), (56085, 11), (56341, 11), (56597, 11), (56862, 2), (58600, 4), (58623, 1),
    (60120, 8), (60153, 7), (60376, 8), (60632, 8), (60668, 4), (60888, 8), (60927, 1), (61144, 8),
    (61400, 8), (61783, 2), (62197, 11), (62453, 11), (62571, 3), (62669, 5), (62748, 2), (62902, 3),
    (62937, 1), (63055, 1), (63346, 6), (63373, 1), (63450, 6), (63486, 2), (63666, 2), (63767, 1),
    (63908, 1), (63930, 1), (63972, 1), (64107, 1), (64203, 16), (64252, 3), (64263, 2), (64287, 1),
    (64313, 1), (64340, 1), (64377, 7), (64409, 1), (64435, 1), (64457, 1), (64483, 1), (64495, 1),
    (64515, 1), (64535, 1), (64547, 1), (64559, 1), (64586, 1), (64606, 1), (64618, 1), (64630, 1),
    (64657, 1), (64677, 1), (64689, 1), (64701, 1), (64728, 1), (64748, 1), (64760, 1), (64768, 1),
    (64784, 1), (64800, 1), (64808, 1), (64824, 1), (64840, 1), (64891, 1), (64922, 1), (64930, 1),
    (64938, 1), (64946, 1), (64973, 2), (64987, 1), (65004, 20), (65151, 1), (65533, 3)]

FONT = range(32, 128)


def items():
    """(id, kind, address, length, what the decoder needs)"""
    out = []

    def add(name, kind, address, length, **more):
        out.append((name, kind, address, length, more))

    for y in range(orig.ROWS):
        row = 256 * (orig.TOP + y)
        add(f'skool/cells{y:02}', 'bytes', row, 96, used_by='tile numbers of a row, 32 for each part of the skool')
        add(f'skool/colours{y:02}', 'bytes', row + 128, 96, used_by='attributes of a row')
        add(f'people/state{y:02}', 'variables', row + 96, 32, used_by=f'person {y}')
        if y < 20:
            add(f'people/week{y:02}', 'bytes', row + 224, 32, used_by=f'his command list in each lesson, 224 to 255')
    add('skool/tiles', 'tiles', 0x8000, 3 * 2048, used_by='3 parts of 256 tiles; the 8 bytes of a tile are 256 apart')
    add('lessons/rooms', 'bytes', 0xACE0, 32, used_by='teacher and room of each lesson')
    add('lessons/week', 'bytes', 0xFE00, 64, used_by='the timetable')
    for column in range(3):
        for r in range(4):
            page = 256 * (orig.SPRITE_PAGE + 4 * column + r)
            add(f'cast/tiles{column}{r}', 'bytes', page, 104, used_by='tile of each state that faces left')
            add(f'cast/tiles{column}{r}right', 'bytes', page + 127, 105, used_by='the same to the right, and the pellet')
            add(f'cast/pellet{column}{r}', 'bytes', page + 255, 1, used_by='the pellet to the right')
    add('cast/boys', 'tiles', 0xB900, 4096, used_by='tiles of the boys: a byte to set, a byte to keep, for each line')
    add('cast/teachers', 'tiles', 0xC900, 4096, used_by='tiles of the teachers')
    for i in range(6):
        add(f'font/{"width" if not i else "column" + str(i)}', 'bytes', 0xD920 + 256 * i, 96, used_by='for the letters 32 to 127')
    add('panel/number', 'variables', 0xD900, 32)
    for name, at in (('bubble1', 60160), ('bubble2', 60416), ('lesson', 60672), ('score', 60928), ('logo', 61184)):
        add('panel/' + name, 'box', at, 216, used_by='24 attributes, then 24 lines of 8 bytes')
    add('panel/under', 'variables', 59904, 216)
    add('start/states', 'bytes', 0xDB00, 21)
    add('start/columns', 'bytes', 0xDC00, 21)
    add('start/flags', 'bytes', 0xDD00, 21)
    add('rooms/floors', 'bytes', 30608, 28, used_by='pairs: first column after the room, number of the room')
    add('rooms/places', 'bytes', 27082, 8, used_by='where a walk at random goes')
    add('panel/edges', 'bytes', 30115, 17)
    add('lessons/questions', 'bytes', 31256, 26, used_by='low bytes of the texts and of their gaps')
    add('keys/actions', 'bytes', 26624, 30, used_by='letter and routine')
    add('keys/kempston', 'variables', 26655, 1)
    add('keys/table', 'bytes', 26656, 96, used_by='entry of `actions` for the keys 32 to 127')
    add('keys/actions2', 'bytes', 26752, 12)
    add('keys/normal', 'bytes', 26764, 10)
    add('keys/int2', 'bytes', 26774, 10)
    add('sound/notes', 'bytes', 32263, 16, used_by='length and pitch')
    add('sound/theme', 'tune', 32353, 34)
    add('sound/shields1', 'tune', 32434, 12)
    add('sound/shields2', 'tune', 32446, 23)
    add('variables/view', 'variables', 32512, 256)
    add('lists/addresses', 'bytes', 0xFE80, 96, used_by='of the command lists 128 to 222')

    def text_end(at):
        # 3 in a spoken text goes on with the 8 spaces at 55830
        while orig.memory[at] not in (0, 3):
            at += 1
        return at + 1

    def texts(name, first, last, step=0):
        """Texts that end with 0 or 3, one after the other or in fields of `step`."""
        at, n = first, 0
        while at < last:
            end = text_end(at)
            add(f'text/{name}{n:02}', 'text', at, step or end - at)
            at, n = at + step if step else end, n + 1

    def texts_at(name, *places):
        for n, at in enumerate(places):
            add(f'text/{name}{n:02}', 'text', at, text_end(at) - at)

    texts_at('controls', 26836)
    for page, first in ((173, 44392), (174, 44648), (175, 44904), (176, 45160), (177, 45416), (178, 45672), (179, 45928),
                        (180, 46184), (181, 46440), (182, 46696), (183, 46952)):
        texts(f'cast{page}', first, first + 1)
    texts('space', 46199, 46200)
    texts('names', 55680, 55792, 14)
    texts_at('sir', 55792, 55830)
    texts_at('revision', 55936, 55945)
    texts('rooms', 55952, 56064, 16)
    for n, at in enumerate((56192, 56448, 56704, 56960)):
        texts(f'reprimand{n}', at, at + 128, 16)
    texts('2000', 56832, 56833)
    texts('answers', 57088, 58600, 12)
    texts('boards', 58624, 59904, 32)
    texts('demo', 60384, 60416, 16)
    texts('understood', 60640, 60641)
    texts_at('speech', 61440, 61457, 61468, 61499, 61508, 61543, 61568, 61598, 61624, 61652, 61665, 61689, 61699, 61714,
             61741, 61785, 61819, 61847, 61889, 61926, 62050, 62109, 62166)
    texts('names_wanted', 64108, 64109)
    texts('mumps', 64150, 64151)
    texts('year', 65248, 65280, 16)
    texts_at('playtime', 65280, 65333, 65423)

    starts = sorted(orig.memory[0xFE80 + 2 * n] | orig.memory[0xFE81 + 2 * n] << 8 for n in range(48))
    for a, b in zip(starts, starts[1:] + [65024]):
        add(f'lists/{a}', 'list', a, (64384 if a < 64384 <= b else b) - a)

    taken = sorted((a, n) for _, _, a, n, _ in out)
    firsts = sorted([a for a, _ in taken] + CODE + [a for a, _ in UNUSED] + [65536])
    for a in CODE:
        add(f'code/{a}', 'code', a, next(f for f in firsts if f > a) - a)
    # what is in an item after all, is not unused
    held = bytearray(65536)
    for _, _, a, n, _ in out:
        held[a:a + n] = b'\x01' * n
    for a, n in UNUSED:
        while n and held[a]:
            a, n = a + 1, n - 1
        m = 0
        while m < n and not held[a + m]:
            m += 1
        if m:
            add(f'unused/{a}', 'unused', a, m)
    return out


def main():
    table = [{'id': 'tape/' + n, 'kind': k, 'pieces': [{'file': 1, 'offset': a, 'length': b}]} for n, k, a, b in (
        ('header1', 'tape', 0, 21), ('basic', 'tape', 21, 31), ('header2', 'tape', 52, 21), ('screen_start', 'tape', 73, 3),
        ('loader', 'code', 6988, 18), ('screen_end', 'tape', 7006, 1), ('game_start', 'tape', 7007, 3), ('game_end', 'tape', 47970, 1))]
    table.append({'id': 'loading/screen', 'kind': 'screen', 'pieces': [{'file': 1, 'offset': orig.SCREEN_OFFSET, 'length': orig.SCREEN_LENGTH}]})
    for name, kind, address, length, more in sorted(items(), key=lambda i: i[2]):
        table.append({'id': name, 'kind': kind, 'pieces': [{'file': 1, 'offset': orig.offset(address), 'length': length}],
                      'address': f'0x{address:04X}', **more})
    with open(os.path.join(HERE, 'map.json'), 'w') as f:
        f.write('[\n' + ',\n'.join(' ' + json.dumps(i) for i in table) + '\n]\n')


if __name__ == '__main__':
    main()
