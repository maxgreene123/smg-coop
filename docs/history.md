# History: findings, reports, agents

What was found and decided, newest first. Nothing here is a to-do: open work is in [WIP.md](WIP.md), status in [../PLAN.md](../PLAN.md). Read this when you wonder why something is the way it is.

Add a section per session: what was found, not what was done (the feature table in [features.md](features.md) holds that).

## Session 3 (2026-12-06): what was found
- The Wii strap screen is not dead time: the game loads its system files while it shows. Skipping it and loading the debug stage at a fixed early frame crashed (null reads); the debug stage now loads 300 frames after the title screen's stage is set up. The big saving came from running the test Dolphin unthrottled with fast disc reads.
- The game's 2D camera in Bowser's Star Reactor is upside down against gravity in places, and invisible walls (PlaneCollisionCube) stand between the players and a head-on camera: a chase camera that follows gravity and checks walls ends up inside Luigi. Luigi's camera copies Mario's 2D view instead.
- A warp does not move a player who stands where the game keeps them in place (Ghostly Galaxy's start): they snap back when no longer held. Seen in the Bomb Boo test; not a mod bug.
- The star-get is a bind plus one animation ("PowerStarGet") placed by the star's matrix. A second player in the game's remote-demo state with that matrix moved 170 units sideways does the same motion beside the first.
- The purple coin counter was never across the split line: it sits at the left, so only player 1 saw it.
- One debug test (hazards) no longer fitted under 64 KB beside the release code: debug builds got their own layout.

## Session 2 (2026-12-05, night): what was found
- Rides read "the player" while free: a swing's grab sensor sits at the player's height, a pole's along its length, and "may I catch again" asks whether the player has landed. With player 1 only, Luigi caught a swing just at its end and was re-caught the frame after jumping off. Fix: Game/Ride classes are in aiming.cpp's list (nearer player), and the hit sensor update is a third aimed part of `LiveActor::movement`.
- A launch star hands the game's camera "back to the player" after the flight (`CameraTargetArg::setTarget`): with Luigi riding, Mario's camera started following Luigi. Both camera doors are shut for player 2's binds: event cameras and the camera target.
- The white half in deep seas was older than this session: bloom turned on by hand (`WaterAreaHolder`) while split. Underwater "grey" in Beach Bowl's lagoon is the game's own look there.
- The old `MP_DEBUG_TRAVEL` never fired its launch star because it shook the Wii Remote before the game read it. `MP_DEBUG_BINDS` replaces it.

## Session 1 (2026-12-05): agents and what they merged

Research agents wrote drafts and notes per game system (areas, bosses, split screen, story, real Wii: [research/](research/)). Three more agents (hazards, aiming, water) built and tested in sandboxes. The main session merged all of it. Every sandbox of that session is removed.

| Agent | Where | Task | Status |
|---|---|---|---|
| Integration | main session | Merged from the research drafts: cutscenes.cpp, the full areas.cpp (switch areas, stood-on objects, hazards, black holes, invisible walls, death floors, player light), Luigi's air/Bee meter (hud.cpp), debug_areas.cpp (tests 1-7), build.py's Wii checks. splitfx.cpp is merged too (runs clean; its underwater filter for Luigi's half does not show yet). Still staged in `work/pending/`: profile.cpp (on-screen frame timing for the Wii). Hand-over with every working test command: this session's transcript; the commands are in `docs/test-recipes.md` | main session |
| Hazards | (sandbox removed) | Every long hazard on Luigi. Agent's A/B runs: Bowser's shock waves 0 hits without the fix, every wave with it; fire bar, fire jet, lava geyser, electric rails (new fix), Mecha-Koopa fire all hit Luigi with Mario far away; two players at one hazard take turns | merged (hazards.cpp, debug_hazards.cpp, scripts/stageobjects.py, areas.cpp edits); in main after the merge: `hazard RESULT KoopaShockWave: held p2 touched 93 frames, hit 3` |
| Aiming | (sandbox removed) | Enemies that read player 1's position directly: one choke point (LiveActor::movement's nerve and control for Game/Enemy and Game/Boss classes) answers with the nearer player. A/B tested by the agent on an Octoomba and a Magikoopa | merged (aiming.cpp, debug_aiming.cpp, scripts/stagesurvey.py); after the merge the Bowser and Dino Piranha fights, the regression and the pit test pass in the main folder |
| Water | (sandbox removed) | The intro lake is the planet's "Indirect" model: a ViewProjmap (mode 9) material sampling the screen capture, its texture matrix baked into the display list in calcAnim. Fixed at draw time for every such model (98 archives: crystals, ice, Boos...): the baked matrix is reloaded for the half being drawn. Also: mirror reflections in the 60 fps second pass, indirect particles' projection (unverified) | merged into split.cpp; verified in main: `build/test/lake-compare.png` (off / 30 / 60 fps look alike) |

Notes on this table, added 2026-12-06:
- `work/pending/` was the staging folder for drafts (not in git; leftovers may still be on this machine). `profile.cpp` has since moved to `src/profile.cpp`. `src/` is what counts.
- The underwater filter and tint for Luigi's half are in `src/splitfx.cpp` now ([features.md](features.md), row "No image effect while split").

State of the Wii image at the end of session 1:

The last WBFS built and tested by the main session (clipping, camera zoom, mirror water, power-up models, boss targeting; no cutscene/areas work) is `out/wbfs/...RMGEMP.wbfs`. User-reported still open: both views must stay on in boss fights (split turns off on boss event cameras); Bowser's shock waves miss Luigi.

Both reports are fixed since: the Bowser fight row in the table below.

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

## Old notes

Text that was replaced when the docs were restructured on 2026-12-06. Kept so that no statement is lost; each is out of date.

- `PLAN.md`, feature table, air meter row ended: "The Bee meter is untested. Luigi's half has no underwater tint yet (work/pending/splitfx.cpp)". Now: the Bee meter shows in the `MP_DEBUG_POWERUP` test (its running down is untested), and the tint is in `src/splitfx.cpp`.
- `PLAN.md`, feature table, areas row ended: "Flip panels: untested (the test dropped Luigi beside the panel)". Now: `MP_DEBUG_AREAS=4` logs `flip panel ... p2 on it 1, nerve changed 1` (`build/test/areas4.txt`, `build/test/all-flip.txt`).
- `PLAN.md`, feature table, cutscenes row began: "Cutscenes, player 1's star-get and Mario's miss: Luigi sits out (parked) and returns beside Mario" and ended "boss fights themselves not yet verified". Now: Luigi celebrates beside Mario in a Power Star's star-get; several boss fights are tested ([checklist.md](checklist.md)).
- `PLAN.md`, layout section: "`debug.cpp` holds all debug-only hooks and state (`MpState::debug`)". Now: the scripted tests are spread over `src/debug*.cpp`; their state is still `MpState::debug`.
- `PLAN.md`, layout section: "`scripts/dolphin-test.sh run SECONDS`: boots `build/smg1` in an off-screen test Dolphin". Now: the window is on screen, on the biggest display (`scripts/window.py`).
- `PLAN.md`, layout section, list of debug options: "`MP_DEBUG_INPUT`, `MP_DEBUG_PAUSE`, `MP_DEBUG_FEATURES`, `MP_DEBUG_TRAVEL`, `MP_DEBUG_POWERUP`, `MP_DEBUG_SCREEN`: scripted tests and logs (see `src/debug.cpp`)". Now: the full list is in [testing.md](testing.md).
- `PLAN.md`, resume notes: "`build/smg1` holds the release build of the current code". Now: it holds whatever was built last; a test run leaves a debug build there.
- `PLAN.md`, agents section: "Agents (none running)" and "No sandboxes are left". True at the end of session 3; sandboxes exist again (see `PLAN.md`).
- `PLAN.md`, checklist, Power Star row: "Either player takes it; the other sits the star-get out. Grand Stars untested". Now: the other player celebrates beside the one with a Power Star and sits out only a Grand Star's.
- `PLAN.md`, checklist: eight more rows had their notes corrected; each keeps its old note in the row ([checklist.md](checklist.md), "Old note:").
- `PLAN.md`, galaxy sweep: "debug builds grant player 1 the spin". Now: both players (`src/debug.cpp`).
- `PLAN.md`, checklist, "How to test a row", step 2: "Add a scripted test to `src/debug.cpp`: find the object (record it from its init, as `MP_DEBUG_TRAVEL` does for launch stars), put the right player on it, and script Wii Remote input." Now: [checklist.md](checklist.md), "How to test a row".
- `docs/testing.md` began: "Notes for a project skill" and "There is no CLAUDE.md for this project. `PLAN.md` is the live status, checklist and agent table." Now: `CLAUDE.md` exists, and the checklist and agent history have their own files.
- `docs/testing.md`, regression: "then `run 110`". Now `run 65`: the test Dolphin runs unthrottled. The sample logs in `docs/log-samples/` were made with `run 110`.
- `docs/testing.md`, debug options: "MP_DEBUG_SPLIT=0|1|2". Now 0 to 3 (3 is Auto).
