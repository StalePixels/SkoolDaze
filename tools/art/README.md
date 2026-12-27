# The painters

`tools/art/all.sh` paints every picture, writes the palettes and the masks, and checks them. It needs Python 3 with Pillow, and the original in `original/`.

| File | What it paints |
|---|---|
| `skool.py` | `art/scene/skool.png`, room by room |
| `panel.py` | `art/scene/panel.png` |
| `cast.py` | `art/scene/cast.png` |
| `loading.py` | `art/loading/screen.png` |
| `stage.py` | `gfx/stage.png`, drawn from nothing |
| `palette.py` | the ramps of every set, and the 16 slices of the sprites |
| `common.py` | the original's pixels, ramps and saving |

To correct a colour, change it in `palette.py` and run `all.sh`. The masks hold indexes, so a ramp keeps its first index and its length.

The programs read the shapes from the original through `tools/scene.py` and `tools/map/orig.py`. They have coordinates that say where a thing is, and what it is made of. Nothing of the original goes in them.

The light comes from the upper left, in every picture. A side wall that the original shades with a chequer is one flat tone here.
