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
| The round: every scripted test of a list, one build and one run each | `sh tests/round.sh [LIST [NAMES]]` (default list `tests/round.txt`, 250 tests on 2026-12-23; the boss fights: `tests/fights.txt`, 23, and `tests/fights-p1.txt`, 21; `tests/pointers-wii.txt`: the twelve pointer tests of the round, for a Wii-like run of them alone; a line that starts with `#` is a comment; NAMES is a `grep -E` pattern on test names; logs in `build/round/`), then `sh tests/judge.sh` (PASS, FAIL or NONE per test) |
| Is a Dolphin of the user's running? | `sh scripts/dolphin-test.sh busy` (lists them; exit status 1 when there is one). `run` refuses by itself then |
| Name the code at addresses from a crash screen or a log | `python -I scripts/where.py [--map DIR/mod.map] ADDRESS...` (every build writes `mod.map`, the mod's functions with their addresses, beside its `main.dol`; the game's own come from Petari's symbol list) |
| Parallel agent workspace | `sh scripts/sandbox.sh NAME`, `... diff NAME`, `... remove NAME` |
| Where an object is placed, per galaxy and scenario | `python -I scripts/stageobjects.py NAME [NAME...] [--galaxy GALAXY] [--scenario N]` |
| Where a model's collision has a floor of a kind (a honey wall), or what is at a spot | `python -I scripts/collision.py MODEL [--wall Fur] [--at X Y Z]`, `--find --wall Fur` for every model |
| The camera areas of a galaxy, with each one's camera (kind, angles, the direction it looks) | `python -I scripts/camareas.py` (`--help` for its options; `--count`: how many areas use each kind of camera) |
| Check every hook against the untouched game file | `python -I scripts/check_hooks.py [--all]` (each `kmCall` site must be a `bl`, each `kmBranch` a function start, each `kmWritePointer` slot must hold a function start; `--all` adds the debug sources). Run it after adding hooks. With `--all` it ends `416 hooks, 17 flagged` (2026-12-23). The seventeen are known to be safe: three `bctrl` sites (aiming.cpp, hazards.cpp, interaction.cpp), cannon.cpp's five `li r3,0` sites, split.cpp's `lwz` in `ImageEffectDirector::movement` (reasons: `docs/wii-audit.md`), starbits.cpp's `li r3, 0` in `FullnessMeter::control` (0x803571C0, like the cannon's), one debug-only branch in `debug_bosses.cpp`, and six `kmBranch` hooks of camera.cpp on a function's last instruction, a plain `b` to another function (a `kmCall` there would lose the return address) |
| Wii image (only when the user asks, and no Dolphin has it open) | `python scripts/build.py wbfs` |

Every build copies `build/main.dol` into `build/smg1/sys/main.dol`: the extracted game always holds the last build, and a test run boots it. After a test run that is a debug build. `wbfs` compiles first and refuses `-D` options (except `MP_PROFILE`), so a Wii image is always a release build.

