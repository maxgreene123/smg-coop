# Sandbox `enemies`: status (stopped on request, 2026-12-07)

Made from main at ced4cf8. All testing stopped; no Dolphin of this sandbox runs. Release build compiles:
`python scripts/build.py --check build/check-rel` gives `mod code: 0x806c0000-0x806cd680` (0xD680). Base ced4cf8 measured in an isolated copy: 0xD300. Growth +0x380 (896 bytes).

Run logs of every test below: `build/enemies/NAME.txt` (the `[mp]` lines), `NAME.build.txt`, `NAME.run.txt`. Helper: `sh build/enemies/run.sh NAME STAGE LIMIT UNTIL -D ...` (process check, debug build, run, log copy, error count). All runs had 0 error lines.

## Per item

### 1. Walking enemies notice, chase, attack the nearer player (existing `MP_DEBUG_AIMING`, two new options)
Done and tested (no code fix needed for these):
- Goomba (Kuribo `0x8056C5BC`), `EggStarGalaxy -D MP_DEBUG_SCENARIO=1 -D MP_DEBUG_AIMING=0x8056C5BC -D MP_DEBUG_AIMING_AHEAD`, `UNTIL='test done: aiming'`, run 220 (`aim-kuribo2`): phase 1 nerve FindPlayer `0x8069f9b4` t=1220, Chase `0x8069f9b8` (d2 423 -> 119), AttackSuccess `0x8069f9bc`, `life p1 3 p2 2`; phase 2 the same on player 1 (`life p1 2`, then 1, `player 1 down`), player 2 untouched. Without `_AHEAD` (`aim-kuribo`) it never noticed player 2: the test put him behind it, outside its sight fan.
- Li'l Cinder (Meramera `0x8056D17C`), `HellProminenceGalaxy -D MP_DEBUG_SCENARIO=1 -D MP_DEBUG_AIMING=0x8056D17C` (`aim-cinder`): phase 1 `aimed p1 0 p2 60`, d2 482 -> 172, `face2` 79-94, `life p2 2` t≈1400; phase 2 `aimed p1 60 p2 0`, d1 -> 287, `life p1 2` t≈2000.
- Piranha (PackunPetit `0x8056EAD0`), `EggStarGalaxy -D MP_DEBUG_SCENARIO=1 -D MP_DEBUG_AIMING=0x8056EAD0 -D MP_DEBUG_AIMING_AHEAD` (`aim-packun`): turns to the near one (`face2 97/99`, nerve `0x8069fc40`/`fc44` with `aimed p2`; phase 2 `face1 97/99` with `aimed p1`). Each near player then went `down` (probably fell off the small planet the spot is on): partly shown.
- Koopa (NokonokoLand `0x8056E35C`), `OceanRingGalaxy -D MP_DEBUG_SCENARIO=1 ... -D MP_DEBUG_AIMING_AHEAD` (`aim-koopa`): walks its rail in Walk `0x8069fbbc` with `reads 0`: a Koopa Troopa does not look for the player at all (only its collisions and messages matter; tested in item 2).
- Bullet Bill: item 3. Octoomba and Magikoopa were passed earlier (recipe row) and not rerun.
- Boo (Teresa `0x805712AC`), PhantomGalaxy scenario 1 (`aim-boo`): not reached. Its Boos are in DarknessRoomZone/TeresaHouseZone; a player warped there is put back within 5 frames (player 1 too). Same with the Koopas of StarDustGalaxy's ThrowTutorialZone. Next try: `OceanPhantomCaveGalaxy` scenario 1, GhostShipCaveZone Boos at (-12257 1716 -83833).
- Chomps: no enemy class; they are `Rock` (MapObj, rolling on a rail from a RockCreator: `WanwanRolling`), they do not chase. Untested.
New test options in `src/debug/debug_aiming.cpp`: `MP_DEBUG_AIMING_AHEAD` (the near player in front of the enemy), `MP_DEBUG_AIMING_SCENE_X/_Y/_Z` (target nearest that spot; written, compiled, not run).

