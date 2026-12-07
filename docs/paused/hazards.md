# Sandbox `hazards`: status (stopped on the coordinator's request, 2026-12-07)

Made from main at ced4cf8. All testing stopped; no Dolphin of this sandbox runs. The sandbox compiles:
`python scripts/build.py --check build/check-rel` gives `mod code: 0x806c0000-0x806cd300 (0xd300 of 0x10000 bytes)`
(release 54.0 KB, unchanged from main: the one release change is a single call). `python -I scripts/check_hooks.py --all`: no new hooks.

Run logs: `build/runs/NAME.txt` (the `[mp]` lines), `NAME.build.txt`, contact sheets `NAME.png`, full frames `NAME-fN.png`.
Runner scripts (sandbox only, not for merging): `build/tools/t.sh`, `build/tools/t2.sh` (build, user-Dolphin check, run with `UNTIL='test done'`, save lines, sheet), `build/tools/findargs.py`, `build/tools/findfloor.py` (scan stage and object archives for area args and collision floor codes).

## Changed files

| File | Change |
|---|---|
| `src/respawn.cpp` | `mpRespawnIfPending`: `actor->getMario()->stopJump();` after `closeStatus`. Release code. A player who died in a lava hop kept the hop's jump after the respawn and flew about 1000 units up before landing beside the partner (run `lava-p2`: y -20655 -> -21635 -> back, landed t=1310); with it the respawned player lands at once (run `lava-p2b`: landed t=1230). No hook. Rerun the regression after merging (not run after this change). |
| `include/mp.hpp` | `MpDebug`, at the end: `f32 spot[3]; f32 spotUp[3]; u32 spotFrame;` (debug only). Declaration `void mpDebugAreasInput();` |
| `src/debug/debug.cpp` | In `debugInput`: `#ifdef MP_DEBUG_AREAS mpDebugAreasInput(); #endif` (3 lines) |
| `src/debug/debug_areas.cpp` | New test `MP_DEBUG_AREAS=8` (spot test, header comment lists its options); `mpDebugAreasInput`; `spotFrame` reset in `mpDebugAreasSceneEnd` |
| `src/debug/debug_hazards.cpp` | WIP 11 fixed (`down` counts lives spent, not the pending flag: a respawn's flag can be set and cleared between two test frames); `MP_DEBUG_HAZARD_BOTH` (the other player held 110 beside the test player in the same hazard, back to their spot after each turn); kinds `CrystalCageMoving` and `FlameGun` added; BeamGoRoundBeam held at the beam's own sensor (its middle missed the beam by 1100; this last change is untested) |

No new hooks, no new `MpState` fields (only the three `MpDebug` fields above).

## The spot test (`-D MP_DEBUG_AREAS=8`)
At t=1200 (later than the other area tests: flyin.cpp puts a player 2 far below player 1 back above them for 180 frames after the fly-in) one player (`_WHO`, default 2) is put at a spot: `_X/_Y/_Z`, or with `_FIND=code` the nearest floor with that collision floor code (rays along "up" on a grid, `_RANGE` 8000, `_STEP` 250, at least `_APART` 1500 from the other player). Options `_UP`, `_LIFE`, `_AGAIN`, `_OTHER_X/Y/Z`, `_BESIDE`, `_SWIM` (scripted Wii Remote: stick, A strokes, Nunchuk Z dive, two shakes, A held), `_SPIN`, `_LEAVE=n`, `_FRAMES`. Every 10 frames per player: `[mp] spot t=N pK (x y z) life L st S floor F sink K swim W air A under U ground G plane P up (..)/100 | pending D lives N camwater C` (st: Mario status, 6 swim, 9 fire dance; floor 10 fire, 25 sink death). `under` (mDrawStates.mIsUnderwater) always read 0: not a useful field. Ends with `test done: areas 8`.

## Item 1: lava, cold water, quicksand, poison, black hole: DONE and tested (all errors 0, `FRAMES=0`)
Build `python scripts/build.py -D MP_DEBUG -D MP_DEBUG_STAGE=<S> -D MP_DEBUG_AREAS=8 <opts>`, run `UNTIL='test done' FRAMES=0 sh scripts/dolphin-test.sh run 250`.
- Lava, Luigi (`lava-p2b`): HellProminenceGalaxy, `-D MP_DEBUG_AREAS_FIND=10 -D MP_DEBUG_AREAS_FRAMES=400`. `spot: 4225 rays, floor code 10 found`; p2 `st 9 floor 10`, life 3->2 (t=1024) ->1 (t=1112), `player 2 down: respawning at partner` (t=1199), p2 lives 4->3, lands beside p1 by t=1230; p1 `st 0`, life 3, lives 4 throughout.
- Lava, Mario (`lava-p1`): same with `-D MP_DEBUG_AREAS_WHO=1`: p1 burns, `player 1 down: respawning at partner`, game lives 4->3, p1 put above p2; p2 untouched.
- Cold water (Freezeflame's freezing water is a WaterCube with Obj_arg1=1, IceMountainZone), Luigi (`cold-p2`): IceVolcanoGalaxy, `-D MP_DEBUG_AREAS_X=14800.0f -D MP_DEBUG_AREAS_Y=-20976.0f -D MP_DEBUG_AREAS_Z=3049.0f -D MP_DEBUG_AREAS_UP=250.0f -D MP_DEBUG_AREAS_FRAMES=600`: p2 `st 6 swim 1`, life 3->2->1 every ~120 frames, `player 2 down: respawning at partner`, p2 lives 3; p1 (45900 away) life 3 air 3600. Mario (`cold-p1`, `_WHO=1`): the same for p1, p2 untouched.
- Quicksand (Dusty Dune's QuickSand2DZone, floor code 25), Luigi (`sand-p2`): SandClockGalaxy, `-D MP_DEBUG_AREAS_FIND=25 -D MP_DEBUG_AREAS_X=8040.0f -D MP_DEBUG_AREAS_Y=-138880.0f -D MP_DEBUG_AREAS_Z=72508.0f -D MP_DEBUG_AREAS_FRAMES=600`: p2 `plane 1 floor 25 sink 92`, `sink 212`, `player 2 down: respawning at partner` (t≈1270), back beside p1 113000 away; p1 never `sink` > 0. Mario (`sand-p1`, `_WHO=1 _FRAMES=400`): `player 1 down: respawning at partner`, p2 never sinks.
- Poison swamp: the game has none. No collision table in ObjectData or StageData has floor code 18 (SinkPoison) or 17 (Sink) (`build/tools/findfloor.py`). Nothing to test.
- Black hole, Luigi alone (`bh-p2`): EggStarGalaxy, `-D MP_DEBUG_AREAS_X=-17079.0f -D MP_DEBUG_AREAS_Y=-12212.0f -D MP_DEBUG_AREAS_Z=-9523.0f -D MP_DEBUG_AREAS_UP=0.0f -D MP_DEBUG_AREAS_FRAMES=300` (700 from SoramameZone's hole, range 750): swallowed within 10 frames, `player 2 down: respawning at partner`, p2 lives 3; p1 (15000 away) life 3, lives 4. (Not run for Mario alone; area test 3 covers the hole staying active.)

## Item 2: swimming: DONE for the log and frames, shell underwater NOT rerun
`swim-p2` (FRAMES=1): HeavenlyBeachGalaxy, `-D MP_DEBUG_AREAS_X=-3000.0f -D MP_DEBUG_AREAS_Y=-1800.0f -D MP_DEBUG_AREAS_Z=0.0f -D MP_DEBUG_AREAS_UP=0.0f -D MP_DEBUG_AREAS_SWIM -D MP_DEBUG_AREAS_LEAVE=620 -D MP_DEBUG_AREAS_FRAMES=700 -D MP_DEBUG_CAMERA`, run 400. p2 `st 6 swim 1 camwater 1`, air 3600 -> 2905 (p2 only), p1 on land `swim 0 air 3600 camwater 0`; after `p2 put beside the other` (t=1820) p2 `swim 0 camwater 0`. Frames (`swim-p2.png`, `swim-p2-f1700.png`): Luigi's half under water (filter, marine snow, his AIR meter), Mario's half normal. `swim-p1` (`_WHO=1`): mirror image (`swim-p1-f1700.png`: Mario's half under water, Luigi's normal). Note: after player 1 is put on land the game's camera still reported in water at t=1900 (`camwater 1`): the game's own camera after a teleport, not judged further. Not done: the shell under water (the existing recipe "Luigi carries and throws a shell" covers it in the log; WIP 33 stays: the shell follows Mario's water state). The Wii Remote's feel stays a real-Wii check.

## Item 3: 2D sections, gravity, camera areas: IN PROGRESS
- Dusty Dune 2D: `sand-p2` shows `plane 1` for player 2 alone (no camera lines in that run).
- Dreadnought CanonTurnOverZone (`dread-in`, frames, run killed by the stop before its sheet was written): CannonFleetGalaxy, `-D MP_DEBUG_AREAS_X=-12064.0f -D MP_DEBUG_AREAS_Y=6356.0f -D MP_DEBUG_AREAS_Z=16097.0f -D MP_DEBUG_AREAS_FRAMES=600 -D MP_DEBUG_CAMERA`: p2 stands in the 2D room `plane 1` 50877 from player 1. Judge its camera lines in `build/runs/dread-in.txt` (`plane 1 forward ...`); the frames were lost.
- Melty Molten 3 (`m3-in`, `m3-both`): the spot (15017 -3226 -33074, the PlaneModeCube's middle) is deadly: the put player went down within 10 frames (in `m3-both` both went down on one frame and both respawned: no stage restart). Next: `-D MP_DEBUG_AREAS_FIND=0 -D MP_DEBUG_AREAS_RANGE=3000` with the same X/Y/Z (gravity there points +y), then `_BESIDE`.
- Not run: `dread-both`, `sand-cam`, `dark-in` (DarkRoomGalaxy PhantomDarknessRoomZone 2D, spot (6500 -10300 13700)), BattleShipGalaxy 3 UfoGravityTurnOverZone, the gravity flip with the arrows (ArrowSwitch, CanonTurnOverZone local (5550 1447 80): `_SPIN` beside it, galaxy about (-5477 9953 16097)). Commands for all of them: `build/tools/batch3.sh`.
- Camera areas: researched only. Player 2's camera ignores CubeCameraBox areas. A fix for fixed-direction (parallel) areas would read the area at player 2 (`MR::getAreaObj("CubeCamera", pos)`), make the chunk id (`CameraParamChunkID_Tmp::createCubeID(area->mZoneID, area->mObjArg0)`), get the chunk from CameraManGame's `mChunkHolder`, and for a CameraParallel take `mAngleA/B` from its general params (CamTranslatorParallel::setParam) as player 2's forward. Estimated 300 to 400 bytes; not written. No frame evidence yet of where the chase camera looks bad.
- Ghostly: PhantomGalaxy has no PlaneModeCube; galaxies with 2D sections: BattleShip 3, CannonFleet 1, CosmosGarden (RabbitMazeZone), DarkRoom 1 (three), HellProminence 2 and 3, KoopaBattleVs1/2/3, SandClock 1, TeresaMario2D 1 (`python -I scripts/stageobjects.py PlaneModeCube`).

## Item 4: long hazards: MOSTLY DONE
Build `-D MP_DEBUG -D MP_DEBUG_STAGE=<S> -D MP_DEBUG_HAZARD [opts]`, run `UNTIL='test done' FRAMES=0 ... run 300`, all errors 0.
- WIP 11 fixed and tested (`hz-melty`, HellProminenceGalaxy): `hazard RESULT FireBar: held p2 touched 179 frames, hit 2, down 0 (life 3->1) | other p1 touched 0, hit 0, down 0`; `hazard RESULT LavaGeyser: held p2 touched 268 frames, hit 2, down 1 (life 1->1) | other p1 touched 0, hit 0, down 0` with `player 2 down: respawning at partner` (the death is now counted); `all hazards tested`.
- WIP 22, two players in one hazard (`hz-melty-both`, `-D MP_DEBUG_HAZARD_BOTH`): `hazard RESULT FireBar: held p2 touched 175 frames, hit 2, down 0 (life 3->1) | other p1 touched 172, hit 2, down 0 (life 3->1)`: the bar's sensor reaches each in turn (turn lines: p2 touched t=1020-1060, p1 t=1040-1070, again t=1200-1240 / 1220-1250). LavaGeyser: `player 2 down`, `player 1 down`, both respawned, one `created` line only.
- SearchBeamer (`hz-armada`, KoopaJrShipLv1Galaxy): `held p2 touched 0 frames, hit 3, down 2 | other p1 touched 0, hit 0`: p2 alone is shot (p1 8700 away untouched). ElectricRail there: `touched 656 frames, hit 4, down 2 | other p1 touched 0`.
- ElectricRail and ElectricRailMoving (`hz-battle2`, BattleShipGalaxy scenario 2): `touched 640 frames, hit 4, down 2` and `touched 374 frames, hit 4, down 2`, p1 0. CrystalCageMoving: `touched 608 frames, hit 0`: its sensor follows player 2 (a cage does not hurt).
- LavaProminenceTriple with its "attack" sensor exists only in HellProminenceGalaxy scenario 3 (`hz-melty3`): `touched 290 frames, hit 0` with p2 at life 1: touched but no damage. Unexplained; next: `-D MP_DEBUG_SCENARIO=3 -D MP_DEBUG_HAZARD -D MP_DEBUG_HAZARD_ONLY=3` for p2 at full life and the same with `_WHO=1` to compare (A/B: is it the test spot or player 2).
- BeamGoRoundBeam (`hz-dread`, CannonFleetGalaxy): `touched 0`: the test's spot missed the beam (1100 away). Spot changed to the beam's sensor; rerun with `-D MP_DEBUG_HAZARD_ONLY=5`. Dreadnought's ElectricRail (-1523 -6987 954): touched 0 (probably switched off in that scenario); MechanicKoopaMini: touched 0 (not active).
- Tarantox's sensors: not rerun (the Tarantox recipe in test-recipes.md shows player 2 hit twice).
- WIP 12 (area test 5 in Melty Molten): not rerun. IceVolcanoGalaxy has 11 CollisionArea boxes as an alternative.

## Item 5: indirect particles per half: NOT STARTED (planned)
Plan: a debug-only counter in `split.cpp`'s `splitParticleProjection` per `drawHalf` (new `MpDebug` field), logged in the spot test's lines; runs with `-D MP_DEBUG_SPLIT=2` and `=1` where heat haze is in view (Melty Molten's lava; LavaSteam in HellHomeZone near (2050 -20894 -4700) needs switch 2 or 9; Bowser's fire in KoopaBattleVs1Galaxy).

## Item 6: lens flares and talk balloons: RESEARCH ONLY
- Flares: `splitfx.cpp` turns them off while split (LensFlareDirector::checkArea answers 0). A flare per half would need per-half BrightCamInfo, per-half visibility read-backs and the flare's 2D models drawn per half: far over the budget. Suns with a LensFlareArea: EggStarGalaxy (sun (26107 0 -35948)), AstroGalaxy, BreakDownPlanetGalaxy, AstroDome. Not checked in frames.
- Talk balloon beak: `TalkMessageCtrl::updateBalloonPos` always runs with player 1's view (the CameraContext holds it during the update), also in player 2's talks, so in player 2's talk the beak is shown and pointed by where the speaker is in Mario's half (hidden when Mario's camera does not see the speaker). A fix: wrap the `updateBalloonPos` calls of `TalkBalloon::updateBalloon` and `TalkBalloonEvent::updateBeak` in `mpUsePlayer2View`/`mpUsePlayer1View` when `MpState::talkPlayer2`, and let `beakScreenWidth` (splitfx.cpp) answer the whole width then. Short balloons (`TalkBalloonShort`) are placed by player 1's camera too. Not written; next: `-D MP_DEBUG_TALK` in HoneyBeeKingdomGalaxy with `FRAMES=1`, frames about 1435-1700.

## Final reruns: NOT DONE
The regression, area tests 1-7, the hazard row, the 2D section row, Beach Bowl 60 fps frames and the pit rows were not rerun after the changes. The respawn change (`stopJump`) needs the regression and both pit rows before merging.

## For the next session
- Main session docs rows (once rerun): WIP 11 done (down counter); WIP 22 done (two players in one hazard); WIP 23 partly (SearchBeamer, electric rails, crystal cage done; LavaProminenceTriple touched without damage; BeamGoRound to rerun); checklist "Lava, freezing water, quicksand, black holes" ✔ (poison: not in the game); "Water areas / swimming" ✔ for both players (log and frames).
- Respawn into a jump: fixed by `stopJump` (lava deaths).
- A spot test put at t=1000 is undone by flyin.cpp's landing guard (player 2 far below player 1 within 180 frames of the fly-in): start scripted puts after about t=1100.
- `scripts/stagedata.py` hides arguments equal to 1 (`v not in (-1, 1.0, 0)`): Obj_arg1=1 (cold water) does not show.
