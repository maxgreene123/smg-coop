# Work in progress

Open work, most important first. Status and next steps: [PLAN.md](../PLAN.md). What is done: [features.md](features.md). Full checklist by game system: [checklist.md](checklist.md). Debug options named below: [testing.md](testing.md).

## Broken or half done

| # | What | Where | Notes |
|---|---|---|---|
| 3 | Pull star test for player 2 alone did not bind in a main-folder run after the merge | `src/binds.cpp`, `src/costar.cpp`, `src/screenpos.cpp`, `src/debug_binds.cpp` | Passed in `agents/pullstar` (stage delay 300). In the main folder (delay 60, `build/test/fix/m-pull-p2.txt`) the pull star was below player 2's picture (`point ... visible 0`, pointer y 465-529 of 456) and player 2 fell unbound. The "both" test passed in the same round. Likely the test's camera framing, not the mod: rerun, and aim the test's pointer where the star shows. |
| 4 | Luigi cannot use cannons himself | `src/player2.cpp`, `src/binds.cpp` | A cannon is aimed with Wii Remote 1's pointer through player 1's camera. Luigi rides along instead (parked while Mario is in the cannon, back beside Mario when Mario stands). Own use needs an aim view for the cannon in Luigi's half, and Wii Remote 2's pointer world position through its own half (the star pointer turns depth into a world position with one projection, viewport and view: each pointer needs its own in `StarPointerController::movement`). Pull stars are done (features.md). |
| 5 | A "P2" pointer star (Wii Remote 2's cursor) shows at the split line in player 1's half | `src/costar.cpp`, `src/screenpos.cpp` | Seen in Honeyhive, Battlerock and Kingfin's galaxy (also over Mario in the last frames of Kingfin's cutscene), never in player 2's half. Wii Remote 2 has no pointer in those runs: perhaps its parked position, clamped to player 1's view. |
| 6 | No water glow while split | `src/split.cpp` | Bloom copies and redraws the whole screen from small tiles drawn into the picture's corner. Per half it would bloom the other half twice (60 fps) or a stale picture (30 fps). Needs the effect's passes told apart: restore unclipped, glow clipped to the half. Water keeps its depth tint. |
| 7 | One "A" prompt at a time | `src/talk.cpp` | The talk director keeps one candidate and one prompt. Two players at two characters: one waits. Needs a second candidate slot and prompt layout. |
| 8 | Split line on rippling water: player 2's half, and the 30 fps mode | `src/splitfx.cpp` | Player 1's half at 60 fps is fixed (edge strip before the capture). Player 2's half samples player 1's finished picture across the line; at 30 fps each half samples the other's last picture. A few pixels, not blue. Cannot be drawn over. |
| 9 | Pull stars, player 2's side: known limits | `src/binds.cpp`, `src/screenpos.cpp` | No occlusion check for Wii Remote 2's pointer in player 2's half: its depth reads "far", so a pull star behind a planet can be grabbed. Wii Remote 2's cursor never becomes the "hand". Wii Remote 1's pointer stroking over player 2's bubble still spins it (the beam reads controller 0 through the game's camera). |

## Test code

| # | What | Where | Notes |
|---|---|---|---|
| 11 | Hazard test: the `down` counter misses a death | `src/debug_hazards.cpp` | Melty Molten: `hazard RESULT FireBar: ... down 0` while player 2 went down at t≈1393 (`player 2 down: respawning at partner`). Bookkeeping in the test only. |
| 12 | Area test 5 (invisible wall) in Melty Molten | `src/debug_areas.cpp` | Spoiled by player 2's lava fall on joining (fixed since); its box is in the lava sea, so the burn hop may carry player 2 out. Rerun, or use a wall away from lava. Area test 6 passes in Melty Molten since the fix and in `KoopaBattleVs1Galaxy`. |

## Written, not tested

| # | What | How to test |
|---|---|---|
| 13 | Player 2 throws a Bomb Boo at Bouldergeist (`bosses.cpp`). Catching one and having it hang from Luigi's hand is tested (Bouldergeist's fight) | The Bouldergeist row in [test-recipes.md](test-recipes.md), then a scripted swing towards the boss. The harness found no awake Bomb Boo outside the fight (the one in PhantomGalaxy's nest zone sleeps). |
| 14 | Bomb timer once per half (`banner.cpp`) | Same code as the purple coin counter. A bomb minigame (Battlerock or Dreadnought garbage). |
| 15 | Luigi on sling stars, vines, ropes, Star Ball, manta ray, bubbles | `-D MP_DEBUG_BINDS=VTABLE` with the object's vtable (list in `docs/test-recipes.md`). Vines need `MP_DEBUG_BINDS_WALK`. |
| 16 | Pull stars: capsule planets (`BlueStarCupsulePlanet`), the 30 fps split mode, player 2 dying while on the beam | `MP_DEBUG_BINDS_POINT` with `MP_DEBUG_SPLIT=1`; a capsule planet's vtable for `MP_DEBUG_BINDS`. |
| 17 | Bosses: later phases and defeats of every boss (idle players never damage them); Baron Brrr's chase towards player 2; Major Burrows' reaction to a ground pound while he comes up (JumpOut). The fights themselves start and run in both halves for King Kaliente, Bugaboom, Kamella, Bowser Jr.'s airship, Bowser 2, Bouldergeist, Tarantox (up to the restart in item 2), Bowser 3 (from the restart point), Major Burrows, Baron Brrr (item 1); before: Bowser 1, Dino Piranha, Fiery Dino Piranha, Kingfin, Topmaniac | A scripted attack per boss, or play. Recipes: [test-recipes.md](test-recipes.md), "Bosses". |
| 18 | Bullet Bill, Torpedo Ted homing on Luigi | Launchers fire only for a near player. `MP_DEBUG_AIMING=0x80568B60` waits for a live bullet; none came near Buoy Base's launchers. |
| 19 | Bee flight meter running down | Meter shows beside Luigi in the air (`MP_DEBUG_POWERUP`). Scripted flight does not take off. |
| 20 | Luigi's talks that trigger events: shops, Hungry Lumas, Rosalina, Lubba's map | Play them. |
| 21 | Grand Star taken by Luigi (Mario sits it out; no shared celebration) | After a boss. |
| 22 | Two players in one hazard take turns | No scripted test puts both in one hazard. |
| 23 | SearchBeamer, LavaProminenceTriple, BeamGoRoundBeam, moving crystal cages, Tarantox sensors | `MP_DEBUG_HAZARD` with `MP_DEBUG_HAZARD_ONLY=kind`. LavaProminenceTriple needs a galaxy where it has its "attack" sensor: in Melty Molten every one is scenery (LavaProminenceEnvironment, same class) without it. In the Tarantox fight player 2 was hit twice by his attacks. |
| 24 | Indirect particles per half (Bowser's fire haze, lava steam) | No such particle was in view in any run. |
| 25 | Skipped fly-in (A on a visited galaxy) | Needs a save. Test runs have none. |
| 26 | Wii Remote 2 connect and disconnect in play | Harness cannot unplug a remote. |
| 27 | Luigi's voice | Listen. |
| 28 | Auto split mode on a real Wii | Dolphin never misses a frame. Tested with forced slow frames (`-D MP_DEBUG_AUTO`). The threshold (three slow frames close together, then 30 fps for ten seconds) is a guess until a Wii shows real numbers. |
| 29 | 2D sections other than Bowser's Star Reactor's first room | Luigi's camera copies Mario's 2D view when Mario is in the section too. Mario elsewhere: head-on from the side the camera was on. Ghostly's 2D race, Melty Molten 3, Dusty Dune's quicksand. |

## Not started

Nothing.

## Real Wii checks (user)

1. Boots from USB Loader GX. Both remotes.
2. 60 fps split in heavy galaxies: Gusty Garden, Toy Time, Melty Molten, Bowser's Star Reactor. Build with `python scripts/build.py wbfs -D MP_PROFILE`, pause, read the three lines (cpu, draw, gpu in milliseconds; slow = frames that took too long). Then try "Split screen: Auto".
3. Mario's half at 60 fps: any model jumping for one frame.
4. Luigi takes each power-up: Bee, Boo, Spring, Ice, Rainbow. Bee: fly until the meter is empty.
5. Luigi alone on a launch star, a sling star, a pipe, a pole, a swing, a vine. Mario's picture must not move.
6. Luigi takes a Power Star: both celebrate. Luigi talks to a Toad (A on Wii Remote 2).
7. Star bits with the pointer in Mario's half and in Luigi's half.
8. A dive in a deep sea (Kingfin's galaxy, Sea Slide): both halves show the scene.
9. Rippling water or ice at the split line, 60 fps: no blue band in Mario's half.
10. A speed-run comet and a purple coin comet: timer and counter in each half.
11. Pull stars: Luigi points Wii Remote 2 at a pull star in his half and holds A: he is pulled alone. Mario on a pull star: Luigi stays where he is. Both at once.
12. 1 to 2 hours across many galaxies. Freeze on a stage load means out of memory.
13. 4:3 and 16:9, 480p.
14. Ghostly Galaxy 3: Luigi spins a Bomb Boo and swings it (lower priority: catching and holding one passed in Dolphin).

## Limits to watch

- Code room, release: 42.6 KB of 64 KB (the build prints the exact size; it was 59.7 KB before the size work of 2026-12-06: three Petari headers no longer compile their unused static functions into every object). Debug builds have their own, larger room (80 KB: `MP_DEBUG_STATE_ADDR` in `include/mp.hpp`), so a scripted test does not have to fit under the release limit.
- `MpState`: 4 KB room.
- The Star Bunny's balloon call in Gusty Garden (CosmosGardenGalaxy) logs `player 2 talks` when player 2 lands near it. Harmless: nothing hung.
- By design: a respawn puts the player at the partner even when the partner is far outside a boss arena.
