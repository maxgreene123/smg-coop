# Sandbox "menus": status when testing was stopped (2026-12-07)

Made from main at ced4cf8. Testing was stopped on the coordinator's order in the middle of a lives-test run (its Dolphin was stopped; no run is going). The sandbox compiles: release `python scripts/build.py --check build/check-rel` = 0xDA80 of 0x10000 (baseline 0xD300: +0x780, 1920 bytes); debug with `-D MP_DEBUG_MENUS=1` 0xF8E0 of 0x14000; debug talk with `CHOOSE`/`BOTH` 0xFAE0. `python -I scripts/check_hooks.py --all`: 293 hooks, the 9 known flags only; every new hook "ok".

NOTE: `build/smg1/sys/main.dol` holds the last debug build (MENUS=1). Logs of runs: `build/res/NAME.txt` (the `[mp]` lines), helper `build/t.sh NAME LIMIT [UNTIL] [FRAMES]` (does the Dolphin process check, runs, extracts lines, counts errors).

## Per item

### 1. NPC talks that trigger events, yes/no from Wii Remote 2, windows, WIP 40 — written, NOT tested
- Release code written (input.cpp): pointer menus take Wii Remote 2. `MR::isStarPointerPointingPane` / `isStarPointerPointingTarget` asked for channel 0 also try channel 1, and `MR::testDPDMenuPadDecideTrigger` takes A from either remote, as decided by `menuRemotes()`: Wii Remote 1 only when "Player 2" is Off or Wii Remote 2 is not connected; during a conversation (`talkBusy`) only the talker's remote (so a yes/no in Luigi's talk is Wii Remote 2's); otherwise both. Covers ButtonPaneController (pause menu buttons, every yes/no: talks, the game-over save prompt, SysInfoWindow), the scenario select's stars, galaxy map icons; the galaxy map's four `testCorePadTriggerA(0)` calls take the same A. Cheap form: with both allowed, Wii Remote 1 pointing and Wii Remote 2's A also decides (not tied per remote).
- Test code written (debug_talk.cpp, single mode): `MP_DEBUG_TALK_AT_X/_Y/_Z` (character nearest a spot), `MP_DEBUG_TALK_CHOOSE=1|2` (talker's pointer on Yes/No + A while a yes/no shows, via `mpDebugChooseYesNo`), `MP_DEBUG_TALK_BITS=N`, `MP_DEBUG_TALK_END=T`, `MP_DEBUG_TALK_BOTH` (both players at one character pressing A on the same frames). Logs `talk t=N: yes/no shows/gone`, `yes/no decided: yes Y`, `talk t=N events: star bits ... lives ... p1/p2 life ... mode`.
- Planned runs (none done), stage / AT spot (from `scripts/stageobjects.py`):
  - shop Luma: KoopaJrShipLv1Galaxy sc 1, TicoShop (-21452 4920 -39884), `CHOOSE=1 BITS=100 END=2600`
  - sign: EggStarGalaxy, SignBoard (-5300 -12950 -17282)
  - Polari / galaxy map: AstroGalaxy, ButlerMap and Butler (1543 909 -1599)
  - penguin race: OceanRingGalaxy sc 2, PenguinRacerLeader (-10300 1550 8800), `CHOOSE=1 END=3500` (then lose: expect the game's miss)
  - Boo race: PhantomGalaxy sc 2, TeresaRacer (20294 -28189 13467)
  - Hungry Luma talk: Good Egg 2 TicoFat (-32844 -6985 -29029)
  - WIP 40: `MP_DEBUG_TALK_WHO=3` in HeavenlyBeachGalaxy with `-D MP_DEBUG_SPLIT=1`; signs in the second slot: WHO=3 in EggStarGalaxy with AT1 (-5300 -12950 -17282), AT2 (-5865 -12110 -17620) (two signs 1066 apart; check their talk type in the t=1150 listing); same frame: `MP_DEBUG_TALK -D MP_DEBUG_TALK_BOTH`.
- Windows from Wii Remote 2 (letters, storybook, Hungry Luma info): input.cpp hooks unchanged, still untested (need story state).

### 2. Comet Observatory — not started (research only)
- Dome entrances are `AstroChangeStageCube` areas: player 1's position only (`MR::getPlayerPos`), and domes (`Obj_arg0` 5) need `MR::hasGrandStar(arg2)`: locked with no save. Idea, not written: a vtable hook on its movement that runs it again in player 2's scope (either player enters; ~60 bytes).
- Observatory placements (scenario 1): TicoGalaxy Hungry Lumas (3150 649 1700, wants 50, SW_A 10) and (-1250 950 7300, wants 100, SW_A 11); TicoAstro, KinopioAstro (layerc), Rosetta (layere, SW_B 25), ButlerMap/Butler (1543 909 -1599), 8 AstroChangeStageCubes.
- Test code written: `MP_DEBUG_STARBITS_FEED_VTABLE` in debug_starbits.cpp (pointer2's test file, 5 lines): the feeding test can take the Observatory's `TicoGalaxy` (vtable 0x805A09A4): `-D MP_DEBUG_STAGE=AstroGalaxy -D MP_DEBUG_STARBITS -D MP_DEBUG_STARBITS_FEED -D MP_DEBUG_STARBITS_FEED_VTABLE=0x805A09A4`. Not run.
- Launch stars in the hub: use the existing `MP_DEBUG_BINDS=0x8058FF8C` with a hub star's spot; not run.

### 3. Lives, game over, pause — partly tested
- `-D MP_DEBUG -D MP_DEBUG_STAGE=EggStarGalaxy -D MP_DEBUG_MENUS=1`, `sh build/t.sh m1c 280 'test done' 1` (run `m1c`/`m1d`, 0 error lines; the test has no `test done` yet because the game over waits on its prompt):
  - PASS player 1 at 0 lives uses one of player 2's: `menus t=1100 lives set to 0/2`, `player 1 down: respawning at partner`, `lives 0/1 ... pending 1 0`, then player 1 80 from player 2.
  - PASS player 2 at 0 lives sits out: `player 2 down with no lives left: out for this stage`, `p2 life 0 hidden 1 parked 1`.
  - PASS a 1-up brings player 2 back with full health (fix below): `a 1-up`, `t=1452 p2 life 3 hidden 1 parked 1`, `lives 1/1 out 0`, `player 2 joins` t≈1481, 79 from player 1. Before the fix he came back with health 0 (run `m1b`).
  - Both out: `player 2 down with no lives left`, player 1's damage death at 0 lives: GAME OVER, then the game's "Save your progress and quit?" window (frames `build/res/m1c.png`, frames 2136-4500). Not a hang: the game waits for a pointer choice. Wii Remote 2's pointer on its "No" pane (found) with A did NOT select it (run `m1d`, 15 tries). Last run (`m1e`, stopped) adds a control (Wii Remote 1 after 600 frames) and logs `valid 0/1, in screen, pointing` per channel to tell whether Wii Remote 2's pointer is invalid in that window (likely `getStarPointerLayout(1)->mIsPointerValid` false, or the SysInfoWindow's own star pointer mode). NEXT: rerun `m1e`, read the `window's button` lines; if Wii Remote 1 works and 2 does not, the menu pointer change needs the 2P pointer made valid there. Then see what follows the prompt (Yes: `-D MP_DEBUG_MENUS_YES`), and whether both players come back with fresh lives (`mpLivesStageStart` gives player 2 3 if at 0; consider the game's own count instead).
  - Note: `decLife(0)` alone never kills (health 0, no death): the test sets `MarioActorNrvGameOver` after it.
- Pause menu buttons with Wii Remote 2's pointer: test written (`MP_DEBUG_MENUS=2`), not run.
- WIP 35 done, not run: `MP_DEBUG_PAUSE` without `MP_DEBUG_SPLIT` sets split mode 60 fps at t=1 (debug.cpp), so its recipe needs no extra option. Rerun the pause recipe without `-D MP_DEBUG_SPLIT=2` and check the documented 60 fps lines (`t=1491 ... split 0`, `t=1761 ... split 1`).

### 4. Races and comets — written, NOT tested
- Daredevil comets ("Dark" comets, 1 health point: `MR::isGalaxyDarkCometAppearInCurrentStage`): respawn.cpp `catchDeath` now returns false there: a hit on either player is the game's own miss (restart), no respawn at the partner. Test written: `-D MP_DEBUG_STAGE=BattleShipGalaxy -D MP_DEBUG_SCENARIO=4 -D MP_DEBUG_MENUS=6` (t=1200 player 2 hurt; after the restart player 1 hurt; done at t=600 of the third start). Note: the test hurts with `decLife`, which never kills (see item 3): change it to set the game-over nerve too, as MENUS=1 does. Dark comets: BattleShip 4, CosmosGarden 4, HellProminence 4, OceanPhantomCave 4, Phantom 4.
- Rail races (penguins, Boos): respawn.cpp hook on `PlayerRacer::updateRacer`: the race judge runs as the player further along the race rail (player 2's scope when player 2 is), so either player's finish wins. Untested.
- Cosmic Mario: Ghost comets HoneyBeeKingdom 4, IceVolcano 4, OceanRing 4, ReverseKingdom 4. Win: either player takes its Power Star (binds.cpp); plan `-D MP_DEBUG_STAGE=HoneyBeeKingdomGalaxy -D MP_DEBUG_SCENARIO=4 -D MP_DEBUG_STORY=3 -D MP_DEBUG_STORY_STAR_HERE`. Loss: `-D MP_DEBUG_END=N`, expect `player 2 sits out the miss` and a second `created` line. Edge case seen in code: `GhostPlayer::attackSensor` judges by player 1's rush sensor only, so Cosmic Mario touching the star during Luigi's star-get could still count as his win.
- Purple coins: test written (`-D MP_DEBUG_SCENARIO=5 -D MP_DEBUG_MENUS=5` in EggStarGalaxy: player 2 put on each live purple coin, `coins` lines, the star). Not run. Bomb timer: not started.

### 5. Prologue and ending — not started
- Every `MP_DEBUG_MENUS` build logs stage changes (`menus f=F: stage S, player 2 P, lives A/B`) and a line every 600 frames with no player 2: use with `MP_DEBUG_STAGE=PeachCastleGardenGalaxy` / `EpilogueDemoStage` and long limits.

### 6. Skipped fly-in — written, NOT tested
- `-D MP_DEBUG_STAGE=EggStarGalaxy -D MP_DEBUG_MENUS=3`: debug.cpp sets `GameDataFunction::onGalaxyScenarioFlagAlreadyVisited(stage, scenario)` before the load; Wii Remote 2's A every 30 frames from t=150 until player 2 is in play; expect `player 2 joins` far before t≈973 and both players together.

### 7. First-person view for player 2 (WIP 43, gap 9) — written, NOT tested
- split.cpp: D-pad up on Wii Remote 2 already puts player 2 in the game's own `MarioFpView` state (his update reads Wii Remote 2). New: that state's `MR::startSubjectiveCamera` / `endSubjectiveCamera` calls are skipped when the state is player 2's (they drove player 1's game camera), and `firstPersonView()` makes player 2's half look from his head (120 up), turned by Nunchuk 2's stick like `CameraSubjective` (dead zone 0.3, speed eased x0.9, up 45 / down 80 / sides 80 degrees). D-pad down or A leaves it (the state's own rule). Outside first-person, D-pad down does what the game does for player 1 (only a "camera NG" sound, from the game's camera code for Wii Remote 1): nothing added.
- Unchecked: the stick's up/down sign (written as stick up = look up; the game's `CameraSubjective` may invert: compare with player 1 in the test's `fp` lines, "up N" column); in player 1's half Luigi in first person has his head and hands hidden (the game hides them on the actor). `isPossibleToShiftToFirstPersonCamera` follows player 1's camera area.
- Test written: `-D MP_DEBUG_STAGE=EggStarGalaxy -D MP_DEBUG_MENUS=4` (`fp t=...` lines every 10 frames t=1090-1600, frames 1275-1700 for the picture).

### Final reruns — none done
Regression, the three talk rows, gaps, pause, HUD rows, comet timer, purple coin, Observatory, ending and prologue rows: all still to run after the changes (release code changed in input.cpp, split.cpp, respawn.cpp, lives.cpp).

## Changed files
- `src/input.cpp`: pointer menus for Wii Remote 2 (release).
- `src/split.cpp`: player 2's first-person view; MarioFpView's subjective camera calls (release; includes MarioState.hpp, GamePadUtil.hpp, MathUtil.hpp).
- `src/respawn.cpp`: daredevil comets are the game's miss; rail races follow the player further along (release; includes EventUtil.hpp, RailUtil.hpp).
- `src/lives.cpp`: a 1-up that brings back a player 2 who sat out restores his health (release, 3 lines).
- `src/settings.cpp`: debug only (`MP_DEBUG_MENUS`): records the pause menu, logs `menus t=N: pause menu appears`.
- `src/debug/debug_menus.cpp`: new (helpers in every debug build; tests under `MP_DEBUG_MENUS=1..6`).
- `src/debug/debug_talk.cpp`: AT spot, CHOOSE, BITS, END, BOTH options.
- `src/debug/debug.cpp`: calls `mpDebugMenusFrame` (every frame, before the no-player-2 return) and `mpDebugMenusInput`; visited flag for MENUS=3; pause test forces 60 fps; header lines for MENUS and PAUSE.
- `src/debug/debug_starbits.cpp` (pointer2's test file): `MP_DEBUG_STARBITS_FEED_VTABLE`.
- `include/mp.hpp`: fields and declarations below.

## Hooks added (all checked with check_hooks.py: ok)
| Address | Kind | Replaces | File |
|---|---|---|---|
| 0x803FA9EC | kmBranch + trampoline (stwu r1,-32) | `MR::isStarPointerPointingPane` | input.cpp |
| 0x803FABD4 | kmBranch + trampoline (stwu r1,-64) | `MR::isStarPointerPointingTarget` | input.cpp |
| 0x803D2B6C | kmBranch | `MR::testDPDMenuPadDecideTrigger` | input.cpp |
| 0x8035A6F0 | kmCall | `GalaxyMap::tryFocusIn`'s `MR::testCorePadTriggerA(0)` | input.cpp |
| 0x8035C5D8 | kmCall | `GalaxyMapController::tryChangeMode`'s `testCorePadTriggerA(0)` | input.cpp |
| 0x8035C73C | kmCall | `GalaxyMapController::tryDisplayAndKeyWait`'s `testCorePadTriggerA(0)` | input.cpp |
| 0x8035DBCC | kmCall | `GalaxyMapGalaxyDetail::exeDisplay`'s `testCorePadTriggerA(0)` | input.cpp |
| 0x8031181C | kmCall (asm passes r31 = the state) | `MarioFpView::start`'s `MR::startSubjectiveCamera` | split.cpp |
| 0x80311904 | kmCall | `MarioFpView::update`'s `MR::endSubjectiveCamera` | split.cpp |
| 0x80311978 | kmCall | `MarioFpView::close`'s `MR::endSubjectiveCamera` | split.cpp |
| 0x803119C8 | kmCall | `MarioFpView::forceClose`'s `MR::endSubjectiveCamera` | split.cpp |
| 0x8019823C | kmBranch + trampoline (stwu r1,-96) | `PlayerRacer::updateRacer` | respawn.cpp |

## New fields
- `MpState` (at its end): `bool p2FirstPerson; f32 p2LookAngle[2]; f32 p2LookSpeed[2];` (split.cpp).
- `MpDebug` (at its end): `u32 menusStage; u8 menusStep; u32 menusFrame; void* menusPause; bool menusYesNo; bool menusDecided; const LayoutActor* menusLayout;`.
- Declarations (debug section of mp.hpp): `mpDebugMenusFrame`, `mpDebugMenusInput`, `mpDebugPointAt`, `mpDebugChooseYesNo`, `mpDebugTalkEvents`.

## Code size
Release 0xD300 -> 0xDA80 (+1920 bytes; budget was about 2 KB). `firstPersonView` alone is 0x278 bytes (JMASin/CosDegree inline); trim there first if room is needed.

## For the next session
- Finish item 3's game-over check (rerun `m1e`): whether Wii Remote 2's pointer is valid in the game-over save window; if not, the menu-pointer change does not reach system windows and needs the 2P pointer enabled there.
- The game over with both players out works as in the game: GAME OVER, then "Save your progress and quit?" (pointer Yes/No). With no Wii Remote pointer scripted, it waits forever: not a hang.
- Run every written test above, then the final reruns. Fix MENUS=6's hit (use the game-over nerve, not `decLife`).
