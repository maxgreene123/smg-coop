# smg-coop: notes for agents

2-player co-op mod for Super Mario Galaxy (Wii, USA, RMGE01). Player 1: game's Mario. Player 2: second `MarioActor` (Luigi), added by the mod. C++ on CodeWarrior GC/3.0a3, Petari headers, linked into `main.dol` with Kamek. Must run on a real Wii.

Read first: `PLAN.md` (where we are, next steps), `docs/WIP.md` (open work), `docs/architecture.md` (how it works), `docs/testing.md` (build options, log format, pass rules), `docs/test-recipes.md` (commands that work).

Then as needed: `docs/features.md` (what is done and tested), `docs/checklist.md` (test checklist per game system), `docs/design/` (designs of the larger features), `docs/wii-first-session.md` (first session on a real Wii), `docs/wii-audit.md` (real-Wii audit, memory per galaxy), `docs/history.md` (findings, user reports, past agents). Index of all docs: `docs/README.md`.

Skill `galaxy-coop-testing` holds the full procedure. Load it if you have it.

On Linux: `docs/linux.md` first (set-up from a fresh clone, what differs from Windows, the user's standing instructions).

## Hard rules

1. **Never test while the user plays.** Before every `dolphin-test.sh run` or `sweep.sh`, list `Dolphin.exe` processes (`sh scripts/dolphin-test.sh busy` lists the user's, on Windows and Linux). Command line without `dolphin-user`: the user's. Wait. Builds and `--check` builds stay fine. (`run` also refuses by itself: `stopped: the user's Dolphin is running`.)
2. **WBFS only when the user asks.** Never while Dolphin has it open.
3. **Hands off `play/`:** the user's Dolphin profiles, saves and test disc (`play/dolphin-play`, `play/dolphin-testplay`, `play/testplay-disc`). Never change, build into, clean or delete anything there. `build/` holds nothing of the user's.
4. **Launch Dolphin only through `scripts/dolphin-test.sh`.** Never move, click or focus windows. No computer use.
5. **Remove a sandbox only with `sh scripts/sandbox.sh remove NAME`.** It holds junctions to shared folders. `rm -rf` deletes those.
6. **Commit or push only when the user asks.**

## Not in git (set up per machine)

| Path | What | How |
|---|---|---|
| `Petari/` | Decomp: compiler, headers, symbols | Clone SMGCommunity/Petari. `python configure.py --version RMGE01`, `ninja` |
| `tools/kamek/Kamek.exe` | Linker | Treeki/Kamek release |
| `tools/wit/` | Disc tool | wit.wiimm.de |
| `Game/` | User's disc image | User's own |
| `build/smg1/` | Extracted game | `wit extract` of the DATA partition |
| `build/main.orig.dol` | Untouched `sys/main.dol` | Copy before first build |
| `build/dolphin-user/` | Test Dolphin profile | `sh scripts/dolphin-test.sh setup` |
| `out/wbfs-own-save/`, `out/wbfs/` | Wii image with its own save (RM1EMP); the one with the original game's save (RMGEMP) | `python scripts/build.py wbfs`; `... wbfs-shared` (hard rule 2); `-D MP_PROFILE` and `-D MP_DIAG` are the only options it takes |
| `agents/NAME/` | Sandboxes | `sh scripts/sandbox.sh NAME` |
| `build/round/` | Logs of the last test round | `sh tests/round.sh` |
| `work/` | Old drafts, all merged into `src/` | Nothing. Not needed |

## Commands

```sh
python scripts/build.py                                   # release
python scripts/build.py -D MP_DEBUG -D MP_DEBUG_STAGE=EggStarGalaxy -D MP_DEBUG_FEATURES
python scripts/build.py --check DIR [--src draft.cpp]     # compile and link only, touches nothing else
UNTIL='test done' FRAMES=0 sh scripts/dolphin-test.sh run 100   # test run: stops at the test's end, 100 s at most
FRAMES=1 ...                                              # the same with frame dumps: about 3x slower, only when frames are judged
python -I scripts/frames.py build/dolphin-user/Dump/Frames OUT.png 8 1325 2225
sh scripts/sweep.sh EggStarGalaxy HoneyBeeKingdomGalaxy   # each galaxy to t=2400 (END=N), 150 s at most
sh scripts/fuzz.sh EggStarGalaxy HoneyBeeKingdomGalaxy:2  # random play per GALAXY[:SCENARIO] (SEED=n END=t): "errors 0" and "test done", or a find
TOUR=1500 STAGES=10 SEED=2 sh scripts/fuzz.sh EggStarGalaxy  # random play through 10 galaxies in one run (what one stage leaves behind for the next)
sh tests/round.sh [LIST [NAMES]]                          # every test of tests/round.txt (or those whose name matches NAMES): build, run, log to build/round/
sh tests/judge.sh                                         # PASS, FAIL or NONE per test of the round, by its log lines
SCALE=6 EXTRA_C='Dolphin.Core.CPUCore=5 Dolphin.Core.MMU=True' EXTRA_D='-D MP_DEBUG_DIRTY=0xCD' sh tests/round.sh   # the round as a Wii's CPU sees it (about 4 hours; docs/testing.md, "Wii-like runs")
EXTRA_D='-D MP_DEBUG_SLOW' sh tests/round.sh             # the round with Auto fallen back to the 30 fps split, as on a slow Wii (x-default fails by design)
sh tests/round.sh tests/fights.txt [NAME]                # the boss fights to their ends (about 30 minutes for all fourteen)
sh tests/round.sh tests/fights-p1.txt [NAME]             # the same with player 1 attacking and taking the star (about 25 minutes)
python -I scripts/check_hooks.py --all                    # every hook against the untouched main.dol (11 known flagged sites)
python -I scripts/where.py ADDRESS...                     # the function at each address of a crash screen (mod: build/mod.map of that very build)
sh scripts/sandbox.sh NAME                                # own workspace for a parallel agent
```

Every scripted test logs `[mp] test done: <name>` at its end. `-D MP_DEBUG_END=N` logs `[mp] test done: t=N` (a run with no script, or a longer look at one). The run's last output line says why it stopped: `stopped: time limit` means the test did not finish. `t=0` is about dumped frame 175. Commands per test: `docs/test-recipes.md`.

Log: `build/dolphin-user/Logs/dolphin.log`, lines with `[mp]`. Errors: `grep -ciE "invalid (read|write)|exception|panic"` must give 0. On Linux each log line ends in a carriage return: strip it (`tr -d '\r'`, as `tests/round.sh` does) before comparing whole lines.

On Linux the shell may be zsh, which does not split an unquoted `$opts`: run loops over a test list's lines with `sh`, not typed into zsh.

Judge a run by expected `[mp]` lines, in order. Never by error count alone: a run can fail with 0 errors.

Regression after any change to players, lives, respawn, input, frame loop: `-D MP_DEBUG_FEATURES` in `EggStarGalaxy`, `UNTIL='test done' FRAMES=0 sh scripts/dolphin-test.sh run 100` (about 12 s). Six pass steps in `docs/testing.md`.

Every build starts in split mode Auto (the release default since 2026-12-06; in Dolphin it draws like 60 fps). A test that needs a 60 fps start passes `-D MP_DEBUG_SPLIT=2` (the pause test does).

## Code rules

- Include `kamek.h` and `mp.hpp` first.
- All mutable data in `MpState` (`include/mp.hpp`). No globals, no statics, no file-scope objects with constructors.
- Hooks: `kmBranch`, `kmCall`, `kmWritePointer`, `kmWrite32`. One per source line. Comment what it replaces. Grep `src/` for the address first.
- Addresses: `Petari/config/RMGE01/symbols.txt`. Disassemble `Petari/build/RMGE01/main.elf` with `Petari/build/binutils/powerpc-eabi-objdump.exe`.
- Code limit 80 KB for release (0x14000; it was 64 KB until 2026-12-12). Build prints the size. Release is at 69.2 KB (0x114C0, 2026-12-22); 71.5 KB (0x11DE0) with `MP_PROFILE` and `MP_DIAG`. Debug builds have 96 KB (own layout in `include/mp.hpp`).
- A log line of the mod itself (not of a test): `mpLog(...)`, not `OSReport`. Release builds compile it to nothing (1 KB saved); `MP_DEBUG`, `MP_WARP` and `MP_LOG` builds log. Inside `#ifdef MP_DEBUG`: `OSReport`.
- Fix at a choke point, not per caller.
- Player 2 as "the player": `mpEnterPlayer2` / `mpLeavePlayer2`. Gate on `mpActivePlayer2()`.
- Player 1 for sure: `mpState()->player1`. `MarioHolder`'s actor is player 2 inside a scope.
- Scripted input goes in `debugInput` (after the remotes are read), not in `mpDebugFrame`.
- Mario's "up": `getAirGravityVec()`. Not `getGravityVec()`.
- One test option per debug build.
- A backslash in a Bash or Python heredoc gets eaten: a C string's `\n` becomes a real newline. Use the Edit tool for string literals and regular expressions.
- A float is read or written only at an address that is a multiple of 4 (copy odd bytes with `memcpy` first). Anything else is an exception on a Wii; Dolphin's JIT does not show it.
- Code an interrupt may call (the game's Wii Remote callbacks, draw-sync callbacks, alarms) must not depend on player 2's scope: it can land inside one.
- Each behaviour lives in the module that owns it. Table in `docs/architecture.md`.

## Parallel agents

Main session plans, merges, owns `PLAN.md`. One sandbox per agent that builds or runs tests:

```sh
sh scripts/sandbox.sh NAME          # agents/NAME: own src, build, test disc, Dolphin profile
sh scripts/sandbox.sh diff NAME     # its own changes (against base/: the source it was made from)
sh scripts/sandbox.sh remove NAME
sh scripts/agent-watch.sh 12 NAME   # prints a line when a sandbox goes quiet for 12 minutes
```

Agent report must give: changed files, each hook (address, what it replaces), new `MpState` fields, code size, exact build and run commands, expected and actual `[mp]` lines, error count, what stayed untested.

Merge: review the diff, check hook clashes and code size, apply to main (a file main has changed since: `git merge-file src/F agents/NAME/base/src/F agents/NAME/src/F`), build, run the regression plus the agent's own test, update `PLAN.md` and the docs (`docs/README.md`, "Which file to update"), remove the sandbox.

A long round started as a background command dies with the agent's host when that restarts (and leaves its Dolphin running; the next `run` stops it). Start it as a unit of its own: `systemd-run --user --unit=NAME --collect -E PATH="$PATH" sh SCRIPT` (Linux; `docs/linux.md`).

A sandbox's `docs/`, `tests/` and `PLAN.main.md` (a copy of `PLAN.md`) are copies from when the sandbox was made: the main folder's are the ones kept up to date.
