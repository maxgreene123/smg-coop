#!/bin/sh
# Load galaxies with both players and record what happens, for the PLAN.md
# checklist: for each galaxy, a debug build that jumps there from the title
# (no save needed), a test run, the [mp] log lines, errors and a contact
# sheet of the frames, in build/sweep/GALAXY/.
#
#   sh scripts/sweep.sh [SECONDS] GALAXY...
set -e
repo=$(cd "$(dirname "$0")/.." && pwd)
seconds=75
case "$1" in [0-9]*) seconds=$1; shift ;; esac
for galaxy in "$@"; do
	out="$repo/build/sweep/$galaxy"
	mkdir -p "$out"
	python "$repo/scripts/build.py" -D MP_DEBUG -D "MP_DEBUG_STAGE=$galaxy" > "$out/build.txt" 2>&1 || { echo "$galaxy: build failed"; continue; }
	FRAMES=1 sh "$repo/scripts/dolphin-test.sh" run "$seconds" > /dev/null 2>&1
	log="$repo/build/dolphin-user/Logs/dolphin.log"
	grep -E "\[mp\]" "$log" | sed 's/.*N\[OSREPORT\]: //' | grep -v " nrv \|helpers chose" > "$out/mp.txt" || true
	grep -iE "invalid (read|write)|exception|panic" "$log" > "$out/errors.txt" || true
	python -I "$repo/scripts/frames.py" "$repo/build/dolphin-user/Dump/Frames" "$out/sheet.png" 8 1900 > /dev/null 2>&1 || true
	printf '%s: %s errors, joins %s, frames %s\n' "$galaxy" "$(wc -l < "$out/errors.txt")" \
		"$(grep -c 'player 2 joins' "$out/mp.txt")" "$(ls "$repo/build/dolphin-user/Dump/Frames" | wc -l)"
done