Every build (`--check` too) first checks the SHA-1 of `build/main.orig.dol` (`check_orig_dol` in `scripts/build.py`): it must be the USA revision 0 DOL (`9a71008ae1ee9010e267fa67d1f0b0d4f0e895dd`, Petari's `config/RMGE01/config.yml`), the one every hook address is for. Another revision or region, or an already patched DOL, stops the build.

The release starts in split mode Auto (since 2026-12-06; it was 60 fps). Debug builds too, unless `-D MP_DEBUG_SPLIT=N`. In Dolphin, Auto stays at 60 fps (no slow frames), so most tests see no change; a test that sets or reads the split mode itself (the pause test) passes `-D MP_DEBUG_SPLIT=2`.

## The test Dolphin
`scripts/dolphin-test.sh run SECONDS` boots `build/smg1` in a Dolphin of its own:
- Own profile, `build/dolphin-user` (`sh scripts/dolphin-test.sh setup` makes it; `run` makes it when missing). The user's Dolphin settings and saves are not touched.
- Idle CPU priority.
- Unthrottled, with fast disc reads: the game's frames come out the same, sooner. `SPEED=1 sh scripts/dolphin-test.sh run N` for real speed.
- The window (832x456) opens on the biggest display: `scripts/window.py` writes its place into the profile's `Qt.ini` before each run.
- Frames are dumped as PNG files unless `FRAMES=0`. `FRAMES=0` is about three times faster with the same log: use frames only when a pass is judged from pictures. The regression test takes about 12 s with `FRAMES=0` alone (22 s with other test runs going, 64 s with frames).
- `EXTRA_C='Section.Key=Value ...'`: more Dolphin settings for this run only, each passed as `-C Section.Key=Value`. For stricter emulation (the real-Wii audit used `Dolphin.Core.MMU=True`, `CPUThread=False`, `SyncGPU`, an accurate CPU cache, EFB and XFB copies to RAM without deferred copies, safe texture cache) or the TV's shape (`SYSCONF.IPL.AR=0` for 4:3, `=1` for 16:9).
- `UNTIL='regex'`: the run stops when a log line matches (`grep -E`, looked for once a second). Dolphin then runs `SETTLE` more seconds (default 1), so the frames up to the match are dumped. SECONDS is only the upper limit.
- Every scripted test logs `[mp] test done: <name>` when its last step and its last log window are over. `-D MP_DEBUG_END=N` logs `[mp] test done: t=N` instead (for a run with no script, or to watch a test for longer). So `UNTIL='test done'` fits every run.
- The last output line says why the run stopped: `stopped: a log line matched '...' after N s (limit M s)` is the normal end; `stopped: time limit, M s: no log line matched '...'` means the test did not get there (run it longer, or read the log: it may be stuck); `stopped: Dolphin was gone after N s` is a crash or a window closed by hand.
- Output: `build/dolphin-user/Logs/dolphin.log` and `build/dolphin-user/Dump/Frames/`. Both are deleted at the start of the next run.
- It first stops any Dolphin left over on the same profile, and stops its own at the end.

## Build options (`-D NAME` or `-D NAME=VALUE`)

`-D MP_DEBUG` turns the debug code on (`src/debug*.cpp`) and gives the build the larger code room (96 KB). Every debug build:
- skips the Wii strap screen at boot;
- logs both players' positions once a second, each cutscene's start and end, and player 2's state when it changes;
- gives both players the spin (it is story-locked, and debug runs start with no save);
- logs `draw buffer group T overflows: N models, room for M (model)` when a draw buffer group gets more models than the scene made room for (`debug_memory.cpp`, since 2026-12-21; the game writes past the group's array unchecked). No test of the round logs one;
- logs `[mp] test done: <name>` when its scripted test is over (names: `src/debug*.cpp`, or the Until column in [test-recipes.md](test-recipes.md)).

One scripted test per build. The options in "Goes with any test" can be added to it.

The header of `src/debug/debug.cpp` lists most options, and each `src/debug/debug_*.cpp` describes its own test frame by frame: those headers are the full list. The tables below were checked against `src/` at commit 9baa14f (plus `MP_DEBUG_STARBITS_FEED` of f3c50dc, 2026-12-06 evening) and have the options added since in their own tables; some options of 2026-12-12 and 2026-12-18 (the races of `debug_race.cpp`, the rides to their goals of `debug_rides.cpp`) are only in the headers. Not in `debug.cpp`'s header: `MP_DEBUG_APART`, `MP_DEBUG_AUTO`, `MP_DEBUG_GAPS` (in `debug_gaps.cpp`'s), `MP_DEBUG_STARBITS` (in `debug_starbits.cpp`'s), `MP_DEBUG_GLOW_OFF`, `MP_DEBUG_BAND_OFF`, `MP_DEBUG_NO_PLAYER2` and `MP_DEBUG_CIOS_MEM2` (in `debug_memory.cpp`'s).

### Goes with any test
| Option | What it does | Where |
|---|---|---|
| `MP_DEBUG_STAGE=Name` | Loads that galaxy straight from the title screen. No save needed. | debug.cpp |
| `MP_DEBUG_SCENARIO=N` | The scenario (star) to load. Default 1. | debug.cpp |
| `MP_DEBUG_STAGE_DELAY=N` | Frames to wait after the title screen's stage is set up. Default 60 (300 until 2026-12-06). The stage is asked for only once the title scene runs with no scene change under way (from about 37 frames), so 60 is no longer dropped. | debug.cpp |
| `MP_DEBUG_END=N` | Logs `[mp] test done: t=N` at t=N. For a run with no script; with a scripted test it replaces the test's own marker (to watch it for longer). | debug.cpp |
| `MP_DEBUG_SPLIT=N` | Starts in split mode N: 0 off, 1 30 fps, 2 60 fps, 3 Auto. Without it: Auto, as the release (60 fps until 2026-12-06). | boot.cpp |
| `MP_DEBUG_BOSS_X=x`, `_Y=y`, `_Z=z` | Puts player 1 at that spot, player 2 beside, at t=900 or later, once player 1 stands, nothing is parked and no cutscene runs. Wii Remote 1's A is pressed through cutscenes (boss talk). | debug.cpp |
| `MP_DEBUG_BOSS_FRAME=N` | The first frame for that. Default 900. | debug.cpp |
| `MP_DEBUG_BOSS2_X/Y/Z`, `MP_DEBUG_BOSS3_X/Y/Z` | A second and a third spot, each 120 frames after the one before. | debug.cpp |
| `MP_DEBUG_BOSS_P2_X/Y/Z` | After the last spot: player 2 alone at this spot, again every 10 seconds (in the way of the boss's attacks). | debug.cpp |
| ... the boss spots' end | With no other scripted test: `test done: boss` once both players have been in play for 1200 frames in a row (no cutscene, player 2 not parked) after the last spot. | debug.cpp |
| `MP_DEBUG_BOSS_ACTOR=VTABLE` | With `MP_DEBUG_BOSS_X`: the actor with that vtable nearest player 1 at the first spot is the boss. Logs `boss nrv N (x y z) dead D \| p1 A away life L \| p2 B away life M parked P` at each change of its nerve (the first 150) and once a second. Vtables: [test-recipes.md](test-recipes.md), notes, "Bosses". | debug.cpp |
| `MP_DEBUG_BOSS_COCOON` | Tarantox (with `MP_DEBUG_BOSS_ACTOR=0x8055D624`): three seconds after the gate cutscene his cocoon breaks, as a sling pod shot breaks it. | debug.cpp |
| `MP_DEBUG_BOSS_POUND` | Major Burrows (with `MP_DEBUG_BOSS_ACTOR=0x805566A8`): every five seconds player 2 is put 500 above the boss and ground-pounds (Nunchuk Z); logs `player 2's ground pound lands`. | debug.cpp |
| `MP_DEBUG_CAMERA` | Logs player 2's camera once a second. | debug.cpp |
| `MP_DEBUG_SCREEN` | Logs where both players show on screen through each camera, and the way back from the screen to the world. | debug.cpp |
| `MP_DEBUG_MEMORY` | Logs each scene's free heap, objects (`objects: N of 4864`: the game's list of them, which does not check) and file requests when it is set up, at the test's end and when it ends; what player 2 costs (`memory: player 2 costs ... KB MEM1, ... KB MEM2`), each of player 2's HUD parts and the second pull star beam. | debug_memory.cpp, player2.cpp, hud.cpp, lives.cpp, binds.cpp |
| `MP_DEBUG_NO_PLAYER2` | No player 2 and no other character's power-up archives: the game's own memory use, to compare with `MP_DEBUG_MEMORY`. | player2.cpp, powerups.cpp |
| `MP_DEBUG_CIOS_MEM2` | A stress test only: MEM2's arena ends 2 MB lower, at 0x933E0000 (the layout of IOS 4 to 22). Not what a Wii running the game from USB Loader GX has: its IOS (the d2x bases 56 to 58, the disc's IOS33) ends MEM2 where Dolphin does. Even the unmodded game runs out of memory with it in Good Egg. | debug_memory.cpp |
| `MP_DEBUG_LUIGI_SAVE` | The save is Luigi's (`MR::isPlayerLuigi` answers yes): player 1 plays Luigi, player 2 Mario. | debug.cpp |
| `MP_DEBUG_NO_TUTORIAL` | The Star Ball and manta ray tutorials count as seen (debug runs have no save): the ball waits to be ridden, the ray starts at once. | debug.cpp |
| `MP_DEBUG_RIDES` | In a Star Ball stage: each player is put on their own ball; each Wii Remote tilted in turn; both killed in turn (each respawns with their ball); Wii Remote 2 drops out (with `-D MP_DEBUG_PAD2_GONE=2100`); both balls get the goal's message. In a manta ray stage: player 1 rides, the race starts, player 2 comes back on their own ray; A held, Wii Remote 2 rolled; the drop-out (`-D MP_DEBUG_PAD2_GONE=1850`); player 2 killed (the miss, the restart). Lines `rides t=...` and `rays t=...`. With `-D MP_DEBUG_NO_TUTORIAL`. | debug_rides.cpp |
| `MP_DEBUG_TOGETHER` | The setting "When close: One screen" is on from boot. t=1100 player 2 beside player 1; t=1300-1309 Wii Remote 2's D-pad left; t=2100 player 2 1600 above player 1. Lines `together t=N: split S one screen T, D apart` on every change. | debug_together.cpp |
| `MP_DEBUG_ROWS_FORM=VTABLE` [`_ITEM=n`, `_X/_Y/_Z`, `_UP`, `_WHO`, `_OTHER=n`] | A player in a form (the item's number; `_OTHER`: the partner's) is put on the object with that vtable (a Bee flower, a leaking pipe) twice; lines with the object's nerve and the player's height, ground and form. `MP_DEBUG_ROWS_WATCH=VTABLE` [`_NEAR=d`] goes with any test: every second, each actor of that class near player 2 (place, dead, clipped, hidden, nerve). `MP_DEBUG_ROWS_LIVES`: the lives on every change. | debug_rows.cpp |
| `MP_DEBUG_SHAKE` | A strong camera shake asked for as player 2 (t=1200), as player 1 (t=1300), by nobody (t=1400); lines `shake t=N: half 1 A, half 2 B` give each half's projection offset. With `-D MP_DEBUG_SPLIT=2`. | debug_camera.cpp |

### Scripted tests (one per build)
`t` is `MpState::debug.stageFrames`: frames since player 2 exists in the stage.