### 2. Luigi's touch, stomp, spin, kick, ground pound, star bit, shell
Done and tested with the new test `src/debug/debug_enemies.cpp` (`MP_DEBUG_ENEMIES`, header comment lists the acts). Player 1 stays at the start, 2500-27000 away, life 3 throughout.
- Goomba: `EggStarGalaxy -D MP_DEBUG_SCENARIO=1 -D MP_DEBUG_ENEMIES=0x8056C5BC -D MP_DEBUG_ENEMIES_ACTS=41325`, `UNTIL='test done: enemies'`, run 300 (`en-goomba2`; first run `en-goomba` acts 13425):
  - stomp: FlatDown `0x8069f9c8`, `dead 1`, player 2 bounces (h 150 -> 336), `coins` +1 when he lands (the coin pops at the Goomba; he collects it);
  - spin: Stagger `0x8069f9c4` 10 frames after the shake; walking into it: BlowDown `0x8069f9d4` t=2130, `dead 1` (kick); its 3 star bits pop where it dies;
  - ground pound: HipDropDown `0x8069f9cc`, `dead 1`, `coins` +1;
  - star bit (Wii Remote 2's pointer in player 2's half, B): `player 2 shoots a star bit ...`, `bits` -1 per shot, Stagger `0x8069f9c4` (run `en-goomba` t=2855; in `en-goomba2` the Goomba walked and the shots missed);
  - side touch: in `en-goomba2` act 5 the Goomba chased and hit player 2 (`p2 life 2` t=3010, `life 1` t=3161, `player 2 down` later), player 1 `life 3`. (The scripted walk-into act 4 ended in a stomp instead: the Goomba hops when it finds the player.)
- Koopa shell: FIXED (bug found). `OceanRingGalaxy -D MP_DEBUG_SCENARIO=1 -D MP_DEBUG_ENEMIES=0x8056E35C -D MP_DEBUG_ENEMIES_ACTS=18 -D MP_DEBUG_ENEMIES_KEEP` (`en-koopa-fix`): stomp -> ShellStart `0x8069fbe8`, landing on the shell -> BecomeJetTurtle `0x8069fbf8`, `held 0x814ab274 ... 61-92 from the player, 22900 from the other` t=1260-1590. A/B with `-D MP_DEBUG_ENEMIES_PULL_OFF` (`en-koopa-off`): the shell flew 22,000 units to player 1 and stayed in his hands (`2115 -> 88 from the other`).

### 3. Bullet Bill homing (HomingKiller `0x80568B60`)
Done and tested, no fix needed: `EggStarGalaxy -D MP_DEBUG_SCENARIO=3 -D MP_DEBUG_AIMING=0x80568B60 -D MP_DEBUG_AIMING_FRONT=1500.0f -D MP_DEBUG_AIMING_NEAR=900.0f`, `UNTIL='test done: aiming'`, run 300 (`aim-bill`; the DorayakiFortressZone launchers, switched on by the test): `3 launchers started`; shots at t=1150 and t=1597 with `player 2 900 in front`: MoveStart `f5e4`, ChaseStart `f5ec`, Chase `f5f0`, `aimed p1 0 p2 30`, d2 -> 213 / 194, Break `f5f8`, `p2 life 2` then `1`; shot t=2057 with `player 1 900 in front`: `aimed p1 30 p2 0`, d1 748 -> 422, `face1` 89-95 (log ends at t=2230 in the excerpt, test done at 2401).

