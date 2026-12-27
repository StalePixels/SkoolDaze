#!/usr/bin/env python3
"""Compares src/rules with the original, pass by pass.

usage: rules.py [-k] [NAME ...]      -k: with the logs that are there

Each scenario runs the original in MAME with a list of keys and pokes, and then the C rules
on this computer with the same random numbers and keys. After each pass, everybody's bytes
and the state must be equal. SKOOL_ROMS is the folder of MAME's ROM sets.
"""
import os
import random
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
OUT = os.path.join(ROOT, 'build', 'test')
ERIC = 172 * 256 + 96
WALKS = 'QAOP' * 6 + 'opqa' + 'OOOPPP' * 3


def play(seed, passes, lesson, start_mode=None, keys=WALKS + 'sfhjwJJJFFHHHU', quick=True):
    """Random keys. The bell comes early, so that the lessons go by."""
    r, out, n = random.Random(seed), [], 1
    out.append(f'poke 1 32761 {(lesson - 1) & 63}')
    if start_mode:
        out.append(f'poke 2 32746 {start_mode}')
    held, left = 'P', 0
    while n < passes:
        if not left:
            held, left = r.choice(keys), r.choice((1, 1, 2, 5, 9))
        left -= 1
        out.append(f'key {n} {ord(held)}')
        n += r.randint(2, 12)
        if held == 'w' and r.random() < .7:
            for c in r.choice(('1066', 'abc', 'ABCDEFGHIJKLM', 'i am ERIC!')) + '\r':
                out.append(f'key {n} {ord(c)}')
                n += r.randint(9, 14)
    if quick:
        for at in range(1500, passes, 1500):
            out.append(f'poke {at} 32760 0')
    return out


def place(seed, passes, lesson, mode, spots, keys):
    """ERIC goes from spot to spot, and does what is worth doing there."""
    r, out = random.Random(seed), [f'poke 1 32761 {(lesson - 1) & 63}', f'poke 2 32746 {mode}']
    n = 60
    while n < passes - 200:
        y, x, state, left = r.choice(spots)
        out += [f'poke {n} 32763 0', f'poke {n} {ERIC + 1} {y}', f'poke {n} {ERIC + 2} {x}', f'poke {n} {ERIC} {state}',
                f'poke {n} 32512 {left}']
        for k in range(r.randint(2, 6)):
            out.append(f'key {n + 4 + 30 * k} {ord(r.choice(keys))}')
        n += r.randint(90, 200)
    return out


SHIELD_SPOTS = [(155, 5, 0), (155, 7, 0), (162, 47, 0), (162, 55, 0), (162, 65, 128), (169, 26, 0), (169, 28, 0),
                (169, 30, 0), (169, 65, 0), (169, 68, 128), (158, 73, 0), (164, 73, 0), (164, 16, 128), (155, 78, 0)]
def look(spots):
    """The view at a spot, so that a shield there is on the screen."""
    return [(y, x, s, max(0, min(64, (x - 12) & ~7))) for y, x, s in spots]


def lesson_in(room):
    """The first lessons in a room, with each teacher."""
    sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
    import orig
    seen, out = set(), []
    for n in range(64):
        what = orig.memory[0xAC00 + orig.memory[0xFE00 + n]]
        if what & 15 == room and what not in seen:
            seen.add(what)
            out.append(n)
    return out


CHAIRS = {1: (155, 50), 2: (155, 66), 3: (162, 31), 4: (162, 45)}


def in_class(room, mode, passes=7000):
    """ERIC sits in class, in each lesson of a room."""
    y, x = CHAIRS[room]
    out, n = [f'poke 2 32746 {mode}'], 1
    lessons = lesson_in(room)
    each = passes // len(lessons)
    for lesson in lessons:
        out += [f'poke {n} 32761 {(lesson - 1) & 63}', f'poke {n + 1} 32760 0'] if n > 1 else [f'poke 1 32761 {(lesson - 1) & 63}']
        for at in range(n + 300, n + each, 50):
            out += [f'poke {at} 32763 128', f'poke {at} {ERIC} 5', f'poke {at} {ERIC + 1} {y}', f'poke {at} {ERIC + 2} {x}']
        # half way he stands on a board that he wrote on
        n += each
    return out


