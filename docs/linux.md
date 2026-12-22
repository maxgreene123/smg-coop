# Working on Linux

How to set this project up on a Linux system and work on it there. The set-up stands on its own: a fresh clone in its own folder, tools downloaded for Linux, the game extracted from your own disc image. Nothing is taken from a Windows copy of the project.

**All of it ran on Arch Linux on 2026-12-08 and 09** (a fresh clone, Python 3.14, ninja 1.13, Dolphin 2609, Hyprland), step 8 (the Wii image) included: `wit verify` passes it and its `sys/main.dol` is the build's. The tools download and unpack as written, Petari builds, and the release build gives the same `build/main.dol` as on Windows, byte for byte (the SHA-1 of step 6), with `333 hooks, 9 flagged`; nothing had to be changed in `scripts/build.py`. The round passed, 88 of 88 with 0 error lines, after two faults in `scripts/dolphin-test.sh` were fixed (both about Hyprland: "Where test windows open"). What that first session found: "Session 7" in `history.md`. Still open: "Open points" at the end.

## What you need

- A 64-bit x86 Linux with a graphical session (a test run opens a Dolphin window).
- Your own Super Mario Galaxy disc image, USA (RMGE01), revision 0, as `.wbfs` or `.iso`. An `.rvz` must be converted first (Dolphin: right-click the game, "Convert File", or `dolphin-tool convert`).
- About 8 GB of disk space: the image, the extracted game (3.2 GB), Petari's build.

In the repository: the mod's source, the scripts, the tests and the docs. Not in it, and made in the steps below: `Petari/`, `tools/`, `Game/`, `build/`, `out/`.

## Set-up

### 1. Packages

| Distribution | Command |
|---|---|
| Arch, Manjaro, EndeavourOS | `sudo pacman -S --needed git python python-pillow ninja unzip curl dolphin-emu` |
| Debian, Ubuntu, Mint | `sudo apt install git python3 python3-pil ninja-build unzip curl dolphin-emu` |
| Fedora | `sudo dnf install git python3 python3-pillow ninja-build unzip curl dolphin-emu` |

- **Python 3.8 or newer.** The scripts take `python`, or `python3` where there is no `python`. Commands in the docs say `python`: type `python3` if your system has only that.
- **Pillow** is for `scripts/frames.py` (contact sheets of dumped frames). Without a package: `python3 -m pip install --user pillow`. Without Pillow the round still runs and copies the kept frames; only the contact sheets are missing (so on the project's Arch machine until 2026-12-22, when Pillow was installed).
- **Dolphin.** The tests were made with Dolphin 2609. A distribution's package can be years older: check `dolphin-emu --version`, and prefer a current build (Arch's package is current; elsewhere the Flatpak `org.DolphinEmu.dolphin-emu` or a build from dolphin-emu.org). For a Dolphin that is not `dolphin-emu` on the `PATH`, see "Another Dolphin" below.
- No Wine and no .NET are needed: steps 3 and 4.

