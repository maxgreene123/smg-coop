# Test checklist: where single-player logic may break co-op

One row per game system, to test with both players. Update a row's mark and note when you test or fix it.

- Features that are done, with their test evidence: [features.md](features.md).
- Untested items in priority order, with how to test each: [WIP.md](WIP.md).
- Commands that work: [test-recipes.md](test-recipes.md). How to read a run: [testing.md](testing.md).

Status: ☐ untested, ✔ works, ✘ broken (bug noted), ◐ partly.

A mark with "(was ...)" in its note was changed on 2026-12-06, when this list moved out of `PLAN.md` and was checked against the code and the feature table, or later that day ("evening": after the merges of session 5). The old mark and note are kept in the row. "Main folder `NAME`" is a log in `build/test/fix/`; the command is in [test-recipes.md](test-recipes.md).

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
| Sling star (SpinDriver), warp pad | ✔ | (was ◐, evening) Sling star: Luigi alone, Mario's view untouched, main folder `r01`; Mario alone the same (sandbox). Warp pad: Luigi travels to the pair pad and Mario's camera stays his (`cam 0`), main folder `r08`; before the fix the pad's camera stayed on Mario's half (interaction.cpp). Old note: "Same code path as launch stars (sling star) and Luigi's own state code (warp pad: its camera is kept off Mario's); untested" |
| Cannon | ✔ | (2026-12-08) Missed shot, split off, two cannons, B, "Up" cannon, 30 fps tested (`v-*`, `p-upcan*`). (was ◐, evening) Either player, one at a time (cannon.cpp). Luigi in a cannon: aim view in his half, Wii Remote 2's pointer and A, lands on the next ship (main folder `s-cannon`); Mario in a cannon still carries Luigi along; letting go while aiming resets the cannon (sandbox). Untested: B to leave, "Up" cannons, 30 fps, split "Off". Old note: "Mario's; Luigi goes along (parked)" |
| Sling pods (SpaceCocoon) | ✔ | (2026-12-08) Player 2's pod listens to Wii Remote 2's pointer through his half (slingpods.cpp); tested for both players (`k-pods2`, `k-pods1`). Pods with a Toad: untested |
| Pole (Pole.cpp: 26 control calls) | ✔ | Luigi walks up, jumps, grabs, hangs, jumps off; Mario too (his pole camera runs) |
| Swing / trapeze | ✔ | Luigi grabs, slides, swings, jumps off, is not re-caught at once |
| Vines (Plant), ropes, springs | ◐ | (2026-12-08) Fluffs and jump branches bind each player alone (`o-fluff2`, `o-branch2`). Springs: untested. (evening) Vine: Luigi's spin grows the seed, he grabs it in the air, climbs with Wii Remote 2's shakes, slides down, lets go (main folder `r02`). Creeper: grabbed, launched at the top (sandbox). Rope (SwingRope): grabbed, slides, swings, A jumps off, no re-catch (main folder `r03`). Springs: no spring object tested. Old note: "Same mechanism as poles and swings; untested" |
| Star Ball (Tamakoro), manta ray (SurfRay), bubble (Bubble) | ✔ | (2026-12-08) The end of each ride puts player 2 back beside player 1 (`e-ball-end`, `e-ray-end`). The courses themselves are not played. (was ◐, evening) Star Ball and manta ray are whole-stage rides, player 1's: player 2 is refused (main folder `r04`; manta ray: sandbox) and rides along parked while player 1 rides; a fall is the game's miss and the stage restarts with the ride (`r05`, `r06`). Before: player 2 rode the stage's only ball, fell, and the ball was lost. Bubbles: each player gets their own; Wii Remote 2's pointer blows player 2's (bubbles.cpp, `r07`). Untested: the course and the race end to end (tilt and pointer input). Old note: "Open to Luigi now; untested (tilt and pointer controls)" |
| Pull stars, blue stars (co-star) | ✔ | (2026-12-08) Capsule planets for player 2, 30 fps, death on the beam, a star behind the ground (not grabbed), hand cursor, only Wii Remote 2 spins his beam: all tested (`o-capsule2`, `n-*`). Each player's own (binds.cpp: a second beam for player 2; Wii Remote 2's pointer through its half). Tested in Space Junk: player 2 alone (main folder `s-pull-p2`, since the test puts the star in front of his camera), player 1 alone (player 2 stays free), both at once. Wii Remote 2's depth is read in its own half since the star bit work. Untested: capsule planets, 30 fps split, player 2 dying on the beam, a star behind a planet. Old notes: "Mario's (pointer-based). Luigi goes along, parked, and rejoins when Mario stands (tested in Space Junk)"; "a later main-folder run of the player 2 test did not bind (the star was out of player 2's picture: WIP)" |
| Power Star / Grand Star pickup | ✔ | Either player takes it. Power Star: the other celebrates beside them. Grand Star: the other sits the star-get out (cutscenes.cpp). Tested both ways with `MP_DEBUG_STORY=3` (main folder `s-star`, `m-story3`). Grand Stars untested |
| Shells, Bob-ombs, coconuts (held objects) | ◐ | (2026-12-08) A shell Luigi holds takes Luigi's water state; a Koopa shell goes to the nearer player (`q-koopa`). Coconuts: untested. (was ☐, evening) Luigi carries and throws a shell (main folder `r09`) and picks up and throws a Bob-omb (`r10`). A shell Luigi holds looks by Mario's water state (WIP). Coconuts have no carry state (kick and spin only): not tested. Old note: "Holding an item may be player 1 only" |

### Power-ups (state checks)
| Power-up | Status | Notes |
|---|---|---|
| Bee, Boo, Spring, Fire, Ice, Rainbow (invincibility), Red Star (flying) | ✔ | (2026-12-08) Red Star: Luigi takes it and flies (`q-redstar`). Fire Luigi lights a torch (`q-torch`). Open: Bee flower and leaking pipe checks untested (WIP 51). Power-ups go to whoever touches the item (lives.cpp, MR::changePlayerItemStatus); the Rainbow Star to whoever caught it (it gave its power-up to Mario before the fix). Tested (evening): Bee with its flight meter running down (main folder `m-bee`), Fire (`r13`), Rainbow (`r14`); Boo, Ice, Spring (sandbox `rides`); each `p2 mode N`, `p1 mode 0`, no freeze. Player 2's first transformation keeps the split (`m-first`). Red Star: not reached (no save). Old notes: "Untested: Honeyhive's Bee Mushroom is caged and debug runs have no spin (no save)"; "Bee: tested with `MP_DEBUG_POWERUP` in Honeyhive (`p2 mode 4`; the Bee Mushroom is caged there, so the test hands it to Luigi as the item would). The other forms: untested" |
| First-time transformation and its window | ✔ | (2026-12-08) No zoom on player 1's camera; the window names the character ("Bee Luigi"). (new, evening) Player 2's own: the split stays, player 1 is held, A on either remote closes the window (cutscenes.cpp, input.cpp; main folder `m-first`). Left: player 1's camera zooms slightly; the window says "Bee Mario" (WIP) |
| Life Mushroom (max life 6) | ✔ | Goes to whoever caught it (lives.cpp): `p2 life 6`, `p1 life 3` (main folder `r15`, player 1 1500 above it, and `g-far`, player 1 50000 away). The meter that grows to six is the taker's (hud.cpp; frames `g-far.png`: Luigi's meter shows 6 in his half). Before the late fix of 2026-12-06 a player 1 far away left the mushroom frozen: Luigi's 2D camera took Mario's view (split.cpp). Old notes: "Player 1 50000 away: Luigi stands on it and nothing happens (open, WIP)"; "Goes to whoever touches it (same path as power-ups); untested" |
| Coins healing, air bubbles | ✔ | Refill both players (lives.cpp); tested with a scripted coin |
| Water air meter | ✔ | (was ☐) Luigi has his own meter beside him in his half (hud.cpp); tested with `MP_DEBUG_AREAS=7` in Beach Bowl. Old note: "Each player has their own air; the HUD air meter is Mario's only" |

