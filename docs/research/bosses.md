# Bosses with two players: findings and drafts

> **Status, 2026-12-06.** Research notes of the first session. The drafts were in `work/bosses/` and are merged: `cutscenes.cpp` into `src/cutscenes.cpp`, `targeting_bosses.cpp` into `src/targeting.cpp`, `bosses.cpp` into `src/bosses.cpp`. Draft state is in `MpState` now. Changed since: player 2 catches and swings Bomb Boos (they no longer ignore player 2's spins). Which boss warp spots start a fight: [test-recipes.md](../test-recipes.md), notes. Kept as written on 2026-12-05; the rest of this file is not updated. "Fixed in draft" now means merged into `src/`. The `--check ... --src work/...` commands no longer apply (`work/` is not in git). Check an address against `src/` before relying on it. Current state: [features.md](../features.md), [checklist.md](../checklist.md).

Drafts (compile and link with the current `src/`, release and `-D MP_DEBUG`):

| File | What |
|---|---|
| `cutscenes.cpp` | Generic: during any boss cutscene (and other scene-stopping cutscenes) player 2 is parked, then comes back beside player 1 once player 1 plays again. Debug logging of cutscenes, and a debug warp to a boss arena for harness runs |
| `targeting_bosses.cpp` | `MR::moveAndTurnToPlayer` (both overloads) aims at the nearer player, like the helpers in `targeting.cpp` (Bowser, Topmaniac, Baron Brrr chase/flee with it) |
| `bosses.cpp` | Per boss: Major Burrows also reacts to player 2's ground pounds; Bomb Boos (Bouldergeist) ignore player 2's spins; Bowser Jr.'s cannon-shell bounce goes to the player who ground-pounded it |

Checked with:
```
python scripts/build.py --check build/check-bosses --src work/bosses/cutscenes.cpp --src work/bosses/targeting_bosses.cpp --src work/bosses/bosses.cpp
python scripts/build.py --check build/check-bosses/debug -D MP_DEBUG -D MP_DEBUG_STAGE=EggStarGalaxy -D MP_DEBUG_BOSS_X=-8400.0f -D MP_DEBUG_BOSS_Y=-2559.0f -D MP_DEBUG_BOSS_Z=-37800.0f --src work/bosses/cutscenes.cpp --src work/bosses/targeting_bosses.cpp --src work/bosses/bosses.cpp
```
No errors or warnings; no .bss/.sdata/.ctors (the 0x20-byte `.data` is Petari's weak `MR::FunctorBase` vtable, as in every existing object). Not run in Dolphin (the user was playing).

## Summary per boss

| Boss | Galaxy (stage), scenario | Status |
|---|---|---|
| Dino Piranha | Good Egg (`EggStarGalaxy`) 1 (also 4, speed run) | **Fixed in draft** (cutscenes). Fight works |
| Fiery Dino Piranha | Melty Molten (`HellProminenceGalaxy`) 3 | **Fixed in draft** (same code as Dino Piranha) |
| King Kaliente | Good Egg 3; Bowser Jr.'s Lava Reactor (`FloaterOtakingGalaxy`) 1 | **Fixed in draft** (cutscenes). Coconuts always go to Mario (works) |
| Bowser Jr.'s airship | Bowser Jr.'s Airship Armada (`KoopaJrShipLv1Galaxy`) 1 | **Fixed in draft** (cutscenes, cannon-shell bounce). Shell-throwing by Luigi: untested generally |
| Megaleg (Bowser Jr.'s robot) | Bowser Jr.'s Robot Reactor (`TriLegLv1Galaxy`) 1 | **Fixed in draft** (cutscenes). Walks and reacts to Mario only (works, cosmetic) |
| Kingfin | Bonefin (`SkullSharkGalaxy`) 1 | **Fixed in draft** (cutscenes; return works under water) |
| Topmaniac | Battlerock (`BattleShipGalaxy`) 3 (4 = daredevil); Dreadnought (`CannonFleetGalaxy`) 3 | **Fixed in draft** (cutscene, chase aims at nearer player). Fight works |
| Bouldergeist | Ghostly (`PhantomGalaxy`) 3 | **Fixed in draft** (cutscenes; Bomb Boos ignore Luigi's spins) |
| Tarantox | Space Junk (`StarDustGalaxy`) 3 | **Fixed in draft** (cutscenes: Luigi was left outside the planet). **Unsure**: its hit sensors sit at Mario's depth |
| Major Burrows | Gusty Garden (`CosmosGardenGalaxy`) 2 | **Fixed in draft** (cutscenes, Luigi's ground pounds count) |
| Baron Brrr | Freezeflame (`IceVolcanoGalaxy`) 1 | **Fixed in draft** (cutscenes, nearer-player chase/flee). Ice throws aim at Mario (works) |
| Bugaboom | Honeyhive (`HoneyBeeKingdomGalaxy`) 3 | **Fixed in draft** (cutscenes). Fight works |
| Kamella | Space Junk 2 (`BossKameck`); Deep Dark (`OceanPhantomCaveGalaxy`) 1 (`BossKameck2`) | **Fixed in draft** (cutscenes). Fight works |
| Bowser | `KoopaBattleVs1Galaxy`, `KoopaBattleVs2Galaxy`, `KoopaBattleVs3Galaxy`, scenario 1 | **Fixed in draft** (cutscenes and the planet moves after them; chase aims at nearer player). **Unsure**: untested end-to-end, many phases |

(Stage and scenario numbers come from each galaxy's `ScenarioData.bcsv` zone masks and the zone lists in the stage archives.)

## The common problem: cutscenes move player 1 only

Every boss starts its intro, phase changes and defeat as a DemoDirector cutscene ("demo") and drives "the player" (MarioHolder's actor = player 1) through it: `MR::setPlayerBaseMtx`, `MR::setPlayerPosAndWait`, `MR::setPlayerPos`, `MR::hidePlayer`/`showPlayer`, `MR::startBckPlayer`, `MR::getPlayerDemoActor`, `MarioAccess::readyRemoteDemo`. All start through `DemoDirector::startDemo` with a `MR::MovementControlType` (stored in `DemoDirector::_34`), which `SceneNameObjMovementController` turns into:
- type 1 (`tryStartDemo`, `requestStartDemo`, registered time-keep demos): everything stops except the cast, **both players included**: player 2 freezes in place, stays drawn, and its hit sensors stay live (the SensorHitChecker keeps running; Kingfin even switches it on explicitly). Damage is ignored during demos (`Mario::checkDamage` returns early while `MR::isDemoActive()`), but it looks wrong, and objects still push it.
- type 2 (`*MarioPuppetable*`): the scene stops but the player category runs, so **player 2 keeps playing on Wii Remote 2 through the cutscene** while player 1 is puppeted.
- type 3: talks.

Many cutscenes end with player 1 somewhere new: Dino Piranha's opening flies Mario into the arena (`DinoPackunDemoPosition`); Kingfin, Major Burrows, Bouldergeist, Bugaboom, Kamella reset Mario to named spots; Tarantox's gate demo carries Mario through the planet's gate into the arena; Megaleg's defeat puts Mario on top of it; Bowser's sequencers teleport Mario onto the next planet right as a cutscene ends (`KoopaDemoJumpToPlanet`, `KoopaDemoFallToPlanetVs3Lv2/Lv3`, `setPlayerPosAndWait("戦闘開始（マリオ）")`, "Ｌｖ３内側（マリオ）"...). Player 2 stayed behind, sometimes outside the arena.

**Fix (cutscenes.cpp):** once a frame, after `DemoDirector::movement` (it runs in play and during cutscenes): if a type 1 or 2 cutscene is active and player 2 is playing, park player 2 exactly as player2.cpp does (hide, no effects, no hit sensors, `player2Parked`). player2.cpp then keeps it at player 1 and skips its update. When no cutscene has run for 20 frames and player 1 is shown (`!_482`), not bound (`!_934`), alive (`isEnableNerveChange`) and on the ground or swimming (or 180 frames have passed), player 2 is put beside player 1 (player2.cpp's `warpBeside` math) and unparked. player2.cpp's own "player 1 landed 30 frames" check may unpark first; both are fine (the draft notices and drops its claim).
Not parked for: talks (type 3), and cutscenes started by a MarioActor (power-up transformations "マリオ変身"/"マリオスーパー化": the transforming player's own update ends them, parking that player would hang the cutscene).
If player 2 was already parked (intro, travel, Player 2 off, out of lives) the draft leaves it to player2.cpp.

## Findings per boss

**Dino Piranha / Fiery Dino Piranha** (`Boss/DinoPackun*`). Started by stage switch A (a `SwitchSphere` around the arena planet, player 1 only). All four cutscenes (opening, cry, angry, down) are puppetable (`DinoPackunDemo::startTryDemo`, type 2); `DinoPackun::resetPosition` puts Mario at a fixed spot facing the boss; the opening flies Mario in. Without the fix Luigi runs around during the cutscenes and is not brought into the arena. Fight: tail hits are messages (interaction.cpp); sight checks use `MR::isInSightConePlayer` = covered helpers (nearer player). Works.

**King Kaliente** (`Boss/OtaKing`). Appear and down cutscenes are type 1 (`OtaKing::invalidateClippingAndStartDemo` → `MR::requestStartDemo`), with `MR::hidePlayer` at step 1; after the defeat Mario stays hidden until the Power Star cutscene ends (`exeAppearStar`). The draft waits for Mario to be shown. Fight: coconuts are thrown at and returned to player 1 (`CocoNutBall::setVelocityToPlayer`, `hitBackToPlayer`); Luigi can return one (`receiveMsgPlayerAttack` runs as Luigi, `isValidReceivePunch` uses Luigi's position) but its arc is computed from Mario's position. Works; King Kaliente only targets Mario.

**Bowser Jr.'s airship** (`Enemy/KoopaJrShip`, `Demo/DemoKoopaJrShip`). Turn and break cutscenes are registered time-keep demos (type 1); Bowser Jr.'s talk is a demo part. Damage comes from Koopa shells hitting it (enemy message, any thrower). `KoopaJrShipCannonShell`: a ground pound on a shell sets `HipDropDown`, and the next frame `exeDown` calls `MR::jumpPlayer` = player 1 even if Luigi did it (fixed: the player nearer the shell bounces). Bowser Jr. faces Mario (cosmetic).

**Megaleg** (`Boss/Tripod*`). Opening and defeat cutscenes are puppetable, the damage cutscene type 1; the defeat puts Mario on top of Megaleg (`sEndMarioPosition`). Its steps come from `TripodBossStepStartArea` (player 1's position), its "player riding" state and warning lights from `checkRideMario` (player 1), and only a foot pressing player 1 is lifted (`tryLeaveLegOutOfPlayer`): Luigi under a foot is crushed (respawn at partner). Core hits are messages. Works, Mario-centric.

**Kingfin** (`Boss/SkeletalFishBoss`). Appear, two power-up and death cutscenes are type 1 (`exeDemoWait` → `MR::tryStartDemo`), Mario hidden and reset to "マリオ再セット位置1/2". Fight is under water, so the draft's return accepts a swimming player 1 (player2.cpp's own check needs ground and would not bring Luigi back until Mario touches the floor). Damage from thrown shells (any player).

**Topmaniac** (`Boss/BossBegoman`). First-contact cutscene is a registered demo. Collisions run as Luigi when Luigi is touched (`isPlayerExistSide`, `isOnGroundPlayer` evaluate Luigi), spins and stomps are messages. Chasing used `MR::moveAndTurnToPlayer` (player 1 only, now nearer player). Works.

**Bouldergeist** (`Boss/Polta*`). Puppetable cutscenes with `MR::setPlayerPos` to named spots. Bomb Boos (`Enemy/BombTeresa`): a spin (spin attack or spin range message) starts `Drift`, after which the Boo hangs from player 1's right hand (`calcPlayerJointMtx("HandR")`), turns to player 1 and swings with Wii Remote 1 (`isPadSwing(WPAD_CHAN0)`): Luigi's spin made a Boo fly to Mario. Fixed by ignoring Luigi's spins on Bomb Boos (same rule as binding objects; applies to Bomb Boos everywhere). Luigi therefore cannot use Bomb Boos; Mario must.

**Tarantox** (`Boss/TombSpider*`). The gate cutscene carries Mario (in the cocoon, a ride Luigi cannot take) through the planet's gate into the arena; chance, round-end and death cutscenes are puppetable and reset Mario with `resetPlayerPosTombSpider`. Without the fix Luigi stays outside. Unsure: `TombSpiderSensorCtrl` sets the depth (z) of all Tarantox's hit sensors to player 1's z every frame. The arena has a `PlaneCircularModeCube` (2D plane mode), so both players should share z and Luigi's hits should register; needs a test.

**Major Burrows** (`Boss/Dodoryu*`). Cutscenes are type 1 with `MR::hidePlayer` and a reset to "マリオ再セット". `Dodoryu::control` calls `checkHipDrop` every frame: `MR::isPlayerHipDropLand()` (player 1) is what makes him jump out of the ground; Luigi's ground pounds did nothing. Fixed: checked for both players (player 2 as "the player"). His underground chase uses `MR::getPlayerPos` (Mario only).

**Baron Brrr** (`Enemy/IceMerameraKing`). Opening time-keep demo and angry demo (registered, puppetable). Flies, chases and flees with `MR::moveAndTurnToPlayer` (21 calls; now nearer player); throws ice at Mario's predicted position. Works.

**Bugaboom** (`Boss/BossStinkBug*`). Opening/fly/angry/finish cutscenes are puppetable with Mario set at a demo spot. `MR::offPlayerControl` during its fall reactions (player 1 only; Luigi keeps control: harmless). Ground-pound hits are messages. Works.

**Kamella** (`Boss/BossKameck*`). Battle cutscenes are puppetable. Spins and shell hits are messages; beams aim at Mario's ground. Works.

**Bowser** (`Boss/Koopa*`). Cutscenes of both types everywhere (start, stairs, power-up, down, planet moves) with `setPlayerPosAndWait` to named spots, and teleports of Mario right after cutscenes (see above): Luigi was left on the old planet; now he follows after Mario lands. Shockwaves check `isOnGroundPlayer` inside the collision (correct for Luigi). Chase, roll, hip-drop and guard states move with `moveAndTurnToPlayer` (now nearer player); fire aims at Mario; `isPlayerDamaging` (Mario) ends some attacks. Unsure only because the fight has many phases and none is tested.

## Hooks

All addresses US (RMGE01). Each came from `Petari/config/RMGE01/symbols.txt` and was disassembled from `Petari/build/RMGE01/main.elf`; the original word at each address in `build/main.orig.dol` matches the disassembly, and the `--check` DOL shows it replaced by a branch/pointer into the mod (compared with a small DOL reader).

| Address | Hook | Replaces | Verified |
|---|---|---|---|
| 0x80562C84 | `kmWritePointer` (cutscenes.cpp) | `__vt__12DemoDirector` (0x80562C70) + 0x14 = movement, `DemoDirector::movement` 0x800BA1CC | vtable dump: dtor 0x800BA774 at +8, movement 0x800BA1CC at +0x14 (same layout as MarioActor's vtable + 0x14 used by player2.cpp) |
| 0x800BA1AC | `kmCall` (cutscenes.cpp) | `bl DemoFunction::loadDemoArchive` (0x800BC330) in `DemoDirector::DemoDirector` (0x800BA0C4) | last call of the constructor, result stored at this+0x24; `this` is in r31 (callee-saved) |
| 0x803C13E4 | `kmBranch` (targeting_bosses.cpp) | `MR::moveAndTurnToPlayer(LiveActor*, TVec3f*, f32 x4)` | the ActorMoveParam overload (0x80058D5C) loads its 4 floats and `b 0x803C13E4`, so it is covered too |
| 0x803C19A8 | `kmBranch` (targeting_bosses.cpp) | `MR::moveAndTurnToPlayer(LiveActor*, f32 x4)` | symbols + disassembly |
| 0x8004ED3C | `kmCall` (bosses.cpp) | `Dodoryu::control`'s `bl Dodoryu::checkHipDrop` (0x800500E4), r3 = this | disassembly of `control__7DodoryuFv` |
| 0x800E0E98 | `kmCall` (bosses.cpp) | `BombTeresa::receiveMsgPlayerAttack`'s `bl BombTeresa::requestDrift` (0x800E10B0), after `isMsgPlayerSpinAttack` | disassembly; only two callers of requestDrift in Petari's source |
| 0x800E108C | `kmCall` (bosses.cpp) | `BombTeresa::receiveOtherMsg`'s `bl requestDrift`, after `isMsgSpinStormRange` | as above |
| 0x801153F0 | `kmCall` (bosses.cpp, asm shim) | `KoopaJrShipCannonShell::exeDown`'s `bl MR::jumpPlayer` (0x803F2404) | `mr r31,r3` at 0x80115390, r31 untouched up to the call; the shim passes r31 as the shell (relocation checked in the object) |

## State to add to MpState (integration)

The draft keeps its state at the placeholder `MP_STATE_ADDR + 0x800` (not cleared at boot; the DemoDirector constructor hook resets it at every scene start). Move into `MpState`:
```
struct MpCutscene {
    MarioActor* parked;   // player 2, parked for a cutscene (else null)
    u16 freeFrames;       // frames since the last cutscene ended
#ifdef MP_DEBUG
    bool debugCutscene;   // a cutscene ran last frame (logs)
    bool debugWarped;     // MP_DEBUG_BOSS_*: players put at the boss
#endif
};
```
Integration notes:
- cutscenes.cpp copies player2.cpp's `parkPlayer2`, `warpBeside`, `unparkPlayer2` (and their constants). Better: make those non-static in player2.cpp (declare in mp.hpp) and call them.
- The reset could move to player2.cpp's `initPlayers` (where the other per-stage state is reset); then the 0x800BA1AC hook can go.
- targeting_bosses.cpp belongs in `src/targeting.cpp` (use its `targetPos`; the copy here is identical).
- If another draft (story/areas) also wraps `DemoDirector::movement` (vtable 0x80562C84), merge them into one function.

## Risks

- **Scope**: every type 1/2 cutscene parks Luigi, not only bosses: Power Star / launch-star appearances, switch cutscenes, first-time info popups (`InformationObserver`), scripted NPC scenes. Afterwards Luigi stands beside Mario even if he was elsewhere. That matches how travel works, but the story subagent (Power Star cutscenes) should know; if unwanted, filter by demo name or limit to boss stages.
- One frame of Luigi may show at the start of a cutscene started by an actor that updates after the DemoDirector in the frame (parking happens at the next DemoDirector update).
- If player 1 stays hidden after a cutscene for a long time, the draft waits; player2.cpp's own check does not look at "hidden" and may bring Luigi back first (it needs 30 frames on the ground with no cutscene).
- `MarioAccess::readyRemoteDemo` / `endRemoteDemo` act on "the player". A puppeting cutscene started from inside a message involving player 2 (interaction.cpp's scope) would prepare player 2 instead of player 1. No boss does this (their cutscenes start from their own nerves or switch listeners). If it shows up: wrap the call sites 0x800BE044 (`startDemoSystem`), 0x800BE884 (`DemoStartRequestUtil::startDemo`) and 0x800BA754 (`doDemoEndRequest`'s `endRemoteDemo`) to run with player 1 in MarioHolder.
- `moveAndTurnToPlayer` is game-wide: `MechanicKoopaMini`, `BombHei` (Bob-ombs), `Karon` (Dry Bones), `DharmaSambo`, `BombBird`, `Metbo`, `BegomanBase` and others now also go for the nearer player (the same rule `targeting.cpp` applies everywhere). Fleeing actors (Baron Brrr's escape) flee the nearer player.
- Bomb Boos: Luigi can no longer use them at all. A fuller fix: remember which player caught a Boo (a few pointers in MpState, set in the requestDrift wrapper while player 2 is "the player") and run that Boo's movement as player 2 (`mpEnterPlayer2` makes `calcPlayerJointMtx`, `getPlayerPos` and Wii Remote reads follow Luigi) until it leaves `Drift`/`DriftRelease`.
- Major Burrows: both players' ground pounds in the same frame call his reaction twice (an extra sound at most).
- The cannon-shell shim depends on `this` being in r31 in the US build (checked).

## Harness tests (priority order)

The drafts must be in `src/` for a test build (`build.py` takes `--src` only with `--check`): copy the three files to `src/` (or integrate). Then per test:
```
python scripts/build.py -D MP_DEBUG -D MP_DEBUG_STAGE=<stage> -D MP_DEBUG_SCENARIO=<n> -D MP_DEBUG_BOSS_X=<x>f -D MP_DEBUG_BOSS_Y=<y>f -D MP_DEBUG_BOSS_Z=<z>f
sh scripts/dolphin-test.sh run 150
python scripts/frames.py
```
`MP_DEBUG_BOSS_*` puts Mario at that spot (Luigi beside him) 900 stage frames after player 2 appeared (`-D MP_DEBUG_BOSS_FRAME=N` to change), once nothing is parked and no cutscene runs. Spots are each arena's own start point (zone `StartInfo`) or switch area, turned into galaxy coordinates from the stage archives (zone rotation applied, so treat them as approximate; the log prints where Mario ended up). Debug builds give Mario the spin.

Look for, in `build/dolphin-user/Logs/dolphin.log`:
- `[mp] t=... debug: players put at the boss (...)`
- `[mp] t=... cutscene starts: type N starter ... p2 parked 0` then `[mp] cutscene: player 2 waits`
- `[mp] t=... cutscene ends: p1 (...) hidden 0 bound 0` then `[mp] cutscene over: player 2 back beside player 1` (or player2.cpp's `[mp] player 2 joins`)
- the once-a-second `p1 (...) p2 (...)` lines: after the cutscene, p2 within about 100 units of p1
- no crash, no stuck cutscene (a `cutscene starts` with no `cutscene ends`)

and in the frames: no Luigi during the cutscene (full screen), Luigi beside Mario in the split screen afterwards.

| # | Boss | Stage, scenario | Warp spot (x, y, z) | What it proves |
|---|---|---|---|---|
| 1 | Dino Piranha | `EggStarGalaxy` 1 | -8400, -2559, -37800 (above the arena planet; its `SwitchSphere` starts the fight) | The generic path: puppetable intro that moves Mario into the arena (type 2). Also check Luigi does not move during it |
| 2 | Bowser (Star Reactor) | `KoopaBattleVs1Galaxy` 1 | 2124, 589, -4718 (arena start; switch 1 at the arena centre) | Cutscenes then Mario teleported onto Bowser's planet: Luigi must follow after Mario lands. Also `moveAndTurnToPlayer`: Bowser walks towards Luigi when Luigi is nearer (watch the frames; targeting.cpp's "helpers chose player 2" counter does not include this helper) |
| 3 | Kingfin | `SkullSharkGalaxy` 1 | 20, 5940, 20 (zone start; `SwitchSphere` at the planet) | Type 1 cutscene, Mario hidden and reset under water: Luigi returns while Mario swims (`p1 ... ground 0`) |
| 4 | King Kaliente | `EggStarGalaxy` 3 | 28603, 20277, -33873 | Type 1 with `hidePlayer`: Luigi hidden during the appear cutscene, back only after Mario is shown |
| 5 | Tarantox | `StarDustGalaxy` 3 | -53046, -18454, -41725 (zone start; the gate cutscene starts when Mario is within 6000 of Tarantox at -54513, -27654, -40778) | Luigi ends up inside the planet with Mario after the gate cutscene. Then (user test) whether Luigi's hits on Tarantox register |
| 6 | Major Burrows | `CosmosGardenGalaxy` 2 | 19817, 4903, 450 (zone start, layer C; `SwitchCube` at 18453, 3216, 312) | Type 1 cutscenes with `hidePlayer`. The ground-pound fix needs Luigi to ground-pound while Burrows is up: script Wii Remote 2 (jump, then Z on the Nunchuk) or leave to the user test |
| 7 | Bouldergeist | `PhantomGalaxy` 3 | -34400, -41850, -17900 (`SwitchCylinder`; arena start -39951, -39544, -21388) | Puppetable cutscenes with `setPlayerPos`. Bomb Boo fix: user test |
| 8 | Megaleg | `TriLegLv1Galaxy` 1 | arena start not extracted (the zone is all map parts); use MP_DEBUG_TRAVEL or the user test | Opening (type 2) and damage (type 1) cutscenes |
| 9 | Bugaboom | `HoneyBeeKingdomGalaxy` 3 | -24567, 9560, -20783 (zone start; `SwitchCylinder` at -29520, 10700, -27760) | Puppetable cutscenes with a set Mario spot |
| 10 | Kamella | `StarDustGalaxy` 2 | -24039, -11225, -44186 (`SwitchCube` 73, next to Kamella) | Puppetable battle cutscenes |
| 11 | Bowser Jr.'s airship | `KoopaJrShipLv1Galaxy` 1 | -498, 4731, -44373 (zone start) | Registered type 1 cutscenes (turn, break) |
| 12 | Topmaniac | `BattleShipGalaxy` 3 | 27855, 39042, 31344 (`SwitchCylinder`) | First-contact cutscene; chase of the nearer player |
| 13 | Baron Brrr | `IceVolcanoGalaxy` 1 | 16435, -10851, 2264 (`SwitchCube` 19; zone is rotated, least certain) | Opening time-keep demo, angry demo; chase/flee of the nearer player |
| 14 | Fiery Dino Piranha | `HellProminenceGalaxy` 3 | -12557, 5400, -26288 | Same as 1 |
| 15 | Bowser Vs2 / Vs3 | `KoopaBattleVs2Galaxy` 1 / `KoopaBattleVs3Galaxy` 1 | -40887, 14722, 7864 / 50256, 33457, 129945 | Planet changes in Vs3 (`FallToPlanetVs3Lv2/Lv3`) |

Regression checks (no boss): `sh scripts/sweep.sh 80 EggStarGalaxy HeavensDoorGalaxy AstroGalaxy` with the drafts in: fly-in, intro parking and travel (`-D MP_DEBUG_TRAVEL`) unchanged; a power-up (`-D MP_DEBUG_POWERUP`): Luigi's transformation cutscene must not park him (log shows `cutscene starts ... starter <p2>` and no `player 2 waits`).

User tests in the warp build (add these destinations to `settings.cpp`'s list): Gusty Garden 2 (Luigi ground-pounds next to Major Burrows' spike: he should jump out), Ghostly 3 (Luigi spins a Bomb Boo: nothing happens; Mario's spin still catches one), Airship Armada 1 (Luigi ground-pounds a cannon shell: Luigi bounces, not Mario), Space Junk 3 (Luigi hits Tarantox's eyes/glands).
