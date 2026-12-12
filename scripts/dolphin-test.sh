#!/bin/sh
# Dolphin test harness. Uses its own Dolphin user folder (build/dolphin-user),
# so the normal Dolphin settings, saves and controller config are untouched.
# Test runs open the Dolphin window on the biggest display (the 4K monitor,
# not the 1080p one): scripts/window.py writes the place into the profile.
# Under Hyprland (Linux) they open on the workspace TEST_WORKSPACE names,
# without taking the focus (docs/linux.md, "Where test windows open").
#
#   scripts/dolphin-test.sh setup
#       Create build/dolphin-user: copies the Super Mario Galaxy save from the normal Dolphin
#       NAND, mutes audio, sets up Wii Remotes 1 and 2, logs OSReport to a file.
#       Hyprland: TEST_WORKSPACE=N stores the workspace for test windows in the profile.
#   scripts/dolphin-test.sh run SECONDS
#       Boot the extracted game in build/smg1, which holds the current mod
#       build (python scripts/build.py), for SECONDS, then stop. Debug builds
#       can jump straight into a galaxy (src/debug/debug.cpp), so no save states.
#       Set FRAMES=0 to skip dumping frames (dumping slows emulation down).
#       Set UNTIL='regex' to stop as soon as a log line matches (grep -E),
#       for example UNTIL='test done': every scripted debug test logs
#       "[mp] test done: <name>" at its end, and -D MP_DEBUG_END=N logs
#       "[mp] test done: t=N" (src/debug/debug.cpp). SECONDS is then the upper
#       limit. Dolphin runs SETTLE more seconds (default 1) after the match,
#       so the frames up to it are dumped. The last line printed says why
#       the run stopped.
#       Output: build/dolphin-user/Logs/dolphin.log, build/dolphin-user/Dump/Frames/
#       Refuses to start while a Dolphin of the user's runs (CLAUDE.md, hard
#       rule 1): the last line is then "stopped: the user's Dolphin is running".
#   scripts/dolphin-test.sh busy
#       List the user's Dolphin processes (any Dolphin whose command line does
#       not name a dolphin-user test profile). Exit status 1 when there is one.
#
# Works on Windows (Git Bash) and on Linux (docs/linux.md).
set -e

repo=$(cd "$(dirname "$0")/.." && pwd)
user="$repo/build/dolphin-user"
case "$(uname -s)" in
MINGW* | MSYS* | CYGWIN*) windows=1 ;;
*) windows=0 ;;
esac
if [ "$windows" = 1 ]; then
	dolphin=${DOLPHIN:-"/c/Program Files/Dolphin/Dolphin.exe"}
	save_default="$APPDATA/Dolphin Emulator/Wii/title/00010000/524d4745/data"
else
	dolphin=${DOLPHIN:-dolphin-emu}
	save_default="${XDG_DATA_HOME:-$HOME/.local/share}/dolphin-emu/Wii/title/00010000/524d4745/data"
fi
# Test boots run the extracted game (build/smg1), which scripts/build.py
# updates with every build, so tests need no WBFS rebuild. Dolphin reads
# its ID (RMGE01) from the extracted disc header.
game_dir_dol="$repo/build/smg1/sys/main.dol"
python=$(command -v python || command -v python3)
save_src=${SMG1_SAVE:-"$save_default"}

# A path as Dolphin wants it.
win() {
	if [ "$windows" = 1 ]; then cygpath -w "$1"; else printf '%s\n' "$1"; fi
}

# Linux: "PID command line" of every running Dolphin. Its process is named
# dolphin-emu however it was started (package, Flatpak, a wrapper script);
# DOLPHIN_NAME for another name (an AppImage's).
linux_dolphins() {
	for p in $(pgrep -x "${DOLPHIN_NAME:-dolphin-emu}" 2> /dev/null); do
		# (No command line: a process on its way out, a stopped test run's.)
		line=$(tr '\0' ' ' < "/proc/$p/cmdline" 2> /dev/null)
		[ -z "$line" ] || printf '%s %s\n' "$p" "$line"
	done
}

# A word in single quotes, for a shell command line.
quote() {
	printf "'%s'" "$(printf '%s' "$1" | sed "s/'/'\\\\''/g")"
}

