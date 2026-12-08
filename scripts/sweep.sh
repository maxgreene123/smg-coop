#!/bin/sh
# Load galaxies with both players and record what happens, for the PLAN.md
# checklist: for each galaxy, a debug build that jumps there from the title
# (no save needed), a test run, the [mp] log lines, errors and a contact
# sheet of the frames, in build/sweep/GALAXY/.
#
#   sh scripts/sweep.sh [SECONDS] GALAXY...
#
# Each run stops at t=2400 (frames since player 2 appeared: about 1400 after
# player 2 joins; END=N for another t), or after SECONDS (default 150) when
# the stage does not get that far. The summary line says which.
set -e
repo=$(cd "$(dirname "$0")/.." && pwd)
seconds=150
end=${END:-2400}
python=$(command -v python || command -v python3)
case "$1" in [0-9]*) seconds=$1; shift ;; esac
for galaxy in "$@"; do
	out="$repo/build/sweep/$galaxy"
	mkdir -p "$out"
	"$python" "$repo/scripts/build.py" -D MP_DEBUG -D "MP_DEBUG_STAGE=$galaxy" -D "MP_DEBUG_END=$end" > "$out/build.txt" 2>&1 || { echo "$galaxy: build failed"; continue; }
	UNTIL='test done' FRAMES=1 sh "$repo/scripts/dolphin-test.sh" run "$seconds" > "$out/run.txt" 2>&1
	log="$repo/build/dolphin-user/Logs/dolphin.log"
	grep -aE "\[mp\]" "$log" | sed 's/.*N\[OSREPORT\]: //' | grep -av " nrv \|helpers chose" > "$out/mp.txt" || true
	grep -aiE "invalid (read|write)|exception|panic" "$log" > "$out/errors.txt" || true
	# From t of about 1500 on (t=0 is about dumped frame 175).
	"$python" -I "$repo/scripts/frames.py" "$repo/build/dolphin-user/Dump/Frames" "$out/sheet.png" 8 1680 > /dev/null 2>&1 || true
	printf '%s: %s errors, joins %s, frames %s, stopped: %s\n' "$galaxy" "$(wc -l < "$out/errors.txt")" \
		"$(grep -c 'player 2 joins' "$out/mp.txt")" "$(ls "$repo/build/dolphin-user/Dump/Frames" | wc -l)" \
		"$(sed -n 's/^stopped: //p' "$out/run.txt")"
done
