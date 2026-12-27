#!/bin/sh
# Paints every picture again, then writes the palettes and the masks and checks them.
set -e
cd "$(dirname "$0")/../.."
for painter in skool panel cast loading stage; do
	python3 "tools/art/$painter.py"
done
mkdir -p gfx/palettes
python3 tools/masks.py palette skool art/scene/skool.png
python3 tools/masks.py palette sprites art/scene/cast.png
python3 tools/masks.py palette loading art/loading/screen.png
python3 tools/masks.py palette stage gfx/stage.png
python3 tools/masks.py make loading
python3 tools/scene.py make
python3 tools/scene.py check
python3 tools/masks.py check