# Hyprland only: the workspace test windows open on, away from the user's
# work. TEST_WORKSPACE, or what "setup" stored in the profile (a sandbox
# copies it with the profile). Empty: the compositor places the window.
test_workspace() {
	[ -n "$HYPRLAND_INSTANCE_SIGNATURE" ] && command -v hyprctl > /dev/null || return 0
	if [ -n "$TEST_WORKSPACE" ]; then
		echo "$TEST_WORKSPACE"
	else
		cat "$user/Config/workspace" 2> /dev/null || true
	fi
}

# The user's Dolphin processes: every Dolphin that does not run a test
# profile (a main or sandbox build/dolphin-user). One line each.
user_dolphins() {
	if [ "$windows" = 1 ]; then
		# (A Dolphin that is just starting or ending has no command line
		# to read for a moment. With several sandboxes running tests, such
		# a one of theirs was taken for the user's and a test skipped: look
		# again, up to three times. One whose command line stays unreadable
		# counts as the user's.)
		powershell -NoProfile -Command "\$found = @(); foreach (\$try in 1..4) {
			\$found = @(Get-CimInstance Win32_Process -Filter \"Name='Dolphin.exe'\" |
				Where-Object { \$_.CommandLine -notmatch 'dolphin-user' });
			if (-not (\$found | Where-Object { -not \$_.CommandLine })) { break };
			Start-Sleep -Milliseconds 700 };
			\$found | ForEach-Object { '{0} {1}' -f \$_.ProcessId, \$_.CommandLine }" 2> /dev/null | tr -d '\r'
	else
		linux_dolphins | grep -v dolphin-user || true
	fi
}

# Stop the Dolphin processes using this harness's user folder, and no
# others (the user may be playing in another Dolphin at the same time).
# Prints how many it stopped.
stop_harness_dolphin() {
	if [ "$windows" != 1 ]; then
		n=0
		for p in $(linux_dolphins | grep -F -- "$user " | cut -d' ' -f1); do
			kill -9 "$p" 2> /dev/null && n=$((n + 1))
			# Until it is gone (5 s at most): started through Hyprland it is
			# no child of this script, so "wait" does not wait for it.
			for try in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 23 24 25; do
				[ -e "/proc/$p" ] || break
				sleep 0.2
			done
		done
		echo "$n"
		return
	fi
	powershell -NoProfile -Command "\$n = 0; Get-CimInstance Win32_Process -Filter \"Name='Dolphin.exe'\" |
		Where-Object { \$_.CommandLine -like '*$(win "$user") *' } |
		ForEach-Object { Stop-Process -Id \$_.ProcessId -Force; \$n++ }; \$n" 2> /dev/null | tr -d "[:space:]" || true
}

