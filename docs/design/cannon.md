# Player 2 uses cannons himself: design

## How the game's cannon works (Petari `Game/MapObj/MarioLauncher.cpp`)

- Wait: a "Bind" sensor (`ATYPE_MARIO_LAUNCHER_BIND`, auto-rush). The player touching it asks
  `ACTMES_AUTORUSH_BEGIN`; `doReady` binds "the player".
- Ready, PlayerIn (player animations), Prep: `doPrep` sets `mCameraTargetMtx` (the cannon's base
  matrix moved up 150 and, for a front cannon, forward 200), hides the player. Then `doAim`:
  sight layout at Wii Remote 1's pointer, `PointerGuidance_MarioLauncher` (asks Wii Remote 1 to
  point at the screen), `startLauncherCamera` (event camera `CAM_TYPE_DPD` on the cannon's
  target matrix), `resetCameraMan`, `setLauncherCameraAngle`, star pointer mode "MarioLauncher".
- Aim: sight at Wii Remote 1's pointer; A (`testSystemTriggerA` / `testCorePadTriggerA(0)`, both
  `MR::getWPad(0)`) fires through `doEject`: needs Wii Remote 1's pointer on screen, shoots along
  `calcWorldRayDirectionFromScreen(pointer 1)` (CameraContext view and fovy), `shakeCameraStrong`,
  ends the aim camera, starts the flight camera. B: `doReject`, `endLauncherCamera`,
  `resetCameraMan`.
- Flight: the shell flies, carries the player (`setPlayerBaseMtx` on `UpdateBaseMtx`), lands with
  `endBindAndPlayerJump`; `Land` ends the flight camera.
- The aim camera (`CameraDPD`, type UpdateWithTarget): eye = target position + target up * 120;
  axes = the target matrix's X/Y/Z; turned by the pointer (blended):
  front = M * RotX(-elev) * RotY(-bx * rangeX) * RotX(by * rangeY) * (0,0,1), likewise up.
  Front cannon: rangeX 0.8, rangeY 0.3, elev 0.62. Up cannon: 0.3, 0.3, pi/2.

## The mod today

`binds.cpp`'s `addRushSensor` keeps player 2 off cannon sensors; `player2.cpp`'s `isTravelling`
parks player 2 while player 1 is in a cannon (carried, back beside player 1 after landing).

## Design

1. **Player 2 may bind to a cannon** (`binds.cpp`, `addRushSensor`): the cannon sensor is
   refused only to a player whose partner is in a cannon (one player in a cannon at a time: the
   sight layout, the star pointer mode and the launcher camera events are the game's one each).
   Once bound, the existing machinery runs the cannon as player 2's: its nerve and control in
   player 2's scope (`mpEnterBind`, via `aiming.cpp`), its messages too (`interaction.cpp`),
   `p2Camera` set, so the launcher and flight event cameras run on player 2's camera
   (`camera.cpp`, since 2026-12-22; before, they were dropped and the mod computed an aim view).
   A and B in the cannon's scope read Wii Remote 2 already (`MR::getWPad` swap).
2. **Camera calls that bypass the event cameras**: `MR::resetCameraMan` resets player 2's camera
   while `p2Camera` is set; `MR::shakeCameraStrong` shakes player 2's half (`split.cpp`).
3. **Wii Remote 2's pointer for the cannon** (`cannon.cpp`, hooks inside `MarioLauncher` only):
   - each `li r3,0` that passes channel 0 to `isStarPointerInScreen`,
     `getStarPointerScreenPositionOrEdge` and `getStarPointerScreenPosition` (exeAim, doAim,
     doEject) becomes a call answering the channel: 1 in player 2's scope, else 0 (the struct
     return of `...OrEdge` is not touched this way);
   - `requestMarioLauncherGuidance` (Wii Remote 1's "point at the screen") and
     `startStarPointerModeMarioLauncher` (Wii Remote 1's cursor mode) not for player 2;
   - `doEject`'s `calcWorldRayDirectionFromScreen`: through player 2's view (CameraContext holds
     `split.p2View` for the call; `screenpos.cpp` already maps the screen position to the
     half whose view is set). Logs `[mp] player 2 fires a cannon`.
4. **The aim view in player 2's half**: the game's own aim camera (`CameraDPD`, event camera
   `CAM_TYPE_DPD`) on player 2's camera, with its narrow field of view (`MpState::splitFovy`).
   It asks for the pointer as a place on the whole screen: `aimPointingPos` (`cannon.cpp`) maps
   the half of the player who aims to it. Logs `[mp] player 2 aims a cannon` once per aim.
   (Until 2026-12-22 `mpCannonView` computed this view beside a camera of the mod's own.)
   The telescope frame (`MarioLauncherLayout`, a full-screen vignette) darkened player 1's
   half: its draw is moved to player 2's half (layout view shifted, scissor to the half).
   A RUSH_CANCEL while player 2 aims (parked for a cutscene, respawn) first runs `doReject`
   (sight and frame off, cannon shown), then `doLanding` as the game does.
5. **Player 1 in a cannon: as today.** Player 2 is carried (parked) and reappears beside player 1
   after the landing. Reasons: tested behaviour, player 1 keeps the full screen for the aim, and
   the pair arrives together. Player 2 can still use the cannon himself (alone) at any other
   time; player 1 cannot enter a cannon while player 2 is in one.

## Limits

- Two cannons of different aim ranges used at once share the aim camera's data (the chunk "launcher"): the last one to start sets the range for both.
- No "point at the screen" guidance for Wii Remote 2.
- The cannon's `Land` nerve ends the (never started) flight camera outside any scope: harmless.
- A shot that hits nothing for 360 frames kills player 2 (the game's abyss kill); the respawn
  puts him at player 1, then the cannon's let-go gives him its landing jump there.

## Test

`MP_DEBUG_BINDS=0x805847FC` (cannon vtable) with a new `MP_DEBUG_BINDS_CANNON`: player 2 held at
the cannon t=1200-1260 until bound; from t=1260 that player's pointer is in the centre of their
half (on screen), moved by `MP_DEBUG_BINDS_CANNON_X/Y`; A at t=1500 (the existing bind test
press) fires. No shaking. Bowser Jr.'s airship armada (`KoopaJrShipLv1Galaxy`), cannon at
(-19978 2584 -32622), `MP_DEBUG_BINDS_CANNON_Y=107.0f`: the shot lands on the next ship's deck.
