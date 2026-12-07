# Sandbox `forms`: status when testing was stopped (2026-12-07)

Made from main at ced4cf8. Release build compiles: `python scripts/build.py --check build/check-rel` gives
`mod code: 0x806c0000-0x806cd6e0` (0xD6E0, was 0xD300 at ced4cf8: +992 bytes). Debug builds compile (last: 0xF600 of 0x14000).
No test Dolphin of this sandbox is running. Helper files (not for merging): `build/forms-tmp/` (`t.sh` build+run helper,
`NAME.txt` = `[mp]` lines of each run, contact sheets `first.png`, `first-crop.png`, `red-sheet.png`, `red-zoom.png`).

## Per item

### 1. WIP 32, first transformation of player 2: DONE, TESTED
- Zoom: `MR::zoomInTargetGameCamera` / `zoomOutTargetGameCamera` from player 2's update are dropped (player 1's camera left alone; player 2's chase camera not zoomed: nothing to do there).
- Text: the window's player-name tag is filled in at draw time from `MR::isPlayerLuigi` (the save's character; `gIsLuigi` does not matter). For player 2's window the text is run through `ReplaceTagProcessor::Replace` once, as player 2 (talk.cpp's existing hook answers `isPlayerLuigi` with player 2's character while `p2Context` is set), and the window gets the plain text.
- Test: `python scripts/build.py -D MP_DEBUG -D MP_DEBUG_STAGE=HoneyBeeKingdomGalaxy -D MP_DEBUG_POWERUP -D MP_DEBUG_POWERUP_FIRST`, `UNTIL='test done' FRAMES=1 sh scripts/dolphin-test.sh run 400`. Lines: `transformation camera zoom in: player 2's, dropped`, `t=1801 cutscene starts: type 1 starter <p2>`, `explanation window: player 2's`, `t=1931 cutscene ends`, `transformation camera zoom out: player 2's, dropped`, the Bee flight lines as in the recipe (`sub meter 2`, fly 179 → 55, 180 on the ground), `test done: powerup`; errors 0. Frame 2100: "You transformed into Bee Luigi!" (before: "Bee Mario"). Also seen in the Boo/Ice/Spring/Fire/Red Star runs ("Flying Luigi" in frames 1600-1675 of the Red Star run).