def whole(lesson, mode, there, year=False):
    """One lesson to its bell. `there`: the parts of it, in 32nds, with ERIC on his chair."""
    sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
    import orig
    room = orig.memory[0xAC00 + orig.memory[0xFE00 + lesson]] & 15
    y, x = CHAIRS.get(room, (169, 45))
    out = [f'poke 1 32761 {(lesson - 1) & 63}', f'poke 2 32746 {mode}', 'poke 3 32760 17']
    for n in range(200, 4500, 20):
        here = n * 32 // 4500 in there
        y1, x1, state, status = (y, x, 5, 128) if here else (169, 88, 0, 0)
        out += [f'poke {n} {ERIC + 1} {y1}', f'poke {n} {ERIC + 2} {x1}', f'poke {n} {ERIC} {state}', f'poke {n} 32763 {status}']
    if year:            # the year is on every board when the teacher comes
        out += [f'poke 150 {a} 172' for a in (32749, 32751, 32753)]
        out += [f'poke 150 {32667 + i} {ord(c)}' for i, c in enumerate('1066')]
        out += [f'poke 150 {b + i} {ord(c)}' for b in (32680, 32686, 32692) for i, c in enumerate('1066')]
    return out


def with_teacher(number, room=None):
    """The first lesson of ERIC with this teacher, 0 to 3, or in a room."""
    sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
    import orig
    for n in range(64):
        what = orig.memory[0xAC00 + orig.memory[0xFE00 + n]]
        if (what & 15 < 5 and what >> 4 == number) if room is None else what & 15 == room:
            return n


ALL = range(32)
LAST_SHIELD = ['poke 90 32747 1', 'poke 92 32747 1', f'poke 95 {ERIC + 1} 155', f'poke 95 {ERIC + 2} 6', f'poke 95 {ERIC} 0',
               'poke 95 32512 0', 'poke 95 32763 0', 'key 98 106', 'key 200 106', 'key 300 106']


def told(seed):
    """Playtimes only, with the answer to little boy 10."""
    out = ['poke 1 32761 63', f'poke 2 32746 {seed % 3 + 1}']
    for n in range(60, 7000, 7 + seed % 5):
        out.append(f'key {n} {ord("u")}')
    for n in range(300, 7000, 450):
        out += [f'poke {n} 32761 63', f'poke {n + 1} 32760 0'] if n < 2500 else []
    return out


def special(lesson, mode, meets=None):
    """A special playtime to its end. ERIC answers little boy 10. `meets`: who comes to him."""
    out = [f'poke 1 32761 62', f'poke 1 {65024 + 63} {lesson}', f'poke 2 32746 {mode}']
    out += [f'key {n} {ord("u")}' for n in range(60, 7000, 9)]
    if meets:
        for n in range(3000, 7000, 300):
            for who, x in ((172, 60), (meets, 60)):
                at = who * 256 + 96
                out += [f'poke {n} {at} {0 if who == 172 else 32}', f'poke {n} {at + 1} 169', f'poke {n} {at + 2} {x}']
    return out


def silent():
    """Little boy 10 gets no answer, and says it again."""
    return [x for x in special(245, 1) if not x.startswith('key')]


def crowd(lesson):
    """Everybody meets on one spot again and again: falls, trips, and ANGELFACE's fist."""
    out = [f'poke 1 32761 62', f'poke 1 {65024 + 63} {lesson}', 'poke 2 32746 2']
    for n in range(200, 7000, 150):
        spot = 30 + n // 150 % 40
        for who in range(163, 170):
            at = who * 256 + 96
            # the high byte of his task: he may be on a staircase
            out += [f'poke {n} {at + 10} 0', f'poke {n} {at + 1} 169', f'poke {n} {at + 2} {spot + who % 3}']
        out += [f'poke {n} {168 * 256 + 96} 32', f'poke {n} {168 * 256 + 98} {spot + 6}', f'poke {n} {ERIC} 128',
                f'poke {n} {ERIC + 1} 169', f'poke {n} {ERIC + 2} {spot + 3}', f'poke {n} 32763 0', f'key {n + 20} 104']
    return out


