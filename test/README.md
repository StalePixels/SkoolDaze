# Tests

The original runs in MAME's 48K Spectrum, and this game in its Next. Both give a log of their state after each pass of the main loop, and the logs must be equal.

| Variable | |
|---|---|
| `SKOOL_ROMS` | the folder of MAME's ROM sets, with `spectrum` |
| `SKOOL_HARNESS` | the folder of pinesy-harness |
| `SKOOL_BUILD` | `release` or `debug`: the NEX for `test/next`. `release` is the default |
| `SKOOL_GAME` | the full path of this folder, for the `.scn` files. The harness stops with `missing file for put` without it |
| `PINESY` | the emulator |

The tape must be in `original/`.

- `rules/rules.py [-k] [NAME ...]` compares `src/rules`, compiled for this computer, with the original. Each scenario has keys and changes of memory. The log also has the original's random numbers, and the rules get the same ones. `-k` uses the logs that are there. Name only the scenarios that you need: the original runs for a minute or more in each.
- `next/lockstep.py [--60] [NAME ...]` runs the NEX with a log of `rules.py`, and compares its state with the original's. It also shows how long the program works on each picture. A frame at 50 Hz is 20 ms. `scroll`, `sound` and the start-up are not in it.
- `next/scroll.scn`, with `next/scroll.lua` as the probe, compares Layer 2 with the skool in RAM after each scroll of the demo.
- `next/sound.lua` is a probe that writes the levels for the DAC in each frame. `rules/sounds.lua` measures every sound of the original.
- `next/profile.lua` is a probe that lists where the CPU is in slow frames. Its first lines have its variables.
- `rules/time.py` fits the time of a pass (`PASS_*` in `src/main.c`) to the logs. It needs numpy.
- `boot/boot.scn` starts the NEX beside the original and saves Layer 2 with the loading screen.