### Hazards and areas
| Hazard | Status | Notes |
|---|---|---|
| Bottomless pits (DeathArea) | ✔ | Checked for both players |
| Lava, freezing water, quicksand, black holes | ✔ | (2026-12-08) Each hurts and kills only the player in it, both ways round (hazards work); a death in mid lava-hop respawns cleanly. (was ☐) Black holes: tested for both players, they stay active after a respawn (`MP_DEBUG_AREAS=3`). "Death" floors: tested (`MP_DEBUG_AREAS=1`). Lava, freezing water, quicksand: Mario's own update reads them at his own position, so they are per player (areas.cpp's header); untested. Old note: "Kills come through MarioActor (per player), but areas may only check player 1's position" |
| Water areas / swimming | ✔ | (2026-12-08) Luigi dives and swims while Mario stands, and the other way round: air and the underwater picture per player. (was ☐) Mario's own update reads water areas at his own position, so they are per player (areas.cpp's header). Seen in tests: Luigi under water in Beach Bowl (`MP_DEBUG_AREAS=7`), both players swimming in Kingfin's sea. No test of its own. Old note: "Water areas may only detect player 1" |
| Gravity areas, 2D sections, camera areas | ◐ | (2026-12-08) Luigi alone in a 2D room has his own head-on view (Dusty Dune, Dreadnought `p-dread`). Open: Melty Molten 3, gravity-flip rooms, camera areas (WIP 29, 48). 2D sections: Luigi's camera head-on (tested in Bowser's Star Reactor). Camera areas follow player 1; gravity is per actor |
| Long hazards (fire bars, lava geysers, beams, shock waves...) | ◐ | (2026-12-08) Two players in one fire bar take turns; search beams and electric rails hit Luigi only. (2026-12-09) LavaProminenceTriple hits Luigi as it hits Mario (one hit while held in it, Melty Molten scenario 3); the "no damage" of 2026-12-08 was the test's order (below, `test-recipes.md`). Open: BeamGoRound. Either player (hazards.cpp). Tested: Bowser's shock waves; in Melty Molten a fire bar and a lava geyser hit Luigi held in them (`MP_DEBUG_HAZARD`). The 1202 invalid reads of that test were in the test code only (it read the "attack" sensor of scenery that has none; fixed). Untested: LavaProminenceTriple (needs a galaxy where it has its sensor), SearchBeamer, BeamGoRoundBeam, crystal cages, two players in one hazard |
| Switches/areas triggered "by the player" (SwitchArea) | ✔ | (was ☐) Either player triggers them (areas.cpp); tested with only Luigi inside (`MP_DEBUG_AREAS=2`). Old note: "Only player 1 triggers them" |