### 2. WIP 33, held objects follow their holder: DONE, TESTED (shell); Bob-omb not rerun
- Choke point: the logic (nerve and control) of an object player 2 holds runs as player 2, like a bound object (`mpEnterBind`). Held = `MarioActor::_428[0.._468-1]` (held sensors, set by `memorizeSensorThrow`) or `_424` (being taken). Not `_424` alone: it is cleared once the object is held.
- Test: the shell row of test-recipes.md (`HeavenlyBeachGalaxy`, scenario 3, `-D MP_DEBUG_BINDS=0x80582464 ... -D MP_DEBUG_BINDS_HOLD -D MP_DEBUG_END=1700`), FRAMES=0. New `hold t=` lines (debug_binds.cpp, HOLD only). After: t=1220-1400 `held by p1 0 p2 1 | swimming p1 0 p2 1 | swim look 1 carry look 0`; throw at t=1400 as before (Throwing `0x806a090c`, shell 397, 806, 1240 ... from p2). Before (A run, `build/forms-tmp/shell-before.txt`): `swim look 0 carry look 1` while Luigi swims. Errors 0.
- Other held objects: Bob-omb (`BombHei::exeTaken`: `sendMsgTaken`, `startSoundPlayer`) now also runs as player 2 while held. Its recipe row was NOT rerun. Coconuts have no carry state. PenguinCoach asks `isPlayerTakingActor` (player 1's): not changed.

### 3. WIP 36, Red Star and the forms
- Red Star for Luigi: DONE, TESTED. New debug option `MP_DEBUG_POWERUP_FLY` (with `MP_DEBUG_POWERUP_ITEM=0x80599AA4`): `MR::isOnGameEventFlagRedDriver` answers yes (the Observatory's Red Star is `Obj_arg7 1`, dead without that event), then t=1640 player 2 put 600 up, Wii Remote 2 shaken from t=1650 every 15 frames, stick forward t=1660-1760; `fly t=` lines every 10 frames.
  Command: `python scripts/build.py -D MP_DEBUG -D MP_DEBUG_STAGE=AstroGalaxy -D MP_DEBUG_POWERUP_ITEM=0x80599AA4 -D MP_DEBUG_POWERUP_FLY -D MP_DEBUG_POWERUP_CLOSE=0`, `UNTIL='test done' FRAMES=0 sh scripts/dolphin-test.sh run 300`.
  Lines: `item: ... at (6282 50 2151)`, `transformation camera zoom in: player 2's, dropped`, `item t=1300: p1 mode 0 ... | p2 mode 7`, `explanation window: player 2's`, `fly t=1660: p2 mode 7 flying 1` ... to t=1800 (p2 moves (6353 575 2151) → (7911 -277 2845)), `p1 mode 0 flying 0 (2813 787 -3759)` and `event camera 0` in every line, `test done: powerup item`; errors 0. Frames (FRAMES=1, `red-sheet.png` 1450-1975): Mario's half unchanged, Luigi flies with the red trail in his half, window "Flying Luigi". Flying Luigi's colours come from Luigi's own model's `ColorChange` btp (green cap): for the user to look at on the real game.
- Boo, Ice, Spring rows: PASSED in this sandbox (FRAMES=0; commands = the recipe row "Power-up: Boo, Ice, Spring" with `-D MP_DEBUG_POWERUP_CLOSE=0`): Boo `p2 mode 6`, Ice `p2 mode 3`, Spring `p2 mode 5`, each `p1 mode 0` to t=1800, no `sits out`, `explanation window: player 2's`, `test done: powerup item`, errors 0 (36 s, 40 s, 76 s).
- Fire Luigi lights a torch: TESTED. New debug option `MP_DEBUG_POWERUP_AT=VTABLE` with `_AT_X/Y/Z` (`_AT_D`, default 400): t=1610 the target, t=1620/1660/1700 the taker put beside it facing it, shake 10 frames later; `at t=` lines with the target's nerve.
  Command: `python scripts/build.py -D MP_DEBUG -D MP_DEBUG_STAGE=IceVolcanoGalaxy -D MP_DEBUG_SCENARIO=2 -D MP_DEBUG_POWERUP_ITEM=0x80599B20 -D MP_DEBUG_POWERUP_X=15950.0f -D MP_DEBUG_POWERUP_Y=2314.0f -D MP_DEBUG_POWERUP_Z=-108250.0f -D MP_DEBUG_POWERUP_CLOSE=0 -D MP_DEBUG_POWERUP_AT=0x8057C698 -D MP_DEBUG_POWERUP_AT_X=16850.0f -D MP_DEBUG_POWERUP_AT_Y=2180.0f -D MP_DEBUG_POWERUP_AT_Z=-110650.0f`, FRAMES=0, run 300.
  Lines: `item t=1300 ... p2 mode 2`, `at: target 0x... (vtable 8057c698)`, `fireball hit: player 2's ball rumbles Wii Remote 2` (t≈1635), candlestand nerve WaitFire `0x806a0540` → Fire `0x806a0544` (t=1650) → Burn `0x806a0548` (t=1710); player 1 102179 away, `p1 mode 0`; errors 0.
- Fixed by reading the code, partly tested:
  - Bee flower (`BeeFlowerHover::exeSoftTouchWait` asked player 1's Bee form: the flower gave way under Bee Luigi when Mario was no Bee). Now: holds while everyone on it is a Bee. NOT TESTED (BeeFlowerHover vtable 0x8057B4CC, HoneyBeeKingdomGalaxy FlowerRoadZone, e.g. (19556, -6390, -8918)).
  - Leaking pipe's ice (`WaterLeakPipe::exeFreeze` kept the ice only for an Ice player 1). NOT TESTED (IceVolcanoGalaxy scenario 1, WaterLeakPipe vtable 0x80591A7C at (15615, -19428, 4217)).
  - Fireballs: `FireMarioBall::tryToKill` kills a ball more than 3000 from "the player" (`MR::isNearPlayer`). Player 2's balls now run as player 2 (`moveFireBall`). The A/B run (`-D MP_DEBUG_FIREBALL_OFF`, same command) ALSO lit the torch with player 1 102179 away: `MR::isNearPlayer` is probably already answered for the nearer player by targeting.cpp. So this hook is likely unnecessary: next session should check and drop it (saves code) unless something else in the ball's logic needs it.
- Not done: Boo Luigi through a wall/cage (CollisionArea with Obj_arg1 -1 is areas.cpp's, already handled there; `TransparentWall` is placed in no stage), Ice Luigi making ice on water, Spring high jump, Bee on a honey wall, a form lost by a hit or water. All of these run in the player's own update (own state): expected fine, untested.
- Seen, not mine: `FountainBig::updateHitSensor` places its water column's sensor at player 1's height (`getPlayerPos`): hazards agent. `JumpStand`, `BeeFlowerHover::exeHardTouch` shake player 1's camera (`shakeCameraNormal`).

### 4. Coconuts and springs: NOT STARTED (no runs)
- Plan: `MP_DEBUG_BINDS=0x8057D558` (CocoNut) in HeavenlyBeachGalaxy at (-4460, -434, -3510) with `_BINDS_BESIDE=100.0f` (spin) and with `_BINDS_WALK=200.0f` (kick); `MP_DEBUG_BINDS=0x805827CC` (JumpStand) in FactoryGalaxy at (3120, -2869, -31254) with `_BINDS_UP=100.0f`. CocoNut's push/kick checks run in collisions/messages (interaction.cpp scope); JumpStand is a bind (AutoRushBegin): both expected to work.

### 5. Transparent forms / screen box: NOT STARTED (no runs)
- Finding: `MarioActor::isUseScreenBox` is not Boo. It is `_A08` 3 or 7 (`decideShadowMode`): swimming with the camera under water / near the water's edge. Boo's translucency uses no screen box. splitfx.cpp (hazards agent) already cuts the box per half being drawn (`captureScreenBox`, 0x802B7030). `_A08` uses `mCamPos = MR::getCamPos()` (whose camera during player 2's update?). Test needs both players swimming near the surface with cameras under water (`MP_DEBUG_AREAS=7 -D MP_DEBUG_AREAS_BOTH`), frames at `MP_DEBUG_SPLIT=2` and `=1`.

### 6. WIP 39, fireball hit rumble on Wii Remote 2: DONE, TESTED (log)
- The existing hook was right. New debug log in `rumbleFireBallHit`: `fireball hit: player N's ball rumbles Wii Remote C` (C = the WPad's channel after the swap). Fire run above: `player 2's ball rumbles Wii Remote 2`. Felt rumble: real Wii only.

### Final reruns (regression, Bee flight, first transformation, Fire, Rainbow, Life Mushroom, shell, Bob-omb): NOT DONE
- Run after these changes: first transformation (pass), shell (pass), Boo/Ice/Spring (pass). Still to run: FEATURES regression (touches aiming.cpp's fast path and binds.cpp), Fire row (IceVolcano scenario 1), Rainbow, Life Mushroom, Bob-omb, Bee flight row (`MP_DEBUG_POWERUP` without FIRST).

## Hooks added (all checked with `python -I scripts/check_hooks.py --all`: only the 9 known flags)
| File | Hook | Address | Replaces |
|---|---|---|---|
| cutscenes.cpp | kmCall | 0x80365C04 | `InformationObserver::exeDisp`: `MR::appearInformationMessage` (Life Mushroom, Luigi save) → `appearExplanationFromDisp` (asm: observer from r30) |
| cutscenes.cpp | kmCall | 0x80365C24 | ... the same call for every other explanation |
| cutscenes.cpp | kmCall | 0x802B2780 | `MarioActor::calcAnimInMovement`: `MR::zoomInTargetGameCamera` |
| cutscenes.cpp | kmCall | 0x802B2934 | ... `MR::zoomOutTargetGameCamera` |
| powerups.cpp | kmWritePointer | 0x805A282C | `__vt__13FireMarioBall` movement slot (`LiveActor::movement`) → `moveFireBall` (not with `MP_DEBUG_FIREBALL_OFF`; probably unneeded, see above) |
| powerups.cpp | kmCall | 0x801B2B7C | `BeeFlowerHover::exeSoftTouchWait`: `MR::isPlayerElementModeBee` → `flowerHolds` (asm: flower from r31) |
| powerups.cpp | kmCall | 0x80252DF4 | `WaterLeakPipe::exeFreeze`: `MR::isPlayerElementModeIce` → `iceHolds` (asm: ice step from 0x8C(r30)) |
| debug.cpp (MP_DEBUG_POWERUP_FLY) | kmBranch | 0x803CD994 | `MR::isOnGameEventFlagRedDriver` → true |

Lines changed in other agents' files (one line each):
- aiming.cpp (enemies), `isNothingToAim`: `player2->_468 != 0 || player2->_424 != nullptr ||` added (a held object's logic is let through the fast path).
- binds.cpp, `mpEnterBind`: `&& !isHeldBy(player2, actor)` plus the new static `isHeldBy` above it.

Debug-only edits: powerups.cpp's fireball-hit log; cutscenes.cpp's zoom and window logs (`#ifdef MP_DEBUG`); debug.cpp: `MP_DEBUG_POWERUP_FLY`, `MP_DEBUG_POWERUP_AT` (+ `_AT_X/Y/Z`, `_AT_D`), `MP_DEBUG_POWERUP_WHO_PAD` (internal); debug_binds.cpp: `hold t=` lines with `MP_DEBUG_BINDS_HOLD` (+ HitSensor include). The header comment of debug.cpp does not list the new options yet.

## New fields
- MpState: none.
- MpDebug (end): `LiveActor* powerupTarget;` (MP_DEBUG_POWERUP_AT; reset in `mpDebugSceneEnd`).

## Doc rows for the main session (once the final reruns pass)
- WIP 32: done (zoom dropped, window names player 2's character). WIP 33: done (held objects run as their holder). WIP 36: Red Star done; coconuts/springs open. WIP 39: rumble channel shown by log (felt: Wii).
- Recipe rows to add: "Power-up: Red Star, Luigi flies" and "Fire Luigi lights a torch, Wii Remote 2 rumbles" (commands above); shell row: add the `hold` lines; Boo/Ice/Spring row: passed again in sandbox `forms`.
