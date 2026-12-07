# cannon2 sandbox: status (stopped on request, 2026-12-07)

Task: cannons for player 2, the open limits (WIP 34 and 42, checklist row "Cannon"). Made from main at ced4cf8.
The sandbox compiles: `python scripts/build.py --check build/check-rel` gives `mod code: 0x806c0000-0x806cd5c0`.
Release code: 0xD300 (54.0 KB) before, 0xD5C0 (54.7 KB) now: +704 bytes.

Helper used for every run: `sh build/t.sh NAME UNTIL FRAMES LIMIT <build options>` (builds with `-D MP_DEBUG`, refuses to
run if a Dolphin without `dolphin-user` is running, saves the `[mp]` lines to `build/runs/NAME.txt`, prints the error
count). Logs of every run: `build/runs/*.txt`, contact sheets `build/runs/*.png`.
Common options below, called `$C`: `-D MP_DEBUG_STAGE=KoopaJrShipLv1Galaxy -D MP_DEBUG_BINDS=0x805847FC
-D MP_DEBUG_BINDS_X=-19978.0f -D MP_DEBUG_BINDS_Y=2584.0f -D MP_DEBUG_BINDS_Z=-32622.0f -D MP_DEBUG_BINDS_CANNON`,
Until `test done`, Limit 300-400. All runs below: 0 error lines.

## Design decision (read first)

The task's item 5 says player 2 must not be parked while player 1 is in a cannon, and asks for both players in two
cannons at once. Done that way:
- Split screen on (30 fps, 60 fps, Auto): player 1's cannon no longer parks player 2 (`player2.cpp` `isTravelling`);
  both players may be in two cannons at once (`binds.cpp` `addRushSensor` refuses nothing then). Player 1 aims in the
  left half: the game's aim camera there, its pointer remapped to that half (`cannon.cpp` `aimPointingPos`), its
  telescope frame and pointer guidance drawn in the left half.
- Split screen "Off": as before, player 1's cannon carries player 2 (parked), and one player in a cannon at a time.
  Player 2's own cannon turns the split on for the whole time he is bound to it (getting in, aim, flight), in Auto
  mode, and off again after the landing (item 2's choice; reason: every split-screen piece of the cannon then works
  unchanged, nobody waits, and the rule is recomputed every frame from player 2's bind, so a respawn, let-go or park
  ends it: no hang possible).
If the main session prefers the old "player 1's cannon carries player 2" also while split, revert the `isTravelling`
line and the `addRushSensor` condition; the rest still works.

## Per item