### Enemies and bosses
| Kind | Status | Notes |
|---|---|---|
| Walking enemies (Goomba, Koopa...) | ✔ | (2026-12-08) Goomba and Li'l Cinder chase and hurt the nearer player, both ways (`q-aim-goomba`). Movement helpers aim at the nearer player (targeting.cpp). Enemies that read the player's position directly see the nearer player too (aiming.cpp; A/B tested on an Octoomba and a Magikoopa, `MP_DEBUG_AIMING`). Old note: "enemies reading player 1's position directly still go for Mario" |
| Objects/enemies handling Luigi's touch, stomp, throw or hit | ✔ | (2026-12-08) Koopa shell and Karikari fixed (`q-koopa`, `q-kari`). interaction.cpp: during any message or collision involving Luigi, "the player" is Luigi (fixes Goomba ground-pound checks, shells flying to Mario's hand, ground-pounds launching Mario, and about 20 more found by a source scan). Star Bunny and penguin catches ignore Luigi. Not yet tested on a real Goomba |
| Stomps and spins by Luigi | ✔ | (2026-12-08) Stomp, spin, kick, ground pound, star bit on Goombas (`q-goomba`); ground pound beside a Poihana (`q-poi`). Sensors work per actor; Luigi was hurt by enemies in tests |
| Bosses (Dino Piranha, King Kaliente, Bowser Jr., Bowser...) | ◐ | (2026-12-08) Dino Piranha to the end with Luigi attacking. Other fights: scripted and queued (WIP 17). Fight starts and runs in both halves, either player hurt, respawn at the partner: Bowser 1, Dino Piranha, Fiery Dino Piranha, Kingfin, Topmaniac; since 2026-12-06 from each fight's real trigger: King Kaliente, Bugaboom, Kamella, Bowser Jr.'s airship, Bowser 2, Bouldergeist, Tarantox (until both players went down within a frame and the stage restarted: fixed since, both now respawn, `MP_DEBUG_PIT_SAME`), Bowser 3 (from the restart point), Major Burrows (player 2's ground pound makes him hide: three of three landings in AppearSign). Baron Brrr: player 2's camera stuck close on Luigi's head, fixed since (a camera held in by walls turns towards Mario's view; `pull 99%`, both halves show the arena: [history.md](history.md), session 4, "Later the same day"). Untested: later phases and defeats (idle players), Baron Brrr's chase towards player 2. Recipes: `docs/test-recipes.md`, "Bosses". Old note: "Tested: Bowser 1, Dino Piranha, Fiery Dino Piranha, Kingfin, Topmaniac (intro, then the fight in both halves); intros of Major Burrows and Bowser 3. The rest: `docs/test-recipes.md`, notes" |
| Bomb Boos (Bouldergeist) | ◐ | A Bomb Boo player 2 catches runs as player 2's (bosses.cpp): tested in Bouldergeist's fight, it hangs from Luigi's hand (nerve Drift about 260 frames, circling Luigi, the tongue from his hand in both halves). Untested: player 2 throwing it at Bouldergeist |
| Bullet Bills, Torpedo Teds (HomingKiller) | ✔ | (2026-12-08) The Bullet Bill homes on each player (`q-bill`). (new, evening) A Torpedo Ted homes on the player in front of it: player 2 (main folder `r11`, `aimed p2 30`, hit) and player 1 (sandbox). A Bullet Bill itself (same class) not run |
| Enemies that grab the player (Chomps, Undergrunts...) | ✔ | (2026-12-08) Karikari (cling to the bitten player, his shake frees him) and Poihana (grabs and throws Luigi). No other grabbing enemy in the code. |