| Option | What it does | Where |
|---|---|---|
| `MP_DEBUG_FEATURES` | The regression test (below): player 2 walks off, teleports back (button 1), is hurt, healed by a coin, dies and respawns; then player 1 dies and respawns. t=1100 to 1550. | debug.cpp |
| `MP_DEBUG_INPUT` | Wii Remote 2: stick up t=1000-1060, A at t=1080 (until 2026-12-06: stick t=900-1020, mostly before player 2 joined). Player 2 should walk, then jump; player 1 should stay put. | debug.cpp |
| `MP_DEBUG_PAUSE` | Opens the pause menu at t=1300, then the settings page, and changes settings. Its recipe needs `-D MP_DEBUG_SPLIT=2` (a 60 fps start). | debug.cpp |
| `MP_DEBUG_METER1` | Player 2's life meter after a come-back with one life left (`hud.cpp`): health 1 at t=1100, "Player 2: Off" from t=1110 to 1169, a Life Mushroom's catch at t=1400; `meter t=N: ... one-hit meter 0` lines every 30 frames | debug.cpp |
| `MP_DEBUG_SETTINGS=1\|2\|3` | The settings kept with the save file (`settings.cpp`). 1: Wii Remote 2 pauses, opens the settings page and turns the split off, Wii Remote 1 sets "One screen" (`stored, flags 0x..` at each change); at t=2000 the file's flag byte goes through the game's writer and reader into the stage-start copy (cleared first), the settings are put back to the defaults and read as a load reads them. 2: the same, then file 1 is written to the console's memory at t=2100 (the test profile gets a `GameData.bin`). 3: a later start: file 1 loaded at t=300 as the file select loads it, its settings logged. After 2 and 3 remove the profile's save ([test-recipes.md](test-recipes.md)) | debug.cpp, settings.cpp |
| `MP_DEBUG_GAPS` | Checks from the co-op gaps review, in a speed-run comet (`MP_DEBUG_SCENARIO=4`): who may spin (t=5, 6, 11), Wii Remote 2's + opens (t=1100) and closes (t=1160) the pause menu, then Wii Remote 1's (t=1200, t=1250), both players Fire (t=1290: power-up music), 30 star bits and Wii Remote 2's pointer with B (t=1300-1560), the comet timer set to 2 seconds left (t=1580): one miss. `test done: gaps` at t=2000. | debug_gaps.cpp |
| `MP_DEBUG_HUD` | Wii Remote 1's stick held t=1300-1340: the shared counters hide and show again (frames: each half has its own). | debug.cpp |
| `MP_DEBUG_WII_HOME` | Wii Remote 1's HOME at t=1200 and t=1500: the HOME menu opens over the split (with `MP_DEBUG_SPLIT=1` both halves must show the whole menu). The second press does not close it. `test done: home` at t=1700. | debug.cpp |
| `MP_DEBUG_STARBITS` | Star bits with each Wii Remote, phases A to F (t=1260-2299): Wii Remote 2 shoots and collects in player 2's half, Wii Remote 1 in player 1's, each pointer in the other's half. Player 2 is put at `MP_DEBUG_STARBITS_X/Y/Z` (default beside the start planet's pipe, about 3200 from player 1). | debug_starbits.cpp |
| ... `MP_DEBUG_STARBITS_FEED` | Instead of the phases: feeding Good Egg 2's Hungry Luma (`MP_DEBUG_SCENARIO=2`) with Wii Remote 2 (`_FEED_WHO=1`: Wii Remote 1, the control). `feed` lines every 20 frames (what the Luma wants, the count, pointed, which remote and half, `p2 feeds`); `test done: feed`. | |
| `MP_DEBUG_WARP` (with `-D MP_WARP`) | Pause menu, settings page, the Warp row's next destination (Good Egg 1), button 1. | debug.cpp |
| `MP_DEBUG_TURN` | Player 2 walks t=1050-1079 (the stage's start camera stays until its player moves), then Wii Remote 2's D-pad left t=1100-1171: turns player 2's camera where the game's turns (not where an area fixes the direction, as at Good Egg's start); Nunchuk 2's C at t=1240 puts it back behind player 2 (`turn t=1240: C pressed`). `test done: turn` at t=1330. | debug.cpp |
| `MP_DEBUG_APART` | t=1100: player 2 is put at the launch star farthest from player 1 (clipping far from player 1's camera). Not in `debug.cpp`'s header list. | debug.cpp |
| `MP_DEBUG_COLLIDE` | t=1100: player 2 is put inside player 1. t=1200: 140 units behind, then walks into them (t=1320-1360). | debug.cpp |
| `MP_DEBUG_PIT` | t=1100: both players high in the air; player 1 killed at t=1105, player 2 at t=1110. `MP_DEBUG_PIT_SAME`: both at t=1105. | debug.cpp |
| ... `MP_DEBUG_PIT_OUT=1\|2` | Both killed at t=1105, player 2 with no lives left. 1: player 2 first (player 1 gets the game's miss, once; the stage starts again and the test ends in that second start). 2: player 1 first (player 1 respawns; player 2 is out). `pit out` lines: pending respawns, lives, player 2 out and parked. | debug.cpp |
| `MP_DEBUG_POWERUP` | Player 2 is put on the stage's first Bee Mushroom; if it is still caged at t=1800, player 2 is given it as the item would. t=2000: player 2 is put 600 up and Wii Remote 2's A is held to t=2149 (Bee flight: the meter runs down). | debug.cpp |
| ... `MP_DEBUG_POWERUP_FIRST` | Player 2's first Bee (the save's "seen" flag left off): the first-time camera and explanation window run; `first bee` lines every 10 frames t=1800-1970 (`camera 2 N away`: the close-up in player 2's half); Wii Remote 1's stick held t=1810-1950; Wii Remote 2's A at t=1930 closes the window. | |
| `MP_DEBUG_POWERUP_ITEM=VTABLE` | Player 2 is held `MP_DEBUG_POWERUP_BESIDE` (default 70) units beside the live item with that vtable nearest `MP_DEBUG_POWERUP_X/Y/Z` (default: player 1) and spins (t=1200-1299: crystal cages break), then is put on it every 10 frames t=1300-1599 until it is gone. `item t=...` lines: both players' mode and life. `test done: powerup item`. Vtables: Boo `0x805999AC`, Fire `0x80599B20`, Ice `0x80599B9C`, Spring `0x80599C18`, Red Star `0x80599AA4`, Rainbow Star `0x8057B614`, Life Mushroom `0x8057B740`. | debug.cpp |
| ... `MP_DEBUG_POWERUP_WHO=1` | Player 1 takes it. | |
| ... `MP_DEBUG_POWERUP_P1_NEAR=d` | Player 1 waits d units above the item. | |
| ... `MP_DEBUG_POWERUP_CLOSE=0` | Wii Remote 1's A through cutscenes from t=1500 (closes a first-time explanation). | |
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
| ... `MP_DEBUG_BINDS_CANNON` | Cannons (vtable `0x805847FC`): no shaking; t=1260-1699 that player's pointer is in the middle of their half, moved by `MP_DEBUG_BINDS_CANNON_X/Y` screen units (default 0); the A press at t=1500 fires. | |
| ... `MP_DEBUG_BINDS_CANNON_CANCEL` | With `CANNON`: "Player 2: Off" t=1400-1429 (player 2 lets go while aiming), then on. | |
| ... `MP_DEBUG_BINDS_SEED` | Vines: t=1060-1099 the player is held 120 beside the target's seed and shakes every 15 frames (a spin grows it); `seed` lines give its nerve. Use with `MP_DEBUG_BINDS_FRAME`. | |
| ... `MP_DEBUG_BINDS_CLIMB` | With `WALK`: while bound, the Wii Remote is shaken every 20 frames (vines and Creepers climb on a shake), until test time 1700. | |
| ... `MP_DEBUG_BINDS_GO` | With `X/Y/Z`: the player is held at the spot from t=1100 until the target is looked for; the target is the live one nearest the spot; `N live near the spot` lines. | |
| ... `MP_DEBUG_BINDS_ESCAPE=T` | Nunchuk Z at t=T; the player put beside the other at T+120 and back at the spot at T+300. | |
| ... `MP_DEBUG_BINDS_BLOW` | Bubbles: once caught, t=1300-1499, the player's A held and their pointer 400 units right of the bubble in their half; `blow` lines. | |
| ... `MP_DEBUG_BINDS_HOLD` | Held objects: no shaking until one shake at t=1400 (picked up by touch, thrown by a shake). | |
| ... its end | `test done: binds` at t=2001 (at t=1200 when there is no target). | |
| `MP_DEBUG_POINTER` | Wii Remote 1's pointer is held on player 2 in their half (t=1200-1499), then on player 1 (t=1500-1799). | debug_pointer.cpp |
| `MP_DEBUG_TALK` | Player 2 is put beside the nearest character and presses A. `MP_DEBUG_TALK_WHO=1`: player 1. | debug_talk.cpp |
| ... `MP_DEBUG_TALK_WHO=3` | Each player at their own character (Beach Bowl's two penguins by default; `MP_DEBUG_TALK_AT1_X/_Y/_Z`, `_AT2_X/_Y/_Z` pick others): the player the director did not pick takes it with A and talks, then the other. | |
| `MP_DEBUG_AIMING=VTABLE` | Player 2 beside the nearest enemy with that vtable and player 1 far (t=1200), then the other way round (t=1800). | debug_aiming.cpp |
| ... `MP_DEBUG_AIMING_NEAR=d`, `MP_DEBUG_AIMING_FAR=d` | The distances. Near: default 450. Far: default where the player stands. | |
| ... `MP_DEBUG_AIMING_FRONT=d` | Bullet Bills, Torpedo Teds: launchers turned on at t=1140; each time a shot comes out, the near player is put NEAR units in front of it, the other d behind. No phases at fixed times; the target is looked for until t=2399. | |
| ... `MP_DEBUG_AIMING_SWAP=T` | With `FRONT`: player 2 is the near one before T (default 1800), player 1 after. | |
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

### Added in session 6 (2026-12-07 and 08)

Each is described in the header comment of its file; the commands that passed are in [test-recipes.md](test-recipes.md), "Added on 2026-12-07 and 08".

| Option | File | What it does |
|---|---|---|
| `MP_DEBUG_PODS` [`_WHO=1`] [`_X/_Y/_Z`] | `debug_pods.cpp` | A player gets into a sling pod, drags it with their pointer and lets go |
| `MP_DEBUG_CAMERA_AREA` [`_X/_Y/_Z`] | `debug_camera.cpp` | Player 2 put into a camera area (default: Good Egg's pirate ship) and out again, the D-pad held in and out, then player 1 put at the same spot: `camera area same: directions D/1000, places N apart` holds player 2's camera against player 1's (1000 and next to 0 where the area leaves no choice) |
| `MP_DEBUG_BINDS_ENDMSG=msg`, `_ENDMSG_T=t` | `debug_binds.cpp` | A ride gets its goal's message (Star Ball 0xB3, manta ray 0xEF) |
| `MP_DEBUG_BINDS_POINT_HIDE=h`, `_STROKE`, `_KILL=t` | `debug_binds.cpp` | Pull star held behind the ground; each pointer stroked across player 2's beam; player 2 killed on the beam |
| `MP_DEBUG_BINDS_CANNON_B`, `_CANNON_LATE=t`, `_CANNON_P1_X/_Y/_Z` | `debug_binds.cpp` | B instead of A; a late shot; player 1 in a second cannon |
| `MP_DEBUG_POWERUP_FLY`, `MP_DEBUG_POWERUP_AT=VTABLE` [`_AT_X/_Y/_Z`] | `debug.cpp` | The Red Star's event counts as passed and the taker flies; the taker is put at a target and shakes (a torch) |
| `MP_DEBUG_AIMING_AHEAD`, `_SCENE_X/_Y/_Z` | `debug_aiming.cpp` | The near player in front of the enemy; the enemy nearest a spot |
| `MP_DEBUG_ENEMIES=VTABLE`, `_ACTS=digits`, `_KEEP`, `_X/_Y/_Z` | `debug_enemies.cpp` | Acts on one enemy, one digit each (list in the file); the log lines end `cam X cam2 Y`: 1 while an event camera runs in player 1's, player 2's camera |
| `MP_DEBUG_AREAS=8` [`_X/_Y/_Z`, `_FIND=code`, `_RANGE`, `_FRAMES`] | `debug_areas.cpp` | A player put at a spot or on the nearest floor with a floor code; both players' state every 10 frames |
| `MP_DEBUG_HAZARD_BOTH` | `debug_hazards.cpp` | Both players held in one hazard |
| `MP_DEBUG_BOSS_FIGHT` and its sub-options | `debug_bosses.cpp` | Scripted attacks on a boss. Do not add `MP_DEBUG_END`: it replaces the `test done` line |
| `MP_DEBUG_MENUS=1..6` | `debug_menus.cpp` | Lives, pause buttons, skipped fly-in, first-person view, purple coins, daredevil comet (test `u-menus6`: each player hurt once, the game's miss both times, the comet's "retry?" answered by the test) |
| `MP_DEBUG_TALK_AT_X/_Y/_Z`, `_CHOOSE=1\|2`, `_BITS=n`, `_END=t`, `_BOTH` | `debug_talk.cpp` | The character nearest a spot; the talker answers a yes/no; star bits given; both players press A on the same frames |
| `MP_DEBUG_STARBITS_FEED_VTABLE=v` | `debug_starbits.cpp` | The feeding test on another Luma class |
| `MP_DEBUG_POINTER_WATCH` | `debug_pointer.cpp` | Logs each cursor's state when it changes |

### Added on 2026-12-21 (session 12)

Each is described in the header comment of its file; the commands that passed are in [test-recipes.md](test-recipes.md), "Added on 2026-12-21".

| Option | File | What it does |
|---|---|---|
| `MP_DEBUG_AREAS_CAMERA` (with `MP_DEBUG_AREAS=7 -D MP_DEBUG_AREAS_BOTH`, Beach Bowl) | `debug_areas.cpp` | Player 2's camera beside player 1 swimming in the pool: `pool camera t=N: p1 swim S p2 swim S2 \| p1 camera back B height H \| p2 camera back B2 height H2` every 30 frames; at the end `pool camera: alike 1` when the two distances and heights agree |
| `MP_DEBUG_STORY_JUMP` (with `MP_DEBUG_STORY=1`) | `debug.cpp` | From the cutscene's end (t=1320) to t=1800 player 1 jumps on the spot each time they have stood 10 frames; `story jump` lines say when player 2 came back, how far apart, and how far player 1 landed from where they stood then. `test done: story 1` at t=1900 |
| `MP_DEBUG_NUNCHUK2` | `debug.cpp` | Nunchuk 2 counts as unplugged t=1100-1159 (too short for a notice) and t=1300-1699 (the game's window from about 90 frames on, for 150), as the game's extension callback marks it; `nunchuk t=N: Nunchuk 2 in\|out, notice count C, warning W (message) \| p2 parked P` on each change. `test done: nunchuk` at t=1900 |
| `MP_DEBUG_RIDES_HOLE_KILL` (with `MP_DEBUG_RIDES=3` or `4`, a Star Ball stage) | `debug_rides.cpp` | The first ball's rider is killed as the goal hole takes the ball: `the hole takes ball B, F frames after the kill`; then that ball, with its rider back on it, is put above the hole again and goes through as the second |
| `MP_DEBUG_STARBITS_FEED_ONE_SCREEN` | `debug_starbits.cpp` | The feeding test with "When close: One screen" on from t=1100 (the players stand 500 apart: one picture). The `feed ... layouts` lines also give the screen now (`split S 60 fps E one screen O`) and whose the guidance's last text request was (`text of player N`) |
| `MP_DEBUG_STARBITS_FEED_P1_AWAY=d` | `debug_starbits.cpp` | (Changed.) Player 2 held 200 from the Luma, player 1 d away. With `_WHO=1` Wii Remote 1 feeds and the meter stays player 1's; with Wii Remote 2 feeding and `_OFF`, the guidance stays player 2's after Wii Remote 2 leaves the screen |
| `MP_DEBUG_RACE_P1_DOWN` (with `MP_DEBUG_RACE=2 -D MP_DEBUG_RACE_GHOST`) | `debug_race.cpp` | Player 1's health is kept at 0 from the runner's first put at the star until they hold it (`race t=N: player 1 at no health`): player 1 sits the star-get out, and Cosmic Mario's lost state must still come |
| `MP_DEBUG_RACE_LOSE` with `MP_DEBUG_RACE_GHOST` | `debug_race.cpp` | (New use.) The run is lost: Cosmic Mario takes the star (`race lost N: Cosmic Mario wins`), the game's miss follows, the comet's "retry?" buttons are answered as their Yes does, and the test ends once both players have been in play 300 frames in the new start (`test done: cosmic lost`). With a Boo race (`MP_DEBUG_TALK`, `MP_DEBUG_RACE=2`): its Boo comes in first, then its talk and the game's retry |
| `MP_DEBUG_RACE_BOO` [`_BOO_WHO=1\|2`] [`_BOO_GAP=N`] | `debug_race.cpp` | Boo's Boneyard (`TeresaMario2DGalaxy` 1): both players become Boos t=1100-1189, before the talk at t=1200 (`race t=N: player P becomes a Boo`). `_WHO`: only that player; `_GAP`: player 2 N frames after player 1 |
| `MP_DEBUG_BOSS_STORY_JOIN` (with `MP_DEBUG_PROGRESS`, the airship's fight) | `debug_bosses.cpp` | After the star-get, the Observatory's story runs to its end: its "Save your progress?" window is answered No by Wii Remote 1's pointer (`fight t=N: the save window: ...`); the test ends once player 2 has been in play 300 frames in a row after at least two story cutscenes (`fight: player 2 in play after the story ...`). `MP_DEBUG_BOSS_AFTER` is then the latest end |
| `MP_DEBUG_PODS` at a pod with a Toad (Space Junk, `_X=-61111.0f _Y=-28932.0f _Z=-23474.0f`, with `_WHO=1`) | `debug_pods.cpp` | The player (`_WHO`) is put on the ground in front of the pod (`MP_DEBUG_PODS_STAND_X/_Y/_Z`: -61000, -28850, -22800) and launches the Toad with their pointer and A; the script goes on while player 2 is parked (the Toad's aim cutscene parks him). The `pods` lines give the pod's rider (0 none, 1 player 1, 2 player 2, 3 another: a Toad) |
| `MP_DEBUG_WALK=1\|2\|3` [`_WHO=1`] | `debug_walk.cpp` | A player walked by the stick, through the game's own stick mapping (`Mario::calcMoveDir`), to points in the world. 1: a Bee up a honey wall (HoneyBeeExGalaxy; `_X/_Y/_Z`: a spot near another wall, which `python -I scripts/collision.py MODEL --wall Fur` finds). 2: up Megaleg's leg (`_LEG`): his foot, the knee, its far side; then put on the plate over the hip, and from there to the top. 3: squashed under Megaleg's foot, back at the partner, `walked M in 60 frames, squashed 0`. `test done: walk` |
| `MP_DEBUG_ENEMIES_BRING=d` (with `MP_DEBUG_ENEMIES_AT`) | `debug_enemies.cpp` | The victim is held d behind the target (and d / 2 up) until the target moves: a coconut that has an enemy in its way |
| `MP_DEBUG_LETTER=1\|2` (with `MP_DEBUG_PROGRESS` and the talk options at the Observatory's mail Toad, 2500 750 -2600) | `debug_progress.cpp`, `debug_talk.cpp` | Peach's letter with its 1-Ups (1; `MP_DEBUG_TALK_CHOOSE=1` takes them) or Luigi's letter (2) waits at the Toad: `letter t=N: shows`, `closed` |
| `MP_DEBUG_LIBRARY` (`MP_DEBUG_STAGE=LibraryRoom`, `MP_DEBUG_PROGRESS=20`) | `debug_library.cpp` | Rosalina's reading and the storybook with Wii Remote 2: `library f=N` lines, `test done: library` |
| `MP_DEBUG_RESULT` (with `MP_DEBUG_STORY=3`) | `debug_library.cpp` | The result screens in the dome after a star, put away with Wii Remote 2's A: `result f=N: the screens show`, `are gone`, `test done: result` |
| `MP_DEBUG_TURN_BOTH` (with `MP_DEBUG_TURN`; a stage whose start has a camera that turns: Honeyhive) | `debug.cpp` | Both players walk t=1000-1029 (the game keeps a stage's start camera until its player has moved), then both Wii Remotes' D-pad left t=1100-1119. `turn both: the game's camera (vtable V) may turn left L, right R` at t=1095 (0x80560530 a `CameraFollow`, 0x805620b0 a `CameraTower`, 0x80561580 a `CameraParallel`, which does not turn); `turn both t=N: camera 1 (x y z)/1000 sine S cosine C \| camera 2 ...` at t=1095, 1130, 1160, 1200, 1300: each camera's turn since t=1095 about its player's "up" (a positive sine: the view turned left); `turn both: the same way 1` at t=1300. `test done: turn` at t=1330 |
| `MP_DEBUG_POINTERS=1..4` (goes with any test) | `debug_pointer.cpp` | Both pointers are held on the screen from the moment the debug stage is asked for, through cutscenes, loads and every split start and end. 1: both in the left half; 2: both in the right; 3: Wii Remote 1 left, Wii Remote 2 right; 4: both sweep across the split line (Wii Remote 1 crosses every 48 frames, Wii Remote 2 every 5). `pointers t=N: split S (F frames) every E \| 1 at (x y) in I half H read R ready D world (x y z) \| 2 at ... \| beam2 B cursor2 K guidance G` at each split change, on the first 12 frames of a split and every 120 frames |
| `MP_DEBUG_AREAS_SWIM_X/_Y/_Z` (with `MP_DEBUG_AREAS=7`) | `debug_areas.cpp` | Both players are held every frame 600 under the water's surface at that spot (Beach Bowl's twin-falls lake: 11097 7325 43443), so that a camera like player 2's old one stayed under water and the swimming screen box showed. No test uses it alone since 2026-12-23: the lake's camera area holds both cameras far above the water (the swimbox tests: with `MP_DEBUG_AREAS_SWIM_RUN`, below) |
| `MP_DEBUG_AREAS_SWIM_RUN` (with `MP_DEBUG_AREAS=7 -D MP_DEBUG_AREAS_BOTH` and `_SWIM_X/_Y/_Z`) | `debug_areas.cpp` | Both players are put there once and swim, a stroke of A every 40 frames; both sticks to the right from r=200 to 329, a half turn. `swim run r=N pK (x y z) swim S moved M behind B` every 30 frames: B is the cosine x1000 between the way the player's camera looks and the way the player swims (1000: right behind) |
| `MP_DEBUG_RIDES=5` (a manta ray stage) | `debug_rides.cpp` | 2000 frames of the race raced, both rays steered along the course by their own Wii Remote's tilt and A. `ride cam t=N pP ...` every second and `ride cam all: ...` at the end, per player: the camera's nearest and farthest distance, where the rider is in their half, the smallest `behind`, the frames out of the picture |
| `MP_DEBUG_BOSS_BURROWS`, `MP_DEBUG_BOSS_ROUND=R`, `MP_DEBUG_BOSS_STAR_NEAR=D` (with `MP_DEBUG_BOSS_FIGHT`) | `debug_bosses.cpp` | Major Burrows beaten as a player beats him: a ground pound while his back is out of the ground, then spins. A ground pound aimed at a target that rolls round a planet, R from its middle. Only a star within D of the boss counts as the fight's (Baron Brrr's galaxy has a hidden one too) |
| `MP_DEBUG_BOSS_SWITCH`, `MP_DEBUG_BOSS_NEAR2=D` (King Kaliente in the Lava Reactor) | `debug.cpp`, `debug_bosses.cpp` | The boss's switch A is turned on when he is found (the fight starts by the players' arrival), and the platforms in the lava do not sink. The reach for a target in the second nerve (`MP_DEBUG_BOSS_TNRV2`: the coconut he bats back), when it is not `MP_DEBUG_BOSS_NEAR` |
| `MP_DEBUG_BINDS_CANNON` | `debug_binds.cpp` | (Changed.) Also `cannon guidance t=N: frame1 A frame2 B text C drawn in half H` every 20 frames: Wii Remote 1's frame, Wii Remote 2's "2P" frame, the text, and the half the guidance was drawn in (-1 whole screen, 2 each player's parts in their own half) |

### Added on 2026-12-23 (session 16)

| Option | File | What it does |
|---|---|---|
| `MP_DEBUG_MAPOBJ=1..5` [`_X/_Y/_Z`, `_OFF`, `_UP`, `_LEAF`, `_N`] | `debug_mapobjects.cpp` | Player 2 on an object, player 1 far away. 1: a seesaw (or nut) near `_X/_Y/_Z`, player 2 on each end, then one player on each: `seesaw: tilt A ..., B ..., C ...`; 2: a palm leaf while player 1 jumps, then up through it: `leaf: ...`; 3: the snow, walked, spun and pounded: `snow: depth ...`; 4: a strange rock, how often it pushes player 2 away: `rock: player 2 pushed N of 40 times`; 5: Snow Cap's rabbits caught by player 2: `rabbits: ...`. Pass rules in the file's header |
| `MP_DEBUG_EVENTS=1..4` [`_LATE`, `_OTHER`, `_X/_Y/_Z`] | `debug_events.cpp` | Event cameras that begin for one player and end from elsewhere. 1: both players on warp pads (`_OTHER`: on the two ends of one pair); 2: a hidden pad shows itself for player 2; 3: player 1 dies on the dandelion puff near `_X/_Y/_Z`; 4: player 2 joins for the first time where gravity points the other way (with `-D MP_DEBUG_PAD2_FROM=900`). Pass rules in the file's header |
| `MP_DEBUG_GATEWAY=3` | `debug_gateway.cpp` | Player 2 catches the Gateway's three bunnies: `player 2 caught it: player 1 is brought there` three times, `3 of 3 bunnies caught, all by player 2` |

### A/B switches (build without one fix, to show the bug)
The switches for fixes long proven were taken out of the source on 2026-12-11 (git has them). Two stay, as possible fallbacks on a slow Wii:

| Option | Leaves out | Where |
|---|---|---|
| `MP_DEBUG_BAND_OFF` | the patch of the capture texture across the split line, in both halves and the underwater filter (the band is back) | splitfx.cpp |
| `MP_DEBUG_GLOW_OFF` | bloom per half: every image effect off while split | glow.cpp |

### Not debug options
| Option | What it does |
|---|---|
| `MP_WARP` | Test build for the user's own session: a Warp row in the pause menu's Multiplayer page, and button 1 teleports to the partner. See "Testing in the user's session". |
| `MP_PROFILE` | Frame times in the pause menu, for a real Wii (`src/profile.cpp`). `wbfs` accepts it. |
| `MP_DIAG` | Fault finding on a real Wii (`src/crash.cpp`): a hang detector (8 seconds without a frame bring up the crash screen, headed SYSTEM RESET, with the frame thread's stack and the GPU's state) and safer starts (Wii Remote 1's 1, 2 or B held while a stage loads: no player 2, split Off, split at 30 fps). `wbfs` accepts it. Every build, this option or not, shows the game's crash screen at once on a crash. |
| `MP_DEBUG_NEWGAME` | With `MP_DEBUG_STAGE` (its value is not used): the stage is asked for as the file select does after loading a file. With no save that is a new game: the prologue with its picture book, Peach's letter and the arrival at the castle, which a plain jump to `PeachCastleGardenGalaxy` leaves out. Wii Remote 1's A is pressed every 40 frames. Test `m-newgame`. |
| `MP_DEBUG_PROGRESS=N` | Story progress without a save: N Power Stars are taken in the game's in-memory save data before the stage is asked for (the game's own order: star 1 of each open galaxy, then star 2...), with the galaxy and story event flags that follow. 0: until `MP_DEBUG_STAGE`'s galaxy is open. No save is written. With AstroGalaxy use `MP_DEBUG_SCENARIO=-1`. Logs `progress: N stars (grand G, galaxies open M), story S` | debug_progress.cpp |
| `MP_DEBUG_SELECT=1\|2\|3` | With `MP_DEBUG_PROGRESS`: 1 = a dome's galaxy select, 2 = the scenario select from the title, both worked with Wii Remote 2's pointer and A; 3 = the scenario select that the test's own script leads to (`u-finalbattle`), worked with Wii Remote 1's. `MP_DEBUG_SELECT_BACK` (with 1): Wii Remote 2's B first leaves the "Fly to this galaxy" window, the scenario select and the galaxy select, each once (`back: ...` lines), then the way goes on. `MP_DEBUG_TALK_MAP=1\|2` (with the talk options): the galaxy map opened by the map Luma's talk, left with B (1) or the back button (2) | debug_select.cpp, debug_talk.cpp |
| `MP_DEBUG_POINTER_END=N`, `_DROP=N`, `_BACK=N`, `MP_DEBUG_POINTER_LEFT`, `MP_DEBUG_POINTER_OLD` | Wii Remote 1's pointer in the left half, a stage's end at t=N, the remote's pointer update skipped from `_DROP` until `_BACK` frames after the end (0: the first frame with no camera). `_OLD`: the code before the fix of 2026-12-18 (a null read at 0x8039D450) | debug_pointer.cpp |
| `MP_DEBUG_DIRTY=0xNN` | Memory as a real Wii has it: at boot the heaps' memory (MEM1, MEM2) and the main stack below its top are filled with that byte, where Dolphin has zeros. A read of something nothing has set then gives rubbish, as on the Wii. Logs `dirty memory: ...`. Use with any test, and with `EXTRA_C='Dolphin.Core.MMU=True'` so a bad pointer raises the exception. |
| `MP_DEBUG_CRASH=N` | A crash on purpose at t=N (a write through a null pointer). With `EXTRA_C='Dolphin.Core.MMU=True'` the game's crash handler runs and debug builds log `crash screen: error 2 at 0x... (lr ...), address 0x00000010` and the stack (`crash.cpp`). Dolphin's frame dumps stop at a crash, so the screen itself is not in them. |
| `MP_DEBUG_HANG=N` [`MP_DEBUG_HANG_WAIT`] | A hang on purpose at t=N: the frame thread loops, or with `_WAIT` waits for ever. With `-D MP_DIAG` the hang detector logs `crash screen: error 0 at ...` 8 game seconds later. Test `x-hang` (its run ends at its time limit, by design). |
| `MP_DEBUG_FOLLOW` | `debug_follow.cpp`: player 1 runs about by a stick script (r=0 to 1500, from 90 free frames on; A held now and then through the talks before), player 2 stands. `follow r=N` lines every 30 frames: player 1's place, the game's camera (place, direction, `behind`: how squarely behind player 1, `dist`), and player 2's camera (`cam back`, `height`, direction, `turned`). Runs with `-D MP_DEBUG_NO_PLAYER2` too (the game as it is), to lay the two logs side by side: player 1's camera must be the same. Player 2's must not move: the same `cam back N height M` and `turned 1000` on every line. Test `y-follow`. |
| `MP_DEBUG_GATEWAY` | `debug_gateway.cpp`, in `HeavensDoorGalaxy`: the Gateway Galaxy's first-visit story without its bunny chase: the opening, the tower's part, player 1 put beside Rosalina, her Luma hand-over with the spin explanation. `gateway: ...` lines per step. Test `p-gateway`. `=2`: the bunny is put in its waiting state and player 2 beside it: the chase cutscene must start (`p-bunny`). |
| `MP_DEBUG_PAD2_GONE=N` | Wii Remote 2 drops out at t=N for two seconds (`mpPadConnected`), in the middle of what the test has player 2 doing. With `MP_DEBUG_TALK -D MP_DEBUG_TALK_BOTH` and N=1290: in Luigi's talk, which Wii Remote 1's A then closes (`m-talk-drop`). |
| `MP_DEBUG_PAD2_FROM=N` | Wii Remote 2 counts as switched off until t=N of each stage (`mpPadConnected`): a player switches it on at any moment, the test Dolphin has it on from boot. With `MP_DEBUG_NEWGAME`, whose A presses make player 1 jump every 40 frames: a join after play began waits for player 1 to stand still, so N past the cutscene's end (t=2597) shows no join. |
| `MP_DEBUG_HOLD=BUTTONS` | Wii Remote 1 holds these buttons (KPAD bits) all the time: for `MP_DIAG`'s safer starts (0x0200 = 1, 0x0100 = 2, 0x0400 = B). |
| `MP_DEBUG_FOLLOW=2` | As `MP_DEBUG_FOLLOW`, with player 2 busy: runs to and fro, jumps, spins, turns their camera with the D-pad and C. Player 1's part of every line must equal the run with `-D MP_DEBUG_NO_PLAYER2`. Lines `follow before r=-N` (every 10 frames from the opening's end to the script's start) show the game's camera coming to rest. Tests `y-follow0` (no player 2), `y-follow` (player 2 standing), `y-follow2` (busy); `tests/judge.sh` compares them. |
| `MP_DEBUG_FUZZ=SEED` | `debug_fuzz.cpp`, run by `sh scripts/fuzz.sh GALAXY[:SCENARIO]...`: both players play at random (stick, jumps, spins, crouch, star bits, camera), are put beside objects of the stage every 450 frames, and Wii Remote 2 drops out now and then (2 frames to 4 seconds). `MP_DEBUG_FUZZ_TOUR=N` [`MP_DEBUG_FUZZ_STAGES=K`]: a tour: each stage is left for another galaxy at a t between N and 2N, K stages in all (`test done: tour`). Every frame the rules of two-player play are checked; a broken one logs `fuzz BAD t=N: ...`. "The random-play test" below. |
| `MP_DEBUG_SLOW` | With any test: split mode Auto counts every frame as slow, as on a Wii that cannot draw the place twice in a TV frame. 30 fps from the third frame of every split, three frames at 60 fps every ten seconds. |
| `MP_DEBUG_CRASH_ALIGN` | With `MP_DEBUG_CRASH=N`: the crash is a float read at an odd address (an alignment exception on a Wii, error 5). Dolphin raises it only on its interpreter cores (`EXTRA_C='Dolphin.Core.CPUCore=5'`); on the JIT the read goes through (`the unaligned read went through`). The control for "Wii-like runs" below. |
| `MP_LOG` | A release build that logs: the mod's own `[mp]` lines (`mpLog` in `include/mp.hpp`) are compiled in. A plain release build has none of them (1 KB less code); `MP_DEBUG` and `MP_WARP` builds always log. |

## Wii-like runs

Dolphin's fast CPU core (the JIT) lets through what a Wii's CPU faults on. Three settings bring a run closer to the Wii; each works with one run or the whole round:

- `EXTRA_C='Dolphin.Core.CPUCore=5'`: the cached interpreter. A float read or written at an address that is no multiple of 4 raises the alignment exception, as on a Wii. About five times slower. Proof that it works: `-D MP_DEBUG_CRASH=300 -D MP_DEBUG_CRASH_ALIGN` logs `crash screen: error 5`.
- `EXTRA_C='Dolphin.Core.MMU=True'`: a read or write through a bad pointer raises the exception (without it Dolphin logs `Invalid read` and goes on).
- `-D MP_DEBUG_DIRTY=0xCD`: memory starts full of rubbish, not zeros.
- A slow console: `-D MP_DEBUG_SLOW` (Auto falls back to 30 fps at every split), or `EXTRA_C='Dolphin.Core.OverclockEnable=True Dolphin.Core.Overclock=0.25'` (the emulated CPU at a quarter of its speed: frames really miss the TV's beat).

The whole round that way (about four hours; 5.5 hours for 191 tests on 2026-12-22 on Linux, with other test runs beside it: `PASS 193, FAIL 0`; `SCALE` multiplies every time limit, `EXTRA_D` adds build options to every test):

```sh
SCALE=6 EXTRA_C='Dolphin.Core.CPUCore=5 Dolphin.Core.MMU=True' EXTRA_D='-D MP_DEBUG_DIRTY=0xCD' sh tests/round.sh
```

A crash shows as `crash screen: error N at 0x...` in the test's log and counts in the round's `errors`. On the cached interpreter the address is a little late (the exception is taken at the end of a block of instructions); the faulting data address (`address 0x...`) is exact.

## The random-play test

```sh
sh scripts/fuzz.sh EggStarGalaxy HoneyBeeKingdomGalaxy:2      # GALAXY[:SCENARIO]; SEED=n END=t LIMIT=seconds
TOUR=1500 STAGES=10 SEED=2 sh scripts/fuzz.sh EggStarGalaxy   # a tour: 10 stages in one run, starting there
EXTRA_D='-D MP_DEBUG_NEWGAME' TAG=newgame sh scripts/fuzz.sh PeachCastleGardenGalaxy   # on top of another debug option
```

One debug build and one run per galaxy (`-D MP_DEBUG_FUZZ=SEED`, to t=END, Dolphin's MMU on), logs in `build/fuzz/GALAXY-SCENARIO-SEED/`. The summary line per run: error lines, how often the stage started, each player's respawns, why the run stopped. A good run has 0 errors and stops at `test done`. A find is a `crash screen`, an `Invalid read`, a run that stops at its time limit (a hang), or a `fuzz BAD` line: a rule of two-player play broken (between frames nothing is left as player 2's; positions are places; a respawn happens within a second; player 2 with lives and a connected remote is not left parked while player 1 stands or swims for 20 seconds in all; player 1 is not left held for 20 seconds with no cutscene; player 1's update does not stand still for 2 seconds with no cutscene: that line names the game scene's state, and a stand at GAME OVER's save window or a comet's retry buttons is logged as `fuzz t=N: the stage stands at ...`, not as BAD). The input comes from the frame count and the seed alone, so the same command gives the same run again. On a comet a miss ends at the game's "retry?" buttons, and a GAME OVER at its save window; the random input can press neither: such a run stands there to its end.

A tour (`TOUR=N`) looks for what one stage leaves behind for the next: at a t between N and 2N the stage is left for another galaxy (the hash picks both), as the pause menu's Warp row leaves one, whatever the players are doing: down, parked, on a ride, in a talk, Wii Remote 2 gone. With N below 700 the stage is left during its intro or the fly-in. `fuzz t=N: tour, stage K is GALAXY (leaving with ...)` per change; logs in `build/fuzz/GALAXY-SCENARIO-SEED-tour/`; 900 s at most (`LIMIT=1500` for N above 2000).

## Timeline of a debug test run
- Debug builds switch the Wii Remotes' auto sleep off (`MR::setAutoSleepTimeWiiRemote` is replaced; `-D MP_DEBUG_KEEP_SLEEP` leaves it). Scripted input is written after the remotes are read, so their idle timers never see it: until 2026-12-11 a run lost Wii Remote 2 five minutes of game time in (player 2 parked for good), then Wii Remote 1 (the game's "reconnect" window, the stage paused).
- The game boots (debug builds skip the Wii strap screen) and shows the title. 60 frames after the title's stage is set up, once the title scene runs, the debug build jumps to `MP_DEBUG_STAGE`.
- The test Dolphin runs unthrottled with fast disc reads (`SPEED=1 sh scripts/dolphin-test.sh run N` for real speed): about 45 game frames a second with frame dumps on, about three times as fast without. `t=0` is about dumped frame 175: frame ≈ t + 175. (About 400 before 2026-12-06, when the stage delay was 300; about 2150 before the strap screen was skipped.) Frame numbers written before 2026-12-06 are about 225 too high for new runs.
- Player 2 is created during stage setup, flies in with player 1, and joins about 980 stage frames later in Good Egg (other stages differ: about 840 in Bowser's Star Reactor, about 70 in the Comet Observatory).
- `t=` in the log is `MpState::debug.stageFrames`, which counts from when player 2 exists. Scripted tests act at fixed `t` values (FEATURES: 1100 to 1550) and log `test done` at a fixed `t` or when their last step is over (FEATURES: t=1700).
- With `UNTIL='test done'` a run lasts as long as its test: the regression takes about 12 s alone with `FRAMES=0` (22 s with other test runs going, 64 s with frames). Several runs at once are slower each.
- A stage with no player 2 (the ending, the domes, the Library, the file select) never counts `t`: a run there has no `test done` line and stops at its time limit.

## Log lines (`build/dolphin-user/Logs/dolphin.log`, OSReport lines start with `[mp]`)
- A release build logs nothing (since 2026-12-08): the lines below come from `MP_DEBUG`, `MP_WARP` and `MP_LOG` builds.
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
- `[mp] player 2 stops waiting for player 1 to settle`: after a cutscene, player 1 has been free 180 frames without standing 30 in a row (jumping all the time): player 2 comes back at their next landing of 4 frames (player2.cpp).
- `[mp] the goal hole lets go of a ball with no rider`: a Star Ball whose rider went down, was parked or dropped out no longer holds the goal hole (rides.cpp).
- `[mp] t=N event cameras: p1 A p2 B, films its player: p1 C p2 D` (every debug build, on each change): whether an event camera runs in each player's camera, and whether each camera's target is its own player. After a ride, a talk or a cutscene it must come back to `p1 0 p2 0, films its player: p1 1 p2 1`.
- `[mp] player 2's camera starts over: data D, N of 1000 along player 1's gravity`: it was made or jumped; D 1: it took the camera data of player 1's place.
- `[mp] objects: N of 4864` (every debug build, once per stage): the game's list of objects with a name, and its room.
- `[mp] t=N player 2's camera films something else` (every debug build): outside an event camera, player 2's camera had a target other than player 2 in that frame (`camera.cpp`, `checkTarget`). Must not appear; `tests/judge.sh` looks for it in every log (`camera2-target`).
- `[mp] t=N start camera: p1 S p2 S2` (every debug build, on a change): who still has the stage's start camera ("Welcome to the Galaxy!"). It ends when its player moves; until then the D-pad neither turns it nor starts the first-person view, for either player. A jump far away (a respawn, a test's warp) counts as a move.
- `[mp] t=N side by side, other cameras: p1 ZONE NAME (type T, start S), p2 ...` (every debug build): both players have stood within 200 units of each other on the ground for a second, with no event camera, and their cameras use other camera data (`camera.cpp`, `checkAlike`; `start 1`: still the stage's start camera, which ends when its player moves). Not a fault by itself: the game keeps the last area's camera outside all areas, so two players who came different ways differ. Look at it when a test shows it that did not before.
- `[mp] draw buffer group 0xT overflows: N models, room for M (model)` (every debug build): the scene made a draw buffer group too small for its models (`debug_memory.cpp`). Must not appear.
- `[mp] test done: <name>` (debug builds): the scripted test is over; `test done: t=N` with `-D MP_DEBUG_END=N`. `UNTIL='test done'` stops the run there.
- `[mp] player N celebrates the star too`: the other player joins a Power Star's star-get.
- `[mp] player 2 talks`: a conversation started as player 2's.
- `[mp] player N lets go`: a parked or respawning player dropped what they held.
- `[mp] talk director: second A prompt made (4328 bytes of heap)`: each stage with a talk director (the title stage too). `[mp] player N takes the talk director with A`: the player at the second prompt started their talk.
- `[mp] player 2 rides along on player 1's ride`: player 1 got on the manta ray outside its race; player 2 is parked until the race runs or player 1 stands again.
- `[mp] player N's Star Ball comes along`, `[mp] player 2's manta ray comes along`: a respawned or returning player is put above their own ride, which is put at the partner's (rides.cpp).
- `[mp] manta ray: player 2 down, the miss is player 1's too`: a fall in the manta ray's stage is the game's miss for both, as on a daredevil comet.
- `[mp] player 2 aims a cannon`, `[mp] player 2 fires a cannon at (x y)`: player 2 in a cannon (debug builds only).
- `[mp] player 2 shoots a star bit from (...) at (...)`, `[mp] star bit at (...) goes to player 2`: star bits for player 2.
- `[mp] power-up music: kept / stops (p1 mode A, p2 mode B)` (debug): a form's music when one player leaves it.
- `[mp] talk: the player is Luigi (player 2's talk)` (`MP_DEBUG_TALK`): a character asked who the player is during player 2's talk.
- `[mp] t=... glow: sea bloom in player 2's half P% | cameras in water: ...` (debug, once a second): the sea's bloom in player 2's half.
- `[mp] t=... cutscene starts: type N ...` / `cutscene ends: ...`: every cutscene (type 1 stops the scene, 2 moves player 1, 3 is a conversation).
- `[mp] split: slow frames, 30 fps for a while` / `[mp] split: back to 60 fps`: the Auto split mode switching.
- `[mp] cpu per frame: logic 6140 us, 3D drawing 1440 us (split 1, every frame 1)`: CPU time on Dolphin's emulated clock. A real Wii is slower, and the GPU time is not included.
- `[mp] t=... p1 nrv ... | p2 nrv ...` and `helpers chose player 2 N times`: diagnostics. Most checks can ignore them.
- **Errors:** `grep -ciE "invalid (read|write)|exception|panic"` on the whole log must give 0. A crash shows up as `Invalid read from 0x...` from Dolphin's memory checks.

## The regression test and how to judge it
Build: `-D MP_DEBUG -D MP_DEBUG_STAGE=EggStarGalaxy -D MP_DEBUG_FEATURES`, then `UNTIL='test done' FRAMES=0 sh scripts/dolphin-test.sh run 100`. The run stops at `test done: features` (t=1700), about 12 s alone; the last output line must say `stopped: a log line matched`. Real logs of both outcomes (made with `run 110`, before the test Dolphin ran unthrottled and before the `test done` line; the other `[mp]` lines are the same):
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

## The round
`tests/round.txt` lists the scripted tests that make up a full check of the mod, one per line: `name limit frames options...` (the limit in seconds, 1 or 0 for frame dumps, then `scripts/build.py` options on top of `-D MP_DEBUG`). `sh tests/round.sh` builds and runs each one after another and writes `build/round/NAME.txt` (the `[mp]` lines), `NAME.build.txt` and `round.txt` (one summary line per test: error lines, stage starts, last `t`, why the run stopped). `sh tests/judge.sh` then prints PASS or FAIL per test from the log lines each test must or must not have (NONE: not run in this round), the runs with error lines or without `test done`, and the totals. A second argument runs part of the list: `sh tests/round.sh tests/round.txt '^s-|^r1'`.

A new test gets a line in `tests/round.txt` and one in `tests/judge.sh`; frames to keep as pictures go in `tests/keep.txt` (`name frame...`). The round skips a test while a Dolphin of the user's runs. It builds into `build/smg1` and uses `build/dolphin-user`: nothing else may build or run in the main folder meanwhile (`--check DIR` builds are fine).

On 2026-12-22 the round had 191 tests and ended `PASS 193, FAIL 0, NONE 26` on that morning's code (`PASS 219, FAIL 0, NONE 0` with both fight lists run too); by the afternoon it had 197 tests, `PASS 225, FAIL 0, NONE 0` with both fight lists. `judge.sh` prints one PASS or FAIL per judge line, and a few tests have more than one, so the PASS count can be a little above the number of tests; the fight lists' lines are NONE in a round that did not run them (26 lines).

- **Carriage returns (Linux).** Dolphin's log lines end in a carriage return on Linux, and `judge.sh` compares whole lines (`y-follow*` against `y-follow0`): four follow tests failed for that alone. `tests/round.sh` strips it (`tr -d '\r'`) since 2026-12-21. A log read by hand needs the same.
- **zsh.** zsh does not split an unquoted `$opts`: a loop over `tests/round.txt` typed into zsh passes each test's options as one word (`Token 'equals' not expected ... option '-d'`). Run such loops with `sh`.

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
- The sandbox gets a copy of `PLAN.md` as `PLAN.main.md`. Its `docs/` and `tests/` are copies from that moment too: the main folder's are the ones kept up to date.
- The main session merges an agent's changes and re-tests in the main folder.
- `sh scripts/agent-watch.sh MINUTES NAME...` prints a line when a sandbox shows no file activity.
- A sandbox also serves the main session as a second test runner: `sh scripts/sandbox.sh NAME`, copy `src/` and `include/` into it, build and run there. The main folder stays free for editing and `--check` builds.
- `sh scripts/sandbox.sh NAME` copies the main folder's source. A sandbox for work on top of another sandbox's source needs that source copied over its `src`, `include`, `tests` and `base/`.
- Four test Dolphins at once (the main folder and three sandboxes, 2026-12-21, Linux) worked: no test stopped at its time limit, but each run is slower.

## Hard rules
- Before every test run, list `Dolphin.exe` processes. If one is running whose command line does not contain `dolphin-user`, the user is playing: do not run tests; wait.
- Never rebuild or overwrite the Wii image (`out/wbfs-own-save/...RM1EMP.wbfs`) while Dolphin has it open, or while the user may be copying it to the Wii. The user's test session uses `play/testplay-disc` and `play/dolphin-testplay`: don't touch them.
- The test window opens on the biggest display (the user's 4K monitor, not the 1080p one). Dolphin's Qt interface ignores `RenderWindowXPos/YPos`: `scripts/window.py` writes the place into the profile's `Qt.ini` before each run, and `dolphin-test.sh` calls it. Never use computer-use or touch the user's windows.
- `dolphin-test.sh run` first stops any Dolphin left over on the same profile, then stops its own at the end. Don't pipe its output into `head` or background it inside a tool call that ends first: a script killed early leaves Dolphin open.
- Sandboxes contain junctions to shared folders: remove them only with `sh scripts/sandbox.sh remove NAME`, never with `rm -rf`.
- Code conventions:
  - include `kamek.h` and `mp.hpp` first;
  - no mutable globals or statics (all state in `MpState`);
  - at most one hook per source line;
  - the release build must stay under 0x14000 bytes (the build prints the size); debug builds have 0x18000.
- Mario's "up" is `getAirGravityVec()`, not `getGravityVec()`, which follows the floor's slope.
- Commit only when the user asks.