1. Shot that hits nothing (360-frame kill), let-go jump at the respawn: DONE AND TESTED. The respawn lets go of the
   cannon standing: `doLanding`'s `endBindAndPlayerJump` becomes `endBindAndPlayerWait` when the cannon's nerve is
   Kill. Either player. The respawn spot itself is the normal one (250 above the partner's last safe spot), like every
   other death, chosen over the game's own miss because the game's miss restarts the stage.
   - Before (baseline, same build without the fix): `$C -D MP_DEBUG_BINDS_CANNON_Y=-200.0f`, run `base-miss`:
     `player 2 down: respawning at partner` t≈1861, then p2 (-28334 1347 -28443) moving off, y 1585, 980, -417, -1117
     (off the ship), and a second `player 2 down: respawning at partner` after `test done`.
   - After: run `miss`, same options: `player 2 aims a cannon`, `player 2 fires a cannon at (624 28)`,
     `player 2 down: respawning at partner`, `player 2 lets go`, t=1880 p2 (-28334 651 -28181), t=1900-2080 p2
     (-28326 538 -28223) standing 80 from p1, no second `down`.
   - Player 1 the same (`p1miss`, `-D MP_DEBUG_BINDS_WHO=1 -D MP_DEBUG_BINDS_CANNON_Y=-200.0f`): `player 1 down`,
     `player 1 lets go`, t=1900 p1 (-28290 538 -28301) standing.
   - Frames of the respawned player standing were not judged (no FRAMES=1 run of `miss`).
2. Split "Off": DONE AND TESTED (log and frames). Run `off`: `$C -D MP_DEBUG_BINDS_CANNON_Y=107.0f -D MP_DEBUG_SPLIT=0
   -D MP_DEBUG_BINDS_CANNON_P1_X=-19728.0f -D MP_DEBUG_BINDS_CANNON_P1_Y=2600.0f -D MP_DEBUG_BINDS_CANNON_P1_Z=-32622.0f`
   (player 1 put 250 beside the cannon: with player 1 far away and split off, the cannon is clipped and player 2 never
   binds; real play has both on one screen). Lines: `split 0` until t=1234, `t=1234 ... split 1` (bound), `player 2
   aims a cannon`, `player 2 fires a cannon at (624 335), direction (0 319 -947)`, flight, (shot missed, see below)
   `player 2 down`, `lets go`, `t=1862 ... split 0`. Frames (`build/runs/off.png`): full screen with both HUDs at
   1380, split from 1463, aim view with sight in player 2's half 1629-1711. Untested: split Off with player 1 in a
   cannon (player 2 should be parked as before) and player 1 refused a second cannon while player 2 is in one.
3. Field of view of player 2's aim view: DONE AND TESTED. Player 2's half eases to 40 degrees as CameraDPD does;
   split.cpp swaps the field of view with the view (`mpUsePlayer2View`/`mpUsePlayer1View`), so drawing, clipping and
   the shot ray use it. While player 1 is in a cannon, player 2's half keeps its own field of view. Same pointer spot,
   same shot (the test now also sets Wii Remote 1's raw pointer, which turns player 1's aim camera):
   - Y=210: `p1cannon` (`-D MP_DEBUG_BINDS_WHO=1 -D MP_DEBUG_BINDS_CANNON_Y=210.0f`) `player 1 fires ... direction
     (0 34 -999)`, t=1840 p1 (-19978 3196 -46374); `p2y210` (`-D MP_DEBUG_BINDS_CANNON_Y=210.0f`) `direction
     (0 33 -999)`, t=1840 p2 (-19978 3189 -46334).
   - Y=-200: p1 (`p1miss`) t=1840 (-19978 15227 -37991); p2 (`miss`) (-19978 15226 -37992); p2 before the fix
     (`base-miss`) (-19978 15421 -37495), 500 off.
   - X=100: p1 (`p1x100`) `direction (489 506 -709)`, t=1800 (-14148 8775 -41284); p2 (`p2x100`) `(491 505 -708)`,
     (-14115 8762 -41271).
4. Guidance for player 2: WRITTEN, RUN, FRAMES NOT JUDGED. Player 2's cannon now asks the game's guidance for Wii
   Remote 2 (`mIsActiveRequest2P`: its "2P" frame while Wii Remote 2 points off the screen). The guidance layout is
   drawn in a half while split (player 1's parts in player 1's half, only the 2P frame: player 2's half), scaled 0.75
   so its text box fits a half. Run `guide` (`$C -D MP_DEBUG_BINDS_CANNON_Y=107.0f -D MP_DEBUG_BINDS_CANNON_LATE=1450`:
   pointer 2 off screen t=1260-1449) finished with 0 errors; its contact sheet `build/runs/guide.png` (frames
   1480-1690) was made but NOT looked at: next step is to look at it (2P frame in the right half?). The 0.75 scale of
   player 1's "Aim with ... and press A" box was also not seen yet (before the scale it was cut at the left edge of
   player 1's half: frame 1640 of run `two`). The "aim with the pointer" message itself for player 2 is not done:
   it is the guidance's 1P part, which tests Wii Remote 1's pointer (`checkRequest1P`); it would need either a second
   StarPointerGuidance layout for player 2 or `checkRequest1P`'s `isStarPointerInScreen(0)` calls answered with
   channel 1 while the request came from player 2 (two `kmCall`s and a flag), and player 1 could not have his own
   guidance at the same time.
5. - Both players in two cannons at once (split): TESTED. Run `two`: `$C -D MP_DEBUG_BINDS_CANNON_Y=107.0f
     -D MP_DEBUG_BINDS_CANNON_P1_X=-26200.0f -D MP_DEBUG_BINDS_CANNON_P1_Y=934.0f -D MP_DEBUG_BINDS_CANNON_P1_Z=-30100.0f`:
     t=1240 p1 and p2 `bound 1`, `player 2 aims a cannon`, p1 `cam 1`, `player 1 fires ... direction (949 314 0)`,
     `player 2 fires ... direction (0 315 -949)` (same elevation), both fly, both killed t≈1860 (missed), both
     `respawning at partner`, both `lets go`, both standing at y 538 from t=1900. Frames: aim views with sights in both
     halves (1560-1640). The telescope frame was not visible in any frame (neither before nor after the change).
   - Player 1 in a cannon while player 2 walks: TESTED. `p1cannon` above: p2 `parked 0` throughout, split stays,
     p2 in place at (-28330 538 -28301); frames: player 1's aim view in the left half with its sight and guidance,
     player 2's half normal.
   - B (leave the cannon), "Up" cannon, 30 fps mode (`-D MP_DEBUG_SPLIT=1`): NOT RUN. The B option is written
     (`-D MP_DEBUG_BINDS_CANNON_B`: B at t=1400 instead of A at 1500). Up cannons (found with `build/arg0.py`):
     BattleShipGalaxy scenario 2, MarioLancherLecture2Zone, galaxy position (36026, -19094, 36378), no switch; the two
     in MarioLancherLecture3Zone need switches. Suggested: `-D MP_DEBUG_STAGE=BattleShipGalaxy -D MP_DEBUG_SCENARIO=2
     -D MP_DEBUG_BINDS=0x805847FC -D MP_DEBUG_BINDS_X=36026.0f -D MP_DEBUG_BINDS_Y=-19094.0f -D MP_DEBUG_BINDS_Z=36378.0f
     -D MP_DEBUG_BINDS_CANNON -D MP_DEBUG_BINDS_CANNON_X=100.0f -D MP_DEBUG_BINDS_CANNON_Y=-100.0f`, once with
     `_WHO=1`, and compare the two `fires ... direction` lines.
- Final reruns (regression, the three cannon rows, pointer row, pull star row): NOT RUN.

## Must know

- The fixed field of view changes where a pointer spot sends player 2: the recipe "Luigi in a cannon" with
  `_CANNON_Y=107` no longer lands on the next ship (direction (0 319 -947), flies over it and is killed at t≈1860).
  Player 1 with scripted raw pointer and `_Y=210` flies under it. A new Y for the recipes is needed; estimate from the
  two runs: about `_CANNON_Y=122`-`125` (untried). The recipe "Mario in a cannon, Luigi along" no longer parks Luigi
  while split (expected now: `parked 0`); with `-D MP_DEBUG_SPLIT=0` it should still park him.
- Test change: cannon tests now set Wii Remote 1's raw pointer (`WPadPointer`) to the star pointer's spot, so player
  1's aim camera no longer follows Dolphin's mouse pointer: player 1's results are now repeatable and differ from the
  old recipe lines.
- Player 1's camera shake when he fires (`setShakeOffset` in the shared projection) probably also shakes player 2's
  half for a moment: not checked.
- With split "Off", a player 2 far from player 1 is in the clipped part of the world (objects there do not run).
  Not new, but any split-Off test must keep player 1 near the object.
- The "P2" pointer star at the split line in player 1's half (WIP 5) shows in most frames of these runs.

## Changed files

- `src/cannon.cpp`: header comment; `mpInCannon`; `requestGuidance` (2P request for player 2); `mpCannonView`
  (field of view); `shotDirection` (debug log for both players, with the direction); `drawInHalf` (new, with scale),
  `drawTelescope` (either player's half), `drawGuidance` (new); `landJump` (new); `aimPointingPos` (new).
- `src/split.cpp` (not in my list; hazards owns its 2D part): `setFovy` (new), field of view swapped in
  `mpUsePlayer2View`/`mpUsePlayer1View`; `split->active` also while player 2 is in a cannon with "Off";
  `everyFrame` treats "Off" as Auto.
- `src/player2.cpp`: `isTravelling` parks player 2 for player 1's cannon only with split "Off" (and its comment).
- `src/binds.cpp`: `addRushSensor` refuses a cannon only with split "Off" while the partner is in one (and comments).
- `src/debug/debug_binds.cpp`: Wii Remote 1's raw pointer scripted in cannon tests; new options
  `MP_DEBUG_BINDS_CANNON_LATE=T`, `MP_DEBUG_BINDS_CANNON_B`, `MP_DEBUG_BINDS_CANNON_P1_X/_Y/_Z`.
- `include/mp.hpp`: `MpState::cannonFovy[2]` (at the end); declaration of `mpInCannon`.

## New hooks (all pass `python -I scripts/check_hooks.py --all`; still the 9 known flags)

- `kmCall(0x801FAF9C, landJump)`: `MarioLauncher::doLanding`'s call of `MR::endBindAndPlayerJump`.
- `kmCall(0x8009836C, aimPointingPos)`: `CameraDPD::calc`'s call of `MR::getCorePadPointingPos`.
- `kmWritePointer(0x805C5450, drawGuidance)`: `StarPointerGuidance`'s vtable entry for draw (`LayoutActor::draw`).
- Changed, same address: `kmWritePointer(0x805847D8, drawTelescope)` (now either player's half).

## New fields

- `MpState::cannonFovy[2]` (f32): [0] player 2's half's field of view, [1] player 1's kept while player 2's view is set.
- No `MpDebug` fields.

## Doc rows for the main session (once the rest is tested)

- WIP 34: items 1 and 3 done; item 2 done (split on while player 2 is in a cannon); item 4 partly (2P frame only).
- WIP 42: two cannons at once and player 1's cannon with player 2 free tested; B, Up, 30 fps still open.
- checklist "Cannon", features.md cannon row, design/cannon.md "Limits" and section 5, architecture.md (player2.cpp:
  parked for player 1's cannon only with split Off).
