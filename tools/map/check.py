#!/usr/bin/env python3
"""Decodes every item of map.json into build/map/, and names the bytes that are in no item.

It stops when two items have the same byte, when a text has no end, when a command list
does not end where the next one starts, or when a table points to something that is not there.
"""
import json
import os
import sys

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import orig  # noqa: E402
from PIL import Image  # noqa: E402

OUT = os.path.join(orig.ROOT, 'build', 'map')
# The operands of the commands in the lists, in bytes, or -1 when nothing comes after one.
COMMANDS = {25247: -1, 25303: 1, 25534: 2, 27111: 0, 27246: 0, 27266: 0, 27453: 2, 27476: 1, 27480: 1, 27808: 0, 31162: -1,
            31807: 0, 31815: -1, 31834: 2, 31838: 2, 31854: -1, 32132: 0, 32158: 0, 32167: 1, 32178: -1, 63374: 0, 63456: 0,
            63488: 0, 63964: -1, 64035: 0}
LOOK = {0: (90, 140, 90), 1: (255, 255, 255), 2: (0, 0, 0)}


def word(at):
    return orig.memory[at] | orig.memory[at + 1] << 8


def text(at, length):
    data = orig.memory[at:at + length]
    end = next((i for i, c in enumerate(data) if c in (0, 3)), None)
    if end is None:
        sys.exit(f'the text at {at} does not end in its item')
    return ''.join(chr(c) if 32 <= c < 128 else f'<{c}>' for c in data[:end])


def command_list(at, length, starts):
    end, out = at + length, []
    while at < end and any(orig.memory[at:end]):
        command = word(at)
        if command not in COMMANDS:
            sys.exit(f'{command} at {at} is not a command')
        n = COMMANDS[command]
        out.append(f'{command} ' + ' '.join(str(orig.memory[at + 2 + i]) for i in range(max(n, 0))))
        at += 2 + max(n, 0)
    if at > end:
        sys.exit(f'the list goes on after {end}')
    return ' / '.join(out)


def bits(name, rows, scale=4):
    im = Image.new('RGB', (8 * len(rows[0]), len(rows)))
    im.putdata([(0, 0, 0) if b >> (7 - i) & 1 else (255, 255, 255) for row in rows for b in row for i in range(8)])
    im.resize((im.width * scale, im.height * scale), 0).save(os.path.join(OUT, name + '.png'))


def pictures():
    bits('skool', [[orig.skool_bits(x, y)[line] for x in range(96)] for y in range(21) for line in range(8)], 2)
    states = orig.STATES
    im = Image.new('RGB', (16 * 26, -(-len(states) // 16) * 34), LOOK[0])
    for n, state in enumerate(states):
        for y, row in enumerate(orig.sprite_pixels(state)):
            for x, v in enumerate(row):
                im.putpixel((n % 16 * 26 + x, n // 16 * 34 + y), LOOK[v])
        # right is left in a mirror
        if state < 128 and orig.sprite_pixels(state) != [r[::-1] for r in orig.sprite_pixels(state + 128)]:
            sys.exit(f'state {state} is not the mirror of {state + 128}')
    im.resize((im.width * 4, im.height * 4), 0).save(os.path.join(OUT, 'cast.png'))
    for name, at in (('bubble1', 60160), ('bubble2', 60416), ('score', 60928), ('logo', 61184)):
        bits(name, [orig.memory[at + 24 + 8 * y:at + 32 + 8 * y] for y in range(24)])
    columns = []
    for c in range(32, 128):
        width = orig.memory[0xD900 + c]
        if not 1 <= width <= 5:
            sys.exit(f'the letter {c} has a width of {width}')
        columns += [orig.memory[0xD900 + 256 * (i + 1) + c] for i in range(width)] + [0]
    columns += [0] * (-len(columns) % 8)
    bits('font', [[sum((columns[8 * k + i] >> (7 - y) & 1) << (7 - i) for i in range(8)) for k in range(len(columns) // 8)]
                  for y in range(8)])


def main():
    with open(os.path.join(HERE, 'map.json')) as f:
        items = json.load(f)
    os.makedirs(OUT, exist_ok=True)
    owner, lines, starts = {}, [], set()
    for i in items:
        for p in i['pieces']:
            if p['offset'] + p['length'] > len(orig.tape):
                sys.exit(f'{i["id"]} is outside the file')
            for at in range(p['offset'], p['offset'] + p['length']):
                if at in owner:
                    sys.exit(f'{i["id"]} and {owner[at]} both have the byte {at}')
                owner[at] = i['id']
        if i['kind'] == 'list':
            starts.add(int(i['address'], 0))
    for i in items:
        at, length = int(i.get('address', '0'), 0), i['pieces'][0]['length']
        if i['kind'] == 'text':
            lines.append(f'{i["id"]} {at}: {text(at, length)}')
        elif i['kind'] == 'list':
            lines.append(f'{i["id"]}: {command_list(at, length, starts)}')
        elif i['kind'] == 'tune':
            notes = orig.memory[at:at + length]
            if notes[-1] or 0 in notes[:-1]:
                sys.exit(f'{i["id"]} does not end with its item')
            lines.append(f'{i["id"]}: ' + ' '.join(f'{n >> 1 & 7}x{n >> 4}{"." if n & 1 else ""}' for n in notes[:-1]))
    for n in range(48):
        if word(0xFE80 + 2 * n) not in starts:
            sys.exit(f'command list {128 + 2 * n} is not in the map')
    for who in range(20):
        for lesson in range(224, 256):
            n = orig.memory[256 * (152 + who) + lesson]
            if n % 2 or not 128 <= n <= 222:
                sys.exit(f'person {who} has no list for the lesson {lesson}')
    pictures()
    with open(os.path.join(OUT, 'items.txt'), 'w') as f:
        f.write('\n'.join(lines) + '\n')
    missing = [at for at in range(len(orig.tape)) if at not in owner]
    runs = []
    for at in missing:
        if runs and at == runs[-1][1] + 1:
            runs[-1][1] = at
        else:
            runs.append([at, at])
    print(f'{len(items)} items. Bytes in no item: ' + (', '.join(f'{a} to {b} (0x{a - 7010 + 0x6000:04X})' for a, b in runs) or 'none'))


if __name__ == '__main__':
    main()
