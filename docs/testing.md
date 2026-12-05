# Notes for a project skill: building and testing the SMG1 co-op mod

There is no CLAUDE.md for this project. `PLAN.md` is the live status, checklist and agent table. This file collects what a skill needs to build, test and judge a run.

## Commands (run from the project folder, or from inside a sandbox)
| Task | Command |
|---|---|
| Release build (updates `build/main.dol` and `build/smg1/sys/main.dol`) | `python scripts/build.py` |
| Debug build that jumps into a galaxy (no save needed) | `python scripts/build.py -D MP_DEBUG -D MP_DEBUG_STAGE=EggStarGalaxy [-D MP_DEBUG_SCENARIO=n] [-D option...]` |
| Compile and link only, into DIR (touches nothing else) | `python scripts/build.py --check DIR [--src extra.cpp]` |
| Test run in the off-screen test Dolphin | `FRAMES=1 sh scripts/dolphin-test.sh run SECONDS` (FRAMES=0 skips frame dumps) |
| Contact sheet of dumped frames | `python -I scripts/frames.py build/dolphin-user/Dump/Frames OUT.png COUNT FIRST LAST` |
| Load galaxies one after another | `sh scripts/sweep.sh SECONDS GALAXY...` (results in `build/sweep/GALAXY/`) |
| Parallel agent workspace | `sh scripts/sandbox.sh NAME`, `... diff NAME`, `... remove NAME` |
| Wii image (only when the user asks, and no Dolphin has it open) | `python scripts/build.py wbfs` |

Debug options are listed at the top of `src/debug.cpp`: MP_DEBUG_FEATURES (the scripted regression test below), MP_DEBUG_INPUT, MP_DEBUG_PAUSE, MP_DEBUG_TRAVEL, MP_DEBUG_POWERUP, MP_DEBUG_WARP (with MP_WARP), MP_DEBUG_SCREEN, MP_DEBUG_SPLIT=0|1|2, MP_DEBUG_TURN, MP_DEBUG_APART, plus the agents' own (MP_DEBUG_STORY, MP_DEBUG_BOSS_X/Y/Z, MP_DEBUG_AREAS, MP_DEBUG_HAZARD, MP_DEBUG_AIMING) as they are merged.

## Timeline of a debug test run
- The game boots, shows the title, and at game frame 1900 the debug build jumps to `MP_DEBUG_STAGE`.
- Player 2 is created during stage setup, flies in with player 1, and joins about 980 stage frames later.
- `t=` in the log is `MpState::debug.stageFrames`, which counts from when player 2 exists. Scripted tests act at fixed `t` values (FEATURES: 1100 to 1550).
- A run of `run 110` takes about 2 minutes and reaches t of about 4100.

## Log lines (`build/dolphin-user/Logs/dolphin.log`, OSReport lines start with `[mp]`)
- `[mp] multiplayer mod loaded`: the mod is running (first frame).
- `[mp] debug: loading EggStarGalaxy scenario 1`: the debug stage jump.
- `[mp] player 2 0x8114d098 created next to player 1 0x810d11fc in EggStarGalaxy`: a stage started (it appears again after a stage restart).
- `[mp] player 2 flies in with player 1` then `[mp] player 2 joins`: the intro worked.
- `[mp] t=1300 p1 (x y z) life 3 | p2 (x y z) life 2 pending 0 0 lives 4/4` (FEATURES, every 20 frames):
  - positions in game units, `life` is health;
  - `pending` is the respawn-pending flags (player 1, player 2);
  - `lives A/B` is the game's (player 1's) lives and player 2's lives.
- `[mp] t=1301 p2 life 2 hidden 0 parked 0 free 1 | split 1 (x y z), 49 from p1`: a snapshot of player 2's state (health, hidden, parked, free to act), the split screen state, position and distance from player 1. This line was added by the integration work.
- `[mp] player 2 down: respawning at partner` / `[mp] player 1 down: ...`: the respawn caught a death.
- `[mp] cpu per frame: logic 6140 us, 3D drawing 1440 us (split 1, every frame 1)`: CPU time on Dolphin's emulated clock. A real Wii is slower, and the GPU time is not included.
- `[mp] t=... p1 nrv ... | p2 nrv ...` and `helpers chose player 2 N times`: diagnostics. Most checks can ignore them.
- **Errors:** `grep -ciE "invalid (read|write)|exception|panic"` on the whole log must give 0. A crash shows up as `Invalid read from 0x...` from Dolphin's memory checks.

## The regression test and how to judge it
Build: `-D MP_DEBUG -D MP_DEBUG_STAGE=EggStarGalaxy -D MP_DEBUG_FEATURES`, then `run 110`. Real logs of both outcomes:
- `docs/log-samples/features-pass.log`
- `docs/log-samples/features-fail.log`, the same test with "Respawn: At partner" off (`-D MP_DEBUG_RESPAWN=0`, a knob that exists only in the sandbox build that made this sample).

A pass has all of these, in order:
1. `player 2 ... created`, `player 2 flies in with player 1`, `player 2 joins`.
2. After `debug: player 2 presses 1` (t=1220), player 2's position is back within about 80 units of player 1 by t=1240 (the players are solid to each other since 2026-12-05 and stay 80 apart; the sample logs predate that and show 49).
3. After `debug: player 2 hurt`, p2 `life 2`; after `debug: coin`, p2 `life 3`.
4. `player 2 down: respawning at partner` (logged just before `debug: player 2 killed`), then `pending 0 1` and `lives 4/3`. By t=1420 player 2 is straight above player 1.
5. `player 1 down: respawning at partner`, then `lives 3/3`.
6. No second `player 2 ... created` line (the stage did not restart), and the error count is 0.

The failing sample, in the order it happened:
1. `debug: player 2 killed` with no `respawning at partner` line before it, and `pending 0 0`.
2. Player 2's position drifts away during its death animation, and the game's lives drop (`lives 3/4`).
3. `player 2 sits out the miss` appears.
4. A second `player 2 ... created` line: the stage restarted.
5. Its error count is still 0, so a run can fail without any error line. Judge by the expected lines.

## Hard rules
- Before every test run, list `Dolphin.exe` processes. If one is running whose command line does not contain `dolphin-user`, the user is playing: do not run tests; wait.
- Never rebuild or overwrite `out/wbfs/...RMGEMP.wbfs` while Dolphin has it open, or while the user may be copying it to the Wii. The user's test session uses `build/testplay-disc` and `build/dolphin-testplay`: don't touch them.
- The test window opens on the biggest display (the user's 4K monitor, not the 1080p one). Dolphin's Qt interface ignores `RenderWindowXPos/YPos`: `scripts/window.py` writes the place into the profile's `Qt.ini` before each run, and `dolphin-test.sh` calls it. Never use computer-use or touch the user's windows.
- `dolphin-test.sh run` first stops any Dolphin left over on the same profile, then stops its own at the end. Don't pipe its output into `head` or background it inside a tool call that ends first: a script killed early leaves Dolphin open.
- Sandboxes contain junctions to shared folders: remove them only with `sh scripts/sandbox.sh remove NAME`, never with `rm -rf`.
- Code conventions:
  - include `kamek.h` and `mp.hpp` first;
  - no mutable globals or statics (all state in `MpState`);
  - at most one hook per source line;
  - the mod must stay under 0x10000 bytes (the build prints the size).
- Mario's "up" is `getAirGravityVec()`, not `getGravityVec()`, which follows the floor's slope.
- Don't commit (not a git repo).
