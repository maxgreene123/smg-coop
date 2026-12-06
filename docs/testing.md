# Building, running a test, judging a run

How to build the mod, run it in the test Dolphin and tell a pass from a fail. Commands that are known to work, with their pass lines: [test-recipes.md](test-recipes.md). What to test: [checklist.md](checklist.md) and [WIP.md](WIP.md). The rules in `CLAUDE.md` come first; "Hard rules" below repeats them with the reasons.

## Commands (run from the project folder, or from inside a sandbox)
| Task | Command |
|---|---|
| Release build (updates `build/main.dol` and `build/smg1/sys/main.dol`) | `python scripts/build.py` |
| Debug build that jumps into a galaxy (no save needed) | `python scripts/build.py -D MP_DEBUG -D MP_DEBUG_STAGE=EggStarGalaxy [-D MP_DEBUG_SCENARIO=n] [-D option...]` |
| Compile and link only, into DIR (touches nothing else) | `python scripts/build.py --check DIR [--src extra.cpp]` |
| Test run in the test Dolphin | `UNTIL='test done' FRAMES=0 sh scripts/dolphin-test.sh run 100` (stops at the test's end marker; 100 is only the upper limit in seconds; `FRAMES=1` dumps frames) |
| Contact sheet of dumped frames | `python -I scripts/frames.py build/dolphin-user/Dump/Frames OUT.png COUNT FIRST LAST` |
| Load galaxies one after another | `[END=N] sh scripts/sweep.sh [SECONDS] GALAXY...` (each stops at t=2400 or END; SECONDS is the limit, default 150; results in `build/sweep/GALAXY/`) |
| Parallel agent workspace | `sh scripts/sandbox.sh NAME`, `... diff NAME`, `... remove NAME` |
| Where an object is placed, per galaxy and scenario | `python -I scripts/stageobjects.py NAME [NAME...] [--galaxy GALAXY] [--scenario N]` |
| Wii image (only when the user asks, and no Dolphin has it open) | `python scripts/build.py wbfs` |

Every build copies `build/main.dol` into `build/smg1/sys/main.dol`: the extracted game always holds the last build, and a test run boots it. After a test run that is a debug build. `wbfs` compiles first and refuses `-D` options (except `MP_PROFILE`), so a Wii image is always a release build.

## The test Dolphin
`scripts/dolphin-test.sh run SECONDS` boots `build/smg1` in a Dolphin of its own:
- Own profile, `build/dolphin-user` (`sh scripts/dolphin-test.sh setup` makes it; `run` makes it when missing). The user's Dolphin settings and saves are not touched.
- Idle CPU priority.
- Unthrottled, with fast disc reads: the game's frames come out the same, sooner. `SPEED=1 sh scripts/dolphin-test.sh run N` for real speed.
- The window (832x456) opens on the biggest display: `scripts/window.py` writes its place into the profile's `Qt.ini` before each run.
- Frames are dumped as PNG files unless `FRAMES=0`. `FRAMES=0` is about three times faster with the same log: use frames only when a pass is judged from pictures. Measured with other test runs going: the regression test takes 22 s with `FRAMES=0`, 64 s with frames.
- `UNTIL='regex'`: the run stops when a log line matches (`grep -E`, looked for once a second). Dolphin then runs `SETTLE` more seconds (default 1), so the frames up to the match are dumped. SECONDS is only the upper limit.
- Every scripted test logs `[mp] test done: <name>` when its last step and its last log window are over. `-D MP_DEBUG_END=N` logs `[mp] test done: t=N` instead (for a run with no script, or to watch a test for longer). So `UNTIL='test done'` fits every run.
- The last output line says why the run stopped: `stopped: a log line matched '...' after N s (limit M s)` is the normal end; `stopped: time limit, M s: no log line matched '...'` means the test did not get there (run it longer, or read the log: it may be stuck); `stopped: Dolphin was gone after N s` is a crash or a window closed by hand.
- Output: `build/dolphin-user/Logs/dolphin.log` and `build/dolphin-user/Dump/Frames/`. Both are deleted at the start of the next run.
- It first stops any Dolphin left over on the same profile, and stops its own at the end.

## Build options (`-D NAME` or `-D NAME=VALUE`)

`-D MP_DEBUG` turns the debug code on (`src/debug*.cpp`) and gives the build the larger code room (80 KB). Every debug build:
- skips the Wii strap screen at boot;
- logs both players' positions once a second, each cutscene's start and end, and player 2's state when it changes;
- gives both players the spin (it is story-locked, and debug runs start with no save);
- logs `[mp] test done: <name>` when its scripted test is over (names: `src/debug*.cpp`, or the Until column in [test-recipes.md](test-recipes.md)).

One scripted test per build. The options in "Goes with any test" can be added to it.

The header of `src/debug.cpp` lists most options, and each `src/debug_*.cpp` describes its own test frame by frame. This table is the full list (checked against `src/` on 2026-12-06).

### Goes with any test
| Option | What it does | Where |
|---|---|---|
| `MP_DEBUG_STAGE=Name` | Loads that galaxy straight from the title screen. No save needed. | debug.cpp |
| `MP_DEBUG_SCENARIO=N` | The scenario (star) to load. Default 1. | debug.cpp |
| `MP_DEBUG_STAGE_DELAY=N` | Frames to wait after the title screen's stage is set up. Default 60 (300 until 2026-12-06). The stage is asked for only once the title scene runs with no scene change under way (from about 37 frames), so 60 is no longer dropped. | debug.cpp |
| `MP_DEBUG_END=N` | Logs `[mp] test done: t=N` at t=N. For a run with no script; with a scripted test it replaces the test's own marker (to watch it for longer). | debug.cpp |
| `MP_DEBUG_SPLIT=N` | Starts in split mode N: 0 off, 1 30 fps, 2 60 fps, 3 Auto. Without it: 60 fps. | boot.cpp |
| `MP_DEBUG_BOSS_X=x`, `_Y=y`, `_Z=z` | Puts player 1 at that spot, player 2 beside, at t=900 or later, once player 1 stands, nothing is parked and no cutscene runs. Wii Remote 1's A is pressed through cutscenes (boss talk). | debug.cpp |
| `MP_DEBUG_BOSS_FRAME=N` | The first frame for that. Default 900. | debug.cpp |
| `MP_DEBUG_BOSS2_X/Y/Z`, `MP_DEBUG_BOSS3_X/Y/Z` | A second and a third spot, each 120 frames after the one before. | debug.cpp |
| `MP_DEBUG_BOSS_P2_X/Y/Z` | After the last spot: player 2 alone at this spot, again every 10 seconds (in the way of the boss's attacks). | debug.cpp |
| ... the boss spots' end | With no other scripted test: `test done: boss` once both players have been in play for 1200 frames in a row (no cutscene, player 2 not parked) after the last spot. | debug.cpp |
| `MP_DEBUG_BOSS_ACTOR=VTABLE` | With `MP_DEBUG_BOSS_X`: the actor with that vtable nearest player 1 at the first spot is the boss. Logs `boss nrv N (x y z) dead D \| p1 A away life L \| p2 B away life M parked P` at each change of its nerve (the first 150) and once a second. Vtables: [test-recipes.md](test-recipes.md), notes, "Bosses". | debug.cpp |
| `MP_DEBUG_BOSS_COCOON` | Tarantox (with `MP_DEBUG_BOSS_ACTOR=0x8055D624`): three seconds after the gate cutscene his cocoon breaks, as a sling pod shot breaks it. | debug.cpp |
| `MP_DEBUG_BOSS_POUND` | Major Burrows (with `MP_DEBUG_BOSS_ACTOR=0x805566A8`): every five seconds player 2 is put 500 above the boss and ground-pounds (Nunchuk Z); logs `player 2's ground pound lands`. | debug.cpp |
| `MP_DEBUG_CAMERA` | Logs player 2's chase camera once a second. | debug.cpp |
| `MP_DEBUG_SCREEN` | Logs where both players show on screen through each camera, and the way back from the screen to the world. | debug.cpp |
| `MP_DEBUG_MEMORY` | Logs each scene's free heap and file requests when it is set up and when it ends. | debug_memory.cpp |
| `MP_DEBUG_CIOS_MEM2` | Gives the game the smaller MEM2 a Wii has under USB Loader GX. Untested. | debug_memory.cpp |
| `MP_DEBUG_WATER_LOG` | Logs the first 16 screen-mapped texture matrices changed for a split half. | split.cpp |

### Scripted tests (one per build)
`t` is `MpState::debug.stageFrames`: frames since player 2 exists in the stage.

| Option | What it does | Where |
|---|---|---|
| `MP_DEBUG_FEATURES` | The regression test (below): player 2 walks off, teleports back (button 1), is hurt, healed by a coin, dies and respawns; then player 1 dies and respawns. t=1100 to 1550. | debug.cpp |
| `MP_DEBUG_INPUT` | Wii Remote 2: stick up t=1000-1060, A at t=1080 (until 2026-12-06: stick t=900-1020, mostly before player 2 joined). Player 2 should walk, then jump; player 1 should stay put. | debug.cpp |
| `MP_DEBUG_PAUSE` | Opens the pause menu at t=1300, then the settings page, and changes settings. | debug.cpp |
| `MP_DEBUG_WARP` (with `-D MP_WARP`) | Pause menu, settings page, the Warp row's next destination (Good Egg 1), button 1. | debug.cpp |
| `MP_DEBUG_TURN` | Wii Remote 2's D-pad turns player 2's camera half a circle from t=1100, to look where player 1's camera does not (clipping). | debug.cpp |
| `MP_DEBUG_APART` | t=1100: player 2 is put at the launch star farthest from player 1 (clipping far from player 1's camera). Not in `debug.cpp`'s header list. | debug.cpp |
| `MP_DEBUG_COLLIDE` | t=1100: player 2 is put inside player 1. t=1200: 140 units behind, then walks into them (t=1320-1360). | debug.cpp |
| `MP_DEBUG_PIT` | t=1100: both players high in the air; player 1 killed at t=1105, player 2 at t=1110. | debug.cpp |
| `MP_DEBUG_POWERUP` | Player 2 is put on the stage's first Bee Mushroom; if it is still caged at t=1800, player 2 is given it as the item would. t=2000-2150: Wii Remote 2's A is held (Bee flight). | debug.cpp |
| `MP_DEBUG_TRAVEL` | Old. Player 1 on a launch star, Wii Remote 1 shaken. The star never fires: the shake is written before the game reads the remotes. Use `MP_DEBUG_BINDS` with `MP_DEBUG_BINDS_WHO=1`. | debug.cpp |
| `MP_DEBUG_BINDS=VTABLE` | A player is put on the nearest object with that vtable (launch star, pipe, pole, swing...) and shakes; A at t=1500. | debug_binds.cpp |
| ... `MP_DEBUG_BINDS_X/Y/Z` | The spot to look near. Default: nearest player 1. | |
| ... `MP_DEBUG_BINDS_UP=h` | Held h units above the object. Default 0. | |
| ... `MP_DEBUG_BINDS_WHO=1` | Player 1 instead of player 2. | |
| ... `MP_DEBUG_BINDS_WALK=d` | Put d units beside it, then stick held towards it and A every 45 frames (poles and vines only take a player moving at them). No shaking. | |
| ... `MP_DEBUG_BINDS_BESIDE=d` | Held d units beside it, shaking (Bomb Boos: a spin catches a near one). | |
| ... `MP_DEBUG_BINDS_POINT` | With `BESIDE` (pull stars): no shaking; that player's pointer on the target, where it shows in their half through their camera, from t=1210, their A held from t=1240. Player 2 by default (Wii Remote 2's pointer), `WHO=1` player 1. Before that (t=1160-1199) `depth` lines check each pointer's depth on player 1; from t=1210 `point` lines. | |
| ... `MP_DEBUG_BINDS_WHO=3` | With `POINT`: both players at once, player 1 held on the other side of the pull star. | |
| ... `MP_DEBUG_BINDS_FRAME=T` | Every time of the test is T-1150 later (a target that only shows up in a boss fight). | |
| ... `MP_DEBUG_BINDS_NERVE=ADDRESS` | With `BESIDE`: from that time a live target is looked for every frame until there is one; the holding and shaking stop once the target has that nerve, and `bind: target caught` is logged (a caught Bomb Boo follows the player's hand). | |
| ... `MP_DEBUG_BINDS_NEAR=d` | Only a target within d units of the spot counts. | |
| ... its end | `test done: binds` at t=2001 (at t=1200 when there is no target). | |
| `MP_DEBUG_POINTER` | Wii Remote 1's pointer is held on player 2 in their half (t=1200-1499), then on player 1 (t=1500-1799). | debug_pointer.cpp |
| `MP_DEBUG_TALK` | Player 2 is put beside the nearest character and presses A. `MP_DEBUG_TALK_WHO=1`: player 1. | debug_talk.cpp |
| `MP_DEBUG_AIMING=VTABLE` | Player 2 beside the nearest enemy with that vtable and player 1 far (t=1200), then the other way round (t=1800). | debug_aiming.cpp |
| ... `MP_DEBUG_AIMING_NEAR=d`, `MP_DEBUG_AIMING_FAR=d` | The distances. Near: default 450. Far: default where the player stands. | |
| `MP_DEBUG_HAZARD` | From t=1000, each kind of long hazard in the stage gets a 12-second turn with a player held in its path. Logs `[mp] hazard RESULT <kind>: held pN touched F frames, hit H`. | debug_hazards.cpp |
| ... `MP_DEBUG_HAZARD_WHO=1` | Player 1 is the one held. Default: player 2. | |
| ... `MP_DEBUG_HAZARD_ONLY=kind` | One kind only (`enum HazardKind` in `debug_hazards.cpp`). | |
| ... `MP_DEBUG_HAZARD_SHOCK` | Bowser's shock waves instead (KoopaBattleVs1Galaxy, with `MP_DEBUG_BOSS_X/Y/Z`). | |
| `MP_DEBUG_AREAS=1..7` | 1 death floor, 2 switch area, 3 black hole, 4 flip panel and collapsing tile, 5 invisible wall, 6 fire bar, 7 air meter. Stage per test: header of `debug_areas.cpp`. `MP_DEBUG_AREAS_BOTH` (with 7): player 1 goes under water too. | debug_areas.cpp |
| `MP_DEBUG_STORY=1` | A cutscene from t=1200 to t=1320: player 2 sits out and joins after. | debug.cpp |
| `MP_DEBUG_STORY=2` | A conversation from t=1200 to t=1390 while Wii Remote 2's stick is pushed: player 2 listens, then jumps at t=1420. | debug.cpp |
| `MP_DEBUG_STORY=3` | The stage's first Power Star appears (t=1200) and player 2 is put on it from t=1300. `MP_DEBUG_STORY_STAR_HERE`: the star is put above player 1. `MP_DEBUG_STORY_WHO=1`: player 1 takes it. | debug.cpp |
| `MP_DEBUG_AUTO` | Three frames count as slow, t=1300 to 1302. For the Auto split mode: use with `MP_DEBUG_SPLIT=3`. | split.cpp |
| `MP_DEBUG_WATER_LOOK=N` | From t=T (`MP_DEBUG_WATER_FRAME=T`, default 420): Wii Remote 2's D-pad right for N frames, Wii Remote 1's D-pad right twice. Both cameras turn to water beside the players. Negative N: left. | debug.cpp |

### A/B switches (build without one fix, to show the bug)
| Option | Leaves out | Where |
|---|---|---|
| `MP_DEBUG_AIMING_OFF` | aiming.cpp's choke point (enemies see player 1 only) | aiming.cpp |
| `MP_DEBUG_WATER_OFF` | the per-half mapping of screen-mapped texture matrices, indirect particles and second-pass mirrors | split.cpp |
| `MP_DEBUG_WATER_OLD` | player 2's own underwater tint and "camera under water" answer (the game's, from player 1's camera) | splitfx.cpp |
| `MP_DEBUG_BAND_OFF` | the edge strip across the split line (the blue band is back) | splitfx.cpp |

### Not debug options
| Option | What it does |
|---|---|
| `MP_WARP` | Test build for the user's own session: a Warp row in the pause menu's Multiplayer page, and button 1 teleports to the partner. See "Testing in the user's session". |
| `MP_PROFILE` | Frame times in the pause menu, for a real Wii (`src/profile.cpp`). The only option `wbfs` accepts. |

## Timeline of a debug test run
- The game boots (debug builds skip the Wii strap screen) and shows the title. 60 frames after the title's stage is set up, once the title scene runs, the debug build jumps to `MP_DEBUG_STAGE`.
- The test Dolphin runs unthrottled with fast disc reads (`SPEED=1 sh scripts/dolphin-test.sh run N` for real speed): about 45 game frames a second with frame dumps on, about three times as fast without. `t=0` is about dumped frame 175: frame ≈ t + 175. (About 400 before 2026-12-06, when the stage delay was 300; about 2150 before the strap screen was skipped.) Frame numbers written before 2026-12-06 are about 225 too high for new runs.
- Player 2 is created during stage setup, flies in with player 1, and joins about 980 stage frames later in Good Egg (other stages differ: about 840 in Bowser's Star Reactor, about 70 in the Comet Observatory).
- `t=` in the log is `MpState::debug.stageFrames`, which counts from when player 2 exists. Scripted tests act at fixed `t` values (FEATURES: 1100 to 1550) and log `test done` at a fixed `t` or when their last step is over (FEATURES: t=1700).
- With `UNTIL='test done'` a run lasts as long as its test: the regression took 22 s with `FRAMES=0` and 64 s with frames, with other test runs going at the same time. Several runs at once are slower each.

## Log lines (`build/dolphin-user/Logs/dolphin.log`, OSReport lines start with `[mp]`)
- `[mp] multiplayer mod loaded`: the mod is running (first frame).
- `[mp] debug: loading EggStarGalaxy scenario 1`: the debug stage jump.
- `[mp] player 2 0x8114d098 created next to player 1 0x810d11fc in EggStarGalaxy`: a stage started (it appears again after a stage restart).
- `[mp] player 2 flies in with player 1` then `[mp] player 2 joins`: the intro worked.
- `[mp] t=1300 p1 (x y z) life 3 | p2 (x y z) life 2 pending 0 0 lives 4/4` (FEATURES, every 20 frames):
  - positions in game units, `life` is health;
  - `pending` is the respawn-pending flags (player 1, player 2);
  - `lives A/B` is the game's (player 1's) lives and player 2's lives.
- `[mp] t=1301 p2 life 2 hidden 0 parked 0 free 1 | split 1 (x y z), 49 from p1`: a snapshot of player 2's state (health, hidden, parked, free to act), the split screen state, position and distance from player 1. This line was added by the integration work. It is logged when health, hidden, parked, free or split changes.
- `[mp] player 2 down: respawning at partner` / `[mp] player 1 down: ...`: the respawn caught a death.
- `[mp] player 2 down with no lives left: out for this stage`: player 2 sits out the rest of the stage.
- `[mp] player 2 sits out the cutscene` (or `the star get`, `the miss`): player 2 is parked for it.
- `[mp] player 2 missed the landing spot: put above player 1`: just after the fly-in, player 2 was in the air more than 250 units below a player 1 who stands (flyin.cpp).
- `[mp] test done: <name>` (debug builds): the scripted test is over; `test done: t=N` with `-D MP_DEBUG_END=N`. `UNTIL='test done'` stops the run there.
- `[mp] player N celebrates the star too`: the other player joins a Power Star's star-get.
- `[mp] player 2 talks`: a conversation started as player 2's.
- `[mp] player N lets go`: a parked or respawning player dropped what they held.
- `[mp] t=... cutscene starts: type N ...` / `cutscene ends: ...`: every cutscene (type 1 stops the scene, 2 moves player 1, 3 is a conversation).
- `[mp] split: slow frames, 30 fps for a while` / `[mp] split: back to 60 fps`: the Auto split mode switching.
- `[mp] cpu per frame: logic 6140 us, 3D drawing 1440 us (split 1, every frame 1)`: CPU time on Dolphin's emulated clock. A real Wii is slower, and the GPU time is not included.
- `[mp] t=... p1 nrv ... | p2 nrv ...` and `helpers chose player 2 N times`: diagnostics. Most checks can ignore them.
- **Errors:** `grep -ciE "invalid (read|write)|exception|panic"` on the whole log must give 0. A crash shows up as `Invalid read from 0x...` from Dolphin's memory checks.

## The regression test and how to judge it
Build: `-D MP_DEBUG -D MP_DEBUG_STAGE=EggStarGalaxy -D MP_DEBUG_FEATURES`, then `UNTIL='test done' FRAMES=0 sh scripts/dolphin-test.sh run 100`. The run stops at `test done: features` (t=1700); the last output line must say `stopped: a log line matched`. Real logs of both outcomes (made with `run 110`, before the test Dolphin ran unthrottled and before the `test done` line; the other `[mp]` lines are the same):
- `docs/log-samples/features-pass.log`
- `docs/log-samples/features-fail.log`, the same test with "Respawn: At partner" off (`-D MP_DEBUG_RESPAWN=0`, a knob that exists only in the sandbox build that made this sample).

A pass has all of these, in order:
1. `player 2 ... created`, `player 2 flies in with player 1`, `player 2 joins`.
2. After `debug: player 2 presses 1` (t=1220), player 2's position is back within about 80 units of player 1 by t=1240 (the players are solid to each other since 2026-12-05 and stay 80 apart; the sample logs predate that and show 49).
3. After `debug: player 2 hurt`, p2 `life 2`; after `debug: coin`, p2 `life 3`.
4. `player 2 down: respawning at partner` (logged just before `debug: player 2 killed`), then `pending 0 1` and `lives 4/3`. By t=1420 player 2 is straight above player 1.
5. `player 1 down: respawning at partner`, then `lives 3/3`.
6. No second `player 2 ... created` line (the stage did not restart), the error count is 0, and the log ends with `test done: features` (a run that stopped on its time limit did not get there).

The failing sample, in the order it happened:
1. `debug: player 2 killed` with no `respawning at partner` line before it, and `pending 0 0`.
2. Player 2's position drifts away during its death animation, and the game's lives drop (`lives 3/4`).
3. `player 2 sits out the miss` appears.
4. A second `player 2 ... created` line: the stage restarted.
5. Its error count is still 0, so a run can fail without any error line. Judge by the expected lines.

## Galaxy sweep
`[END=N] sh scripts/sweep.sh [SECONDS] GALAXY...` makes a debug build per galaxy (jumping there from the title, with `-D MP_DEBUG_END=${END:-2400}`), runs it with `UNTIL='test done'` and frames, and stops it at t=2400 (about 1400 frames after player 2 joins) or after SECONDS (default 150) when the stage does not get that far. It writes to `build/sweep/GALAXY/`: `build.txt`, `run.txt` (the test script's output, with its `stopped:` line), `mp.txt` (the `[mp]` lines without the diagnostics), `errors.txt`, `sheet.png` (a contact sheet from dumped frame 1680 on, about t=1500). It prints one line per galaxy: error count, `player 2 joins` count, frame count, why it stopped. Results so far: [checklist.md](checklist.md).

The sweep builds into `build/smg1` and uses `build/dolphin-user`: one sweep or test run at a time per folder.

## Testing in the user's session
- `python scripts/build.py -D MP_WARP` adds a **Warp** row to the pause menu's Multiplayer page (test builds only): left/right picks a galaxy and scenario, button 1 goes there; both players can spin.
- The user's test session boots `play/testplay-disc` (its own `sys/` with the test `main.dol`; `files` is a junction to `build/smg1/files`) with the profile `play/dolphin-testplay` (a copy of the play profile and its save), so test builds and warps never touch the real save, the WBFS or `build/smg1`.
- The user's play profile is `play/dolphin-play`.
- While it runs: no harness runs. Builds are fine (`build/smg1` is not the session's disc), and `--check DIR` builds compile into DIR only.

## Parallel agents and sandboxes
Rules for agents and the merge steps: `CLAUDE.md`, "Parallel agents".

- Each parallel agent gets a sandbox: `sh scripts/sandbox.sh NAME` makes `agents/NAME/` with its own copy of `src/`, `include/` and `scripts/`, its own build, test disc and Dolphin profile.
- Petari, the tools and the game's files are shared read-only through junctions. Remove a sandbox with `sh scripts/sandbox.sh remove NAME`, never `rm -rf`.
- The sandbox gets a copy of `PLAN.md` as `PLAN.main.md`. It has no `docs/`: read the docs in the main folder.
- The main session merges an agent's changes and re-tests in the main folder.
- `sh scripts/agent-watch.sh MINUTES NAME...` prints a line when a sandbox shows no file activity.
- A sandbox also serves the main session as a second test runner: `sh scripts/sandbox.sh NAME`, copy `src/` and `include/` into it, build and run there. The main folder stays free for editing and `--check` builds.

## Hard rules
- Before every test run, list `Dolphin.exe` processes. If one is running whose command line does not contain `dolphin-user`, the user is playing: do not run tests; wait.
- Never rebuild or overwrite `out/wbfs/...RMGEMP.wbfs` while Dolphin has it open, or while the user may be copying it to the Wii. The user's test session uses `play/testplay-disc` and `play/dolphin-testplay`: don't touch them.
- The test window opens on the biggest display (the user's 4K monitor, not the 1080p one). Dolphin's Qt interface ignores `RenderWindowXPos/YPos`: `scripts/window.py` writes the place into the profile's `Qt.ini` before each run, and `dolphin-test.sh` calls it. Never use computer-use or touch the user's windows.
- `dolphin-test.sh run` first stops any Dolphin left over on the same profile, then stops its own at the end. Don't pipe its output into `head` or background it inside a tool call that ends first: a script killed early leaves Dolphin open.
- Sandboxes contain junctions to shared folders: remove them only with `sh scripts/sandbox.sh remove NAME`, never with `rm -rf`.
- Code conventions:
  - include `kamek.h` and `mp.hpp` first;
  - no mutable globals or statics (all state in `MpState`);
  - at most one hook per source line;
  - the release build must stay under 0x10000 bytes (the build prints the size); debug builds have 0x14000.
- Mario's "up" is `getAirGravityVec()`, not `getGravityVec()`, which follows the floor's slope.
- Commit only when the user asks.
