# Super Mario Galaxy (USA) 2-player co-op: plan and test checklist

## Resume here (state on 2026-12-05, evening)
- Everything is merged, tested and pushed to https://github.com/maxgreene123/smg-coop. No agents running, no sandboxes.
- `build/smg1` holds the release build of the current code. The WBFS in `out/` is older than the code: rebuild it (`python scripts/build.py wbfs`) when the user asks for a Wii build.
- Next work, in order: `docs/WIP.md` items 1 and 2 (underwater tint in Luigi's half, blue band at the split line), then the untested items 5 to 10.
- Start with `CLAUDE.md`, then this file, then `docs/WIP.md`. Working test commands: `docs/test-recipes.md`.
- The user's Dolphin play profile is `build/dolphin-play`; their test session uses `build/testplay-disc` and `build/dolphin-testplay`. Hands off all three.

Local co-op for real Wii hardware (USB Loader GX) and Dolphin. Player 1 (Wii Remote 1) is the game's own Mario. Player 2 (Wii Remote 2 + Nunchuk) is a second MarioActor playing Luigi. No PC or online parts.

## Layout
- `src/*.cpp`, `include/mp.hpp`: the mod (C++), compiled with Petari's CodeWarrior GC/3.0a3 against Petari's headers and linked into `main.dol` with Kamek. Include `mp.hpp` first in every source.
  - Memory (MEM1): code at 0x806C0000 (64 KB room; 26 KB release, 31 KB debug with every option), `MpState` at 0x806D0000 (4 KB room, under 0.5 KB used), the game's heap from 0x806D1000. `boot.cpp` moves the heap up and sets up `MpState` in OSInit. All mutable data lives in `MpState`; `build.py` rejects .bss/.data/.ctors in the objects and code that would reach the state.
  - `frame.cpp` owns the frame-loop hooks (update, calcAnim); `debug.cpp` holds all debug-only hooks and state (`MpState::debug`).
- `scripts/build.py [wbfs] [-D MP_DEBUG ...]`: builds `build/main.dol` and the extracted game in `build/smg1`. `wbfs` also writes `out/wbfs/Super Mario Galaxy Multiplayer [RMGEMP]/RMGEMP.wbfs`. The memory layout comes from `include/mp.hpp`.
- `scripts/dolphin-test.sh run SECONDS`: boots `build/smg1` in an off-screen test Dolphin at idle priority, using `build/dolphin-user`. Logs go to `build/dolphin-user/Logs/dolphin.log` and frames to `Dump/Frames`.
- `scripts/sweep.sh [SECONDS] GALAXY...`: debug build + run per galaxy; results in `build/sweep/GALAXY/`.
- `scripts/frames.py`: contact sheet of the frames.
- `scripts/player_sites.py`: produces `docs/player-sites.md`.
- Debug builds (`-D MP_DEBUG`):
  - `MP_DEBUG_STAGE=EggStarGalaxy`: jump straight from the title into that galaxy; no save needed.
  - `MP_DEBUG_INPUT`, `MP_DEBUG_PAUSE`, `MP_DEBUG_FEATURES`, `MP_DEBUG_TRAVEL`, `MP_DEBUG_POWERUP`, `MP_DEBUG_SCREEN`: scripted tests and logs (see `src/debug.cpp`).
- Rules for test runs: never test while the user's Dolphin is running, and never overwrite the WBFS while it is open.

## Done (tested in Dolphin unless marked)
| Feature | Where |
|---|---|
| Luigi spawns beside Mario in every stage (not the title/file select) and flies in with him | player2.cpp, flyin.cpp |
| Wii Remote 2 drives Luigi; its co-star pointer powers are off while Luigi plays | input.cpp, costar.cpp |
| Side-by-side split screen, Luigi chase camera (D-pad turns it); full screen in cutscenes. Setting "Split screen: Off / 30 fps / 60 fps" (default 60): 60 fps draws the 3D scene twice a frame (both halves every frame; Dolphin: +0.8 ms CPU per frame on Good Egg, the GPU cost needs the real Wii); 30 fps alternates halves | split.cpp |
| Pointer aiming and screen positions of 3D things follow each camera's half | screenpos.cpp |
| Objects near Luigi stay alive and drawn when Mario is far away: clipping counts both cameras (A/B tested: Luigi 27,800 units from Mario in Good Egg; without it his planet and launch star vanished) | clipping.cpp |
| Luigi's camera keeps Mario's camera's distance and height (eased); water reflections (mirror lakes) per half | split.cpp |
| Luigi's power-up models are loaded (the stage only loaded the save character's: Luigi taking a Bee/Boo/Spring/Ice/Rainbow item would freeze) | powerups.cpp |
| Bosses and enemies chase the nearer player (MR::moveAndTurnToPlayer); Major Burrows counts Luigi's ground pound; Bomb Boos ignore Luigi's spin; the airship cannon-shell bounce goes to the player who landed | targeting.cpp, bosses.cpp |
| Split screen drawing: 3D in the half, 2D screen passes (HUD, silhouettes, underwater filter) over the whole screen clipped to the half; water refraction mapped to the half; texture passes in EFB corners (collision shadows) untouched | split.cpp |
| Per-player HUD: life meter each; Luigi's own lives counter (Luigi icon) | hud.cpp, lives.cpp |
| Pause menu "Multiplayer" page (button 2): Split screen, Player 2, Respawn | settings.cpp |
| A death costs that player a life and they respawn beside the partner; pits catch Luigi too | respawn.cpp |
| Luigi with no lives sits out the stage; 1-ups count for both | lives.cpp |
| Button 1 teleports to the partner: debug and test builds only (`MP_DEBUG`, `MP_WARP`); removed from the release at the user's request | player2.cpp |
| Launch stars, sling stars, pipes, cannons, warp pads: Luigi rides along with Mario (tested: launch star capture) | player2.cpp |
| Players don't hit each other (no sparks) but are solid to each other: overlapping bodies push apart through Mario's own push (tested with `MP_DEBUG_COLLIDE`: Luigi put inside Mario → 80 apart within 10 frames; Luigi walking into Mario stops 70 away and pushes him along, never closer than 69) | player2.cpp |
| Cutscenes, the star-get and Mario's miss: Luigi sits out (parked) and returns beside Mario; conversations: Luigi listens; split screen stays on under boss/event cameras, full screen only in cutscenes (FEATURES regression passes; Bowser arena shows both halves; boss fights themselves not yet verified) | cutscenes.cpp, player2.cpp, split.cpp |
| Enemies and other objects aim at the nearer player through the game's movement helpers | targeting.cpp |
| Enemies and bosses that read the player's position directly (Magikoopas, Octoombas, Bullet Bills, Boos, piranha plants, Bowser's fire...) see the nearer player while their own logic runs; Megaleg excluded. Untested: Bullet Bills (switch-gated), power-up-form checks, most bosses | aiming.cpp |
| A death respawns the player above where the partner last stood for half a second (not above a partner in mid-air): two players falling into a pit lose one life each (tested with `MP_DEBUG_PIT`) | respawn.cpp |
| Switch areas trigger for either player; collapsing tiles and waiting platforms react to Luigi; invisible walls push Luigi; black holes keep working after a respawn; death floors kill the player who touched them; each half uses its own player's light. `MP_DEBUG_AREAS` tests pass: death floor, switch area, black hole (both players, stays active), collapsing tile, invisible wall, fire bar. Flip panels: untested (the test dropped Luigi beside the panel) | areas.cpp, debug_areas.cpp |
| Long hazards hit either player (the nearer, or each in turn when both touch): fire bars, fire jets, lava geysers and prominences, beams, shock waves, electric rails, rain clouds, fountains, Tarantox's sensors. Untested: SearchBeamer, LavaProminenceTriple, BeamGoRoundBeam, moving crystal cages, Tarantox, the turn-taking | hazards.cpp |
| Luigi's air meter and Bee flight meter: beside Luigi in his half, draining with his air (`MP_DEBUG_AREAS=7` in Beach Bowl; a hang when Luigi entered water was found and fixed: showing the meter re-entered its own update). The Bee meter is untested. Luigi's half has no underwater tint yet (work/pending/splitfx.cpp) | hud.cpp |
| Coins, star bits, stars, purple coins: one shared count (the game's) | (game) |
| Drop-in/out on Wii Remote 2 connect (untested), Player 2 off/on (tested) | player2.cpp |
| Heap reserved for the mod whatever path the disc loader takes, state set up at boot (real Wii safety) | boot.cpp |

## Testing in the user's session
- `python scripts/build.py -D MP_WARP` adds a **Warp** row to the pause menu's Multiplayer page (test builds only): left/right picks a galaxy and scenario, button 1 goes there; both players can spin.
- The user's test session boots `build/testplay-disc` (its own `sys/` with the test `main.dol`; `files` is a junction to `build/smg1/files`) with the profile `build/dolphin-testplay` (a copy of the play profile and its save), so test builds and warps never touch the real save, the WBFS or `build/smg1`.
- While it runs: no harness runs. Builds are fine (`build/smg1` is not the session's disc), and `--check DIR` builds compile into DIR only.

## Remaining work (2026-12-05, end of day)
| # | Task | Who |
|---|---|---|
| 1 | Luigi's half has no underwater tint: splitfx.cpp's per-half water filter is merged but Luigi's half stayed grey in the Beach Bowl test (`build/test/splitfx-compare.png`) | main session |
| 2 | Thin blue band at the split line at 60 fps on rippling water and ice | main session |
| 3 | Flip panels under Luigi: the test dropped him beside the panel; fix the test, rerun `MP_DEBUG_AREAS=4` | main session |
| 4 | On-screen frame timing for the Wii (`work/pending/profile.cpp`, `-D MP_PROFILE`) and the memory watch (`work/wii/memwatch.cpp`) | main session |
| 5 | "Welcome to the Galaxy!" banner per half (`work/story/banner.cpp`); comet timer, purple coin counter | main session |
| 6 | Untested in the harness: Bullet Bill homing, bosses past Bowser 1 / Dino Piranha / Kingfin, Bee flight meter, SearchBeamer, Tarantox, two players in one hazard | main session or user |
| 7 | Real Wii: boots, 60 fps in heavy galaxies (Gusty Garden, Toy Time, Melty Molten, Bowser's Star Reactor), memory over a long session, Luigi's power-ups, pointer aiming | user |
| 8 | Code room: 48 KB of 64 KB (release). One debug test at a time fits (59 KB); every debug option at once does not | watch |

## Agents (none running)
Parallel agents each get a sandbox (`sh scripts/sandbox.sh NAME`: own copy of src/include/scripts, own build, test disc and Dolphin profile under `agents/NAME/`; Petari, tools and the game files are shared read-only through junctions; remove with `sh scripts/sandbox.sh remove NAME`, never `rm -rf`). The main session merges their changes and re-tests in the main folder. `sh scripts/agent-watch.sh MINUTES NAME...` prints a line when a sandbox shows no file activity. All of 2026-12-05's agents are merged and their sandboxes removed; their notes are in `docs/research/`.

| Agent | Where | Task | Status |
|---|---|---|---|
| Integration | main session | Merged from the research drafts: cutscenes.cpp, the full areas.cpp (switch areas, stood-on objects, hazards, black holes, invisible walls, death floors, player light), Luigi's air/Bee meter (hud.cpp), debug_areas.cpp (tests 1-7), build.py's Wii checks. splitfx.cpp is merged too (runs clean; its underwater filter for Luigi's half does not show yet). Still staged in `work/pending/`: profile.cpp (on-screen frame timing for the Wii). Hand-over with every working test command: this session's transcript; the commands are in `docs/test-recipes.md` | main session |
| Hazards | (sandbox removed) | Every long hazard on Luigi. Agent's A/B runs: Bowser's shock waves 0 hits without the fix, every wave with it; fire bar, fire jet, lava geyser, electric rails (new fix), Mecha-Koopa fire all hit Luigi with Mario far away; two players at one hazard take turns | merged (hazards.cpp, debug_hazards.cpp, scripts/stageobjects.py, areas.cpp edits); in main after the merge: `hazard RESULT KoopaShockWave: held p2 touched 93 frames, hit 3` |
| Aiming | (sandbox removed) | Enemies that read player 1's position directly: one choke point (LiveActor::movement's nerve and control for Game/Enemy and Game/Boss classes) answers with the nearer player. A/B tested by the agent on an Octoomba and a Magikoopa | merged (aiming.cpp, debug_aiming.cpp, scripts/stagesurvey.py); after the merge the Bowser and Dino Piranha fights, the regression and the pit test pass in the main folder |
| Water | (sandbox removed) | The intro lake is the planet's "Indirect" model: a ViewProjmap (mode 9) material sampling the screen capture, its texture matrix baked into the display list in calcAnim. Fixed at draw time for every such model (98 archives: crystals, ice, Boos...): the baked matrix is reloaded for the half being drawn. Also: mirror reflections in the 60 fps second pass, indirect particles' projection (unverified) | merged into split.cpp; verified in main: `build/test/lake-compare.png` (off / 30 / 60 fps look alike) |

The last WBFS built and tested by the main session (clipping, camera zoom, mirror water, power-up models, boss targeting; no cutscene/areas work) is `out/wbfs/...RMGEMP.wbfs`. User-reported still open: both views must stay on in boss fights (split turns off on boss event cameras); Bowser's shock waves miss Luigi.

## Test checklist: where single-player logic may break co-op

`docs/player-sites.md` counts the game's single-player calls by system (Mario's own code excluded):

| Kind | Calls | What it means |
|---|---|---|
| position | 555 | Reads player 1's position |
| state | 497 | Checks player 1's state |
| control | 711 | Moves, animates or hides player 1 |
| covered | 407 | Already aimed at the nearer player |

Each row below is a game system to test with both players. The risk comes from that count and how the system uses the player.

Status: ☐ untested, ✔ works, ✘ broken (bug noted), ◐ partly.

### Rides and objects that bind the player (control-heavy: highest risk)
The object takes over "the player" (animations, position, camera). If Luigi grabs one, the object would drive Mario.

| Object | Status | Expected / notes |
|---|---|---|
| Launch star (SuperSpinDriver) | ✔ | Luigi parks and rides along; Luigi can't use one alone |
| Sling star (SpinDriver), pipe, cannon, warp pad | ☐ | Same rule as launch stars |
| Pole (Pole.cpp: 26 control calls) | ◐ | Luigi can no longer grab any bindable object (player2.cpp addRushSensor); only Mario can use poles. Untested in-game |
| Swing / trapeze, vines (Plant), springs | ◐ | Same as Pole (blocked for Luigi) |
| Star Ball (Tamakoro), manta ray (SurfRay), bubble (Bubble) | ◐ | Mario only (blocked for Luigi); Luigi waits; button 1 to catch up |
| Pull stars, blue stars (co-star) | ☐ | Pointer-based; with Wii Remote 2 being Luigi, only Wii Remote 1's pointer pulls |
| Power Star / Grand Star pickup | ◐ | Luigi touching a star warps Mario onto it, and Mario collects it for the team. Untested: no star is reachable early in the test stage |
| Shells, Bob-ombs, coconuts (held objects) | ☐ | Holding an item may be player 1 only |

### Power-ups (state checks)
| Power-up | Status | Notes |
|---|---|---|
| Bee, Boo, Spring, Fire, Ice, Rainbow (invincibility), Red Star (flying) | ◐ | Power-ups now go to whoever touches the item (lives.cpp, MR::changePlayerItemStatus). Untested: Honeyhive's Bee Mushroom is caged and debug runs have no spin (no save) |
| Life Mushroom (max life 6) | ◐ | Goes to whoever touches it (same path as power-ups); untested |
| Coins healing, air bubbles | ✔ | Refill both players (lives.cpp); tested with a scripted coin |
| Water air meter | ☐ | Each player has their own air; the HUD air meter is Mario's only |

### Hazards and areas
| Hazard | Status | Notes |
|---|---|---|
| Bottomless pits (DeathArea) | ✔ | Checked for both players |
| Lava, freezing water, quicksand, black holes | ☐ | Kills come through MarioActor (per player), but areas may only check player 1's position |
| Water areas / swimming | ☐ | Water areas may only detect player 1 |
| Gravity areas, 2D sections, camera areas | ☐ | Camera areas follow player 1; gravity is per actor |
| Switches/areas triggered "by the player" (SwitchArea) | ☐ | Only player 1 triggers them |

### Enemies and bosses
| Kind | Status | Notes |
|---|---|---|
| Walking enemies (Goomba, Koopa...) | ◐ | Movement helpers aim at the nearer player; enemies reading player 1's position directly still go for Mario |
| Objects/enemies handling Luigi's touch, stomp, throw or hit | ◐ | interaction.cpp: during any message or collision involving Luigi, "the player" is Luigi (fixes Goomba ground-pound checks, shells flying to Mario's hand, ground-pounds launching Mario, and about 20 more found by a source scan). Star Bunny and penguin catches ignore Luigi. Not yet tested on a real Goomba |
| Stomps and spins by Luigi | ◐ | Sensors work per actor; Luigi was hurt by enemies in tests |
| Bosses (Dino Piranha, King Kaliente, Bowser Jr., Bowser...) | ☐ | Boss.cpp has 78 control calls: cutscenes and phases drive player 1 |
| Enemies that grab the player (Chomps, Undergrunts...) | ☐ | |

### Cutscenes, NPCs, menus, hub
| Kind | Status | Notes |
|---|---|---|
| Galaxy intro / fly-in | ✔ | Luigi flies in beside Mario (same path and flight animations) and they land together (flyin.cpp; tested Beach Bowl, Good Egg). Intros without a fly-in: Luigi waits hidden and appears beside Mario. The skipped fly-in (revisits, A button) is untested |
| Star-get cutscene, death cutscenes | ◐ | Luigi's deaths skip the miss; Mario's star cutscene: Luigi stays where he is (split screen off) |
| NPC talk (Toads, Lumas, Rosalina) | ☐ | Talking is player 1's; "A to talk" may show near Luigi |
| Comet Observatory (domes, Hungry Lumas) | ☐ | Dome entry is a bind; the hub is a game stage |
| Pause menu, galaxy map, scenario select, game over | ◐ | The pause menu works |
| Purple coin / speed / daredevil comets, Cosmic Mario races | ☐ | Timers and the race opponent compare to player 1 |
| Luigi's voice and suit effects | ☐ | gIsLuigi is set while Luigi updates; voices unverified |
| Star pointer (Wii Remote 1) with split screen | ◐ | screenpos.cpp: world/screen conversions use the camera's half (`MR::calcScreenPosition`, `MR::calcWorldPositionFromScreen`, pointer targets with player 1's camera; pointer depth read on player 1's frames only). Verified with `MP_DEBUG_SCREEN`: both players' computed positions land on them in both halves, the round trip is within 4 units. Pointing into Luigi's half aims through Mario's camera (off to the right). Not yet tried with a real pointer |
| Mario's transparent forms (screen box capture, `MarioActor::captureScreenBox`) | ☐ | The box now comes from the half-aware `MR::calcScreenPosition`; untested |
| Lens flares (BrightObj), talk-balloon depth checks | ☐ | Their own screen math; still whole-screen |

### Real Wii hardware
| Check | Status |
|---|---|
| Boots from USB Loader GX, both Wii Remotes | ☐ (user test) |
| Frame rate with two players and split screen | ☐ (user test) |
| Long session: memory (two MarioActors and HUD in the scene heap) | ☐ |

## Galaxy sweep (`sh scripts/sweep.sh 80 GALAXY...`)
Each galaxy is loaded from the title with both players and checked for errors, Luigi joining, and the frames.

| Galaxy | Result |
|---|---|
| Comet Observatory (AstroGalaxy) | ✔ split screen, both HUDs |
| Good Egg (EggStarGalaxy) | ✔ (all scripted feature tests run here) |
| Honeyhive (HoneyBeeKingdomGalaxy) | ✔ |
| Gateway (HeavensDoorGalaxy) | ✔ Luigi waits through the bunny's talk (needs A); not a bug |
| Battlerock (BattleShipGalaxy) | ✔ |
| Sea Slide (OceanRingGalaxy) | ✔ |
| Bowser Jr.'s Airship Armada (KoopaJrShipLv1Galaxy) | ✔ after fix: Luigi's lives counter showed ×0, then ×8 |
| Peach's Castle garden (PeachCastleGardenGalaxy) | ✔ after fix: the full-screen bloom smeared the split; image effects are now off while split |

**All 44 galaxies swept: no crashes, and Luigi joins in each.** Subagents reviewed the remaining 36 contact sheets. What they found:
- ✔ fixed: Luigi's camera was tilted or looked at the ground in Bubble Breeze, Matter Splatter and others. The mod used LiveActor::mGravity, which Mario's code doesn't update; it now uses `MarioActor::getGravityVec()`. The camera also now starts facing the way Mario's does.
- ✔ fixed: in Melty Molten, Luigi was placed "beside" Mario over lava, died four times and sat out. Respawns now go straight above the partner (and use the right gravity).
- ✔ fixed: Luigi's camera ended up behind walls (Ghostly, Megaleg's Moon). It now has wall collision (`MR::getFirstPolyOnLineToMap`).
- Cosmetic: the "Welcome to the Galaxy!" banner spans both halves.
- Dreadnought: the yellow light shafts in Luigi's half are the level's own.

