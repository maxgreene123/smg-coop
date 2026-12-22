#!/bin/sh
# Run a list of scripted tests: one debug build and one Dolphin run each.
#
#   sh tests/round.sh [LIST [NAMES]]
#
# LIST (default tests/round.txt) holds one test per line (a line starting
# with # is a comment):
#   name limit frames options...
#     limit    seconds at most (a run stops at the test's "test done" line)
#     frames   1 = dump frames (only when pictures are judged), 0 = log only
#     options  scripts/build.py options, on top of -D MP_DEBUG
# NAMES is a grep -E pattern: only the tests whose name matches run.
#
# Output, in build/round/:
#   NAME.txt        the run's [mp] log lines
#   NAME.build.txt  the build's output
#   round.txt       the summary lines printed here, one per test
#   NAME-fN.png, NAME.png   with frames: the frames tests/keep.txt names
#                   for the test, and a contact sheet from the first to the last
# Then judge the round: sh tests/judge.sh
#
# As a real Wii's CPU would see it (it faults on a float read or written at
# an address that is no multiple of 4; Dolphin does so only on its
# interpreter cores, which are about five times slower):
#   SCALE=6 EXTRA_C='Dolphin.Core.CPUCore=5 Dolphin.Core.MMU=True' EXTRA_D='-D MP_DEBUG_DIRTY=0xCD' sh tests/round.sh
# SCALE multiplies every time limit; EXTRA_D adds build options to every test
# (here: memory filled with rubbish at boot, as a Wii has it).
#
# A test is skipped while a Dolphin of the user's runs (CLAUDE.md, hard rule 1).
repo=$(cd "$(dirname "$0")/.." && pwd)
cd "$repo" || exit 1
list=${1:-tests/round.txt}
names=${2:-.}
out=build/round
log=build/dolphin-user/Logs/dolphin.log
frames_dir=build/dolphin-user/Dump/Frames
mkdir -p "$out"
python=$(command -v python || command -v python3)
: > "$out/round.txt"
say() { echo "$1" | tee -a "$out/round.txt"; }

while read -r name secs frames opts; do
	[ -n "$name" ] || continue
	case $name in '#'*) continue ;; esac  # a comment line
	echo "$name" | grep -qE -- "$names" || continue
	if ! sh scripts/dolphin-test.sh busy > /dev/null; then
		say "$name: SKIPPED, the user's Dolphin is running"
		continue
	fi
	# ($opts unquoted: one word per option.)
	if ! "$python" scripts/build.py -D MP_DEBUG $opts ${EXTRA_D:-} > "$out/$name.build.txt" 2>&1; then
		say "$name: BUILD FAILED"
		grep -i -A3 error "$out/$name.build.txt" | head -8
		continue
	fi
	stopped=$(UNTIL='test done|crash screen' FRAMES=$frames sh scripts/dolphin-test.sh run "$((secs * ${SCALE:-1}))" 2>&1 < /dev/null | tail -1)
	# (tr: on Linux Dolphin's log lines end in a carriage return, and judge.sh
	# compares whole lines.)
	grep -a "\[mp\]" "$log" | sed 's/.*N\[OSREPORT\]: //' | tr -d '\r' > "$out/$name.txt"
	keep=$(sed -n "s/^$name //p" tests/keep.txt)
	if [ "$frames" != 0 ] && [ -n "$keep" ]; then
		for k in $keep; do
			cp "$frames_dir/framedump_$k.png" "$out/$name-f$k.png" 2> /dev/null
		done
		"$python" -I scripts/frames.py "$frames_dir" "$out/$name.png" 12 "${keep%% *}" "${keep##* }" > /dev/null 2>&1
	fi
	say "$name: errors $(grep -aciE 'invalid (read|write)|exception|panic|crash screen: error' "$log"), created $(grep -c 'created next' "$out/$name.txt"), last $(grep -o '^\[mp\] t=[0-9]*' "$out/$name.txt" | tail -1 | cut -c6-), $(echo "$stopped" | sed 's/a log line matched //; s/ (limit.*//')"
done < "$list"
echo "LIST DONE"
