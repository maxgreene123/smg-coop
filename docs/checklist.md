# Test checklist: where single-player logic may break co-op

One row per game system, to test with both players. Update a row's mark and note when you test or fix it.

- Features that are done, with their test evidence: [features.md](features.md).
- Untested items in priority order, with how to test each: [WIP.md](WIP.md).
- Commands that work: [test-recipes.md](test-recipes.md). How to read a run: [testing.md](testing.md).

Status: ☐ untested, ✔ works, ✘ broken (bug noted), ◐ partly.

A mark with "(was ...)" in its note was changed on 2026-12-06, when this list moved out of `PLAN.md` and was checked against the code and the feature table. The old mark and note are kept in the row.

## Where the rows come from

`docs/player-sites.md` counts the game's single-player calls by system (Mario's own code excluded):

| Kind | Calls | What it means |
|---|---|---|
| position | 555 | Reads player 1's position |
| state | 497 | Checks player 1's state |
| control | 711 | Moves, animates or hides player 1 |
| covered | 407 | Already aimed at the nearer player |

Each row below is a game system to test with both players. The risk comes from that count and how the system uses the player.

### Rides and objects that bind the player (control-heavy: highest risk)
The object takes over "the player" (animations, position, camera). If Luigi grabs one, the object would drive Mario.

| Object | Status | Expected / notes |
|---|---|---|
| Launch star (SuperSpinDriver) | ✔ | Each player alone (binds.cpp); tested for both |
| Pipe | ✔ | Luigi through Good Egg's pipe into its hidden room; Mario's view untouched |
| Sling star (SpinDriver), warp pad | ◐ | Same code path as launch stars (sling star) and Luigi's own state code (warp pad: its camera is kept off Mario's); untested |
| Cannon | ◐ | Mario's; Luigi goes along (parked) |
| Pole (Pole.cpp: 26 control calls) | ✔ | Luigi walks up, jumps, grabs, hangs, jumps off; Mario too (his pole camera runs) |
| Swing / trapeze | ✔ | Luigi grabs, slides, swings, jumps off, is not re-caught at once |
| Vines (Plant), ropes, springs | ◐ | Same mechanism as poles and swings; untested |
| Star Ball (Tamakoro), manta ray (SurfRay), bubble (Bubble) | ◐ | Open to Luigi now; untested (tilt and pointer controls) |
| Pull stars, blue stars (co-star) | ◐ | Each player's own (binds.cpp: a second beam for player 2; Wii Remote 2's pointer through its half). Tested in Space Junk: player 2 alone, player 1 alone (player 2 stays free), both at once; a later main-folder run of the player 2 test did not bind (the star was out of player 2's picture: WIP). Untested: capsule planets, 30 fps split, player 2 dying on the beam. Old note: "Mario's (pointer-based). Luigi goes along, parked, and rejoins when Mario stands (tested in Space Junk)" |
| Power Star / Grand Star pickup | ✔ | Either player takes it. Power Star: the other celebrates beside them. Grand Star: the other sits the star-get out (cutscenes.cpp). Tested both ways with `MP_DEBUG_STORY=3`. Grand Stars untested |
| Shells, Bob-ombs, coconuts (held objects) | ☐ | Holding an item may be player 1 only |

### Power-ups (state checks)
| Power-up | Status | Notes |
|---|---|---|
| Bee, Boo, Spring, Fire, Ice, Rainbow (invincibility), Red Star (flying) | ◐ | Power-ups now go to whoever touches the item (lives.cpp, MR::changePlayerItemStatus). Bee: tested with `MP_DEBUG_POWERUP` in Honeyhive (`p2 mode 4`; the Bee Mushroom is caged there, so the test hands it to Luigi as the item would). The other forms: untested. Old note: "Untested: Honeyhive's Bee Mushroom is caged and debug runs have no spin (no save)"; debug builds now give both players the spin |
| Life Mushroom (max life 6) | ◐ | Goes to whoever touches it (same path as power-ups); untested |
| Coins healing, air bubbles | ✔ | Refill both players (lives.cpp); tested with a scripted coin |
| Water air meter | ✔ | (was ☐) Luigi has his own meter beside him in his half (hud.cpp); tested with `MP_DEBUG_AREAS=7` in Beach Bowl. Old note: "Each player has their own air; the HUD air meter is Mario's only" |

### Hazards and areas
| Hazard | Status | Notes |
|---|---|---|
| Bottomless pits (DeathArea) | ✔ | Checked for both players |
| Lava, freezing water, quicksand, black holes | ◐ | (was ☐) Black holes: tested for both players, they stay active after a respawn (`MP_DEBUG_AREAS=3`). "Death" floors: tested (`MP_DEBUG_AREAS=1`). Lava, freezing water, quicksand: Mario's own update reads them at his own position, so they are per player (areas.cpp's header); untested. Old note: "Kills come through MarioActor (per player), but areas may only check player 1's position" |
| Water areas / swimming | ◐ | (was ☐) Mario's own update reads water areas at his own position, so they are per player (areas.cpp's header). Seen in tests: Luigi under water in Beach Bowl (`MP_DEBUG_AREAS=7`), both players swimming in Kingfin's sea. No test of its own. Old note: "Water areas may only detect player 1" |
| Gravity areas, 2D sections, camera areas | ◐ | 2D sections: Luigi's camera head-on (tested in Bowser's Star Reactor). Camera areas follow player 1; gravity is per actor |
| Long hazards (fire bars, lava geysers, beams, shock waves...) | ◐ | Either player (hazards.cpp). Tested: Bowser's shock waves; in Melty Molten a fire bar and a lava geyser hit Luigi held in them (`MP_DEBUG_HAZARD`). The 1202 invalid reads of that test were in the test code only (it read the "attack" sensor of scenery that has none; fixed). Untested: LavaProminenceTriple (needs a galaxy where it has its sensor), SearchBeamer, BeamGoRoundBeam, crystal cages, two players in one hazard |
| Switches/areas triggered "by the player" (SwitchArea) | ✔ | (was ☐) Either player triggers them (areas.cpp); tested with only Luigi inside (`MP_DEBUG_AREAS=2`). Old note: "Only player 1 triggers them" |

