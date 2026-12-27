#!/bin/sh
# original.sh LIST LOG PASSES [demo]: one run of the original in MAME's 48K Spectrum.
# PINESY is the emulator, SKOOL_ROMS the folder of its ROM sets.
: "${PINESY:=/Applications/Pinesy.app/Contents/MacOS/Pinesy}"
: "${SKOOL_ROMS:?the folder that has the spectrum ROM set of MAME}"
here=$(cd "$(dirname "$0")" && pwd); mkdir -p "$here/../../build/test"
w=$(mktemp -d "$here/../../build/test/run.XXXXXX")
SKOOL_LIST=$1 SKOOL_LOG=$2 SKOOL_PASSES=$3 SKOOL_MODE=$4 SKOOL_TAP="$here/../../original/skooldaze.tap" SDL_VIDEODRIVER=dummy \
timeout -k 5 "${SKOOL_TIME:-100}" "$PINESY" -- spectrum -rompath "$SKOOL_ROMS" -video none -sound none -nothrottle \
 -skip_gameinfo -noplugins -autoboot_script "$here/original.lua" -autoboot_delay 0 -cfg_directory "$w" -nvram_directory "$w" \
 -snapshot_directory "$w" > "$w/out" 2>&1
tail -3 "$w/out"; rm -r "$w"
