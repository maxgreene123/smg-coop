# Work in progress

Open work, most important first. Status and next steps: [PLAN.md](../PLAN.md). What is done: [features.md](features.md). Full checklist by game system: [checklist.md](checklist.md). The co-op gaps review, one row per gap: [gaps.md](gaps.md). Debug options named below: [testing.md](testing.md).

Numbers stay with their item. A finished item leaves this file (its evidence goes to `features.md` and `checklist.md`); a new item takes the next free number.

## Broken or half done

| # | What | Where | Notes |
|---|---|---|---|
| 5 | A "P2" pointer star (Wii Remote 2's cursor) shows at the split line in player 1's half | `src/costar.cpp`, `src/screenpos.cpp` | Seen in Honeyhive, Battlerock and Kingfin's galaxy (also over Mario in the last frames of Kingfin's cutscene), never in player 2's half. Wii Remote 2 has no pointer in those runs: perhaps its parked position, clamped to player 1's view. Not rechecked since the star bit work changed the pointer code. |
| 9 | Pull stars, player 2's side: known limits | `src/binds.cpp`, `src/screenpos.cpp` | Wii Remote 2's cursor never becomes the "hand". Wii Remote 1's pointer stroking over the bubble of player 2's pull star beam still spins it (the beam reads controller 0 through the game's camera). Since the star bit work Wii Remote 2's depth is read in its own half (it read "far" before), so a pull star behind a planet should no longer be grabbed through it: untested. |
| 32 | Player 2's first transformation: small leftovers | `src/cutscenes.cpp` | The split stays and player 1 is held (done, features.md). Left: `MR::zoomInTargetGameCamera` / `zoomOut` from player 2's transformation still zoom player 1's camera slightly. The window says "Bee Mario" (the game's message). |
| 33 | A shell Luigi holds looks by Mario's water state | | `JetTurtle::exeThrowWait` reads `MR::isPlayerInWaterMode()`: the swim or carry animation and the bubbles follow Mario. Cosmetic. |
| 34 | Cannon for player 2: limits | `src/cannon.cpp`, `src/respawn.cpp` | A shot that hits nothing is killed after 360 frames (the game's rule); the respawn at player 1 can let the cannon's let-go jump push player 2 off an edge. No aim view with split "Off" (he aims through player 1's camera). His half keeps player 1's field of view (the game's aim camera narrows to 40), so one pointer spot aims a little differently for each player. No "aim with the pointer" guidance for player 2. |
| 27 | Luigi's voice | `docs/design/voice.md` | Not safe as asked: the second voice does not fit the audio memory in most stages, and a stage that runs out hangs while loading. Waiting for the user to pick one of the options in the design note (load it only where it fits; raise player 2's voice pitch; or leave it). |

## Test code

| # | What | Where | Notes |
|---|---|---|---|
| 11 | Hazard test: the `down` counter misses a death | `src/debug_hazards.cpp` | Melty Molten: `hazard RESULT FireBar: ... down 0` while player 2 went down at t≈1393 (`player 2 down: respawning at partner`). Bookkeeping in the test only. |
| 12 | Area test 5 (invisible wall) in Melty Molten | `src/debug_areas.cpp` | Spoiled by player 2's lava fall on joining (fixed since); its box is in the lava sea, so the burn hop may carry player 2 out. Rerun, or use a wall away from lava. Area test 6 passes in Melty Molten since the fix and in `KoopaBattleVs1Galaxy`. |
| 35 | Pause recipe and the default split mode | `src/debug.cpp` | The pause test assumed a 60 fps start. Since the default is Auto, its documented lines need `-D MP_DEBUG_SPLIT=2` (test-recipes.md). Without it: Off at t=1461, 30 fps at t=1491, 60 fps at t=1761. Any other test that needs 60 fps should pass `-D MP_DEBUG_SPLIT=2`. |

## Written, not tested

| # | What | How to test |
|---|---|---|
| 13 | Player 2 throws a Bomb Boo at Bouldergeist (`bosses.cpp`). Catching one and having it hang from Luigi's hand is tested (Bouldergeist's fight) | The Bouldergeist row in [test-recipes.md](test-recipes.md), then a scripted swing towards the boss. The harness found no awake Bomb Boo outside the fight (the one in PhantomGalaxy's nest zone sleeps). |
| 14 | Bomb timer once per half (`banner.cpp`) | Same code as the purple coin counter. A bomb minigame (Battlerock or Dreadnought garbage). |
| 16 | Pull stars: capsule planets (`BlueStarCupsulePlanet`), the 30 fps split mode, player 2 dying while on the beam | `MP_DEBUG_BINDS_POINT` with `MP_DEBUG_SPLIT=1`; a capsule planet's vtable for `MP_DEBUG_BINDS`. |
| 17 | Bosses: later phases and defeats of every boss (idle players never damage them); Baron Brrr's chase towards player 2; Major Burrows' reaction to a ground pound while he comes up (JumpOut). The fights themselves start and run in both halves for King Kaliente, Bugaboom, Kamella, Bowser Jr.'s airship, Bowser 2, Bouldergeist, Tarantox, Bowser 3 (from the restart point), Major Burrows, Baron Brrr; before: Bowser 1, Dino Piranha, Fiery Dino Piranha, Kingfin, Topmaniac | A scripted attack per boss, or play. Recipes: [test-recipes.md](test-recipes.md), "Bosses". |
| 20 | Luigi's talks that trigger events: shops, Hungry Lumas, Rosalina, Lubba's map. Windows from Wii Remote 2's A: letters, Rosalina's storybook, a Hungry Luma's new-planet window, result screens (`input.cpp`; only the first-time explanation window is tested) | Play them. Debug runs have no save. |
| 21 | Grand Star taken by Luigi (Mario sits it out; no shared celebration) | After a boss. |
| 22 | Two players in one hazard take turns | No scripted test puts both in one hazard. |
| 23 | SearchBeamer, LavaProminenceTriple, BeamGoRoundBeam, moving crystal cages, Tarantox sensors | `MP_DEBUG_HAZARD` with `MP_DEBUG_HAZARD_ONLY=kind`. LavaProminenceTriple needs a galaxy where it has its "attack" sensor: in Melty Molten every one is scenery (LavaProminenceEnvironment, same class) without it. In the Tarantox fight player 2 was hit twice by his attacks. |
| 24 | Indirect particles per half (Bowser's fire haze, lava steam) | No such particle was in view in any run. |
| 25 | Skipped fly-in (A on a visited galaxy) | Needs a save. Test runs have none. |
| 26 | Wii Remote 2 connect and disconnect in play | Harness cannot unplug a remote. |
| 28 | Auto split mode on a real Wii (now the default) | Dolphin never misses a frame. Tested with forced slow frames (`-D MP_DEBUG_AUTO`). The rule (three slow frames close together, or more than about one frame in 16, then 30 fps for ten seconds) is a guess until a Wii shows real numbers. A stage that cannot hold 60 fps stutters every ten seconds; the audit suggests doubling the 30 fps time each time it trips in one stage. |
| 29 | 2D sections other than Bowser's Star Reactor's first room | Luigi's camera copies Mario's 2D view when Mario is in the section too. Mario elsewhere: head-on from the side the camera was on. Ghostly's 2D race, Melty Molten 3, Dusty Dune's quicksand. |
| 36 | Red Star (flying) for Luigi; coconuts and springs | No live Red Star in the Observatory without a save. `CocoNut` has no carry state (kick and spin only). No spring object was tested. |
| 37 | Star Ball course and manta ray race end to end, with player 2 riding along | Need tilt or pointer input the scripts do not give. The getting on, the ride-along and a fall (the game's miss) are tested. |
| 38 | Lost races retry (Cosmic Mario, penguins, a Boo race); player 1 using one of player 2's lives at 0; a 1-up bringing back a player 2 who sat out | `respawn.cpp`, `lives.cpp`. The comet time-up is tested (`MP_DEBUG_GAPS`). |
| 39 | Fireball hit rumble on Wii Remote 2; power-up music heard | `powerups.cpp`. The music rule is tested by its log lines only. |
| 40 | Two "A" prompts: the 30 fps split mode, signs and compose talks in the second slot, both players pressing A on the same frame | `MP_DEBUG_TALK_WHO=3` with `MP_DEBUG_SPLIT=1`. Both on one frame: whichever character updates first wins. |
| 41 | Star bits: pointing exactly at the split line, the 30 fps mode, player 2's spin pulling bits, reach beyond 15000 units. Feeding: a Luma in `TicoGalaxy` (only `TicoFat` was run); a star bit player 2 touches and a feed still rumble Wii Remote 1; no depth check for Wii Remote 2's pointer on the Luma; the feeding meter and the "Point at the screen" guidance stay full-screen layouts; the Luma goes into feeding mode only when player 1 is near it or in its guidance area (the game's rule) | `MP_DEBUG_STARBITS` with `MP_DEBUG_SPLIT=1`; `MP_DEBUG_STARBITS_X/Y/Z` farther away. |
| 42 | Cannon for player 2: B (leave the cannon), an "Up" cannon, the 30 fps mode | `MP_DEBUG_BINDS_CANNON` with `MP_DEBUG_SPLIT=1`. |

## Not started

| # | What | Notes |
|---|---|---|
| 43 | First-person view (D-pad up) and D-pad down for player 2 | Gap 9 in [gaps.md](gaps.md). The camera reset on C is done. |

## Real Wii checks (user)

The first session, in order, with the build and what to write down: [wii-first-session.md](wii-first-session.md). In short:

1. Boots from USB Loader GX (video "Disc default", video patch off, Ocarina off, IOS 249). Both remotes.
2. Frame times with `python scripts/build.py wbfs -D MP_PROFILE`: pause and read the 2P and 1P lines (cpu, draw, gpu in milliseconds; slow = frames that took too long) in Gusty Garden 1 and 3, Honeyhive, Gold Leaf, Toy Time 5, Beach Bowl, Bowser's Galaxy Reactor, at 60 fps, Auto (the default) and 30 fps.
3. Bloom areas (Star Festival, Beach Bowl under water): 60 fps held? At 30 fps the half not drawn must not creep or blur.
4. Mario's half at 60 fps: any model jumping for one frame. Luigi's half: refraction, the underwater filter and his see-through box near the water surface show his own picture.
5. Loopdeeloop, Bowser's Galaxy Reactor, Good Egg 1 to 5 load (the tightest memory).
6. Luigi takes each power-up: Bee, Boo, Spring, Ice, Rainbow. Bee: fly until the meter is empty.
7. HOME menu over the split: opens, closes, the picture comes back clean; Reset from it.
8. 4:3 and 16:9, 480p.
9. Wii Remote 2 sleeps and wakes: Luigi parks and rejoins.
10. 1 to 2 hours across many galaxies. Freeze on a stage load means out of memory.
11. Luigi alone on a launch star, a sling star, a pipe, a pole, a swing, a vine, a warp pad. Mario's picture must not move.
12. Luigi in a cannon: his half shows the aim view; he aims with Wii Remote 2 and fires with A.
13. Luigi takes a Power Star: both celebrate. Luigi talks to a Toad (A on Wii Remote 2); two players at two characters each get a prompt.
14. Star bits with each pointer in its own half: shooting and collecting.
15. Pull stars: Luigi points Wii Remote 2 at a pull star in his half and holds A. Mario on a pull star: Luigi stays. Both at once.
16. A dive in a deep sea (Kingfin's galaxy, Sea Slide): both halves show the scene; the sea's glow in the half of the player under water.
17. Rippling water or ice at the split line, 60 and 30 fps: no band in either half.
18. A speed-run comet and a purple coin comet: timer and counters in each half. A comet that runs out of time: one miss, then a retry.
19. Pause with Wii Remote 2's +.
20. Ghostly Galaxy 3: Luigi spins a Bomb Boo and swings it (lower priority: catching and holding one passed in Dolphin).

## Limits to watch

- Code room, release: 54.0 KB of 64 KB (0xD300; the build prints the exact size). It was 42.6 KB after the size work of 2026-12-06 morning; the merges of the evening (talk prompts, cannons, glow, star bits and feeding, rides, the audit's fixes, the nine gaps) added the rest. Debug builds have their own, larger room (80 KB: `MP_DEBUG_STATE_ADDR` in `include/mp.hpp`), so a scripted test does not have to fit under the release limit.
- `MpState`: 4 KB room.
- Memory per stage (Dolphin = Wii, measured by the audit): player 2 costs about 1 MB of MEM1 scene heap and 41-158 KB of MEM2. Least free: MEM1 in Loopdeeloop 1 (732 KB), Bowser's Galaxy Reactor (846 KB); MEM2 in Good Egg 1, 4, 5 and 6 (687 KB; 728 KB without the mod); file cache in Gusty Garden 1 (790 KB). Free memory does not shrink during play. The second "A" prompt costs 4.3 KB of heap in stages with characters.
- Bloom at 60 fps split costs about 2-5 ms of GPU time a frame on a Wii (the audit's estimate): bloom stages will likely drop to 30 fps under Auto. If `MP_PROFILE` shows that, skip bloom while both halves are drawn each frame, or make `MP_DEBUG_GLOW_OFF` a setting.
- The Star Bunny's balloon call in Gusty Garden (CosmosGardenGalaxy) logged `player 2 talks` when player 2 landed near it. Short talks no longer count as talks since the two-prompt work, so it should be gone; not checked in a run.
- By design: a respawn puts the player at the partner even when the partner is far outside a boss arena.