### Enemies and bosses
| Kind | Status | Notes |
|---|---|---|
| Walking enemies (Goomba, Koopa...) | ◐ | Movement helpers aim at the nearer player (targeting.cpp). Enemies that read the player's position directly see the nearer player too (aiming.cpp; A/B tested on an Octoomba and a Magikoopa, `MP_DEBUG_AIMING`). Old note: "enemies reading player 1's position directly still go for Mario" |
| Objects/enemies handling Luigi's touch, stomp, throw or hit | ◐ | interaction.cpp: during any message or collision involving Luigi, "the player" is Luigi (fixes Goomba ground-pound checks, shells flying to Mario's hand, ground-pounds launching Mario, and about 20 more found by a source scan). Star Bunny and penguin catches ignore Luigi. Not yet tested on a real Goomba |
| Stomps and spins by Luigi | ◐ | Sensors work per actor; Luigi was hurt by enemies in tests |
| Bosses (Dino Piranha, King Kaliente, Bowser Jr., Bowser...) | ◐ | Fight starts and runs in both halves, either player hurt, respawn at the partner: Bowser 1, Dino Piranha, Fiery Dino Piranha, Kingfin, Topmaniac; since 2026-12-06 from each fight's real trigger: King Kaliente, Bugaboom, Kamella, Bowser Jr.'s airship, Bowser 2, Bouldergeist, Tarantox (until both players went down within a frame and the stage restarted: WIP), Bowser 3 (from the restart point), Major Burrows (player 2's ground pound makes him hide: three of three landings in AppearSign). Baron Brrr: ◐, player 2's camera stuck close on Luigi's head (WIP). Untested: later phases and defeats (idle players), Baron Brrr's chase towards player 2. Recipes: `docs/test-recipes.md`, "Bosses". Old note: "Tested: Bowser 1, Dino Piranha, Fiery Dino Piranha, Kingfin, Topmaniac (intro, then the fight in both halves); intros of Major Burrows and Bowser 3. The rest: `docs/test-recipes.md`, notes" |
| Bomb Boos (Bouldergeist) | ◐ | A Bomb Boo player 2 catches runs as player 2's (bosses.cpp): tested in Bouldergeist's fight, it hangs from Luigi's hand (nerve Drift about 260 frames, circling Luigi, the tongue from his hand in both halves). Untested: player 2 throwing it at Bouldergeist |
| Enemies that grab the player (Chomps, Undergrunts...) | ☐ | |

### Cutscenes, NPCs, menus, hub
| Kind | Status | Notes |
|---|---|---|
| Galaxy intro / fly-in | ✔ | Luigi flies in beside Mario (same path and flight animations) and they land together (flyin.cpp; tested Beach Bowl, Good Egg). Intros without a fly-in: Luigi waits hidden and appears beside Mario. A Luigi who lands past a small platform's edge (Melty Molten) is put above Mario within 180 frames of the fly-in (tested, 2026-12-06). The skipped fly-in (revisits, A button) is untested |
| Split screen returning after a cutscene | ✔ | (was a fault found 2026-12-06: after Bowser's and Kingfin's cutscenes, 16 frames of a blue still in Mario's half and white in Luigi's) An image effect left on by the cutscene is switched off at once (split.cpp); tested on Kingfin |
| Star-get cutscene, death cutscenes | ◐ | Luigi's deaths skip the miss. Star-get: full screen; the other player celebrates beside the one with a Power Star (cutscenes.cpp; tested both ways, `MP_DEBUG_STORY=3`); Grand Stars untested. Mario's own miss: Luigi sits out. Old note: "Mario's star cutscene: Luigi stays where he is (split screen off)" |
| NPC talk (Toads, Lumas, Rosalina) | ✔ | The nearer player talks (talk.cpp); tested on a Honeyhive bee for both. Talks that trigger events (shops, Hungry Lumas, Rosalina) untested with Luigi |
| Comet Observatory (domes, Hungry Lumas) | ☐ | Dome entry is a bind; the hub is a game stage. Its star bit counter sat across the split line over Luigi's lives counter: moved left while split (banner.cpp; tested) |
| Pause menu, galaxy map, scenario select, game over | ◐ | The pause menu works |
| Purple coin / speed / daredevil comets, Cosmic Mario races | ◐ | Timer and purple coin counter show in each half. Races compare to player 1; untested |
| Luigi's voice and suit effects | ☐ | gIsLuigi is set while Luigi updates; voices unverified |
| Star pointer (Wii Remote 1) with split screen | ◐ | screenpos.cpp: world/screen conversions use the camera's half (`MR::calcScreenPosition`, `MR::calcWorldPositionFromScreen`, pointer targets with player 1's camera; pointer depth read on player 1's frames only). Verified with `MP_DEBUG_SCREEN`: both players' computed positions land on them in both halves, the round trip is within 4 units. Pointing into Luigi's half aims through Luigi's camera (`MP_DEBUG_POINTER`). Pull stars take both pointers, Wii Remote 2's through the camera of its half; bubbles still use Mario's camera. A "P2" pointer star shows at the split line in Mario's half in some galaxies (WIP). Not yet tried with a real pointer. Old note: "pull stars and bubbles still use Mario's" |
| Mario's transparent forms (screen box capture, `MarioActor::captureScreenBox`) | ☐ | The box now comes from the half-aware `MR::calcScreenPosition`; untested |
| Lens flares (BrightObj), talk-balloon depth checks | ☐ | Lens flares fade out while split; the talk balloon's beak is tested against player 1's half (splitfx.cpp). Untested. Old note: "Their own screen math; still whole-screen" |

### Real Wii hardware
| Check | Status |
|---|---|
| Boots from USB Loader GX, both Wii Remotes | ☐ (user test) |
| Frame rate with two players and split screen | ☐ (user test) |
| Long session: memory (two MarioActors and HUD in the scene heap) | ☐ |

## Galaxy sweep (`sh scripts/sweep.sh GALAXY...`)
Each galaxy is loaded from the title with both players and checked for errors, Luigi joining, and the frames. Results per galaxy: `build/sweep/GALAXY/` (`run.txt`, `mp.txt`, `errors.txt`, `sheet.png`). The sweep below ran with 80 seconds per galaxy (`sh scripts/sweep.sh 80 GALAXY...`). Since 2026-12-06 each galaxy stops at t=2400 (`END=N` for another t), and SECONDS is only the limit (default 150).

Eight galaxies at 60 fps split, 2026-12-06 (tests-b): picture fine in all, seam only at the split line. Found: Luigi falling into the lava after Melty Molten's fly-in (fixed), the Comet Observatory's star bit counter across the split line (fixed), a "P2" pointer star at the split line in Mario's half in Honeyhive, Battlerock and Kingfin's galaxy (open: [WIP.md](WIP.md)).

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
- ✔ fixed: Luigi's camera was tilted or looked at the ground in Bubble Breeze, Matter Splatter and others. The mod used LiveActor::mGravity, which Mario's code doesn't update; it now uses `MarioActor::getGravityVec()`. The camera also now starts facing the way Mario's does. (Later changed to `getAirGravityVec()`: user reports in [history.md](history.md).)
- ✔ fixed: in Melty Molten, Luigi was placed "beside" Mario over lava, died four times and sat out. Respawns now go straight above the partner (and use the right gravity).
- ✔ fixed: Luigi's camera ended up behind walls (Ghostly, Megaleg's Moon). It now has wall collision (`MR::getFirstPolyOnLineToMap`).
- ✔ fixed: the "Welcome to the Galaxy!" banner spanned both halves (banner.cpp: once per half).
- Dreadnought: the yellow light shafts in Luigi's half are the level's own.