Only the first command was checked against a package list (Arch's, 2026-12-08). The others name the usual packages; adjust them to your release.

### 2. The repository

```sh
git clone https://github.com/maxgreene123/smg-coop.git
cd smg-coop
```

Every command from here on runs in this folder. Put it on a Linux file system (ext4, btrfs, xfs), not on an NTFS or exFAT drive: sandboxes use symbolic links, the tools need their execute bits, and a build writes thousands of small files.

### 3. Your disc image and the game's files

wit (Wiimms ISO Tools) reads the image. Download it from its own site into `tools/wit/`:

```sh
mkdir -p tools/wit Game build
curl -L -o /tmp/wit.tar.gz https://wit.wiimm.de/download/wit-v3.05a-r8638-x86_64.tar.gz
tar -xzf /tmp/wit.tar.gz -C tools/wit
WIT=$(ls tools/wit/*/bin/wit)
```

Put the image in `Game/` (any file name), then extract its DATA partition and keep an untouched copy of the game's program:

```sh
cp /path/to/your/image.wbfs Game/
"$WIT" extract Game/*.wbfs build/smg1 --psel data
cp build/smg1/sys/main.dol build/main.orig.dol
sha1sum build/main.orig.dol
```

- `build/smg1` must hold `sys/` and `files/` directly. If wit made a `DATA/` folder inside, move its contents up.
- The SHA-1 must be `9a71008ae1ee9010e267fa67d1f0b0d4f0e895dd` (USA, revision 0). Every hook address is for that file; the build refuses any other.
- **Copy `main.dol` now, before the first build.** Every build overwrites `build/smg1/sys/main.dol` with the patched one. If the copy was forgotten, extract again.

### 4. Petari (compiler, headers, symbols)

Use the commit the mod was last built against: it compiles against Petari's headers and links against its symbol map.

```sh
git clone https://github.com/SMGCommunity/Petari.git
git -C Petari checkout f7ada3c67f99debb1fe5a199359a207636280933
mkdir -p Petari/orig/RMGE01/sys
cp build/main.orig.dol Petari/orig/RMGE01/sys/main.dol
(cd Petari && python configure.py --version RMGE01 && ninja)
```

Petari's build downloads its own tools into `Petari/build/`: the CodeWarrior compilers, `sjiswrap.exe`, binutils, and on Linux **wibo**, a small program that runs the Windows compiler. `scripts/build.py` uses that wibo. `ninja` need not finish without errors. What the mod needs afterwards:

| Path | For |
|---|---|
| `Petari/build/compilers/GC/3.0a3/mwcceppc.exe` | compiling |
| `Petari/build/tools/sjiswrap.exe`, `Petari/build/tools/wibo` | running the compiler |
| `Petari/build/binutils/powerpc-eabi-objdump` | the build's checks, disassembling |
| `Petari/build/RMGE01/include/` | generated headers |
| `Petari/build/RMGE01/main.elf` | disassembling the game |

If wibo does not start on your system, use Wine: install it, run `python configure.py --version RMGE01 --wrapper wine`, and set `WRAPPER` in `scripts/build.py` to `["wine"]`.

### 5. Kamek (the linker)

```sh
mkdir -p tools/kamek
curl -L -o /tmp/kamek.zip https://github.com/Treeki/Kamek/releases/download/2026-10-26/Kamek-linux-x64.zip
unzip /tmp/kamek.zip -d tools/kamek
chmod +x tools/kamek/Kamek
```

`scripts/build.py` runs `tools/kamek/Kamek`. If the zip holds the program under another name or in a subfolder, move it so that this path exists.

### 6. Build and check

```sh
python scripts/build.py
sha1sum build/main.dol
python -I scripts/check_hooks.py --all > /dev/null
```

(`check_hooks.py` prints one line per hook, and its summary line to the error stream: with the list sent to `/dev/null` only the summary shows.)

The build prints `mod code: 0x806c0000-0x... (N of 0x14000 bytes; 0x10000 until 2026-12-12)`. The same source gives the same file on every system (same compiler, same linker input). Reference, release build with no options:

| Source (`git log -1 --format=%h -- src include`) | `mod code` line | SHA-1 of `build/main.dol` |
|---|---|---|
| e174d9e | `0xe740 of 0x10000 bytes` | `82329eac6dbc4ad93942df927ab588ff8bcccb48` |
| 7b482e9 | `0xe9a0 of 0x10000 bytes` | `720d157fa5c9cd0533a3cd7235ae8019e7d0cb35` |
| 07c7099 | `0x11780 of 0x14000 bytes` | `1f51c92f1b02cdcba0da14df366db0f0add1f6b4` |
| a37afb0 | `0x110c0 of 0x14000 bytes` | `dfb76da5c50d7388022c948c16010b66a0007cbb` |
| the commit after a37afb0 (2026-12-22) | `0x11180 of 0x14000 bytes` | `3575ac5cfcae9641deb203438fe88e73270afda6` |

`PLAN.md` ("Where we are") gives the pair for the newest source. A different SHA-1 at the same source: find out why before testing anything (another Kamek version, a path that got into an object, line endings). `check_hooks.py --all` ends with `387 hooks, 11 flagged` for 07c7099 (`394 hooks, 11 flagged` on a37afb0, `395 hooks, 11 flagged` on the commit after it): the eleven are known and safe (`docs/testing.md`, the `check_hooks.py` row; the first nine: `docs/wii-audit.md`).

### 7. Test profile and a first test

```sh
sh scripts/dolphin-test.sh busy          # lists Dolphins that are not test runs; exit status 1 when one runs
sh scripts/dolphin-test.sh setup         # makes build/dolphin-user, the tests' own Dolphin profile
sh tests/round.sh tests/round.txt '^s-features$' && sh tests/judge.sh | grep -v NONE
```

`setup` copies a Super Mario Galaxy save from your own Dolphin's folder (`~/.local/share/dolphin-emu`) if there is one, or from the folder `SMG1_SAVE` names; without a save the game starts with no files. The scripted tests need none. Your own Dolphin profile is only read.

**Hyprland:** `TEST_WORKSPACE=12 sh scripts/dolphin-test.sh setup` (any workspace number) makes every test window open on that workspace, without a change of focus and without switching a display to it. See "Where test windows open".

A pass prints `s-features: errors 0, ... 'test done' after N s` and `PASS features`. Then the whole round (191 tests on 2026-12-22, one build and one run each: about 80 minutes on the project's Arch machine; 89 tests took about 45 minutes on 2026-12-09) to see that this system judges like the one the tests were made on:

```sh
sh tests/round.sh && sh tests/judge.sh
```

The last line must say `FAIL 0` (the PASS count is a little above the number of tests, and the boss fights of `tests/fights.txt` and `tests/fights-p1.txt` are NONE unless that list ran; `docs/testing.md`, "The round"). A test listed under "errors or stops in the round" as `SKIPPED, the user's Dolphin is running` did not run: close your own Dolphin and run those again (`sh tests/round.sh tests/round.txt 'NAME1|NAME2'`).

### 8. The Wii image (optional)

```sh
python scripts/build.py wbfs                  # or: wbfs -D MP_PROFILE (frame times in the pause menu)
```

It writes `out/wbfs-own-save/Super Mario Galaxy Multiplayer [RM1EMP]/RM1EMP.wbfs` (a save of its own; `wbfs-shared` writes the image with the original game's save to `out/wbfs/`). Copy that folder to the USB drive's `wbfs` folder (`docs/wii-first-session.md`). Coding agents build it only when the user asks (`CLAUDE.md`, hard rule 2).

## Another Dolphin

`scripts/dolphin-test.sh` starts `dolphin-emu` and looks for running Dolphins by that process name.

| Your Dolphin | Set |
|---|---|
| Another path or name | `DOLPHIN=/path/to/dolphin-emu` |
| Flatpak | `DOLPHIN=/path/to/wrapper`, a two-line script: `#!/bin/sh` and `exec flatpak run --filesystem="$PWD" org.DolphinEmu.dolphin-emu "$@"` (the sandbox must see the project folder) |
| AppImage, or any build whose process is not called `dolphin-emu` | `DOLPHIN=/path/to/Dolphin.AppImage` and `DOLPHIN_NAME=` the process name `pgrep -l -i dolphin` shows while it runs |

Under Wayland, if the window does not open or a run hangs at its start, put `QT_QPA_PLATFORM=xcb` before the command. (Arch's Dolphin 2609 under Hyprland needed nothing: its window is an XWayland one by itself.)

## Where test windows open

Test windows belong away from the screen you work on. On Windows `scripts/window.py` puts them on the biggest display; on Linux it does nothing, and the window manager places the window, except under Hyprland:

- `scripts/dolphin-test.sh run` asks Hyprland to start Dolphin with a rule for its window: a workspace of your choice, opened "silent" (no display switches to it), with no focus for the new window and its requests for focus ignored. The workspace is `TEST_WORKSPACE` in the environment, or the number `setup` stored in the profile (`build/dolphin-user/Config/workspace`; `sh scripts/sandbox.sh NAME` copies it into a sandbox's profile). With neither, or without Hyprland, Dolphin starts as a plain child process and the window opens where the window manager puts it.
- It works with Hyprland's Lua configuration (`hyprctl eval 'hl.exec_cmd(command, { workspace = "12 silent", no_initial_focus = true, suppress_event = "activate activatefocus" })'`, checked on 0.57) and falls back to the older `hyprctl dispatch exec '[workspace 12 silent; ...] command'`. Nothing in your Hyprland configuration is changed.
- Started this way Dolphin is a child of Hyprland, not of the script. The script finds its process by the profile path in the command line, and after stopping it waits until the process is gone. (Without that wait the next test's `busy` check saw the dying process, which has no command line any more, and skipped the test as "the user's Dolphin is running": found in the first Linux round. `busy` also ignores processes without a command line now.)
- Emulation runs at full speed on a workspace that is not shown, frame dumps included.

Other desktops (KWin, sway, GNOME...): a window rule of the desktop for the class `dolphin-emu`, or a `Qt.ini` geometry entry like the one `window.py` writes on Windows. Not done.

## What differs from Windows

`CLAUDE.md`, `docs/testing.md` and `docs/test-recipes.md` were written on Windows. Their rules, commands, log lines and debug options hold on Linux as they are. The differences:

| Windows | Linux |
|---|---|
| Git Bash for `sh`, PowerShell for process lists | One shell; the scripts branch on `uname` |
| Hard rule 1's check: list `Dolphin.exe` processes | `sh scripts/dolphin-test.sh busy` (works on both). `run` refuses by itself while a Dolphin that is not a test run is open |
| `Dolphin.exe` in `C:\Program Files\Dolphin` | `dolphin-emu`, or `DOLPHIN=...` |
| Tools: `Kamek.exe`, `wit.exe`, `powerpc-eabi-objdump.exe`, the compiler run directly | `Kamek`, `wit`, `powerpc-eabi-objdump`, the compiler run under wibo |
| The test window opens on the biggest display (`scripts/window.py`) | Hyprland: on the workspace `TEST_WORKSPACE` or `setup` names. Elsewhere the window manager places it. See "Where test windows open" |
| A sandbox shares `Petari`, `tools` and `build/smg1/files` through junctions | Through symbolic links. Hard rule 5 stays: remove a sandbox only with `sh scripts/sandbox.sh remove NAME` |
| The test profile's keys: `DInput/0/Keyboard Mouse` | `XInput2/0/Virtual core pointer`. Some key names differ, so a few keys of the profile stay unbound. Only playing the test Dolphin by hand needs them: scripted tests set their input inside the game |
| Dolphin's video backend: Direct3D | OpenGL or Vulkan. Logs do not depend on it; pictures can differ in small ways |
| `play/`: the user's Dolphin profiles and test disc (hard rule 3) | No `play/` folder. The user's own Dolphin profile (`~/.local/share/dolphin-emu`, `~/.config/dolphin-emu`) is theirs in the same way: read the save from it at most |

Two more things found on Linux (2026-12-21):

- **Carriage returns.** Dolphin's log lines end in a carriage return on Linux. `judge.sh` compares whole lines (`y-follow*` against `y-follow0`), and four follow tests failed for that alone; `tests/round.sh` strips it now (`tr -d '\r'`). Strip it from a log compared by hand too.
- **Long runs.** A round started as a background command of a coding agent dies when the agent's host restarts, also one started with `setsid nohup ... &` (2026-12-22, twice), and its Dolphin stays behind (the next `dolphin-test.sh run` of that profile stops it). Start a long round as a systemd user unit, which is no child of the agent: `systemd-run --user --unit=smg-round --collect -E PATH="$PATH" sh SCRIPT` (the script: `cd` to the folder, `sh tests/round.sh > FILE 2>&1`, `sh tests/judge.sh > FILE2`). The user manager's environment has Hyprland's variables, so the windows still open on the test workspace (checked with `hyprctl clients`). State: `systemctl --user is-active smg-round`; stop: `systemctl --user stop smg-round`.
- **zsh.** zsh does not split an unquoted `$opts`: a loop over `tests/round.txt` typed into zsh passes each test's options as one word (`Token 'equals' not expected ... option '-d'`). Run such loops with `sh`.

## For a coding agent's first session on a new machine

An agent's memory of this project is kept per machine and per folder, so it starts empty here. Everything about the project is in the repository (`CLAUDE.md` first, then `PLAN.md`). The project owner's standing instructions, to follow and to save again as memories:

- Commit and push straight to `main`. No branches and no pull requests unless asked in words. Commit or push only when asked (`CLAUDE.md`, rule 6).
- Few subagents, to keep usage down. If one is needed: Opus 5.5. Fable 5.2 only when it is stuck.
- Terse answers ("caveman mode") from the main session and from agents. Docs, code comments and commit messages stay in normal prose.
- Never test while the user plays. No computer use, no touching windows. Test windows belong away from the screen the user works on (on Windows: the 4K monitor).
- Luigi gets no voice of his own. His talks show their dialogue boxes, and that is enough (`docs/WIP.md`, "Left as they are (decided)"). Do not reopen it.
- It must run on a real Wii: passing in Dolphin is not enough (`docs/wii-first-session.md`).

Step 3 to 5 download programs (wit, Petari's tools, Kamek) from their projects' own sites: ask the user before downloading.

The `galaxy-coop-testing` skill may be missing on a new machine: `CLAUDE.md`, `docs/testing.md` and `docs/test-recipes.md` cover what it says.

Old test logs, pictures and agents' reports (`build/round/`, `build/agent-results/`) stay on the machine that made them. Their results are in `docs/history.md` and `docs/features.md`.

## Where it may break

Points 1 to 3 held on Arch on 2026-12-08 (nothing broke); they stay here for other systems.

1. **wibo and paths.** `build.py` gives CodeWarrior paths relative to the project folder (`tool_path`), as Petari's own build does. If the compiler does not find a header or a source, look at how Petari's `build.ninja` calls it and match that. (Arch: works as written.)
2. **Compiler messages.** `compile_one` filters Petari's header warnings by the text `### mwcceppc.exe Compiler:` and by "Petari" in the file name. Under wibo, file names in messages may be written another way; then warnings from Petari's headers show up (noise, not a failure). (Arch: a release build prints no warning.)
3. **Kamek.** The program's name in the Linux zip, and whether it takes the options the Windows one takes (`-static=`, `-externals=`, `-input-dol=`, `-output-dol=`; it should: same source). A newer Kamek than the Windows side's could also change `build/main.dol`'s bytes without being wrong. (Arch: the zip of release 2026-10-26 holds `Kamek` at its top level, takes the same options and gives the same bytes.)
4. **Process names.** `busy` and `run` find Dolphins by process name (`dolphin-emu`, or `DOLPHIN_NAME`). Check once, with a Dolphin of your own open, that `sh scripts/dolphin-test.sh busy` lists it; until then do not rely on the script for hard rule 1. (Arch: the test runs' own processes are found and told apart by their profile; the check with a Dolphin of the user's open is still to do.)
5. **Speed.** (Arch: every test stayed inside its limit, also with three Dolphins running at once, and on 2026-12-21 with four: the main folder and three sandboxes, each run slower.) The time limits in `tests/round.txt` come from one Windows PC. A slower machine, another video backend or shader compilation needs more seconds: a run that ends with `stopped: time limit` did not finish; it did not fail. Raise the test's limit in the list.
6. **Case.** Linux file names are case-sensitive. An `#include` or a path that only worked because Windows ignores case fails here; fix the name in the source.
7. **An old Dolphin.** Command-line options (`-u`, `-b`, `-e`, `-C`), log lines or setting names differ in versions years apart. Use a current one.

## Open points

1. **Where test windows open** on desktops other than Hyprland ("Where test windows open" above). The project owner's Arch system runs Hyprland and uses workspace 12 for the tests.
2. **Flatpak and AppImage Dolphins** are described above from how they work in general; neither was tried.
