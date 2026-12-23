#!/bin/sh
# Both players play at random in each galaxy (src/debug/debug_fuzz.cpp): a
# search for crashes and hangs no written test goes near.
#
#   sh scripts/fuzz.sh GALAXY[:SCENARIO]...
#   SEED=3 END=9000 sh scripts/fuzz.sh EggStarGalaxy:2
#
# Each run is a debug build with -D MP_DEBUG_FUZZ=SEED (default 1) that
# stops at t=END (default 7000: about two minutes of play), with Dolphin's
# MMU on, so a bad pointer raises the exception a Wii raises. Per run, in
# build/fuzz/GALAXY-SCENARIO-SEED/: build.txt, mp.txt (the [mp] lines),
# errors.txt. The summary line gives the error lines, the times a stage
# started (more than 1: a miss or GAME OVER restarted it), each player's
# respawns at the partner, and why the run stopped. A good run: 0 errors and
# "stopped: 'test done'". "crash screen" or "time limit" is a find: the
# same command gives the same run again. A "fuzz BAD" line counts as an
# error too: a rule of two-player play was broken (debug_fuzz.cpp lists them).
#
# Not a scenario to play: the hidden star's number in a big galaxy (6; 7 in
# Battlerock and Dusty Dune). The game never loads it, and loading it crashes
# in the game's own SpinDriverPathStorageScenario::setup.
#
# A tour: TOUR=2000 [STAGES=8] sh scripts/fuzz.sh EggStarGalaxy
# starts in that galaxy and leaves each stage for another one (the hash
# picks) at a t between TOUR and twice TOUR, whatever the players are doing,
# until STAGES stages are done ("test done: tour"). It finds what one stage
# leaves behind for the next. Logs in build/fuzz/GALAXY-SCENARIO-SEED-tour/.
#
# Random play on top of another debug option: EXTRA_D adds build options,
# TAG names the run's folder (build/fuzz/GALAXY-SCENARIO-SEED-TAG/):
#   EXTRA_D='-D MP_DEBUG_NEWGAME' TAG=newgame sh scripts/fuzz.sh PeachCastleGardenGalaxy
#   EXTRA_D='-D MP_DEBUG_GATEWAY' TAG=gateway sh scripts/fuzz.sh HeavensDoorGalaxy
# (a new game's opening and the Gateway Galaxy's story, with both players
# pressing buttons through them and playing at random between them).
#
# Skipped while a Dolphin of the user's runs (CLAUDE.md, hard rule 1).
repo=$(cd "$(dirname "$0")/.." && pwd)
cd "$repo" || exit 1
seed=${SEED:-1}
end=${END:-7000}
limit=${LIMIT:-240}
[ -n "${TOUR:-}" ] && limit=${LIMIT:-900}
python=$(command -v python || command -v python3)
log=build/dolphin-user/Logs/dolphin.log
for target in "$@"; do
	galaxy=${target%%:*}
	scenario=1
	case "$target" in *:*) scenario=${target##*:} ;; esac
	name="$galaxy-$scenario-$seed${TOUR:+-tour}${TAG:+-$TAG}"
	out="build/fuzz/$name"
	mkdir -p "$out"
	if ! sh scripts/dolphin-test.sh busy > /dev/null; then
		echo "$name: SKIPPED, the user's Dolphin is running"
		continue
	fi
	if ! "$python" scripts/build.py -D MP_DEBUG -D "MP_DEBUG_STAGE=$galaxy" -D "MP_DEBUG_SCENARIO=$scenario" \
		-D "MP_DEBUG_FUZZ=$seed" -D "MP_DEBUG_END=$end" \
		${TOUR:+-D MP_DEBUG_FUZZ_TOUR=$TOUR -D MP_DEBUG_FUZZ_STAGES=${STAGES:-8}} ${EXTRA_D:-} > "$out/build.txt" 2>&1; then
		echo "$name: build failed"
		continue
	fi
	stopped=$(EXTRA_C="Dolphin.Core.MMU=True ${EXTRA_C:-}" UNTIL='test done|crash screen' FRAMES=0 \
		sh scripts/dolphin-test.sh run "$limit" 2>&1 < /dev/null | tail -1)
	grep -a "\[mp\]" "$log" | sed 's/.*N\[OSREPORT\]: //' > "$out/mp.txt"
	grep -aiE "invalid (read|write)|exception|panic|crash screen|fuzz BAD" "$log" > "$out/errors.txt"
	echo "$name: errors $(wc -l < "$out/errors.txt"), stage starts $(grep -c 'created next' "$out/mp.txt"), respawns p1 $(grep -c 'player 1 down' "$out/mp.txt") p2 $(grep -c 'player 2 down' "$out/mp.txt"), last $(grep -o '^\[mp\] t=[0-9]*' "$out/mp.txt" | tail -1 | cut -c6-), $(echo "$stopped" | sed 's/a log line matched //; s/ (limit.*//')"
done