Debug runs have no save file; debug builds grant player 1 the spin. Other story-gated things are missing.

## Reported by the user while playing (2026-12-05)
| Report | Cause | Status |
|---|---|---|
| Luigi's camera tilted, shakier and more jagged than Mario's | The camera's "up" was Mario's `getGravityVec()`, which follows the floor's slope polygon by polygon. Wall collision also snapped the camera in and out | Fixed: up = against the gravity field (`getAirGravityVec()`), eased; look-at point eases (calmer on jumps); walls pull the camera in at once and release it slowly; teleports cut |
| Water bugged; copies of Mario and Luigi in the water | Water refraction (OceanBowl, OceanRing, WaterRoad, WhirlPool) maps the screen capture as if the picture filled the screen | Fixed: mapped to the half being drawn (`MR::loadTexProjectionMtx`) |
| Mario and Luigi walk through each other | The players ignored each other's sensors (to stop the sparks) and nothing kept them apart | Fixed: overlapping bodies push apart (player2.cpp) |
| Test Dolphin windows open on the 1080p monitor; wanted on the 4K one | Dolphin's Qt interface ignores the window position settings the harness passed | Fixed: `scripts/window.py` writes the window's place into the test profile; verified at 1955,-367 on the 4K display |
| Bowser fight: only Mario's view; Luigi not hurt by the lightning stomps | Split screen turned off under event cameras (boss arenas use them in play); the shock wave's one hit sensor followed Mario | Fixed: split stays on outside cutscenes; long hazards follow the nearer player. Bowser test: `split 1` through the fight, both halves in the frames, Luigi hit 1023 units from Mario |
| Water bug still there in the intro (real Wii, 60 fps): copies of the players in the lake | The lake is not a water object or a mirror but a refracting material on the planet's model, mapped as if the picture filled the screen; at 60 fps Luigi's half also reused Mario's baked matrix | Fixed in split.cpp (reloadBakedTexMtx). Left: a thin blue band at the split line at 60 fps where ripples sample across it |
| Weird shading artifacts | Full-screen 2D passes (Mario's silhouette fill, underwater filter, clip-field fill) were squeezed into the half; the collision shadows' texture pass (drawn into the EFB's top-right corner) was clipped away on Mario's frames, so his shadow texture held Luigi's picture | Fixed: 2D passes use the whole screen (clipped to the half); viewports for texture passes are left alone |

## How to test a row
1. If possible, pick a galaxy where the thing appears early (for example `MP_DEBUG_STAGE=EggStarGalaxy`, scenario via `MP_DEBUG_SCENARIO`).
2. Add a scripted test to `src/debug.cpp`: find the object (record it from its init, as `MP_DEBUG_TRAVEL` does for launch stars), put the right player on it, and script Wii Remote input.
3. Run `sh scripts/dolphin-test.sh run SECONDS`, then read the `[mp]` log lines and a frame contact sheet.
4. Mark the row, and fix in the module that owns the behaviour.