setup() {
	mkdir -p "$user/Config" "$user/GameSettings" "$user/Wii/title/00010000/524d4745/data"
	if [ -d "$save_src" ]; then
		cp "$save_src"/* "$user/Wii/title/00010000/524d4745/data/"
	else
		echo "warning: no Super Mario Galaxy save at $save_src; the game will start with no files" >&2
	fi
	cat > "$user/Config/Dolphin.ini" <<-EOF
	[Analytics]
	PermissionAsked = True
	Enabled = False
	[AutoUpdate]
	UpdateTrack =
	[Interface]
	ConfirmStop = False
	UsePanicHandlers = False
	[DSP]
	Volume = 0
	EOF
	# Frame dumps (only made by "run") as PNGs rather than an XVID AVI.
	cat > "$user/Config/GFX.ini" <<-EOF
	[Settings]
	DumpFramesAsImages = True
	EOF
	cat > "$user/Config/Logger.ini" <<-EOF
	[Logs]
	OSREPORT = True
	OSREPORT_HLE = True
	MASTER = True
	[Options]
	WriteToFile = True
	Verbosity = 4
	EOF
	# Wii Remote 1: mouse + WASD/Shift/Ctrl (same layout as the normal config).
	# Wii Remote 2: IJKL stick, U=A, O=B, N=Z, M=C, 8=1, 9=2, P=shake,
	# comma/period = D-pad left/right (turns player 2's split-screen camera).
	# Wii Remote 2 has no pointer: its IR is always hidden (IR/Hide on; an
	# unmapped IR points at the screen's centre whenever the test window has
	# the mouse or the focus, and the game then draws the "P2" cursor at the
	# split line). Scripted tests set its pointer themselves.
	cat > "$user/Config/WiimoteNew.ini" <<-'EOF'
	[Wiimote1]
	Source = 1
	Device = DInput/0/Keyboard Mouse
	Buttons/A = `Click 0`
	Buttons/B = `Click 1`
	Buttons/1 = `1`
	Buttons/2 = `2`
	Buttons/- = Q
	Buttons/+ = E
	Buttons/Home = RETURN
	D-Pad/Up = UP
	D-Pad/Down = DOWN
	D-Pad/Left = LEFT
	D-Pad/Right = RIGHT
	IR/Up = `Cursor Y-`
	IR/Down = `Cursor Y+`
	IR/Left = `Cursor X-`
	IR/Right = `Cursor X+`
	Shake/X = `Click 2`
	Shake/Y = `Click 2`
	Shake/Z = `Click 2`
	Extension = Nunchuk
	Nunchuk/Buttons/C = LCONTROL
	Nunchuk/Buttons/Z = LSHIFT
	Nunchuk/Stick/Up = W
	Nunchuk/Stick/Down = S
	Nunchuk/Stick/Left = A
	Nunchuk/Stick/Right = D
	[Wiimote2]
	IR/Hide = !`F9`
	Source = 1
	Device = DInput/0/Keyboard Mouse
	Buttons/A = U
	Buttons/B = O
	Buttons/1 = `8`
	Buttons/2 = `9`
	D-Pad/Left = COMMA
	D-Pad/Right = PERIOD
	Shake/X = P
	Shake/Y = P
	Shake/Z = P
	Extension = Nunchuk
	Nunchuk/Buttons/C = M
	Nunchuk/Buttons/Z = N
	Nunchuk/Stick/Up = I
	Nunchuk/Stick/Down = K
	Nunchuk/Stick/Left = J
	Nunchuk/Stick/Right = L
	[Wiimote3]
	Source = 0
	[Wiimote4]
	Source = 0
	[BalanceBoard]
	Source = 0
	EOF
	# Linux has no DInput: the X11 device (its key names differ in places, so
	# some keys above stay unbound there; scripted tests need none of them).
	if [ "$windows" != 1 ]; then
		sed -i 's|^Device = .*|Device = XInput2/0/Virtual core pointer|' "$user/Config/WiimoteNew.ini"
		# Hyprland: the workspace for test windows (test_workspace above).
		[ -z "$TEST_WORKSPACE" ] || echo "$TEST_WORKSPACE" > "$user/Config/workspace"
	fi
	echo "created $user"
}

case "$1" in
setup)
	setup
	;;
busy)
	found=$(user_dolphins)
	[ -z "$found" ] && { echo "no Dolphin of the user's is running"; exit 0; }
	echo "$found"
	exit 1
	;;
run)
	if [ -n "$(user_dolphins)" ]; then
		echo "stopped: the user's Dolphin is running"
		exit 3
	fi
	[ -d "$user" ] || setup
	# Profiles made before Wii Remote 2's IR was hidden (see setup).
	if ! grep -q '^IR/Hide' "$user/Config/WiimoteNew.ini"; then
		sed -i '/^\[Wiimote2\]/a IR/Hide = !`F9`' "$user/Config/WiimoteNew.ini"
	fi
	seconds=${2:-20}
	# One run per profile at a time: a Dolphin left over from an interrupted
	# run would keep the log and frame folder busy.
	# (Only then a wait, for the stopped Dolphin to let go of its files.)
	if [ "$(stop_harness_dolphin)" != 0 ]; then
		sleep 1
	fi
	log="$user/Logs/dolphin.log"
	rm -rf "$user/Dump/Frames" "$log"
	# Dolphin's Qt interface takes the window's place from the profile's
	# Qt.ini, not from RenderWindowXPos/YPos.
	echo "window: $("$python" "$repo/scripts/window.py" "$(win "$user/Config/Qt.ini")")"
	set -- -u "$(win "$user")" -b \
		-C Dolphin.Display.RenderWindowAutoSize=False \
\
		-C Dolphin.Display.RenderWindowWidth=832 -C Dolphin.Display.RenderWindowHeight=456
	# As fast as the PC allows (SPEED=1 for the real speed), and no emulated
	# disc drive delays: the game's frames come out the same, sooner.
	set -- "$@" -C "Dolphin.Core.EmulationSpeed=${SPEED:-0}" -C Dolphin.Core.FastDiscSpeed=True
	if [ "${FRAMES:-1}" != 0 ]; then
		set -- "$@" -C Dolphin.Movie.DumpFrames=True -C Dolphin.Movie.DumpFramesSilent=True
	fi
	# EXTRA_C='Section.Key=Value ...': more Dolphin settings for this run only
	# (stricter emulation: MMU, EFB copies to RAM, ...).
	for setting in ${EXTRA_C:-}; do
		set -- "$@" -C "$setting"
	done
	set -- "$@" -e "$(win "$game_dir_dol")"
	# Lowest CPU priority, so a test never slows down a game being played.
	pid=
	if [ "$windows" = 1 ]; then
		"$dolphin" "$@" &
	elif workspace=$(test_workspace) && [ -n "$workspace" ]; then
		# Hyprland: the compositor starts Dolphin, with a rule for its
		# window (that workspace, and no focus change). The command goes
		# through a launcher script, so its words need no second quoting.
		launcher="$user/launch.sh"
		{
			printf '#!/bin/sh\nexec nice -n 19'
			for word in "$dolphin" "$@"; do
				printf ' %s' "$(quote "$word")"
			done
			printf ' > /dev/null 2>&1\n'
		} > "$launcher"
		# Hyprland with a Lua configuration (0.5x), else the older rule syntax.
		if [ "$(hyprctl eval "hl.exec_cmd([==[sh $(quote "$launcher")]==], { workspace = \"$workspace silent\", no_initial_focus = true, suppress_event = \"activate activatefocus\" })" 2> /dev/null)" = ok ] ||
			[ "$(hyprctl dispatch exec "[workspace $workspace silent; noinitialfocus; suppressevent activate activatefocus] sh $(quote "$launcher")" 2> /dev/null)" = ok ]; then
			# Dolphin is no child of this script: its process, by the profile.
			for try in 1 2 3 4 5 6 7 8 9 10; do
				pid=$(linux_dolphins | grep -F -- "$user " | cut -d' ' -f1 | head -n 1)
				[ -z "$pid" ] || break
				sleep 0.5
			done
			echo "window: Hyprland workspace $workspace"
		fi
	fi
	if [ "$windows" != 1 ] && [ -z "$pid" ]; then
		nice -n 19 "$dolphin" "$@" > /dev/null 2>&1 &
	fi
	[ -n "$pid" ] || pid=$!
	sleep 2
	[ "$windows" != 1 ] || powershell -NoProfile -Command "Get-CimInstance Win32_Process -Filter \"Name='Dolphin.exe'\" |
		Where-Object { \$_.CommandLine -like '*$(win "$user")*' } |
		ForEach-Object { (Get-Process -Id \$_.ProcessId).PriorityClass = 'Idle' }" > /dev/null 2>&1 || true
	# Until the time limit, or sooner: a log line matches UNTIL (looked for
	# once a second), or Dolphin is gone (a crash, or closed by hand).
	start=$(date +%s)
	stopped="time limit, $seconds s"
	[ -z "$UNTIL" ] || stopped="$stopped: no log line matched '$UNTIL'"
	while elapsed=$(($(date +%s) - start)); [ "$elapsed" -lt "$seconds" ]; do
		if ! kill -0 "$pid" 2> /dev/null; then
			stopped="Dolphin was gone after $elapsed s"
			break
		fi
		if [ -n "$UNTIL" ] && grep -qaE -- "$UNTIL" "$log" 2> /dev/null; then
			stopped="a log line matched '$UNTIL' after $elapsed s (limit $seconds s)"
			sleep "${SETTLE:-1}"
			break
		fi
		sleep 1
	done
	stop_harness_dolphin > /dev/null
	wait "$pid" 2>/dev/null || true
	frames=$(ls "$user/Dump/Frames" 2>/dev/null | wc -l)
	echo "frames: $frames in $user/Dump/Frames"
	echo "log:    $log ($(wc -l < "$log" 2>/dev/null || echo 0) lines)"
	echo "stopped: $stopped"
	;;
*)
	sed -n '2,32p' "$0"
	exit 1
	;;
esac