def on_boys():
    """A boy lies under ERIC, who jumps on him and turns round there."""
    out = ['poke 1 32761 63']
    for n in range(100, 1900, 180):
        for who in (152 + n // 180 % 11, 167 + n // 180 % 3):
            at = who * 256 + 96
            base = {167: 48, 168: 32, 169: 16}.get(who, 64)
            for k in range(0, 160, 10):
                out += [f'poke {n + k} {at} {base + 7}', f'poke {n + k} {at + 1} 169', f'poke {n + k} {at + 2} 30',
                        f'poke {n + k} {at + 15} 70', f'poke {n + k} {at + 16} 106', f'poke {n + k} {at + 17} 17']
        out += [f'poke {n} {ERIC + 1} 169', f'poke {n} {ERIC + 2} 30', f'poke {n} {ERIC} {128 * (n // 180 % 2)}', f'poke {n} 32763 0']
        out += [f'key {n + 5 + 17 * k} {ord(c)}' for k, c in enumerate('joopjpxo')]
    return out


def open_safe():
    """The code on each board, then a jump at the safe."""
    out = ['poke 1 32761 63', 'poke 2 32746 2'] + [f'poke 3 {32671 + i} {ord(c)}' for i, c in enumerate('ABCD')]
    for i, (y, x) in enumerate(((155, 45), (162, 29), (162, 44))):
        n = 100 + 500 * i
        out += [f'poke {n} 32763 0', f'poke {n} 32746 2', f'poke {n} {ERIC + 1} {y}', f'poke {n} {ERIC + 2} {x}', f'poke {n} {ERIC} 0']
        out += [f'poke {n} {32671 + k} {ord(c)}' for k, c in enumerate('ABCD')]
        out += [f'key {n + 12 + 14 * k} {ord(c)}' for k, c in enumerate('wabcD ok, this is a long line\r')]
        out += [f'poke {n + 440} {ERIC + 1} 162', f'poke {n + 440} {ERIC + 2} 10', f'poke {n + 440} {ERIC} 0', f'poke {n + 440} 32763 0',
                f'key {n + 446} 106']
    return out


def stairs():
    out = ['poke 1 32761 63']
    for i, x in enumerate((14, 16, 72, 75)):
        n = 100 + 200 * i
        out += [f'poke {n} {ERIC + 1} {162 - (x - 12) if x < 48 else 162 - (77 - x)}'.replace('.0', ''), f'poke {n} {ERIC + 2} {x}', f'poke {n} 32763 0']
        out += [f'key {n + 5 + 12 * k} {ord(c)}' for k, c in enumerate('sSjqqaaQQAAops')]
    return out


CODE = [f'poke 3 {32671 + i} {ord(c)}' for i, c in enumerate('ABCD')]

SCENARIOS = {
    'start': (['key 60 80'], 3000, ''),
    'demo': ([], 7000, 'demo'),
    'week1': (play(1, 7000, 1), 7000, ''),
    'week2': (play(2, 7000, 12), 7000, ''),
    'week3': (play(3, 7000, 24, 2), 7000, ''),
    'week4': (play(4, 7000, 36), 7000, ''),
    'week5': (play(5, 7000, 47, 3), 7000, ''),
    'week6': (play(6, 7000, 54, 2), 7000, ''),
    'playtime': ([x for x in play(7, 7000, 0, 1) if '32760' not in x]
                 + [f'poke {n} 32761 63' for n in range(700, 7000, 1300)]
                 + [f'poke {n + 1} 32760 0' for n in range(700, 7000, 1300)], 7000, ''),
    'shields': (place(8, 7000, 0, 1, look(SHIELD_SPOTS), 'JJJFFFH'), 7000, ''),
    'unflash': (place(9, 7000, 3, 3, look(SHIELD_SPOTS), 'JJJFFFH'), 7000, ''),
    'safe': (CODE + place(10, 10000, 0, 2, look([(162, 10, 0), (162, 8, 128), (162, 29, 0), (155, 45, 0)]), 'JJwabcdAB\rh'), 7000, ''),
    'wacker': (whole(with_teacher(0), 1, ALL), 5000, ''),
    'rockitt': (whole(with_teacher(1), 3, ALL), 5000, ''),
    'withit': (whole(with_teacher(2), 1, ALL), 5000, ''),
    'creak': (whole(with_teacher(3), 1, ALL, True), 5000, ''),
    'creak2': (whole(with_teacher(3), 2, ALL), 5000, ''),
    'late': (whole(with_teacher(1), 1, range(18, 32)), 5000, ''),
    'leaves': (whole(with_teacher(3), 1, [*range(0, 14), *range(22, 32)]), 5000, ''),
    'dinner': (whole(with_teacher(0, 6), 1, [*range(0, 12), *range(20, 32)]), 5000, ''),
    'last1': (['poke 1 32761 63', 'poke 2 32746 1'] + LAST_SHIELD, 1000, ''),
    'last3': (['poke 1 32761 63', 'poke 2 32746 3'] + LAST_SHIELD, 1000, ''),
    'reading': (in_class(1, 1), 7000, ''),
    'map': (in_class(2, 2), 7000, ''),
    'white': (in_class(3, 1), 7000, ''),
    'exam': (in_class(4, 3), 7000, ''),
    'told1': (told(1), 7000, ''),
    'told2': (told(2), 7000, ''),
    'told3': (told(3), 7000, ''),
    'told4': (told(4), 7000, ''),
    'mumps': (special(243, 1, 168), 7000, ''),
    'grass': (special(244, 1), 7000, ''),
    'shooter': (special(245, 2), 7000, ''),
    'shooter2': (special(245, 1), 7000, ''),
    'silent': (silent(), 5000, ''),
    'stampede': (sorted(crowd(252) + [f'poke {n} {152 * 256 + 103} 1' for n in range(250, 7000, 700)]
                        + [f'poke {n} 32711 0' for n in range(100, 7000, 100)], key=lambda x: int(x.split()[1])), 7000, ''),
    'crowd': (crowd(246), 7000, ''),
    'boys': (on_boys(), 2000, ''),
    'open': (open_safe(), 1700, ''),
    'stairs': (stairs(), 1000, ''),
    'lines': (play(11, 7000, 2) + ['poke 1500 32711 3', 'poke 1501 32711 3'], 7000, ''),
}


def run(name, keep):
    todo, passes, mode = SCENARIOS[name]
    todo.sort(key=lambda x: int(x.split()[1]))
    path = os.path.join(OUT, name)
    if not keep:
        with open(path + '.lst', 'w') as f:
            f.write('\n'.join(todo) + '\n')
        done = subprocess.run([os.path.join(HERE, 'original.sh'), path + '.lst', path + '.log', str(passes), mode],
                              capture_output=True, text=True)
        if not os.path.exists(path + '.log'):
            return name, False, done.stdout + done.stderr
    result = subprocess.run([os.path.join(OUT, 'host'), os.path.join(ROOT, 'original', 'skooldaze.tap'), path + '.log',
                             '1' if mode else '0', path + '.cells'], capture_output=True, text=True).stdout.strip()
    good = 'the original has DONE' in result or 'the log ends' in result or 'the rules end' in result
    return name, good, result


def main():
    names = [a for a in sys.argv[1:] if a != '-k'] or list(SCENARIOS)
    os.makedirs(OUT, exist_ok=True)
    subprocess.run(['cc', '-Wall', '-Wno-unused-parameter', '-DHOST', '-I' + os.path.join(ROOT, 'src'), '-o', os.path.join(OUT, 'host'),
                    os.path.join(HERE, 'host.c')] + [os.path.join(ROOT, 'src', 'rules', f + '.c')
                                                     for f in ('state', 'places', 'people', 'eric', 'lesson')],
                   check=True, stderr=subprocess.DEVNULL)
    good = True
    with ThreadPoolExecutor(12) as pool:
        for name, ok, text in pool.map(lambda n: run(n, '-k' in sys.argv), names):
            print(f'{name}: {"equal" if ok else "DIFFERENT"}: {text}')
            good &= ok
    sys.exit(not good)


if __name__ == '__main__':
    main()
