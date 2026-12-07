# Areas and hazards with two players: findings and drafts

> **Status, 2026-12-06.** Research notes of the first session. The drafts were in `work/areas/` and are merged: `deathfloor.cpp`, `switcharea.cpp`, `standon.cpp`, `walls.cpp`, `light.cpp` into `src/areas.cpp`; `hazards.cpp` into `src/hazards.cpp`; `airmeter.cpp` into `src/hud.cpp`; `areas_debug.cpp` into `src/debug/debug_areas.cpp`. Draft state is in `MpState` now. Kept as written on 2026-12-05; the rest of this file is not updated. "Fixed in draft" now means merged into `src/`. The `--check ... --src work/...` commands no longer apply (`work/` is not in git). Check an address against `src/` before relying on it. Current state: [features.md](../features.md), [checklist.md](../checklist.md).

Scope: area objects (`Petari/src/Game/AreaObj`, `Game/Map`), hazards, and the parts of
Mario's own code that reach for "the player" (MarioHolder's actor, player 1). All
addresses are US (RMGE01), from `Petari/config/RMGE01/symbols.txt` and a disassembly of
`Petari/build/RMGE01/main.elf` (`powerpc-eabi-objdump -d`). Stage usage counts come from
the stage archives in `build/smg1/files/StageData` (all 279 archives' placement files and
scenario layer tables were dumped; the collision attribute files in `ObjectData` were
scanned for floor codes).

All drafts compile and link together and one by one:

    python scripts/build.py --check build/check-areas --src work/areas/<file>.cpp
    (all: --src work/areas/deathfloor.cpp --src work/areas/switcharea.cpp
     --src work/areas/standon.cpp --src work/areas/hazards.cpp --src work/areas/walls.cpp
     --src work/areas/airmeter.cpp --src work/areas/light.cpp --src work/areas/areas_debug.cpp)

and `areas_debug.cpp` with `-D MP_DEBUG -D MP_DEBUG_AREAS=1..7`. No warnings. The patched
sites were checked in `build/check-areas/main.dol` (each write and branch lands where
listed below). No hook address overlaps one in `src/`.

## Findings, ranked by gameplay impact

