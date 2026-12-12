#!/bin/sh
# A sandbox for one agent working in parallel with others: its own copy of
# the mod's source (src/, include/, scripts/, tests/) and its own build output,
# extracted game (sys/ copied, the 3.2 GB files/ shared through a junction)
# and Dolphin test profile, under agents/NAME/. Inside it, scripts/build.py
# and scripts/dolphin-test.sh work as in the main folder without touching
# the main folder's build or another sandbox's test runs. Petari and tools
# are shared (read-only) through junctions.
#
#   sh scripts/sandbox.sh NAME        create agents/NAME from the current main source
#   sh scripts/sandbox.sh diff NAME   the sandbox's own changes (against base/, the
#                                     source it was made from)
#   sh scripts/sandbox.sh remove NAME delete agents/NAME (never rm -rf a sandbox
#                                     yourself: its junctions lead to shared folders)
set -e
repo=$(cd "$(dirname "$0")/.." && pwd)
case "$(uname -s)" in
MINGW* | MSYS* | CYGWIN*) windows=1 ;;
*) windows=0 ;;
esac
win() { cygpath -w "$1"; }
# On Linux a symbolic link does a junction's work (docs/linux.md).
junction() {
	if [ "$windows" != 1 ]; then
		ln -s "$2" "$1"
		return
	fi
	powershell -NoProfile -Command "New-Item -ItemType Junction -Path '$(win "$1")' -Target '$(win "$2")' | Out-Null"
}

# Delete a junction itself, never what it points to.
unlink_junction() {
	if [ "$windows" != 1 ]; then
		[ ! -L "$1" ] || rm "$1"
		return
	fi
	powershell -NoProfile -Command "\$p = '$(win "$1")'; if ((Test-Path \$p) -and (Get-Item \$p -Force).LinkType -eq 'Junction') { [System.IO.Directory]::Delete(\$p, \$false) }"
}

if [ "$1" = remove ]; then
	box="$repo/agents/$2"
	[ -n "$2" ] && [ -d "$box" ] || { echo "no sandbox $box" >&2; exit 1; }
	for j in "$box/Petari" "$box/tools" "$box/build/smg1/files"; do
		unlink_junction "$j"
		[ ! -e "$j" ] || { echo "could not unlink $j; stopping" >&2; exit 1; }
	done
	rm -rf "$box"
	echo "removed $box"
	exit 0
fi

if [ "$1" = diff ]; then
	box="$repo/agents/$2"
	# Against the source the sandbox was made from (base/, kept since
	# 2026-12-12): the agent's own changes, whatever main has done since.
	# An older sandbox has no base/: against main as it is now.
	if [ -d "$box/base" ]; then
		for d in src include tests; do
			(cd "$box" && diff -ru "base/$d" "$d") || true
		done
	else
		diff -ru "$repo/src" "$box/src" || true
		diff -ru "$repo/include" "$box/include" || true
	fi
	exit 0
fi

name=$1
[ -n "$name" ] || { sed -n '2,13p' "$0"; exit 1; }
box="$repo/agents/$name"
[ ! -e "$box" ] || { echo "$box exists" >&2; exit 1; }
mkdir -p "$box/build/smg1"
cp -r "$repo/src" "$repo/include" "$repo/scripts" "$repo/tests" "$box/"  # (tests/: a round can run in a sandbox)
# What the sandbox started from, for "diff" and for a three-way merge of
# a file main has changed since (git merge-file MAIN BASE SANDBOX).
mkdir -p "$box/base"
cp -r "$repo/src" "$repo/include" "$repo/tests" "$box/base/"
cp "$repo/PLAN.md" "$box/PLAN.main.md"
cp -r "$repo/docs" "$repo/CLAUDE.md" "$box/"
junction "$box/Petari" "$repo/Petari"
junction "$box/tools" "$repo/tools"
cp "$repo/build/main.orig.dol" "$box/build/"
for f in "$repo"/build/smg1/*; do
	case "$(basename "$f")" in
	files) ;;
	*) cp -r "$f" "$box/build/smg1/" ;;
	esac
done
junction "$box/build/smg1/files" "$repo/build/smg1/files"
# The test profile's settings and the game's save (Dolphin makes the rest).
mkdir -p "$box/build/dolphin-user/Wii/title/00010000"
cp -r "$repo/build/dolphin-user/Config" "$repo/build/dolphin-user/GameSettings" "$box/build/dolphin-user/"
cp -r "$repo/build/dolphin-user/Wii/title/00010000/524d4745" "$box/build/dolphin-user/Wii/title/00010000/"
echo "created $box"
