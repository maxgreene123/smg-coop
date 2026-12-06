#!/bin/sh
# Dolphin test harness. Uses its own Dolphin user folder (build/dolphin-user),
# so the normal Dolphin settings, saves and controller config are untouched.
# Test runs open the Dolphin window on the biggest display (the 4K monitor,
# not the 1080p one): scripts/window.py writes the place into the profile.
#
#   scripts/dolphin-test.sh setup
#       Create build/dolphin-user: copies the Super Mario Galaxy save from the normal Dolphin
#       NAND, mutes audio, sets up Wii Remotes 1 and 2, logs OSReport to a file.
#   scripts/dolphin-test.sh run SECONDS
#       Boot the extracted game in build/smg1, which holds the current mod
#       build (python scripts/build.py), for SECONDS, then stop. Debug builds
#       can jump straight into a galaxy (src/debug.cpp), so no save states.
#       Set FRAMES=0 to skip dumping frames (dumping slows emulation down).
#       Output: build/dolphin-user/Logs/dolphin.log, build/dolphin-user/Dump/Frames/
set -e

repo=$(cd "$(dirname "$0")/.." && pwd)
user="$repo/build/dolphin-user"
dolphin=${DOLPHIN:-"/c/Program Files/Dolphin/Dolphin.exe"}
# Test boots run the extracted game (build/smg1), which scripts/build.py
# updates with every build, so tests need no WBFS rebuild. Dolphin reads
# its ID (RMGE01) from the extracted disc header.
game_dir_dol="$repo/build/smg1/sys/main.dol"
save_src=${SMG1_SAVE:-"$APPDATA/Dolphin Emulator/Wii/title/00010000/524d4745/data"}

win() { cygpath -w "$1"; }

# Stop the Dolphin processes using this harness's user folder, and no
# others (the user may be playing in another Dolphin at the same time).
stop_harness_dolphin() {
	powershell -NoProfile -Command "Get-CimInstance Win32_Process -Filter \"Name='Dolphin.exe'\" |
		Where-Object { \$_.CommandLine -like '*$(win "$user") *' } |
		ForEach-Object { Stop-Process -Id \$_.ProcessId -Force }" > /dev/null 2>&1 || true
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
	echo "created $user"
}

case "$1" in
setup)
	setup
	;;
run)
	[ -d "$user" ] || setup
	seconds=${2:-20}
	# One run per profile at a time: a Dolphin left over from an interrupted
	# run would keep the log and frame folder busy.
	stop_harness_dolphin
	sleep 1
	rm -rf "$user/Dump/Frames" "$user/Logs/dolphin.log"
	# Dolphin's Qt interface takes the window's place from the profile's
	# Qt.ini, not from RenderWindowXPos/YPos.
	echo "window: $(python "$repo/scripts/window.py" "$(win "$user/Config/Qt.ini")")"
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
	set -- "$@" -e "$(win "$game_dir_dol")"
	"$dolphin" "$@" &
	pid=$!
	# Lowest CPU priority, so a test never slows down a game being played.
	sleep 2
	powershell -NoProfile -Command "Get-CimInstance Win32_Process -Filter \"Name='Dolphin.exe'\" |
		Where-Object { \$_.CommandLine -like '*$(win "$user")*' } |
		ForEach-Object { (Get-Process -Id \$_.ProcessId).PriorityClass = 'Idle' }" > /dev/null 2>&1 || true
	sleep "$seconds"
	stop_harness_dolphin
	wait "$pid" 2>/dev/null || true
	frames=$(ls "$user/Dump/Frames" 2>/dev/null | wc -l)
	echo "frames: $frames in $user/Dump/Frames"
	echo "log:    $user/Logs/dolphin.log ($(wc -l < "$user/Logs/dolphin.log" 2>/dev/null || echo 0) lines)"
	;;
*)
	sed -n '2,16p' "$0"
	exit 1
	;;
esac