### 4. Enemies that grab the player
Search result: in Game/Enemy only Poihana binds the player (binder sensor, autorush); Karikari cling through KarikariDirector (not a bind). Sandstorm has a binder but is a hazard (hazards agent). No boss binds.
- Karikari: FIXED (bug found). `EggStarGalaxy -D MP_DEBUG_SCENARIO=1 -D MP_DEBUG_ENEMIES=0x8056B124 -D MP_DEBUG_ENEMIES_ACTS=687 -D MP_DEBUG_ENEMIES_X=-17417.0f -D MP_DEBUG_ENEMIES_Y=-11992.0f -D MP_DEBUG_ENEMIES_Z=-7773.0f` (`en-kari3`): `cling 2 on p2` t=1380, Karikari 132 from player 2; Wii Remote 2's shake t=1400 -> `cling 0`, nerve `0x8069f890`, blown away; act 8 `cling 2 on p2`, `p2 life 2`; act 7 player 2 killed t=2010 -> `player 2 down: respawning at partner` -> `cling 0` t=2015. Player 1 `life 3`, `cam 0` throughout. A/B `-D MP_DEBUG_ENEMIES_CLING_OFF` (`en-kari-off`): the Karikari flew to player 1's joints (10764 from player 1 and closing), player 2's shake freed nothing (`cling 2`), then `player 1 down` and `player 2 down` (both drained).
- Poihana (`0x8056F14C`), HeavenlyBeachGalaxy scenario 1, ColdTwinFallZone: grab works without a fix (binds.cpp): `-D MP_DEBUG_ENEMIES_ACTS=482 -D MP_DEBUG_ENEMIES_KEEP -D MP_DEBUG_ENEMIES_POUND_AHEAD=350.0f -D MP_DEBUG_ENEMIES_X=9683.0f -D MP_DEBUG_ENEMIES_Y=8074.0f -D MP_DEBUG_ENEMIES_Z=40110.0f` (`en-poi`): ShootUp `0x8069fcdc` and player 2 thrown up (h -> 1137) three times; player 1 43600 away, `cam 0`, bound to nothing. Its bind lasts 2 frames (it throws at once), so "shake to get free" and "lets go on death" do not apply. FIXED: player 2's ground pound beside it (`-D MP_DEBUG_ENEMIES_ACTS=2`, `en-poi-pound`): Shock `0x8069fce4` t=1240, then SwoonLand `fcec`, Swoon `fce8`, Recover `fcf0`. A/B `-D MP_DEBUG_ENEMIES_POUND_OFF` (`en-poi-pound-off`): no Shock; it chased and threw player 2.
- Known, not fixed: Poihana's grab rumbles Wii Remote 1 (`MR::tryRumblePadMiddle(this, WPAD_CHAN0)`), also when it grabs player 2.

