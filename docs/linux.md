# Working on Linux

How to set this project up on a Linux system and work on it there. The set-up stands on its own: a fresh clone in its own folder, tools downloaded for Linux, the game extracted from your own disc image. Nothing is taken from a Windows copy of the project.

**Nothing here has run on Linux yet** (written on 2026-12-08, on Windows). The scripts got their Linux side by reading, and were checked on Windows only, where they work as before. The first Linux session follows "Set-up" below, fixes what breaks, and updates this file. "Where it may break" lists the likely spots.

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
- **Pillow** is for `scripts/frames.py` (contact sheets of dumped frames). Without a package: `python3 -m pip install --user pillow`.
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
python -I scripts/check_hooks.py --all | tail -1
```

The build prints `mod code: 0x806c0000-0x... (N of 0x10000 bytes)`. The same source gives the same file on every system (same compiler, same linker input). Reference, release build with no options:

| Source (`git log -1 --format=%h -- src include`) | `mod code` line | SHA-1 of `build/main.dol` |
|---|---|---|
| e174d9e | `0xe740 of 0x10000 bytes` | `82329eac6dbc4ad93942df927ab588ff8bcccb48` |

`PLAN.md` ("Where we are") gives the pair for the newest source. A different SHA-1 at the same source: find out why before testing anything (another Kamek version, a path that got into an object, line endings). `check_hooks.py` ends with `333 hooks, 9 flagged`: the nine are known and safe (`docs/research/wii.md`).

### 7. Test profile and a first test

```sh
sh scripts/dolphin-test.sh busy          # lists Dolphins that are not test runs; exit status 1 when one runs
sh scripts/dolphin-test.sh setup         # makes build/dolphin-user, the tests' own Dolphin profile
sh tests/round.sh tests/round.txt '^s-features$' && sh tests/judge.sh | grep -v NONE
```

`setup` copies a Super Mario Galaxy save from your own Dolphin's folder (`~/.local/share/dolphin-emu`) if there is one, or from the folder `SMG1_SAVE` names; without a save the game starts with no files. The scripted tests need none. Your own Dolphin profile is only read.

A pass prints `s-features: errors 0, ... 'test done' after N s` and `PASS features`. Then the whole round (88 tests, one build and one run each) to see that this system judges like the one the tests were made on:

```sh
sh tests/round.sh && sh tests/judge.sh
```

The last line must be `PASS 88, FAIL 0, NONE 0`.

### 8. The Wii image (optional)

```sh
python scripts/build.py wbfs                  # or: wbfs -D MP_PROFILE (frame times in the pause menu)
```

It writes `out/wbfs/Super Mario Galaxy Multiplayer [RMGEMP]/RMGEMP.wbfs`. Copy that folder to the USB drive's `wbfs` folder (`docs/wii-first-session.md`). Coding agents build it only when the user asks (`CLAUDE.md`, hard rule 2).

## Another Dolphin

`scripts/dolphin-test.sh` starts `dolphin-emu` and looks for running Dolphins by that process name.

| Your Dolphin | Set |
|---|---|
| Another path or name | `DOLPHIN=/path/to/dolphin-emu` |
| Flatpak | `DOLPHIN=/path/to/wrapper`, a two-line script: `#!/bin/sh` and `exec flatpak run --filesystem="$PWD" org.DolphinEmu.dolphin-emu "$@"` (the sandbox must see the project folder) |
| AppImage, or any build whose process is not called `dolphin-emu` | `DOLPHIN=/path/to/Dolphin.AppImage` and `DOLPHIN_NAME=` the process name `pgrep -l -i dolphin` shows while it runs |

Under Wayland, if the window does not open or a run hangs at its start, put `QT_QPA_PLATFORM=xcb` before the command.

## What differs from Windows

`CLAUDE.md`, `docs/testing.md` and `docs/test-recipes.md` were written on Windows. Their rules, commands, log lines and debug options hold on Linux as they are. The differences:

