# Sandbox `pointer2`: status when stopped (2026-12-07)

Made from main at ced4cf8. Stopped on the coordinator's order mid-task. Sources compile: `python scripts/build.py --check build/check-rel` gives release `0xd380` (54.9 KB; before: `0xd300`, so +128 bytes). No test Dolphin left running. Logs of the runs: `work/logs/`, pictures: `work/item1/`, `work/item2/`.

## Per item

### 1. "P2" pointer star at the split line (WIP 5): cause found, harness fixed, tested
- Cause: not the mod. The test Dolphin's Wii Remote 2 has no IR mapping (`scripts/dolphin-test.sh`'s `WiimoteNew.ini`). An unmapped Dolphin IR points at the screen centre (416 193) whenever the test window has the mouse or the focus (the user's mouse passing over a test window; it also moves Wii Remote 1's pointer, which is mapped to the mouse cursor). The game then draws Wii Remote 2's cursor there: at the split line (also over Mario in a full-screen cutscene). It is drawn whole, not clipped. The mod draws it where Wii Remote 2 points, in either half (the star bits test's scripted Wii Remote 2 and the pull star test show it in Luigi's half).
- Evidence (`-D MP_DEBUG_POINTER_WATCH`, new): Honeyhive run, `pointer watch t=1089 Wii Remote 1: at (495 150) in screen 1` and `Wii Remote 2: at (416 193) in screen 1` flip in and out on the same frames (t=1089 in, t=1209 out) as the mouse crosses the window; frame 1420 shows the P2 star at the split line.
- Fix (harness only, `scripts/dolphin-test.sh`): `IR/Hide = !`F9`` under `[Wiimote2]` (setup heredoc) plus a `sed` in `run` that adds it to an existing profile. Before/after with `EXTRA_C='Dolphin.Input.BackgroundInput=True'` (keeps the input gate open; do not reuse: it lets the user's keyboard into the test game, one run got the HOME menu): before `Wii Remote 2: at (416 193) in screen 1` from t=622, after `Wii Remote 2: at (0 0) in screen 0` throughout. Frames: `work/item1/before-after-f880.png` (P2 at the centre before, none after), `work/item1/before-f1300.png`.
- Build: `python scripts/build.py -D MP_DEBUG -D MP_DEBUG_STAGE=EggStarGalaxy -D MP_DEBUG_END=1150 -D MP_DEBUG_POINTER_WATCH`, run `UNTIL='test done' FRAMES=1 sh scripts/dolphin-test.sh run 200`.
- Real Wii: check that Wii Remote 2's cursor shows where it points, in either half, and hides when pointed away.
- Note for main: the main folder's own profile gets the line on its next `run` once this script is merged.

### 2a. Wii Remote 2's cursor as the hand (WIP 9): done, tested
- `binds.cpp` `controlCursor`: Wii Remote 2's cursor becomes `StarPointerKind_HandPointer` while player 2's beam has a pull star in view (`mTarget`) or holds player 2, otherwise the star; the game's layout `DPDPointerSub` has the hand with "P2".
- Test: pull star player 2 recipe (`-D MP_DEBUG_BINDS=0x80580AB0 -D MP_DEBUG_BINDS_BESIDE=700.0f -D MP_DEBUG_BINDS_POINT`, StarDustGalaxy, FRAMES=1). Lines: `point t=1220: pointer 2 ... | cursor 1`, `cursor 0` at t=1260 (the game's own gap between the decided star and the bind, the same for Wii Remote 1), `cursor 1` from t=1280 with `p2 ... bound 1`, `bound 0` by t=1700, 0 errors. Frames: `work/item2/hand-sheet.png` (P2 hand over the pull star and in the bubble, Luigi's half).
- Not shown: the closed hand (A held). The scripted A comes after the star pointer reads the remotes, so the cursor never sees it (same for Wii Remote 1). Real Wii check.

### 2b. Wii Remote 1 spinning player 2's beam (WIP 9): done, tested A/B
- `bubbles.cpp`: two more redirects for player 2's beam (its logic runs in player 2's scope): the stroke (`calcStarPointerStrokeRotateMoment`) and `isStarPointerPointing` in `GCapture::exeHold` take Wii Remote 2 through the camera of its half. A/B switch `MP_DEBUG_BINDS_STROKE_OFF`.
- New test `MP_DEBUG_BINDS_STROKE` (with POINT): A let go at t=1400 (beam's Hold nerve `0x806a07f0`), Wii Remote 1 strokes t=1420-1479, Wii Remote 2 t=1480-1539 (scripted speed `mScreenVel`, a written pointer has none).
- Without the fix (`work/logs/stroke-off.log`): `spin` 24 → 164/1000 under Wii Remote 1, Wii Remote 2 nothing (192 → 129, decaying).
- With the fix (`work/logs/stroke-on.log`): Wii Remote 1 nothing (24 → 16), Wii Remote 2 15 → 198/1000. 0 errors.
- Build: `-D MP_DEBUG -D MP_DEBUG_STAGE=StarDustGalaxy -D MP_DEBUG_BINDS=0x80580AB0 -D MP_DEBUG_BINDS_BESIDE=700.0f -D MP_DEBUG_BINDS_POINT -D MP_DEBUG_BINDS_STROKE`, `UNTIL='test done' FRAMES=0 ... run 250`.

### 2c. Pull star behind the ground for player 2 (WIP 9): bug found, in progress (not fixed)
- New test option `MP_DEBUG_BINDS_POINT_HIDE=h` (with POINT): the player is not moved; t=1200-1499 the pull star is held h above where they stand and 600 ahead as their camera looks.
- `-D MP_DEBUG_BINDS_POINT_HIDE=-500.0f` (player 2, `work/logs/hide-500-who2.log`): FAILS, player 2 grabs the star through the ground: `point t=1211: pointer 2 ... depth 800000 | target ... 2328 deep | cursor 0`, `t=1212 ... depth 1324 ... cursor 1`, `p2 ... bound 1` at t=1280.
- Control `-D MP_DEBUG_BINDS_WHO=1` (`work/logs/hide-500-who1.log`): player 1 never grabs it: depth stale 1533 at t=1211, then 1393 against 2271 deep, `cursor 0`, `bound 0`.
- Cause so far: on the first frame(s) after Wii Remote 2's pointer comes into the screen, its depth read after player 2's half gives the far value (800000, cleared depth); from the next frame it is right. The beam takes the star in that one frame and keeps it (the pull star stays "requested"). Wii Remote 1 (read after half 0) never shows this. The same first-frame far read is in the main folder's star bits log `build/test/fix/s-starbits.txt` (t=1260 and t=1420: `Wii Remote 2 ... depth world (-677616 -88929 -366866)`).
- Not yet known: why the first half-1 read is far. Ideas looked at: `screenpos.cpp` `setStarPointerDrawSyncToken` / `peekPointerDepth` / `movePointer`; the DrawSyncManager breakpoint logic (`Petari/src/Game/System/DrawSyncManager.cpp`). Next step was a debug ring buffer in `MpDebug` recording each peek (frame, token half, channel, z) and each `movePointer` (half, drawReady) for t=1205-1216, to see which token produced 800000. A cheap guard regardless of the cause: in `movePointer`, ignore a read that gives the far value (zDepth 0xFFFFFF) on a pointer's first in-screen frame, or in `isPointing` (binds.cpp) refuse Wii Remote 2 on its first in-screen frame.
- Also an "above" control (`HIDE=600.0f`, `work/logs/hide600.0f.log`): grabbed, as it should be.

### 3. WIP 16: capsule planets, 30 fps, dying on the beam: not tested
- Capsule planets: Space Junk (StarDustGalaxy) `GCaptureTutorialZone` has three `BlueStarCupsulePlanet` (vtable `0x8057C00C`) at (-9073 -27828 -18859), (-6511 -27152 -19024), (-4674 -26466 -17615). Expected problem from the code: `BlueStarCupsulePlanet::isPointable` (0x801B9280) reads `MR::getPlayerPos()` directly (player 1), so player 2 alone far from player 1 cannot point one. Suggested fix: hook it and answer "pointable for either player" (run it again in `mpEnterPlayer2` scope). Not written.
- Test to run: `-D MP_DEBUG_BINDS=0x8057C00C -D MP_DEBUG_BINDS_X=-6511.0f -D MP_DEBUG_BINDS_Y=-27152.0f -D MP_DEBUG_BINDS_Z=-19024.0f -D MP_DEBUG_BINDS_BESIDE=700.0f -D MP_DEBUG_BINDS_POINT`.
- 30 fps: the pull star p2 recipe with `-D MP_DEBUG_SPLIT=1`. Not run.
- Dying on the beam: new option `MP_DEBUG_BINDS_KILL=T` (with POINT) written and compiles, not run: player 2 `forceKill(0)` at t=T (`bind t=...: player 2 killed, bound 1`), then every step from t=1200 runs again from t=T+200 (`second round`). Suggested: `-D MP_DEBUG_BINDS_KILL=1320 -D MP_DEBUG_END=2600`; expected `player 2 down: respawning at partner`, `player 2 lets go`, `bound 0`, then in the second round `bound 1` again.

### 4. WIP 41 star bits (split line, 30 fps, spin, reach): not started
### 5. Checklist "Star pointer (Wii Remote 1) with split screen": not started
### Final reruns (regression, star bits, feed, pull star rows, pointer, bubble): not run on the final code
The pull star player 2 recipe passed on this code (item 2a run). The regression was not run since the changes.

## Hooks added
| Address | Kind | File | Replaces |
|---|---|---|---|
| 0x805C56E8 | kmWritePointer | binds.cpp | `StarPointerLayout` vtable: `control` (0x80388430): Wii Remote 2's cursor kind |
| 0x801E07C8 | kmCall | bubbles.cpp | `GCapture::addRotateAccelPointing`'s call of `MR::calcStarPointerStrokeRotateMoment` |
| 0x801E000C | kmCall | bubbles.cpp | `GCapture::exeHold`'s call of `MR::isStarPointerPointing` |

`python -I scripts/check_hooks.py --all`: 284 hooks, the 9 known flagged ones only; the three new ones `ok`.

## New fields (debug only, end of `MpDebug`)
- `u32 pointerWatch[2]` (MP_DEBUG_POINTER_WATCH)
- `f32 bindHideSpot[3]` (MP_DEBUG_BINDS_POINT_HIDE; MP_DEBUG_BINDS_STROKE: player 1's spot)
No new `MpState` fields.

## Changed files
- `src/binds.cpp` (controlCursor, include, header comment)
- `src/bubbles.cpp` (two kmCalls behind `MP_DEBUG_BINDS_STROKE_OFF`, header comment)
- `src/debug/debug_pointer.cpp` (`MP_DEBUG_POINTER_WATCH`)
- `src/debug/debug_binds.cpp` (`_POINT_HIDE`, `_STROKE`, `_KILL`, cursor kind in `point` lines, `point` lines every frame t<1216)
- `include/mp.hpp` (two `MpDebug` fields)
- `scripts/dolphin-test.sh` (Wii Remote 2 IR hidden)

## Doc rows for the main session (once finished)
- WIP 5: cause is the harness (see item 1); close it after the merge, real-Wii check stays on the user list.
- WIP 9: hand done, stroke done; "behind a planet" is a real bug (first-frame far depth for Wii Remote 2), open.
- testing.md: options `MP_DEBUG_POINTER_WATCH`, `MP_DEBUG_BINDS_POINT_HIDE`, `MP_DEBUG_BINDS_STROKE` (+ A/B `MP_DEBUG_BINDS_STROKE_OFF`), `MP_DEBUG_BINDS_KILL`.
- test-recipes.md row: | Pull star: only Wii Remote 2 spins player 2's beam | StarDustGalaxy | `-D MP_DEBUG_BINDS=0x80580AB0 -D MP_DEBUG_BINDS_BESIDE=700.0f -D MP_DEBUG_BINDS_POINT -D MP_DEBUG_BINDS_STROKE` (add `-D MP_DEBUG_BINDS_STROKE_OFF` for the A/B run) | `test done: binds` | 0 | 250 | `spin` lines: beam nrv `0x806a07f0` (Hold) from t=1410; t=1420-1470 (Wii Remote 1) the spin only falls (24 to 16/1000); t=1480-1530 (Wii Remote 2) it rises (15 to 198/1000). With `_OFF`: Wii Remote 1 raises it (24 to 164), Wii Remote 2 does nothing (sandbox `pointer2`) |