### Cutscenes, NPCs, menus, hub
| Kind | Status | Notes |
|---|---|---|
| Galaxy intro / fly-in | ✔ | Luigi flies in beside Mario (same path and flight animations) and they land together (flyin.cpp; tested Beach Bowl, Good Egg). Intros without a fly-in: Luigi waits hidden and appears beside Mario. A Luigi who lands past a small platform's edge (Melty Molten) is put above Mario within 180 frames of the fly-in (tested, 2026-12-06). The skipped fly-in (revisits, A button) is untested |
| Split screen returning after a cutscene | ✔ | (was a fault found 2026-12-06: after Bowser's and Kingfin's cutscenes, 16 frames of a blue still in Mario's half and white in Luigi's) An image effect left on by the cutscene is switched off at once (split.cpp); tested on Kingfin |
| Star-get cutscene, death cutscenes | ◐ | Luigi's deaths skip the miss. Star-get: full screen; the other player celebrates beside the one with a Power Star (cutscenes.cpp; tested both ways, `MP_DEBUG_STORY=3`); Grand Stars untested. Mario's own miss: Luigi sits out. Old note: "Mario's star cutscene: Luigi stays where he is (split screen off)" |
| NPC talk (Toads, Lumas, Rosalina) | ✔ | The nearer player talks (talk.cpp); tested on a Honeyhive bee for both (main folder `m-talk1`, `m-talk2`). Two players at two characters: each gets an "A" prompt in their half, either starts their talk (Beach Bowl's penguins, `s-talk3`). Characters name the player who talks (log only). Talks that trigger events (shops, Hungry Lumas, Rosalina) untested with Luigi |
| Comet Observatory (domes, Hungry Lumas) | ◐ | (2026-12-08) Open: domes and the Observatory's Hungry Lumas need a save; galaxy map and scenario select with Wii Remote 2 are written, untested. (was ☐, evening) Dome entry is a bind; the hub is a game stage. No player 2 inside the domes (`AstroDome`) or the Library (player2.cpp). The shared counters are in each half (`m-astro`). Feeding a Hungry Luma: either remote, once the Luma is in feeding mode near Mario (tested on Good Egg 2's Luma, main folder `f-feed2`, `f-feed1`; not in the Observatory). Old note: "Its star bit counter sat across the split line over Luigi's lives counter: moved left while split (banner.cpp; tested)" |
| Pause menu, galaxy map, scenario select, game over | ◐ | (2026-12-08) The pause menu's buttons work with Wii Remote 2 (`u-menus2`). Lives to GAME OVER tested (`u-menus1`); the save window after it is not (WIP 45). The pause menu works; Wii Remote 2's + opens and closes it (settings.cpp, main folder `m-gaps`). Result screens and windows that wait for A take either remote (input.cpp; the explanation window tested). The galaxy map reads Wii Remote 1 only. Game over: player 1 at 0 lives uses one of Luigi's first (untested) |
| Ending, credits, prologue | ✔ | (new, evening) No player 2 in the ending stage (`m-epilogue`: full screen, one HUD); the prologue keeps player 2 (`m-prologue`). The real story sequence (movies, staff roll) was not driven |
| HOME menu | ◐ | (new, evening) Opens over the split screen (`MP_DEBUG_WII_HOME`, `x-home`). Closing could not be scripted: real Wii check |
| Purple coin / speed / daredevil comets, Cosmic Mario races | ◐ | (2026-12-08) 100 purple coins by Luigi: the star appears for both (`u-menus5`). Daredevil: left as is (WIP 44). Races: untested (WIP 38). Timer and purple coin counter show in each half, above the shared counters (`m-timer`, `m-purple`). A comet's time running out is one miss and a retry (respawn.cpp, `m-gaps`; before: GAME OVER). Daredevil comets: both players have 1 HP; a hit costs a life and a respawn at the partner (left as is). Races: a lost race is the game's miss (same fix); untested. Old note: "Timer and purple coin counter show in each half. Races compare to player 1; untested" |
| Luigi's voice and suit effects | ✘ | (2026-12-08) The user decided: no own voice. (was ☐, evening) Luigi speaks with the save character's voice: the second voice bank does not fit the audio memory in most stages ([design/voice.md](design/voice.md)). The user decided on 2026-12-06: no own voice for Luigi; the text boxes of his talks are enough (they show in his conversations, with the screen split).. gIsLuigi is set while Luigi updates. Power-up music plays while either player has the form (log only). Old note: "gIsLuigi is set while Luigi updates; voices unverified" |
| Star pointer (Wii Remote 1) with split screen | ✔ | (2026-12-08) The "P2" star on the split line was the test set-up (Wii Remote 2's unmapped pointer), fixed in `dolphin-test.sh`. screenpos.cpp: world/screen conversions use the camera's half (`MR::calcScreenPosition`, `MR::calcWorldPositionFromScreen`). Verified with `MP_DEBUG_SCREEN`: both players' computed positions land on them in both halves, the round trip is within 4 units. Pointing into Luigi's half aims through Luigi's camera (`MP_DEBUG_POINTER`, main folder `s-pointer`). Each pointer's depth is read in its own half (evening). Wii Remote 2's pointer works through its half for pull stars, cannons, bubbles and star bits (shooting and collecting, `s-starbits`). A "P2" pointer star shows at the split line in Mario's half in some galaxies (WIP). Not yet tried with a real pointer. Old notes: "pull stars and bubbles still use Mario's"; "pointer targets with player 1's camera; pointer depth read on player 1's frames only"; "Pull stars take both pointers, Wii Remote 2's through the camera of its half; bubbles still use Mario's camera" |
| Mario's transparent forms (screen box capture, `MarioActor::captureScreenBox`) | ☐ | (2026-12-08) The screen box is used when a player swims near the camera, not for the Boo form; `splitfx.cpp` cuts it per half. Frames with both players swimming at 60 and 30 fps: not taken. The box now comes from the half-aware `MR::calcScreenPosition`; untested |
| Lens flares (BrightObj), talk-balloon depth checks | ◐ | (2026-12-09) The talk balloon's beak points at the speaker in Luigi's half in Luigi's talks (`m-talk2`, a frame looked at; splitfx.cpp). (2026-12-08) Lens flares are off while split (a flare per half is over budget). Old note: "The talk balloon's beak follows Mario's half in Luigi's talks (WIP 47)." Lens flares fade out while split; the talk balloon's beak is tested against player 1's half (splitfx.cpp). Untested. Old note: "Their own screen math; still whole-screen" |

### Real Wii hardware
| Check | Status |
|---|---|
| Boots from USB Loader GX, both Wii Remotes | ☐ (user test; first session: [wii-first-session.md](wii-first-session.md)) |
| Frame rate with two players and split screen | ☐ (user test; the default is Auto since 2026-12-06) |
| Long session: memory (two MarioActors and HUD in the scene heap) | ☐ (user test). Dolphin's memory is the Wii's: the audit measured every galaxy (room in all; free memory does not shrink during play) |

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

Memory sweep of the real-Wii audit (2026-12-06, `wii` sandbox, `MP_DEBUG_MEMORY`): all 44 galaxies at scenario 1, plus scenarios 2 to 6 of nine large galaxies. Every run had 0 errors and Luigi joined, except: Gateway (the bunny's talk keeps Luigi waiting, as above); Gusty Garden 4 (two joins, around a cutscene: not a restart); the scenario 6 runs, which never finish loading (Gusty Garden, Bowser's Factory, Beach Bowl, Sea Slide, Dreadnought) or log invalid reads or writes (Good Egg, Honeyhive, Freezeflame, Melty Molten). The game without player 2 gives the same error counts for Good Egg 6, Dreadnought 6 and Honeyhive 6: loading those scenarios straight from the title with no save, not the mod. The other six were not run without player 2. Figures per galaxy: [research/wii.md](research/wii.md), section 1.6.

## How to test a row

1. If possible, pick a galaxy where the thing appears early (for example `MP_DEBUG_STAGE=EggStarGalaxy`, scenario via `MP_DEBUG_SCENARIO`). Find where an object is placed with `python -I scripts/stageobjects.py NAME --galaxy GALAXY --scenario N`.
2. Try the scripted tests that take a target first (options in [testing.md](testing.md)): `MP_DEBUG_BINDS=VTABLE` for anything a player holds or rides, `MP_DEBUG_AIMING=VTABLE` for an enemy, `MP_DEBUG_HAZARD` for long hazards, `MP_DEBUG_AREAS=N`, `MP_DEBUG_TALK`, `MP_DEBUG_BOSS_X/Y/Z` to put the players somewhere.
3. If none fits, add a scripted test: its own `src/debug/debug_NAME.cpp` (as `debug_binds.cpp`), called from `mpDebugFrame` in `src/debug/debug.cpp`. Find the object among the live actors by its vtable (as `debug_binds.cpp` does) or record it from its init (as `MP_DEBUG_TRAVEL` does for launch stars), put the right player on it, and script Wii Remote input in `debugInput` (after the remotes are read).
4. Run `UNTIL='test done' FRAMES=0 sh scripts/dolphin-test.sh run 100` (`FRAMES=1` when the pass needs pictures), then read the `[mp]` log lines and, with frames, a contact sheet. Give a new test its `test done` line (`mpDebugTestDone`) or build with `-D MP_DEBUG_END=N`.
5. Mark the row. Fix in the module that owns the behaviour (table in [architecture.md](architecture.md)). Add the command and its pass lines to [test-recipes.md](test-recipes.md).