### 5. Enemy logic reading "the player" outside the helpers
Survey script: `python -I build/enemies/enemy_sites.py Enemy` (uncovered calls per file), `build/enemies/enemy_funcs.py` (enclosing function). Most remaining reads (isPlayerHipDropFalling/Land in Kuribo, Takobo, Karon... attackSensor; isPlayerCarryAny in NokonokoLand) sit in attackSensor/receiveMsg, so interaction.cpp's scope already makes them player 2's. Fixed: KarikariDirector::movement (cling), JetTurtle::appearAndTryTaken via NokonokoLand/KameckTurtle/RemovableTurtle (pull), ground-pound and spin reads in enemy logic (Poihana::tryHipDropShock, Poihana::isNeedForGetUp, Hanachan::applyPlayerHipDropReaction, Mogu::isNearPlayerHipDrop, Mogucchi::checkHipDrop, MogucchiHillPiece::control, StinkBugSmall::isShakeChance), spin pull (Teresa::addDriftVelocity, Meramera::updateExtinguishMtx). Only Poihana's shock was tested; Wiggler, Monty Mole, Boo drift and Li'l Cinder spin are untested. Not fixed / not checked: WaterBazooka and StinkBugParent (boss-like, bosses2's area), BombHeiLauncher::exeLauncherWait (MR::isOnPlayer), JumpGuarder/BegomanSpring isPlayerInRush (camera only).

### Final reruns (regression, Torpedo Ted, aiming row, launch star, pull star P2, Bowser 1)
NOT STARTED (stopped before). The next session must run them on this sandbox's sources before merging; the changes touch interaction.cpp, aiming.cpp, respawn.cpp, bosses.cpp (Major Burrows recipe row too, since checkHipDrops changed).

## Changed files
- `src/aiming.cpp`: comment; 9 aimed reads; pull hook.
- `src/interaction.cpp`: Karikari section at the end (4 hooks, `mpLetGoClinging`).
- `src/bosses.cpp` (bosses2's file, 6 lines): `checkHipDrops` clears `MpState::aimPlayer` around both checks, so the first check is player 1's ground pound and the second player 2's (otherwise, with the new aimed hip-drop read, both would read the nearer player).
- `src/respawn.cpp` (1 line): `mpLetGoClinging(index)` after `mpDropBind` in `mpRespawnIfPending`.
- `include/mp.hpp`: fields below, prototypes `mpLetGoClinging`, `mpDebugEnemiesFrame/Input`.
- `src/debug/debug.cpp` (2 lines): calls `mpDebugEnemiesFrame(state)` and `mpDebugEnemiesInput()`.
- `src/debug/debug_aiming.cpp`: `_AHEAD`, `_SCENE_X/Y/Z`.
- `src/debug/debug_enemies.cpp`: new test.

## Hooks added (all checked with `python -I scripts/check_hooks.py --all`: ok)
- aiming.cpp `kmCall` 0x80302564, 0x8030257C, 0x80302594, 0x803025AC: MarioHolder::getMarioActor in MarioAccess::isHipDropFalling -> aimedHolderActor.
- aiming.cpp `kmCall` 0x803025E8: same in MarioAccess::isHipDropLand.
- aiming.cpp `kmCall` 0x80302618, 0x80302634, 0x80302654: same in MarioAccess::isSwingAction.
- aiming.cpp `kmCall` 0x80303EF4: same in MarioAccess::calcSpinPullVelocity (added last; in the builds of aim-boo/packun/cinder/bill, untested on its own).
  (These 9 are under `#ifndef MP_DEBUG_ENEMIES_POUND_OFF`.)
- aiming.cpp `kmBranch` 0x803F2FC4: replaces MR::tryPlayerPullActor (player nearer the shell pulls it; under `#ifndef MP_DEBUG_ENEMIES_PULL_OFF`).
- interaction.cpp `kmBranch` 0x8010E078: replaces MR::getKarikariClingNum (count only for the player they cling to, told by p2Context).
- interaction.cpp `kmBranch` 0x8010E100: replaces MR::removeAllClingingKarikari (only for that player).
- interaction.cpp `kmCall` 0x8010D140: Karikari::attackSensor's call of KarikariDirector::registCling (first bite sets the owner; the other player is not bitten while some cling).
- interaction.cpp `kmWritePointer` 0x8056B2F8: KarikariDirector vtable movement (runs in player 2's scope when they cling to player 2; lets go when player 2 is parked).
  (These 4 are under `#ifndef MP_DEBUG_ENEMIES_CLING_OFF`.)

## New fields
- `MpState::clingPlayer2` (bool, end of MpState).
- `MpDebug` (end): `enemyTarget`, `enemySpot[3]`, `enemyPointer[2]`, `enemyPointerSet`, `enemyHeld`.

## For the next session
- `run.sh` checks only for the user's Dolphin; keep doing the process check.
- Warping a player into some zones (Ghostly's dark rooms, Space Junk's ThrowTutorialZone) is undone within 5 frames for either player: pick enemies in zones the player can reach.
- Test placements on small planets (Good Egg's bean) make players fall off: `player N down` lines there are falls, not enemy damage.
- Suggested recipe rows: the commands above (Goomba acts, Koopa shell, Karikari, Poihana grab, Poihana ground pound, Bullet Bill on each player, Goomba/Li'l Cinder aiming). Checklist rows to update after the reruns: "Walking enemies" (Goomba, Li'l Cinder, piranha tested; Koopa does not chase; Boo not reached), "Objects/enemies handling Luigi's touch..." and "Stomps and spins by Luigi" (Goomba stomp, spin, kick, pound, star bit, side hit; Koopa shell fixed), "Bullet Bills" (Bullet Bill both ways), "Enemies that grab the player" (Karikari fixed, Poihana works, ground-pound shock fixed).
