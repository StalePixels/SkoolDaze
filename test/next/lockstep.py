#!/usr/bin/env python3
"""The rules on the Next beside the original, and the time that each picture takes.

usage: lockstep.py [--60] [NAME ...]

A NAME is a scenario of test/rules/rules.py with a log in build/test. The NEX of SKOOL_BUILD, release or debug, runs
in the harness and gets the random numbers, keys and pokes of the log. After each pass, its
state must be the original's. SKOOL_HARNESS is the folder of pinesy-harness.
"""
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
OUT = os.path.join(ROOT, 'build', 'test')
BUILD = os.environ.get('SKOOL_BUILD', 'release')
NAMES = ['demo', 'week3', 'told1', 'creak', 'boys', 'last3']
# bytes of a person that say nothing: the unused ones, and a low byte with a high byte of 0
UNUSED = {19, 20, 25, 30, 31}
PAIRS = {3, 9, 13, 15}
G = [(0, 0, 3), (3, 154, 1), (4, 155, 4), (8, 159, 4), (12, 163, 4), (16, 236, 2), (18, 168, 5), (23, 238, 2), (25, 174, 5),
     (30, 240, 2), (32, 180, 5), (37, 193, 1), (40, 196, 4), (44, 200, 4), (48, 218, 1), (49, 232, 2), (51, 234, 2), (53, 242, 1),
     (55, 244, 3), (58, 247, 2), (60, 249, 1), (61, 251, 2)]


def equal(ours, original):
    people, state = original.split()
    ours_people, ours_state = (bytes.fromhex(x) for x in ours.split())
    people, state = bytes.fromhex(people), bytes.fromhex(state)
    for n in range(21):
        a, b = ours_people[32 * n:32 * n + 30], people[30 * n:30 * n + 30]
        for i in range(30):
            if i in UNUSED or a[i] == b[i] or (n == 20 and i == 17):
                continue
            if n != 20 and i in PAIRS and not a[i + 1] and not b[i + 1]:
                continue
            return f'byte {i} of person {n} is {a[i]}, not {b[i]}'
    for here, there, size in G:
        for i in range(size):
            at = there + i if here else (0, 100, 101)[i]
            if ours_state[here + i] != state[at]:
                return f'byte {here + i} of g is {ours_state[here + i]}, not {state[at]}'
    return None


def run(name, sixty):
    base = os.path.join(OUT, 'next-' + name)
    with open(base + '.scn', 'w') as f:
        f.write(f'put {ROOT}/build/{BUILD}/SkoolDaze.nex /skool/skool.nex\nput {ROOT}/original/skooldaze.tap /skool/skooldaze.tap\n'
                'autostart .cd "/skool"\nautostart .nexload skool.nex\nno-network\nmame -nothrottle\nseconds 260\ntimeout 110\n')
    env = dict(os.environ, PINESY_HARNESS_PROBE=os.path.join(HERE, 'lockstep.lua'), SKOOL_MAP=f'{ROOT}/build/{BUILD}/tmp/SkoolDaze.map',
               SKOOL_LOG=os.path.join(OUT, name + '.log'), SKOOL_OUT=base + '.out', SKOOL_DEMO='1' if name == 'demo' else '0',
               SKOOL_60='1' if sixty else '0')
    done = subprocess.run([sys.executable, os.path.join(os.environ['SKOOL_HARNESS'], 'run.py'), base + '.scn'], env=env, capture_output=True, text=True)
    want = [l.split(' ', 2)[2] for l in open(os.path.join(OUT, name + '.log')) if l[0] == 'P']
    # where the rules send ERIC home, the log goes on with another game
    host = subprocess.run([os.path.join(OUT, 'host'), f'{ROOT}/original/skooldaze.tap', os.path.join(OUT, name + '.log'),
                           '1' if name == 'demo' else '0'], capture_output=True, text=True).stdout
    home = int(host.split()[1].rstrip(':')) if 'the rules end' in host else None
    passes, times, last = 0, [], 'nothing came: ' + done.stdout[-300:]
    for line in open(base + '.out'):
        if home and passes == home - 1:
            return name, True, f'{passes} passes, then the game ends', times
        if line[0] == 'S':
            wrong = equal(line.split(' ', 2)[2], want[passes])
            passes += 1
            if wrong:
                return name, False, f'pass {passes}: {wrong}', times
        elif line[0] == 'F':
            if passes:
                times.append(float(line.split()[2]))
        last = line.strip()[:60]
    return name, passes > 100 and not last.startswith(('WANTS', 'LEFT')), f'{passes} passes, {last}', times


def main():
    sixty = '--60' in sys.argv
    names = [a for a in sys.argv[1:] if a != '--60'] or NAMES
    good = True
    with ThreadPoolExecutor(6) as pool:
        for name, ok, text, t in pool.map(lambda n: run(n, sixty), names):
            print(f'{name}: {"equal" if ok else "DIFFERENT"}: {text}')
            if t:
                late = sum(1 for x in t if x == 0)
                t = sorted(t)
                print(f'    {len(t)} frames, {late} with no new picture; work in ms: mean {sum(t) / len(t):.1f}, '
                      f'99 % {t[int(.99 * len(t))]:.1f}, most {t[-1]:.1f}')
            good &= ok
    sys.exit(not good)


if __name__ == '__main__':
    main()