Debug runs have no save file; debug builds give both players the spin. Other story-gated things are missing.

## How to test a row

1. If possible, pick a galaxy where the thing appears early (for example `MP_DEBUG_STAGE=EggStarGalaxy`, scenario via `MP_DEBUG_SCENARIO`). Find where an object is placed with `python -I scripts/stageobjects.py NAME --galaxy GALAXY --scenario N`.
2. Try the scripted tests that take a target first (options in [testing.md](testing.md)): `MP_DEBUG_BINDS=VTABLE` for anything a player holds or rides, `MP_DEBUG_AIMING=VTABLE` for an enemy, `MP_DEBUG_HAZARD` for long hazards, `MP_DEBUG_AREAS=N`, `MP_DEBUG_TALK`, `MP_DEBUG_BOSS_X/Y/Z` to put the players somewhere.
3. If none fits, add a scripted test: its own `src/debug_NAME.cpp` (as `debug_binds.cpp`), called from `mpDebugFrame` in `src/debug.cpp`. Find the object among the live actors by its vtable (as `debug_binds.cpp` does) or record it from its init (as `MP_DEBUG_TRAVEL` does for launch stars), put the right player on it, and script Wii Remote input in `debugInput` (after the remotes are read).
4. Run `UNTIL='test done' FRAMES=0 sh scripts/dolphin-test.sh run 100` (`FRAMES=1` when the pass needs pictures), then read the `[mp]` log lines and, with frames, a contact sheet. Give a new test its `test done` line (`mpDebugTestDone`) or build with `-D MP_DEBUG_END=N`.
5. Mark the row. Fix in the module that owns the behaviour (table in [architecture.md](architecture.md)). Add the command and its pass lines to [test-recipes.md](test-recipes.md).
