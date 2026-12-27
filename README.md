# Skool Daze Enhancer

A mod for the ZX Spectrum Next of the 1984 Spectrum game Skool Daze, by Microsphere, with 256-colour pictures, hardware sprites and a skool that scrolls smoothly. The rules, the timetable and the pace are those of the original. Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

<img src="docs/screenshots/staffroom.png" width="256" height="192" alt="ERIC in the staff room, with three teachers near"> <img src="docs/screenshots/lesson.png" width="256" height="192" alt="A lesson with MR CREAK in the Reading Room"> <img src="docs/screenshots/dinner.png" width="256" height="192" alt="A crowd in the dinner hall">

ERIC has to get his report out of the safe in the staff room. Four teachers know the combination, and they only give it away when every shield in the skool flashes.

## Get the game

The game is on SPUN, the Next's package manager: [Skool Daze Enhancer](https://spun.nextbestnetwork.com/catalogue/1y5fgb). On a Next with SPUN:

```
.spun get 1y5fgb
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/1y5fgb/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/skool_daze](https://www.stalepixels.com/dev/spooge/skool_daze/).

## Start it

Open `SkoolDaze.nex` in the NextZXOS Browser. The first run downloads the original tape image through the Next's WiFi and saves it as `skooldaze.tap`, beside the NEX. Later runs need no network. You can also put the file there yourself. It must be 47971 bytes with CRC32 `ACE3CBCD`. The program checks it at each start, and never writes over a file that is on the card.

## Play

The game starts with a demo. Press a key, then N to play, or Y to choose the control keys and give the cast your own names.

| Key | |
|---|---|
| O, P | left, right |
| Q, A | up and down the stairs |
| S | sit down, stand up |
| F | catapult |
| H | hit |
| J | jump |
| W | write on a blackboard. ENTER ends it |
| U | yes, I understood |

With CAPS SHIFT, ERIC runs. A held key repeats like on a Spectrum, so tap to turn. A Kempston joystick moves ERIC, and its button fires.

1. Make all 15 shields flash. Jump at them, or bounce a pellet off a teacher who sits on the floor.
2. Knock the teachers down to see their letters. MR CREAK is too old for that: find out in which year he was born, and write it on the board before his lesson.
3. Write the four letters on a board in the right order. MR WACKER's comes first. Then jump at the safe.
4. Hit all the shields again, and go up a year.

Be in class when the bell has rung, and sit down. With 10000 lines you are sent home.

## Build

You need git, GNU make, Python 3.9 or later, and Docker with `z88dk/z88dk:latest`.

```
git submodule update --init
make            build/debug/SkoolDaze.nex
make release    build/release/SkoolDaze.nex
```

The build does not need the tape. The tools that make the pictures do, in `original/`, and they need Pillow.

`game.cfg` has the settings of the start-up. [docs/map.md](docs/map.md) describes the original, and [AGENTS.md](AGENTS.md) this program.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
