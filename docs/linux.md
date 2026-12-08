# Working on Arch Linux

How to set this project up and work on it on the user's Arch Linux system (the same PC as the Windows one, booted the other way). Written on 2026-12-08, on Windows.

**Nothing here has run on Linux yet.** The scripts got their Linux paths on Windows, by reading, and were only checked there (they still work as before). The first Linux session follows "First session" below, fixes what breaks, and updates this file. "Where it may break" lists the likely spots.

## What comes along, what does not

| Thing | On Linux |
|---|---|
| The repository (`src/`, `include/`, `scripts/`, `tests/`, `docs/`, `CLAUDE.md`, `PLAN.md`) | `git clone`. All of the project's knowledge is in it |
| `Petari/` | Clone and build again: its tools are per system |
| `tools/kamek/`, `tools/wit/` | Linux builds, see below |
| `Game/` (the disc image), `build/smg1/`, `build/main.orig.dol` | From the Windows partition, or extracted again |
| `build/dolphin-user/` (test profile) | `sh scripts/dolphin-test.sh setup` makes a new one |
| `build/round/`, `build/agent-results/`, `build/test/` (old logs, pictures, agents' reports) | Stay on Windows. The docs record their results (`docs/history.md`, `docs/features.md`) |
| `play/` (the user's Dolphin profiles and test disc) | Stays on Windows. Hard rule 3 holds for whatever the user plays with on Linux |
| `out/wbfs/` | Stays on Windows. Rebuild on Linux only when the user asks (hard rule 2) |
| Claude's memory of this project | Kept per machine and per folder: empty on Linux. See "Working preferences" |
| The `galaxy-coop-testing` skill | A plugin of the Windows app; may be missing. `CLAUDE.md`, `docs/testing.md` and `docs/test-recipes.md` cover it |

## Where to put it

Clone into the Linux home folder (ext4 or btrfs), for example `~/Repos/smg-coop`. Do not work in the Windows folder through its NTFS mount:

- Windows keeps the partition locked when it hibernates or uses fast startup; Linux then mounts it read-only or not at all.
- Sandboxes use symbolic links, the tools need their execute bits, and a build writes thousands of small files.
- Two systems building into one `build/` folder leave each other's tool output behind.

Mount the Windows partition read-only and copy from it what is needed (the disc image, the save):

```sh
lsblk -f                                    # find the NTFS partition
sudo mkdir -p /mnt/win
sudo mount -t ntfs3 -o ro /dev/nvme0n1pN /mnt/win
```

The Windows folder is `/mnt/win/Users/NAME/Documents/Repos/smg-coop`.

## First session

### 1. Packages

```sh
sudo pacman -S --needed git python python-pillow ninja unzip dolphin-emu
```

- `dolphin-emu` in Arch's `extra` is version 2609, the same as the Windows one (2609b). Its program is `/usr/bin/dolphin-emu`.
- `python-pillow` is for `scripts/frames.py` (contact sheets).
- No Wine and no .NET are needed: see steps 3 and 4.

### 2. The repository

```sh
git clone https://github.com/maxgreene123/smg-coop.git ~/Repos/smg-coop
cd ~/Repos/smg-coop
```

Pushing needs the user's GitHub sign-in on Linux (`gh auth login`, or an SSH key). Ask the user; do not copy credentials from the Windows partition.

### 3. Petari (compiler, headers, symbols)

The same commit as on Windows: the mod compiles against its headers and links against its symbol map.

```sh
git clone https://github.com/SMGCommunity/Petari.git
git -C Petari checkout f7ada3c67f99debb1fe5a199359a207636280933
mkdir -p Petari/orig/RMGE01/sys
cp /mnt/win/Users/NAME/Documents/Repos/smg-coop/build/main.orig.dol Petari/orig/RMGE01/sys/main.dol
cd Petari && python configure.py --version RMGE01 && ninja; cd ..
```

Petari's build downloads its own tools into `Petari/build/`: the CodeWarrior compilers, `sjiswrap.exe`, binutils, and on Linux **wibo**, a small program that runs the Windows compiler (`Petari/build/tools/wibo`). `scripts/build.py` uses that wibo. `ninja` need not finish without errors: the mod needs `Petari/build/compilers/GC/3.0a3/mwcceppc.exe`, `Petari/build/tools/sjiswrap.exe`, `Petari/build/tools/wibo`, `Petari/build/binutils/powerpc-eabi-objdump`, `Petari/build/RMGE01/include/` and, for disassembling, `Petari/build/RMGE01/main.elf`.

If wibo does not start, give Petari Wine instead (`sudo pacman -S wine`, `python configure.py --version RMGE01 --wrapper wine`) and set `WRAPPER` in `scripts/build.py` to `["wine"]`.

### 4. Kamek and wit

```sh
mkdir -p tools/kamek tools/wit
curl -L -o /tmp/kamek.zip https://github.com/Treeki/Kamek/releases/download/2026-10-26/Kamek-linux-x64.zip
unzip /tmp/kamek.zip -d tools/kamek && chmod +x tools/kamek/Kamek
curl -L -o /tmp/wit.tar.gz https://wit.wiimm.de/download/wit-v3.05a-r8638-x86_64.tar.gz
tar -xzf /tmp/wit.tar.gz -C tools/wit
```

`scripts/build.py` looks for `tools/kamek/Kamek` and `tools/wit/*/bin/wit` (or a `wit` on the `PATH`). If the zip holds the program under another name or in a subfolder, move it so that `tools/kamek/Kamek` exists. These are downloads from the two projects' own sites, the same sources as on Windows; ask the user before downloading (they are programs that will run).

### 5. The game

```sh
mkdir -p Game build
cp "/mnt/win/Users/NAME/Documents/Repos/smg-coop/Game/"*.wbfs Game/
cp /mnt/win/Users/NAME/Documents/Repos/smg-coop/build/main.orig.dol build/
tools/wit/*/bin/wit extract Game/*.wbfs build/smg1 --psel data
```

`build/smg1` must hold `sys/` and `files/` directly (as on Windows). If wit puts them in a `DATA/` subfolder, move them up. `build/smg1/sys/main.dol` is overwritten by every build; `build/main.orig.dol` is the untouched one, and the build checks its SHA-1.

Shorter: copy the whole extracted game, `cp -r /mnt/win/.../smg-coop/build/smg1 build/` (3.2 GB).

### 6. Build, and compare with Windows

```sh
python scripts/build.py
sha1sum build/main.dol
python -I scripts/check_hooks.py --all | grep -vc "| ok"
```

The same source must give the same file on both systems (same compiler, same linker input). Reference, release build with no options:

| Source (`git log -1 --format=%h -- src include`) | `mod code` line | SHA-1 of `build/main.dol` |
|---|---|---|
| e174d9e | `0xe740 of 0x10000 bytes` | `82329eac6dbc4ad93942df927ab588ff8bcccb48` |
| 5872951 (before the clean-up) | `0xeb80 of 0x10000 bytes` | `1756511800dd22bf8cb1724e4efe77a54f91819e` |

`PLAN.md` ("Where we are") gives the pair for the newest source. A different SHA-1 with the same size: find out why before testing anything (Kamek version, a path that got into an object, line endings). `check_hooks.py --all` flags nine known sites (`docs/research/wii.md`).

### 7. Test profile and a first run

```sh
sh scripts/dolphin-test.sh busy        # the user's Dolphin processes; exit status 1 when one runs
SMG1_SAVE="/mnt/win/Users/NAME/AppData/Roaming/Dolphin Emulator/Wii/title/00010000/524d4745/data" sh scripts/dolphin-test.sh setup
sh tests/round.sh tests/round.txt '^s-features$' && sh tests/judge.sh
```

Without `SMG1_SAVE`, `setup` takes the save from the Linux Dolphin's own folder (`~/.local/share/dolphin-emu`), or starts with no save. The scripted tests need none.

The last line must show `PASS features`, and `build/round/round.txt` must say `errors 0` and `'test done'`. Then run the whole round once (88 tests, one build and one run each) to see that Linux judges the same:

```sh
sh tests/round.sh && sh tests/judge.sh
```

## What differs from Windows

| Windows | Linux |
|---|---|
| Git Bash for `sh`, PowerShell for process lists | One shell. No `cygpath`, no PowerShell: the scripts branch on `uname` |
| Rule 1 check: PowerShell `Get-CimInstance ... Dolphin.exe` | `sh scripts/dolphin-test.sh busy` (works on both). `run` also refuses by itself while the user's Dolphin runs |
| `Dolphin.exe` in `C:\Program Files\Dolphin` | `dolphin-emu` (`DOLPHIN=...` for another one, for example a Flatpak wrapper) |
| The test window opens on the 4K display (`scripts/window.py`) | The window manager places it: `window.py` does nothing on Linux. See "Open points" |
| Sandbox shares `Petari`, `tools`, `build/smg1/files` through junctions | Through symbolic links. Rule 5 stays: remove a sandbox only with `sh scripts/sandbox.sh remove NAME` |
| Test profile's keys: `DInput/0/Keyboard Mouse` | `XInput2/0/Virtual core pointer`. Some key names differ, so a few keys of the profile stay unbound. Only playing the test Dolphin by hand needs them; scripted tests set their input in the game (`debugInput`) |
| Dolphin's video backend: Direct3D | OpenGL or Vulkan. Logs do not depend on it; pictures can differ in small ways |
| `build/test/fix/t.sh`, `judge.sh` (old, not in git) | `tests/round.sh`, `tests/judge.sh`, `tests/round.txt` (in git, both systems) |

Everything else is the same: `CLAUDE.md`'s rules and commands, the log's place (`build/dolphin-user/Logs/dolphin.log`), the `[mp]` lines, the debug options.

A Dolphin test run needs a graphical session (it opens a window). Under Wayland Dolphin runs natively or through XWayland; if the window does not open or the run hangs at start, try `QT_QPA_PLATFORM=xcb` before the command.

## Working preferences (Claude's memory does not come along)

Save these again as memories in the first Linux session. They are the user's standing instructions, as given on Windows:

- Commit and push straight to `main`. No branches and no pull requests unless the user asks in words. Commit or push only when the user asks (`CLAUDE.md`, rule 6).
- Few subagents, to keep usage down. If one is needed: Opus 5.5. Fable 5.2 only when it is stuck.
- Caveman mode (terse answers) for the main session and for agents. Docs, code comments and commit messages stay in normal prose.
- Never test while the user plays. No computer use, no touching windows. Test windows belong on the 4K monitor, not on the one the user works on.
- Luigi gets no voice of his own; the text boxes of his talks are enough (decided 2026-12-08, `docs/design/voice.md`).
- It must run on a real Wii: Dolphin passing is not enough (`docs/wii-first-session.md`).

To copy the memory files instead: they are in `/mnt/win/Users/NAME/.claude/projects/C--Users-NAME-Documents-Repos-smg-coop/memory/` and belong in `~/.claude/projects/SLUG/memory/`, where `SLUG` is the Linux project folder's path with every `/` replaced by `-` (Claude Code makes the folder on first start in the project).

## Where it may break

1. **wibo and paths.** `build.py` gives CodeWarrior paths relative to the project folder (`tool_path`), as Petari's own build does. If the compiler does not find a header or a source, look at how Petari's `build.ninja` calls it and match that.
2. **Compiler messages.** `compile_one` filters Petari's header warnings by the text `### mwcceppc.exe Compiler:` and by "Petari" in the file name. Under wibo the file names in messages may be written another way; then warnings from Petari's headers show up (noise, not a failure).
3. **Kamek's name and arguments.** The Linux zip's program name, and whether it takes the same `-static=`, `-externals=`, `-input-dol=`, `-output-dol=` options (it should: same source).
4. **Process names.** `dolphin-test.sh` finds Dolphins with `pgrep -x` on the program's file name (`dolphin-emu`). A Flatpak or AppImage Dolphin has another name: then `busy` would not see the user's Dolphin. Check with a Dolphin of the user's open (ask them) before trusting it.
5. **Speed.** The time limits in `tests/round.txt` come from the Windows side. A slower video backend or shader compilation needs more seconds: a run that ends with `stopped: time limit` did not finish, it did not fail.
6. **Case.** Linux file names are case-sensitive. An `#include` or a path that only worked because Windows ignores case fails here; fix the name in the source.

## Open points (ask the user in the first Linux session)

1. **Where test windows open.** The user wants them on the 4K monitor and away from their work. On Linux this is a window rule of their desktop (KWin, Hyprland, sway...), or a `Qt.ini` geometry entry like the one `window.py` writes on Windows (the display layout would come from `xrandr --listmonitors` or the compositor). Which desktop they use decides it.
2. **Which Dolphin the user plays with on Linux**, and where its profile is. That profile is theirs: read the save from it at most.
3. **The Wii image.** A WBFS built on Linux lands in `out/wbfs/` there; the user copies it to the USB drive.