| Windows | Linux |
|---|---|
| Git Bash for `sh`, PowerShell for process lists | One shell; the scripts branch on `uname` |
| Hard rule 1's check: list `Dolphin.exe` processes | `sh scripts/dolphin-test.sh busy` (works on both). `run` refuses by itself while a Dolphin that is not a test run is open |
| `Dolphin.exe` in `C:\Program Files\Dolphin` | `dolphin-emu`, or `DOLPHIN=...` |
| Tools: `Kamek.exe`, `wit.exe`, `powerpc-eabi-objdump.exe`, the compiler run directly | `Kamek`, `wit`, `powerpc-eabi-objdump`, the compiler run under wibo |
| The test window opens on the biggest display (`scripts/window.py`) | The window manager places it: `window.py` does nothing on Linux. See "Open points" |
| A sandbox shares `Petari`, `tools` and `build/smg1/files` through junctions | Through symbolic links. Hard rule 5 stays: remove a sandbox only with `sh scripts/sandbox.sh remove NAME` |
| The test profile's keys: `DInput/0/Keyboard Mouse` | `XInput2/0/Virtual core pointer`. Some key names differ, so a few keys of the profile stay unbound. Only playing the test Dolphin by hand needs them: scripted tests set their input inside the game |
| Dolphin's video backend: Direct3D | OpenGL or Vulkan. Logs do not depend on it; pictures can differ in small ways |
| `play/`: the user's Dolphin profiles and test disc (hard rule 3) | No `play/` folder. The user's own Dolphin profile (`~/.local/share/dolphin-emu`, `~/.config/dolphin-emu`) is theirs in the same way: read the save from it at most |

## For a coding agent's first session on a new machine

An agent's memory of this project is kept per machine and per folder, so it starts empty here. Everything about the project is in the repository (`CLAUDE.md` first, then `PLAN.md`). The project owner's standing instructions, to follow and to save again as memories:

- Commit and push straight to `main`. No branches and no pull requests unless asked in words. Commit or push only when asked (`CLAUDE.md`, rule 6).
- Few subagents, to keep usage down. If one is needed: Opus 5.5. Fable 5.2 only when it is stuck.
- Terse answers ("caveman mode") from the main session and from agents. Docs, code comments and commit messages stay in normal prose.
- Never test while the user plays. No computer use, no touching windows. Test windows belong away from the screen the user works on (on Windows: the 4K monitor).
- Luigi gets no voice of his own. His talks show their dialogue boxes, and that is enough (`docs/design/voice.md`). Do not reopen it.
- It must run on a real Wii: passing in Dolphin is not enough (`docs/wii-first-session.md`).

Step 3 to 5 download programs (wit, Petari's tools, Kamek) from their projects' own sites: ask the user before downloading.

The `galaxy-coop-testing` skill may be missing on a new machine: `CLAUDE.md`, `docs/testing.md` and `docs/test-recipes.md` cover what it says.

Old test logs, pictures and agents' reports (`build/round/`, `build/agent-results/`) stay on the machine that made them. Their results are in `docs/history.md` and `docs/features.md`.

## Where it may break

1. **wibo and paths.** `build.py` gives CodeWarrior paths relative to the project folder (`tool_path`), as Petari's own build does. If the compiler does not find a header or a source, look at how Petari's `build.ninja` calls it and match that.
2. **Compiler messages.** `compile_one` filters Petari's header warnings by the text `### mwcceppc.exe Compiler:` and by "Petari" in the file name. Under wibo, file names in messages may be written another way; then warnings from Petari's headers show up (noise, not a failure).
3. **Kamek.** The program's name in the Linux zip, and whether it takes the options the Windows one takes (`-static=`, `-externals=`, `-input-dol=`, `-output-dol=`; it should: same source). A newer Kamek than the Windows side's could also change `build/main.dol`'s bytes without being wrong.
4. **Process names.** `busy` and `run` find Dolphins by process name (`dolphin-emu`, or `DOLPHIN_NAME`). Check once, with a Dolphin of your own open, that `sh scripts/dolphin-test.sh busy` lists it; until then do not rely on the script for hard rule 1.
5. **Speed.** The time limits in `tests/round.txt` come from one Windows PC. A slower machine, another video backend or shader compilation needs more seconds: a run that ends with `stopped: time limit` did not finish; it did not fail. Raise the test's limit in the list.
6. **Case.** Linux file names are case-sensitive. An `#include` or a path that only worked because Windows ignores case fails here; fix the name in the source.
7. **An old Dolphin.** Command-line options (`-u`, `-b`, `-e`, `-C`), log lines or setting names differ in versions years apart. Use a current one.

## Open points

1. **Where test windows open.** On Windows they go to the biggest display, away from the user's work. On Linux that takes a window rule of the desktop (KWin, Hyprland, sway, GNOME...), or a `Qt.ini` geometry entry like the one `window.py` writes on Windows (the display layout from `xrandr --listmonitors` or the compositor). Not done: it depends on the desktop in use.
2. **Flatpak and AppImage Dolphins** are described above from how they work in general; neither was tried.