| # | System | Was | Status | Draft |
|---|---|---|---|---|
| 1 | Switch areas (SwitchCube/Sphere/Cylinder, 522 placed) | Only player 1 triggers them: player 2 ahead finds hidden coins and star bits missing, cannons/Bullet Bills/meteors asleep, gravity zones not switched (13 GlobalPlaneGravityInBox, 15 GlobalPointGravity, Disk/Cube/Segment gravities are switched by areas), stairs in Bowser fights not moving | Fixed in draft | switcharea.cpp |
| 2 | Long hazards: fire bars, flame guns, lava geysers/prominences, fire jets (FirePressureRadiate), rotating/search beams, Bowser's shock waves, sandstorms, big fountains, rain clouds, Mecha-Bowser minis' fire, moving crystal cages | Their one hit sensor is moved every frame to the point nearest player 1: player 2 is almost never hit by them | Fixed in draft | hazards.cpp |
| 3 | Stood-on objects (MR::isOnPlayer / MR::isActorOnPlayer, ~80 call sites) | Collapsing tiles (441 placed: Toy Time, Sea Slide, Good Egg, Freezeflame, Beach Bowl) never collapse under player 2; platforms/UFOs that wait for the player, rail movers that stop with the player on, lotus leaves, floaters ignore player 2; flip panels (Good Egg, Toy Time, Gateway, Dreadnought, Dusty Dune) can't be flipped by player 2 | Fixed in draft (flip panels fully; seesaws partial, see risks) | standon.cpp |
| 4 | Air meter | Player 2 has their own air but no meter (hud.cpp drops player 2's sub-meter updates): drowns blind. Same for the Bee flight meter | Fixed in draft (second MarioSubMeter) | airmeter.cpp |
| 5 | Invisible walls (CollisionArea, 163 placed in 28 zones: OnimasuZone 35, TeresaMario2DGalaxy 16, VsHugeBattleShipLv2 11, IceMountain 10, ...) | Only player 1 is pushed out; the box's one collision polygon is moved to the face nearest player 1 each frame, so player 2 walks through everywhere else | Fixed in draft (push for player 2) | walls.cpp |
| 6 | Black holes (BlackHole/BlackHoleCube, 87 placed) | Swallowing any player puts the black hole in its "demo" state forever (it expects the stage to restart). After a respawn (respawn.cpp) the black hole never swallows anything again, player 1 included | Fixed in draft | hazards.cpp |
| 7 | "Death" floor code (instant-death polygons) | Mario::damageFloorCheck / damagePolygonCheck call MarioAccess::forceKill = kill player 1. Player 2 touching one kills player 1, every frame (with respawn: player 1 keeps respawning above player 2 on the same floor). Only one model uses it: TeresaMansionPlanetA (Ghostly Galaxy's mansion, 21 triangles on the upper floors) | Fixed in draft | deathfloor.cpp |
| 8 | Player light (light areas: dark rooms, caves, Ghostly) | LightDirector has one "player light"; player 2's init2 registers last, so both players are lit by the light area player 2 stands in | Fixed in draft (per half) | light.cpp |
| 9 | 2D sections (PlaneModeCube 16, PlaneCircularModeCube, PipeModeCube, TowerModeCylinder, PlaneCollisionCube 14) | Restriction applies to player 2 too (works). But player 2's chase camera does not view the plane head-on, so 2D controls (stick mapped from the camera axes in Mario::stick2Dadjust) feel wrong | Not fixed: split.cpp's camera, see below | - |
| 10 | Clipping (cross-cutting, found via ViewGroupCtrlCube, 624 placed) | Objects are clipped (frozen, not drawn) by player 1's camera frustum (ClippingJudge) and ViewGroupCtrl's areas checked at player 1's position. Away from player 1, player 2's surroundings can freeze/vanish (platforms stop, enemies vanish) | Not fixed (split/visibility, not an area) | - |
| 11 | Water visuals around player 2 | OceanRing (Sea Slide) only animates waves near player 1 and is skipped entirely when player 1 is outside its box (updatePoints__9OceanRing 0x8018CAF0); WaterPlant, WaterRoad::draw, underwater filter (WaterCameraFilter::loadMaterial 0x8038FD04) follow player 1 | Not fixed (cosmetic, split task 5) | - |
| 12 | Minor, player 1 only by design | ChangeBgmCube/BgmProhibitArea/AudioEffectArea/SoundEmitter (shared music), QuakeEffectArea (camera shake), tutorial guidance cubes (Spin/BlueStar/TicoSeed/Tamakoro/HipDrop), PlayerSeArea (footstep sounds), MirrorArea (reflection drawn only when player 1 is in it), ClipFieldSwitch (dark room switch, 3 placed), MessageArea (talk: story task), AstroChangeStageCube (domes: story task), TripodBossStepStartArea (Megaleg: bosses task) | Left as is | - |

### Verified to work per player (no change needed)
Mario's own update reads areas at its own position, so these work for player 2:

- Water and swimming: MarioSwim::checkWaterCube (0x802FE5DC) calls MR::getWaterAreaObj
  with the swimmer's own MarioModule::getTrans (calls at 0x802FE638, 0x802FE744, 0x802FE7B0);
  MR::getWaterAreaObj covers WaterCube/Sphere/Cylinder and the oceans (OceanBowl, OceanRing,
  OceanSphere) by position (WaterAreaFunction::tryInOceanArea). Whirlpools
  (MR::calcWhirlPoolAccelInfo(getTrans())), streams, cold water damage, drowning
  (MarioSwim::decLife -> own MarioActor::forceGameOver at 0x803012D4) are per player. Air
  bubbles and coins already refill both (lives.cpp).
- Gravity: MarioActor::updateGravityVec (0x802B94B8) calls MR::calcGravityVectorOrZero with
  its own mPosition (`addi r4,r3,12` at 0x802B94E4). All gravity kinds (point, cube, plane,
  plane-in-box, segment, disk, parallel, zero-gravity spots) are fields evaluated at a
  position, so player 2 gets the right gravity everywhere. Gravity objects switched on/off by
  switch areas now switch for either player (#1).
- 2D sections: Mario::check2DMode (0x802EC430) reads PlaneModeCube / PlaneCircularModeCube /
  PipeModeCube at Mario::mPosition (Mario+0x130, call 0x802EC470); Mario::updateCubeCode
  (0x802D4964) reads CubeCamera, PullBackCube/Cylinder, PlaneCollisionCube,
  TowerModeCylinder, ForbidTriangleJumpCube, GlaringLightArea, FallsCube, ... at its own
  position. ForbidJump, ForbidWaterSearch, BeeWallShortDist, NonSleepCube (MarioWait),
  ExtraWallCheck (shadow), AreaMoveSphere, DarkMatter: own position.
- Lava/fire floors (DamageFire, FireDance), needles, electric floors, PullBack: own floor
  code in Mario::damageFloorCheck; quicksand (Mario::updateOnSand -> own forceGameOverSink,
  0x803084A8), poison (Mario::updateOnPoison -> own forceGameOver, 0x803085FC), freezing,
  paralysis, crushing, dark matter: own actor. All deaths reach respawn.cpp's hooks.
- Checkpoints (RestartCube): Mario::updateCubeCode calls MR::tryToUpdatePlayerRestartIdInfo
  with its own position (0x802D4AA8), so either player sets the shared checkpoint. (It can
  also switch the stage music section: shared audio, harmless.)
- Pits (DeathArea): respawn.cpp already checks player 2.
- Camera areas (CubeCamera, CameraRepulsive): the game camera reads player 1's cube
  (MarioAccess::getCameraCubeCode); player 2 has split.cpp's chase camera. Fine.
- Image effect areas (Bloom, ScreenBlur, DepthOfField, ...): off while split; follow player 1
  otherwise. Fine.
- Wind: SMG1 has no wind areas. Fans (BigFan) are queried by position (Boo Mario's
  MarioTeresa::checkWind, per player); the Dusty Dune sandstorm is #2.

## The drafts: hooks, verification, risks

### deathfloor.cpp (#7)
| Address | Hook | Original | Verified |
|---|---|---|---|
| 0x802D548C | kmWrite32 `lwz r3,4(r31)` (0x807F0004) | `li r3,3` in Mario::damageFloorCheck (0x802D53A0); Mario in r31 (`mr r31,r3` at 0x802D53B0) | disassembly; Mario::mActor at +4 as in damageWallCheck's own kill (`lwz r3,4(r31)` 0x802D55D0) |
| 0x802D5490 | kmWrite32 `li r4,3` | `li r4,0` | same |
| 0x802D5494 | kmCall killTouchingPlayer | `bl MarioAccess::forceKill` | `case Death` (floor code 1) branch |
| 0x802D57B4 / B8 / BC | same, `lwz r3,4(r30)` (0x807E0004) | Mario::damagePolygonCheck (0x802D5704), Mario in r30 (`mr r30,r3` 0x802D571C) | disassembly |

killTouchingPlayer is `actor->forceKill(type)`, i.e. respawn.cpp's MarioActor::forceKill hook
sees the right player. Risk: none known (same as damageWallCheck's own path). Rarely seen in
play (one planet).

### switcharea.cpp (#1)
| Address | Hook | Verified |
|---|---|---|
| 0x80551560 | kmWritePointer moveSwitchArea | `__vt__10SwitchArea` 0x8055154C, slot +0x14 holds movement__10SwitchAreaFv 0x8002574C (read from main.elf). SwitchArea.cpp is a matching file in Petari; the US disassembly calls isUpdate, isValidSwitchB, isOnSwitchB, getPlayerPos, on/offSwitchA as the source does |

Logic: per player a vote (inside -> trigger; outside -> leave; in the air over an "on the ground
only" area -> no change). Trigger if either votes trigger; a "while inside" area (Obj_arg0 set)
switches off only when both vote leave. With player 2 absent/parked the game's own movement
runs. Player 2's vote uses MR::getPlayerPos / MR::isOnGroundPlayer under mpEnterPlayer2.

Risks: 21 switch areas start a cutscene (DemoGroup SW_APPEAR), by zone: HoneyQueenZone
(Honeyhive), IceMountainZone x3 (Freezeflame), HellShellZone x3 (Melty Molten),
ReverseForestHomeZone x2 (ReverseKingdomGalaxy), ElectricUfoZone (Battlerock),
MarioLancherLecture3Zone x2 (Battlerock), BossBazookaTowerZone (Toy Time),
ElectricUfoLevel2Zone and SpringWaterPlanetZone (Dreadnought), SandUpDownZone (Dusty Dune),
TriPodBossZone (Megaleg), KoopaBattleVs3BossZone, KoopaJrShipBattleLv1Tmp1Zone,
GCaptureTutorialZone, FloaterOtakingGalaxy; and 8 start a Cosmic Mario race (GhostPlayer
SW_APPEAR: Honeyhive, Freezeflame, Sea Slide, ReverseKingdomGalaxy). Player 2 arriving first now starts them with player 1 wherever
player 1 is; demos built around player 1 may warp/animate player 1 there. Expected and in the
spirit of co-op, but watch for it. Gravity switched by player 2 also changes gravity for
player 1 (shared, as for any switch).

### standon.cpp (#3)
| Address | Hook | Verified |
|---|---|---|
| 0x803F2424 | kmBranch isOnPlayer (MR::isOnPlayer(const HitSensor*)) | 0x50-byte function: MarioAccess::getGroundingPolygon(0), compare Triangle::mSensor (+8) |
| 0x803F2474 | kmBranch isActorOnPlayer (MR::isActorOnPlayer) | one instruction `b MarioAccess::isOnActor`; MR::isOnPlayer(const LiveActor*) (0x803BE164) is `b 0x803F2474` |
| 0x805803FC | kmWritePointer moveFlipPanel | `__vt__9FlipPanel` 0x805803E8 slot +0x14 holds LiveActor::movement 0x80165478 |

Both answer "either player"; inside player 2's scope (holder = player 2, interaction.cpp)
they answer for player 2 only, as before. A flip panel only player 2 stands on runs its
movement with player 2 as the player (FlipPanel::checkPlayerOnTop compares the panel with
MR::getPlayerGroundNormal; its rumble then goes to Wii Remote 2).

Risks / known partial cases (callers that use player 1 after an "either" answer):
- Seesaws (MapPartsSeesaw1AxisRotator::updateVelocity, LavaHomeSeesawRotator::updateVelocity,
  SeesawMoveNut::isEnableStart) tilt towards MR::getPlayerPos (player 1) when only player 2
  is on them. Before: they ignored player 2. A per-host scope like moveFlipPanel fixes it,
  but seesaws are MapObjActor setups of many classes.
- WaterBazooka::tryJumpBackPlayerFromBazooka, StinkBugParent::isShakeChance/exePanic,
  CoconutTreeLeaf::update (getPlayerVelocity), OceanSmallTurtle / SpringWaterFloaterSpot
  (isPlayerJumpRising) act on / read player 1.
- Alternative considered: run any object's movement with player 2 as the player while only
  player 2 stands on it (one hook at NameObj::executeMovement 0x80261254, the movement
  delegator's target, member pointer at 0x805BDCC8). Consistent for every stood-on object,
  but anything such an object does to "the player" (demos, binds) would then act on player
  2 outside its normal scope. Not drafted.

### hazards.cpp (#2, #6)
| Address | Hook | Verified |
|---|---|---|
| 0x80163A5C | kmCall updateHitSensor (replaces a `bctrl`) | HitSensorInfo::update (0x80163A28): `lwz r4,8(r3)` sensor, `lwz r3,36(r4)` host, vtable +80 = updateHitSensor, `bctrl` at 0x80163A5C, then `b +0x248`. Same pattern as interaction.cpp's 0x80163CDC |
| 0x801B8150 | kmCall isSwallowedForGood (replaces `bl MR::isSensorPlayer`) | BlackHole::attackSensor (0x801B80E4): after sendArbitraryMsg(ACTMES_INHALE_BLACK_HOLE), `if isSensorPlayer(receiver) setNerve(Demo)` (0x801B8164). BlackHoleNrvDemo (exeDemo) only plays a sound |

Hazard list (vtable +0x50 compared with the class's updateHitSensor; each reads
MR::getPlayerPos/CenterPos, found by scanning every `updateHitSensor__*` for player reads two
calls deep): KoopaShockWave 0x80063DEC, MechanicKoopaMini 0x8011E0C0, SearchBeamer 0x8013C818,
BeamGoRoundBeam 0x801B23AC, CrystalCageMoving 0x801CC384, FireBar 0x801D9D18,
FirePressureRadiate 0x801DB4BC, FlameGun 0x801DC0C4, FountainBig 0x801DE9F4, LavaGeyser
0x801F0E3C, LavaProminenceTriple 0x801F3878, RainCloud 0x80219AFC, Sandstorm 0x80220050.
Left out on purpose: rides player 2 can't use (Trapeze, SwingRope, Plant, JumpBranch, WaterRoad,
GravityLightRoad: binders), TamakoroTutorial, TombSpider (a boss: bosses task).
These functions only position the sensor (and FlameGun/Sandstorm its radius), so running them
twice is safe; the radius is restored with the position. Cost: one vtable read per
host-placed sensor per frame, a second call for the 13 classes while player 2 plays.

Black hole: the demo state is kept only if the swallowed player really entered the game's
black hole miss (MarioActorNrvGameOverBlackHole); a death caught by respawn.cpp, or player 2
going out of lives, leaves it swallowing. Other swallowed sensors (not a player) as before.

Overlap: KoopaShockWave and MechanicKoopaMini are boss-side; tell the bosses task.

### walls.cpp (#5)
| Address | Hook | Verified |
|---|---|---|
| 0x80550E38 | kmWritePointer moveCollisionArea | `__vt__13CollisionArea` 0x80550E24 slot +0x14 holds movement__13CollisionAreaFv 0x80020740. CollisionArea.cpp is not matching in Petari, so the push logic was read from the US disassembly (offsets _3C +0x3C, _40, _50 +0x50, _54 +0x54, _58 +0x58, _5C +0x5C, mPolygon +0x64 match the header) |

After the game's movement, the same push (hitCheck + MR::pushPlayerFromArea) runs with player 2
as the player. hitCheck (0x80020984) moves the polygon only if mPolygon is set (checked at
0x800210BC), so the draft clears mPolygon around player 2's hitCheck: the polygon stays at
player 1's face. Risk: for player 2 the boxes behave like the game's polygon-less ones (push
only), so a fast player 2 may poke into a wall a bit; 45 of the 163 boxes are polygon-less
in the game and work this way for player 1.

### airmeter.cpp (#4)
| Address | Hook | Verified |
|---|---|---|
| 0x803613EC | kmCall createSubMeters | GameSceneLayoutHolder ctor: `bl MarioSubMeter ctor` 0x803613E4, `stw r3,24(r30)`, `bl NameObj::initWithoutIter` 0x803613EC (r3 = the sub meter) |
| 0x803615C8 | kmCall activateSubMeters | activateDefaultGameLayout: `lwz r3,24(r31); bl MarioSubMeter::activate` |
| 0x80361644 | kmCall deactivateSubMeters | deactivateDefaultGameLayout: `bl MarioSubMeter::deactivate` |
| 0x803616EC | kmCall deactivateSubMeters | invalidateStatusLayout: same |
| 0x805C57F8 | kmWritePointer controlSubMeterLayout | `__vt__14SubMeterLayout` 0x805C57CC slot 11 holds control__14SubMeterLayoutFv 0x8038A188 |

No hud.cpp hook is touched (hud.cpp keeps dropping player 2's update2D and mode changes).
Player 2's meter: mode from player 2's state (swimming -> air, PlayerMode_Bee -> flight,
else frame out), fill = MarioSwim::mOxygen / MarioConst mOxygenMax (or Mario::_402 /
mAirWalkTime), as MarioActor::update2D does. Mode changes wait while the HUD is off
(GameSceneLayoutHolder::mIsActiveDefaultGameLayout +0x38). The layouts' own control runs
with player 2 as the player and player 2's view (mpUsePlayer2View), so MR::calcScreenPosition
(screenpos.cpp) puts the meter beside player 2 in player 2's half. Memory: two more small
layouts (FlyMeter, AirMeter archives already loaded) per stage.

### light.cpp (#8)
| Address | Hook | Verified |
|---|---|---|
| 0x80187DA0 | kmCall loadPlayerLight (replaces `bl ActorLightCtrl::loadLight`, r3 = LightDirector::_1C) | LightDirector::loadLightPlayer 0x80187D88, called by MR::loadLightPlayer from GameScene::draw3D and SceneFunction::executeDrawListOpa. MR::initLightCtrlForPlayer (called by MarioActor::init2 at 0x802AEE50 for both players) registers the player light |

Player 2's ActorLightCtrl while split.drawHalf == 1 (60 fps mode: split.cpp calls draw3D once
per half with drawHalf 0/1; 30 fps: the half of the frame), player 1's otherwise. Cosmetic.

## State (placeholder, to move into MpState)
At `MP_STATE_ADDR + 0x900` (airmeter.cpp, `MpAreasState`):

| Field | Type | Meaning |
|---|---|---|
| subMeter1 | MarioSubMeter* | the game's sub meter in the current scene |
| subMeter2 | MarioSubMeter* | player 2's |
| subMode2 | u8 | what player 2's shows: 0 none, 1 air, 2 Bee flight |

Set in createSubMeters before any SubMeterLayout exists, so boot need not clear it (but the
placeholder is outside boot.cpp's memset). airmeter.cpp checks at compile time that MpState
ends before 0x900. Debug only (`areas_debug.cpp`): `MpAreasDebug` at `MP_STATE_ADDR + 0x980`
(recorded objects, ~150 bytes). Other subagents may use the same placeholder: give each its
own MpState member when integrating.

## Integration
- Copy the drafts to `src/` (merge them into one or two files if code room matters: each file
  repeats about 0x290 bytes of header inlines; the seven drafts add 0x2448 bytes together).
- debug.cpp, for the scripted tests: declare `void mpAreasDebugFrame(u32 t); void
  mpAreasDebugSceneEnd();` and call `mpAreasDebugFrame(state->debug.stageFrames)` at the end
  of mpDebugFrame and `mpAreasDebugSceneEnd()` in mpDebugSceneEnd, both under
  `#ifdef MP_DEBUG_AREAS`.
- PLAN.md rows to update: Hazards and areas, Water air meter.

## Harness tests (when the user's Dolphin is closed)
Build each with `python scripts/build.py -D MP_DEBUG -D MP_DEBUG_STAGE=<Galaxy>
-D MP_DEBUG_SCENARIO=<n> -D MP_DEBUG_AREAS=<T>`, then `sh scripts/dolphin-test.sh run 100`
(`FRAMES=0` unless a picture is needed) and read the `[mp] areas` lines in
`build/dolphin-user/Logs/dolphin.log`. Tests start 1000 frames after player 2 appears.
For an A/B check, build the same test without the draft under test (the bug should show).

| T | Stage (scenario) | What happens | Expect (with the draft) | Without the draft |
|---|---|---|---|---|
| 1 | EggStarGalaxy (1), Good Egg | player 2's Mario runs damageFloorCheck with floor code Death | "player 2 on a Death floor: check says 1", "[mp] player 2 down: respawning at partner", p1 pending 0 and p1 life unchanged in the following lines | "[mp] player 1 down" instead |
| 2 | EggStarGalaxy (1) | lists the switch areas, puts player 2 inside the first one-shot one (switch A valid and off, no switch B, player 1 outside) for 30 frames | "switch A on 1" from about t=1010, "p1 inside 0" | stays 0 |
| 3 | EggStarGalaxy (1) (BlackHoleCube in the galaxy, BlackHole in SoramameZone) | player 2 into the first live black hole at t=1000, player 1 at t=1300 | "black hole nerve wait" throughout; player 2 then player 1 respawn at the partner (pending 1 then 0, lives counters drop) | nerve "demo" after t=1000; player 1 not swallowed at t=1300 |
| 4 | EggStarGalaxy (1) (FlipPanel x16 in EggStarFlipPanelZone layer A, CollapsePlane in SoramameZone layer A) | player 2 dropped onto the first flip panel (t=1000), then onto the first collapsing tile (t=1300) | "flip panel ... p2 on it 1, nerve changed 1"; "collapsing tile ... nerve changed 1" | nerve changed 0 for both |
| 5 | HellProminenceGalaxy (1), Melty Molten (5 polygon-less CollisionAreas in the galaxy zone, 2 more in HellHomeZone) | player 2 put inside the first pushing CollisionArea | "p2 inside 0" within a few frames, position moving out | stays inside (falls through) |
| 6 | HellProminenceGalaxy (1) (FireBar in HellLavaBallRisingPlanetZone layer A) or KoopaBattleVs1Galaxy (1) (22 fire bars) | player 2 held in the fire bar's first flame for 90 frames | p2 life drops (and a respawn if it reaches 0); p1 untouched | p2 life unchanged |
| 7 | HeavenlyBeachGalaxy (1), Beach Bowl (WaterCube in HeavenlyBeachZone) | player 2 put inside the first water area, then left to swim | "p2 swimming 1 air <falling>", "meter2 ... mode 1 air shown 1"; frames: the ring meter beside Luigi in the right half (default 60 fps split) | meter2 absent |

Not scripted:
- Death floor in place: Ghostly Galaxy (PhantomGalaxy, scenario 1), inside the mansion
  (TeresaHouseZone, planet TeresaMansionPlanetA): the 21 Death triangles are at model
  x -6807..160, y 3109..4428, z -1970..3487 (planet at zone (-5,-104,0), zone at galaxy
  (-37102,-49846,5205)). Player 2 stepping there must die, not player 1.
- Light (#8): Ghostly Galaxy (1): stand player 1 outside and player 2 inside the mansion
  (button 1 teleports), compare the players' shading in each half of the frames.
- Switch areas that start gravity changes: Dreadnought (CannonFleetGalaxy 2,
  VsHugeBattleShipLv2Zone, 10 GlobalPlaneGravityInBox) or Freezeflame (IceVolcanoGalaxy,
  IceLavaIslandZone): player 2 going first must flip gravity.
- Black hole in Battlerock (BattleShipGalaxy 1, BlackHole in the galaxy zone), as user test.

## Not fixed, for other tasks
- 2D camera for player 2 (split.cpp): in a PlaneModeCube, Mario::mMovementStates._37 is set
  and Mario::_6A0 holds the plane's normal (rotated Z axis of the cube, written in
  check2DMode); player 2's camera should look along it (or copy player 1's camera direction
  when both are in the same section), as the game's 2D camera does. Stages: TeresaMario2DGalaxy,
  HellRotateGround2DPlanetZone (Melty Molten 3), QuickSand2DZone (Dusty Dune), Bowser fights
  (KoopaBattleVs1/2/3), RabbitMazeZone (Gusty Garden), PhantomDarknessRoomZone.
- Clipping by player 1's camera: ClippingJudge::movement (0x8015FCFC) builds the frustums
  from the CameraContext view (player 1's at update time); isJudgedToClipFrustum (0x8015FD74,
  0x8015FDA0) is the choke point. A fix: build a second set from player 2's view
  (MpSplit::p2View) and clip only what is outside both. ViewGroupCtrl::update (0x8016FFF4)
  reads player 1's position for its 624 view-group cubes (forces groups unclipped / LOD):
  run it for both players and OR the flags. Biggest open co-op risk found here.
- OceanRing waves near player 2 (updatePoints 0x8018CAF0), underwater filter
  (WaterCameraFilter::loadMaterial 0x8038FD04), WaterPlant: cosmetic, split task 5.
- Switch areas starting demos before player 1 arrives (see switcharea.cpp risks).
