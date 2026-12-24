# How the mod works

For someone about to change `src/`. What is done and tested: [features.md](features.md). What is open: [WIP.md](WIP.md). Real-Wii audit, memory per galaxy: [wii-audit.md](wii-audit.md).

Designs of the larger features, written by the agents that built them (how the game does it, what the mod changes, hooks, tests): [design/cannon.md](design/cannon.md) (player 2 in a cannon), [design/glow.md](design/glow.md) (bloom per half, the split line on ripples), [design/starbits.md](design/starbits.md) (star bits, the per-half pointer depth, a Hungry Luma's pointer guidance), [design/talk-prompts.md](design/talk-prompts.md) (two "A" prompts). The pull star design was the `pullstar` sandbox's `DESIGN.md` (a copy is in `build/agent-results/pullstar/`, not in git); its summary is in [history.md](history.md), "Agents of session 4".

Game has one player. `MarioHolder` holds one `MarioActor`. Every `MR::*Player*` call reads it. The mod adds a second `MarioActor` and makes the game answer for the right player at the right moment.

## Core ideas

1. **Player 2 is a normal actor.** Created right after player 1 in every stage (`player2.cpp`). Updated like any actor. `MarioHolder` keeps pointing at player 1.
2. **Swap "the player" for a moment.** `mpEnterPlayer2` / `mpLeavePlayer2` (`interaction.cpp`) swap `MarioHolder`'s actor, the Wii Remotes and the "is Luigi" flag. Game code inside the scope acts on player 2. Scopes nest.
3. **Fix at choke points.** One hook where all callers pass, not one patch per object. Examples:
   - `HitSensor::receiveMessage`: every message between actors.
   - `LiveActor::movement`: every enemy's own logic.
   - `GXSetViewport` / `GXSetProjection` / `GXSetScissor`: every draw.
4. **Parking.** Player 2 hidden, untouchable, not updated, kept at player 1. Used in stage intros, player 1's cannon rides with split screen "Off", player 1 on the manta ray outside its race (player 2 rides along), cutscenes, a star get player 2 cannot join (a Grand Star's; a Power Star's when player 2 is dead or respawning), player 1's miss, "Player 2: Off", no Wii Remote 2, out of lives. A parked player 2 lets go of what they hold first. Player 1 sits out the same way when player 2 takes a star and player 1 cannot join (`MpState::player1Parked`). A cutscene player 2's own update starts (his transformation, its explanation window) does not park him.
5. **Binds.** A player holding a pole, vine, swing, ride, launch star, sling star, pipe or cannon is "bound": the object drives "the player" from its own logic. The object player 2 is bound to runs with player 2 as "the player" (`binds.cpp`). Its camera calls go to player 2's camera (`camera.cpp`), not to the game's, which is player 1's (event cameras, the camera target, camera resets; shakes: `split.cpp`). One player per object. A Power Star is a bind too; its cameras are kept (the star get is full screen). Pull stars: the stage's one beam (`GCapture`) does the pulling for "the player", so player 2 has a second beam whose logic always runs as player 2; each player binds to their own beam. A cannon's aim camera is the game's own, on the camera of the player in it (`cannon.cpp`: Wii Remote 2's pointer). The rides a whole stage is built around (Star Ball, manta ray): the stage has one, so player 2 gets a second one, made with the stage's (`rides.cpp`); each takes its own player only.
6. **Each pointer through its own half.** The star pointer has one camera for all pointers. Where a pointer matters for player 2 (pull stars, cannons, bubbles, star bits), the mod runs that check with the camera of the half the pointer is in (`mpPointerCamera`, `mpPlayer2Pointing`) and reads each pointer's depth in its own half (`screenpos.cpp`).

## Memory

| Range | Use |
|---|---|
| 0x806C0000 – 0x806D4000 | Mod code and constants. 80 KB room (64 KB until 2026-12-12). 69.2 KB used (release, 0x114C0, 2026-12-22; the build prints the size). |
| 0x806D4000 – 0x806D5000 | `MpState`: all mutable data. 4 KB room. |
| 0x806D5000 – | Game heap. `boot.cpp` moves its start up (the game's own start was 0x806BFFA0). |

Debug builds (`-D MP_DEBUG`, Dolphin test runs only): 96 KB of code room, so state at 0x806D8000 and heap from 0x806D9000 (`MP_DEBUG_STATE_ADDR`).

Rules:
- No globals, no statics, no file-scope objects with constructors. Kamek runs no static initializers. A real Wii does not clear this memory.
- `boot.cpp` zeroes `MpState` and sets the default settings in `OSInit`, before any game code runs. It fails to compile if `MpState` outgrows its 4 KB.
- `build.py` rejects `.bss`, `.sbss`, `.sdata` and `.ctors` sections, changing data in `.data`, code past the state block, and a DOL section that ends above 0x80900000 (a retail Wii's disc loader refuses it). It also refuses a `build/main.orig.dol` whose SHA-1 is not the USA revision 0 DOL's: every hook address is for that DOL.
- Layout constants live in `include/mp.hpp`. `build.py` reads them from there.

## Hooks

Kamek macros, US addresses (RMGE01):

| Macro | Replaces |
|---|---|
| `kmBranch(addr, fn)` | Whole function |
| `kmCall(addr, fn)` | One call instruction |
| `kmWritePointer(addr, fn)` | One vtable entry |
| `kmWrite32(addr, value)` | One instruction |

One hook per source line. Comment says what it replaces. Two hooks at one address break each other: grep `src/` before adding.

Need the original function after a `kmBranch`? Trampoline: replay its first instruction, jump to original + 4. Two such trampolines run the game's own function where the mod once kept a copy of it (2026-12-21): `getAspectOriginal` in `split.cpp` (`CameraContext::getAspect`: replays `stwu r1,-48(r1)`, jumps to 0x8009728C) under `splitAspect`, which halves the aspect while split, and `judgeMovementOriginal` in `clipping.cpp` (`ClippingJudge::movement`: replays `stwu r1,-32(r1)`, jumps to 0x8015FD00) under `updateJudge`, which then adds player 2's volume.

## Modules

| File | Job |
|---|---|
| `boot.cpp` | Reserve memory. Zero `MpState`. |
| `frame.cpp` | Frame-loop hooks: before update, before calcAnim. |
| `input.cpp` | `MR::getWPad` swaps remotes 1 and 2 inside player 2's scope. Raw button reads. Windows that wait for A take either Wii Remote while player 2 exists, and in a dome or the Library, where player 2 has no character, the menus' remotes (`windowRemotes`): `MR::testSystemPadTriggerDecide` (result screens, system window, prologue letter, intro skip) and seven A-press sites (first-time explanation, Peach's and Luigi's letters, the storybook, a Hungry Luma's window, the prologue book, the skip of the last battle's movie). Nunchuk 2's notice: the game's error watcher (`GameSystemErrorWatcher`, Wii Remote 1 only) is told about a Nunchuk 2 that went as about Wii Remote 1's, from 90 to 240 frames after it went: its "connect the Nunchuk" window, then play goes on with player 2 parked (`updateRemoteStatus`, `MpState::nunchuk2Gone`). |
| `player2.cpp` | Create player 2 (not on the file select, in the ending, `AstroDome` or `LibraryRoom`). Park and unpark (a parked player 2's pull star beam lets go; coming back while player 1 rides a Star Ball or races on the manta ray, player 2 is put above their own ride). Teleport (debug and test builds only). Players push each other apart. Player 2 goes along, parked, while player 1 is in a cannon (split screen "Off") or on the manta ray outside its race (not on a pull star, in a bubble or on a Star Ball: player 2 has their own). Comes back after a cutscene once player 1 has stood 30 frames, or, once player 1 has been free 180 frames, at the next landing of 4 (`MpState::player1FreeFrames`; a Boo player 1 counts as standing); switches player 2's "dummy" sensor off after the come-back, as the game does. At a stage's end player 2 is forgotten with the split's flags and the guidance owner (`forgetPlayer2`). |
| `rides.cpp` | The Star Ball and the manta ray for two: a second ball and a second ray for player 2, made with the stage's from the same placement. Ball: no second star declaration, no tutorial of its own, the ride's music started once and its tempo led by one ball, the star let out by the first ball at the goal, the ball brought along with a respawned or returning player, taken out of the stage while player 2 does not play. Ray: joins no group, out of the stage except in the race, put beside player 1's ray when player 2 comes back, started at once; a fall there is the game's miss for both. The goal hole takes one ball at a time and lets go of a ball whose rider is gone (`moveHole`, on BallOpener's movement entry). `mpRidesFrame` returns at once in a stage with neither a second ball nor a second ray. |
| `binds.cpp` | Player 2 binds to objects, Power Stars and cannons included: which ones, scope for the object's logic (its cameras are player 2's, except a star's: `MpState::p2Camera`); letting go, which ends the event cameras started for player 2; one player in a cannon at a time; a Star Ball or manta ray is offered to its own player only (`rides.cpp`). Pull stars: player 2's own beam (a second `GCapture`, made with the stage's, always run as player 2), each player binds only to their own beam, a pull star asks the beam of the player who points at it, Wii Remote 1's "hand" cursor only for player 1. |
| `cannon.cpp` | Player 2 in a cannon: the cannon's pointer reads (channel 0) take Wii Remote 2 in player 2's scope; no pointer guidance or cursor mode for player 2; the shot's ray through player 2's view; the aim camera's pointer mapped to the half of the player who aims (`aimPointingPos`); the telescope frame drawn in player 2's half only; letting go while aiming resets the cannon. The star pointer's guidance while split (`drawGuidance`, for cannons and Hungry Lumas): each part in its player's half (Wii Remote 1's frame in player 1's, Wii Remote 2's "2P" frame in player 2's, the text in the half of the player whose request it shows); with parts of both players up, drawn once in each half without the other player's parts. Design: [design/cannon.md](design/cannon.md). |
| `bubbles.cpp` | Player 2 in a bubble: the bubble's pointer calls (stroke, "in screen", pointing, world position, cursor mode, the "Point at the screen" guidance) take Wii Remote 2's pointer through the camera of its half while player 2's bubble runs. The camera areas and switches for "the player is in a bubble" go by the bubble of the player who asks. |
| `slingpods.cpp` | Player 2 in a sling pod (`SpaceCocoon`): the pod's pointer calls take Wii Remote 2 through the half it is in (as `bubbles.cpp` does for bubbles). A pod with a Toad stuck in it is either player's to grab (`grabPod`: the pod then aims by the remote that grabbed it). Tarantox's web: a web coin (`SpiderCoin`) in a scenario with no web goes away at its first step, where the game reads through a null web (`bindCoinToWeb`). |
| `starbits.cpp` | Star bits for player 2: Wii Remote 2's shooter, with its pointer in player 2's half, runs with player 2's view and player 2 as "the player"; its bits are marked and fly as player 2's. `StarPiece::tryGotJudge` replaced: each pointer collects for its own player, through the camera of its half; a bit going to player 2 flies and ends as player 2's. The count stays shared. Feeding a Hungry Luma (`TicoFat`, `TicoGalaxy`): its two pointer questions, its B test and its gift's start (`giftStarPieceToTarget`) also take Wii Remote 2, through player 2's half (`MpState::feedPlayer2`). A Luma's meter and counter follow its feeder; its pointer guidance goes to the player whose Wii Remote was on it in its last 4 frames, else the nearer one (`lumaOfPlayer2`); player 2's guidance is Wii Remote 2's, text included, for a Luma and for a cannon (`StarPointerGuidance::request1PGuidance` replaced, `checkRequest1P`'s pointer question answered; `MpState::guidanceAsk2` marks a request as player 2's, `guidanceNew` and `guidanceBy` hold the players who asked for the text with their pointer on the screen: it is drawn in their halves). Design: [design/starbits.md](design/starbits.md). |
| `flyin.cpp` | Player 2 flies in beside player 1 at stage start. For 180 frames after it, a player 2 in the air more than 250 units below a standing player 1 is put above player 1 (missed the landing spot). |
| `interaction.cpp` | Player 2 is "the player" during any message or collision that involves player 2 or the object player 2 is bound to. Refuses a bind to an object the other player holds. What the object starts for player 2 (a bind's camera, a warp pad's, the flight off a springy enemy) goes to player 2's camera; in a cutscene, which has the whole screen, only a bind's does. A rabbit player 2 catches is given the touch as player 1's, and player 1 is brought there (`giveToRabbit`): the catch's cutscene is built around player 1. |
| `targeting.cpp` | Game's movement helpers aim at the nearer player (`mpNearerPlayer2`). Also four map objects that read player 1's place themselves: a 1-Up Mushroom that runs away, a homing fireball, a cannon that turns to aim, the chip counter. |
| `mapobjects.cpp` | Map objects that go by how "the player" stands on them or moves at them: seesaws and a nut on its screw (the weight is the player's who is on it; with both on it, both levers added), palm leaves (solid for the player on them), Snow Cap's snow (cleared by either player's walk, spin and ground pound), Melty Molten's strange rocks. |
| `aiming.cpp` | Enemy, boss and ride logic that reads the player directly sees the nearer player (a free pole or swing puts its grab point beside whoever is nearer); so do the rabbits to catch and Freezeflame's skating penguin. Owns the `LiveActor::movement` hooks (`binds.cpp` enters its scope there). |
| `areas.cpp` | Switch areas, stood-on objects, invisible walls, death floors, player light. |
| `hazards.cpp` | Long hazards and electric rails hit either player. Turn-taking when both touch one. Black holes survive a respawn. |
| `bosses.cpp` | Per-boss fixes: Major Burrows, Bomb Boos (the ones player 2 catches run as player 2's), airship cannon shells. |
| `cutscenes.cpp` | Player 2 sits out cutscenes, except those player 2's own update starts (his transformation, the explanation window of his first one: the split stays, `mpSplitInCutscene`). Star get: the other player celebrates beside the one with a Power Star (the game's remote-demo state, same animation), sits out a Grand Star. Each listens in the other's conversations. |
| `talk.cpp` | Either player talks to characters: the talk director runs each talk as the player it is with. A second candidate slot and a second "A" prompt (an `IconAButton` made with the director) for the other player at another character; their A takes the director. Short balloons do not count as talks. "Is the player Luigi" answers player 2's character during player 2's talk (name, icon, the Luigi branch). Design: [design/talk-prompts.md](design/talk-prompts.md). |
| `banner.cpp` | Layouts drawn once per half: "Welcome to the Galaxy!", comet timer (raised above the counters), a race's count-down and time, purple coin counter, bomb timer. The shared counters (coins, star bits, Power Stars) drawn twice, at the same place in each half (`drawTwice`); in the Comet Observatory the star bit counter sits right of each half's centre. |
| `respawn.cpp` | Catch a death, spend a life, respawn above partner's last safe spot; what the game undoes only by restarting the stage is undone there (a squash's timer, held animations, the collision and the pointers switched off). Pits check player 2. Kill types 1, 2 and 5 (a lost race, a timer that ran out) stay the game's own miss. A race's judge follows the player further along. `MR::getPlayerCurrentBckName` answers the star-get animation when either player plays it (Cosmic Mario's lost state waits for it). |
| `lives.cpp` | Player 2's lives and counter (its icon: the character player 2 plays). Shared refills; a 1-up brings back a player 2 who sat out; player 1 at 0 lives uses one of player 2's. Power-ups go to the toucher; the Rainbow Star and the Life Mushroom to their catcher. |
| `powerups.cpp` | Load both characters' power-up models; the Boo skin's draw buffer group gets room for both (`kmWrite32(0x80538ADC, 2)`). The spin permission for both players. A fireball's hit rumbles its thrower's remote. Power-up music stops only when neither player has the form. |
| `hud.cpp` | Second life meter. Second air and Bee meter. Positions per half. A Life Mushroom grows the meter of the player who took it. |
| `settings.cpp` | Pause-menu settings page (button 2 and the D-pad of either Wii Remote; "Press 2: Multiplayer" under the pause menu's scenario title). The settings kept with the save file: five spare bits of its flag byte (`ConfigDataMisc`), written at every change into the file in play and its stage-start copy, read where `SaveDataHandleSequence::startLoad` has loaded a file. Test builds: Warp row. + or - on either Wii Remote opens and closes the pause menu. |
| `costar.cpp` | Co-star pointer powers off while player 2 plays. `mpPlayer2Pointing`: the game's own Wii Remote 2 pointing check, through the camera of the half that pointer is in (pull stars, star bits); the camera is switched only when the two pointers are in different halves. |
| `camera.cpp` | Player 2's camera: a second `CameraDirector` of the game's (`MpState::camera2`), made with player 2, with its own cameras, camera men, target, smoothing and stack of event cameras, on the stage's camera data (chunks, registers) and shaker, with rail riders of its own. It moves right after the stage's (the director's vtable entry), in player 2's scope and with player 2's view in the CameraContext; the result goes to `MpSplit::p2View` and `MpState::splitFovy`. `MR::getCameraDirector` gives it to code that acts for player 2 (`MpState::p2Camera`): every camera request of the game goes through that function. An event camera ended by code that no longer acts for player 2 is ended on player 2's director when only that one runs it. Starts over when player 2 comes into play or jumps more than 1500 units in a frame: beside player 1 as player 1's camera stands, else behind player 2. Bosses that take the camera during the fight (Bowser, Bugaboom, Dino Piranha, Major Burrows) take both; the flight off a springy enemy is filmed for the player it threw. Event cameras that begin for one player and end from the object's own logic (a warp pad's, a cannon's flight, a hidden pad that shows itself, a ride the player was taken off) end on that player's director (`MpState::warpPod2`, `cannon2`, `flight2`; `mpEndRideCamera`). A Hungry Luma films itself in the half of each player who is near it. First-person view: the game's, without the near plane, depth of field and blur it sets for the whole screen; the partner's push does not end it (`isNotPushed`). |
| `split.cpp` | Split screen and its modes (30 fps, 60 fps, Auto; default Auto). Player 2's view comes from `camera.cpp`. Each half's aspect is half the game's own (`CameraContext::getAspect` through a trampoline). Viewport rules, water and mirror mapping. While split only bloom runs (per half, `glow.cpp`); screen blur and depth of field are off, and one still on when the split starts (after a cutscene) is switched off at once. Clears the GPU's texture cache before player 2's picture. Auto counts slow frames from when the split starts. Camera shakes: one asked for by a player's own update, or by code acting for player 2, shakes that player's half only (the mod runs it, as the game's single shake, and adds it to that half's projection); the world's shakes stay in both. |
| `glow.cpp` | The game's bloom once per half: the passes that rebuild the picture (fill, tiles, the picture drawn back with the nearest texel) over the whole screen, the bloom models and the glow clipped to the half; simple bloom's other-half part drawn black; the texture cache cleared after each effect copy while split; player 2's half shows the bloom of the area player 2 is in, with a fade of its own, and the sea's by player 2's own camera; what a boss or a cutscene sets by hand shows in both. Design: [design/glow.md](design/glow.md). |
| `splitfx.cpp` | Screen effects per half: flares, the talk balloon's place and beak (through the talker's camera), Mario's own effects, underwater filter and tint, "camera under water" per half. After each half's screen capture (and the underwater filter's copy), the capture texture's 32 columns across the split line are overwritten with the half's own edge, mirrored (`patchAcrossLine`: drawn into EFB rows 464-527 below the picture, copied into the texture). Skipped when the render mode's `efbHeight` is above 464 (a loader's forced video mode). |
| `screenpos.cpp` | World-to-screen and back, per half. Each pointer through the half it is in (`mpPointerHalf`, `mpPointerCamera`). Each pointer's depth read in its own half: the pointer's draw-sync token is issued after each half that holds a pointer (a second token at 60 fps when the pointers are in different halves); the depth becomes a world position with that half's view, projection and viewport. |
| `clipping.cpp` | Actor stays alive and drawn if either camera sees it. The game's `ClippingJudge::movement` runs through a trampoline, then player 2's volume is added. |
| `profile.cpp` | `-D MP_PROFILE`: frame times in the pause menu, for a real Wii. Not in release. |
| `crash.cpp` | The game's own crash screen shows at once on a crash (one patched branch: no button code). `-D MP_DIAG`, for fault finding on a real Wii: a hang detector that brings up the same screen, and safer starts by held buttons (their check is in `player2.cpp`). |
| `debug*.cpp` | Scripted tests. Debug builds only. Table below. |

Debug files, in `src/debug/` (options and what each test does: [testing.md](testing.md)). Each compiles to nothing without its `-D` option; `scripts/build.py` compiles `src/*.cpp` and `src/debug/*.cpp`:

| File | Job |
|---|---|
| `debug.cpp` | Called every frame (`mpDebugFrame`) and after the Wii Remotes are read (`debugInput`: scripted input goes there). Stage jump, strap screen skipped at boot, standing logs, the smaller tests (FEATURES, INPUT, PAUSE, COLLIDE, PIT, POWERUP, STORY, BOSS spots...). Its header lists the options. |
| `debug_binds.cpp` | `MP_DEBUG_BINDS`: a player binds to an object. |
| `debug_aiming.cpp` | `MP_DEBUG_AIMING`: which player an enemy goes for. |
| `debug_areas.cpp` | `MP_DEBUG_AREAS=1..8`: areas, stood-on objects, air meter, any spot (bloom areas). |
| `debug_mapobjects.cpp` | `MP_DEBUG_MAPOBJ=1..5`: seesaws, a palm leaf, the snow, a strange rock, Snow Cap's rabbits, each with player 2 on it and player 1 far away. |
| `debug_events.cpp` | `MP_DEBUG_EVENTS=1..4`: event cameras that one player starts and that end from elsewhere: warp pads, a hidden pad, a death on a dandelion puff, a late first join. |
| `debug_hazards.cpp` | `MP_DEBUG_HAZARD`: long hazards on either player. |
| `debug_pointer.cpp` | `MP_DEBUG_POINTER`: Wii Remote 1's pointer through each half's camera. |
| `debug_talk.cpp` | `MP_DEBUG_TALK`: a player talks to a character; `_WHO=3`: each player at their own character. |
| `debug_memory.cpp` | `MP_DEBUG_MEMORY`: free heap and file requests per stage, the cost of player 2 and of each HUD part. `MP_DEBUG_CIOS_MEM2`: a 2 MB smaller MEM2, a stress test only (not a Wii's layout). Every debug build: a check on `DrawBufferHolder::registerDrawBuffer` (`kmBranch(0x80396F74)`) logs a draw buffer group that gets more models than its room. |
| `debug_walk.cpp` | `MP_DEBUG_WALK=1..3`: a player walked by the stick: a Bee on a honey wall, up Megaleg's leg, squashed under his foot and back. |
| `debug_library.cpp` | `MP_DEBUG_LIBRARY`: Rosalina's storybook with Wii Remote 2. `MP_DEBUG_RESULT`: the result screens in the dome. |
| `debug_race.cpp` | `MP_DEBUG_RACE=W`: a race along a rail (the penguins', a Boo's) or Cosmic Mario's run (`_GHOST`) won by player W, or lost (`_LOSE`); `_P1_DOWN`: player 1 cannot celebrate; `_BOO`: Boo's Boneyard with both players Boos. |
| `debug_pods.cpp` | `MP_DEBUG_PODS`: a player uses a sling pod. |
| `debug_camera.cpp` | `MP_DEBUG_CAMERA_AREA`: player 2's camera in a camera area, held against player 1's at the same spot and against the direction the area's data ask for (`expectedDirection`: `split.cpp`'s own camera went by this until 2026-12-22). `MP_DEBUG_SHAKE`: camera shakes per half. |
| `debug_bosses.cpp` | `MP_DEBUG_BOSS_FIGHT`: scripted attacks that drive a boss fight to its end. |
| `debug_enemies.cpp` | `MP_DEBUG_ENEMIES=VTABLE`: stomp, spin, kick, ground pound, star bit, grab on one enemy. |
| `debug_menus.cpp` | `MP_DEBUG_MENUS=1..6`: lives to GAME OVER, pause buttons, skipped fly-in, first-person view, purple coins, daredevil comet; helpers to point at a layout's pane and to answer a yes/no. |
| `debug_starbits.cpp` | `MP_DEBUG_STARBITS`: star bits shot and collected with each Wii Remote in each half. |
| `debug_gaps.cpp` | `MP_DEBUG_GAPS`: checks from the co-op gaps review (spin permission, pause from Wii Remote 2, power-up music, comet time-up). |
| `debug_follow.cpp` | `MP_DEBUG_FOLLOW`: player 1's place and camera over a stick script, to lay beside the game without player 2; `=2`: with player 2 busy. |
| `debug_gateway.cpp` | `MP_DEBUG_GATEWAY`: the Gateway Galaxy's first-visit story; `=2`: player 2 starts the bunnies' chase; `=3`: and catches all three. |
| `debug_rides.cpp` | `MP_DEBUG_RIDES`: each player on a Star Ball, or on a manta ray in its race: tilt per remote, respawn, Wii Remote 2 dropping out, the goal. |
| `debug_rows.cpp` | `MP_DEBUG_ROWS_FORM`, `_WATCH`, `_LIVES`: a player in a form on an object; a class of actors watched near player 2; the lives. |
| `debug_together.cpp` | `MP_DEBUG_TOGETHER`: the setting "When close: One screen" through near, far and camera input. |
| `debug_fuzz.cpp` | `MP_DEBUG_FUZZ=SEED`: both players play at random, visit random objects, Wii Remote 2 drops out; checks the rules of two-player play every frame; with `MP_DEBUG_FUZZ_TOUR`, leaves each stage for another galaxy (`scripts/fuzz.sh`). |

All debug state is `MpState::debug`.

Headers (`include/`):

| File | Job |
|---|---|
| `mp.hpp` | Memory layout, `MpState` and its parts, every function shared between modules. Include it first. |
| `kamek.h` | Kamek's hook macros, adapted: hooks are named by `__LINE__`. |
| `petari.hpp` | Turns Petari's header-defined nerve objects into declarations. `mp.hpp` includes it. |

## Split screen

Left half: player 1, the game's own camera. Right half: player 2, a second set of the game's camera (`camera.cpp`).

Three modes (setting "Split screen"; "Off" is the fourth value; the default is Auto):
- **60 fps:** draw 3D scene twice per frame. Half 0, recompute every model's view for player 2, clear the GPU's texture cache, half 1. HUD once.
- **30 fps:** one half per frame, alternating. Undrawn half keeps old pixels.
- **Auto:** 60 fps while frames keep up with the TV. Three slow frames close together (+16 per slow frame, -1 per normal one, falls back at 48: also more than about one slow frame in 16): 30 fps for 600 frames (ten seconds), then 60 fps again. Counting starts when the split starts (the gap of a cutscene or load is not a slow frame).

Setting "When close: One screen" (off by default): the split is off while the players are within 700 units for 45 frames and player 2 is inside player 1's picture; it is back at once beyond 1100 units, after 20 frames with player 2 out of the picture, for ten seconds after player 2 turns their camera (D-pad, C), and wherever a player's view is their own business (a cannon, player 2's first-person view, a talk). `isTogether` in `split.cpp`.

Viewport rule while split:
- Perspective projection (3D): the half being drawn.
- Orthographic projection (2D screen passes: HUD, silhouette fill, screen clear): whole screen.
- Scissor keeps everything inside the half.
- Custom viewports (texture passes in an EFB corner) left alone.

Screen stays split in player 2's conversations (`talk.cpp`) and in the cutscenes player 2's own update starts (his transformation). Full screen in every other cutscene, in the star get, and while player 2 is parked or absent.

Image effects (bloom, blur, depth of field) work on the whole screen. While split, only bloom runs, once per half (`glow.cpp`: the passes that rebuild the picture over the whole screen, the glow clipped to the half); blur and depth of field are off. Each half shows the bloom of the area its own player is in, and the sea's underwater bloom by its own camera; what a boss or a cutscene turns on by hand shows in both. The director keeps its own state, so the full effect is back when the screen is whole. Mind the two ways an effect gets turned on: by the area player 1 is in (automatic) and by hand (the sea turns bloom on when player 1's camera dives). The hook sits where the director applies the state, after both.

Anything that samples the screen copy with screen-space coordinates assumes one camera filling the screen. Fixed per case:
- `MR::loadTexProjectionMtx` (sea, water roads, whirlpools).
- Model materials in ViewProjmap mode (lakes, crystals, ice): baked matrix reloaded at draw time.
- Mirror camera (Beach Bowl's lake).
- Ripples sample a few pixels across the split line: after each half's capture, the capture texture's columns across the line get that half's own edge, mirrored (`splitfx.cpp`).

On a Wii a screen copy (`GXCopyTex`) does not update the GPU's texture cache, and the game clears it only once a frame. Anything that copies the screen into a texture and reads it again in the second half of the same frame needs `GXInvalidateTexAll` in between (`split.cpp` before player 2's picture, `glow.cpp` after each effect copy, `splitfx.cpp` after the patch). Dolphin has no such cache: it cannot show a missing one.

Player 2's camera (`camera.cpp`; do not work anything out by hand that the game's camera code does):
- It is a `CameraDirector` of the game's. What it does wrong is nearly always one of three things: a request that reached the stage's director instead (the running code acts for player 2 but `MpState::p2Camera` is not set), a request that came to player 2's but names `MarioHolder`'s actor, which is player 1 in player 2's own update (`setTargetPlayer`), or something the scene does to the stage's director alone (the pause of a cutscene, the start camera).
- To judge it, put Mario on the same spot and compare (`-p1` tests, `MP_DEBUG_CAMERA_AREA`), and look at pictures: the log of a camera on the wrong player reads like a good one.
- At a stage's start both cameras show the stage's start camera until their player moves (`startStartPosCamera`).

## Gotchas

- `LiveActor::mGravity` is not updated for Mario.
- `MarioHolder`'s actor is player 2 inside a scope. Mod code that needs player 1 for sure reads `MpState::player1`.
- The star pointer is a system object: it reads the Wii Remotes inside `GameSystemObjHolder::update`. A test that writes pointer samples after that call is a frame late and gets overwritten. Write the pointer controller's position instead (`debug_pointer.cpp`).
- A held button in a scripted test needs both words: `[1]` held every frame, `[2]` on the first.
- Rides decide things by "the player" while nobody holds them (where the grab point sits, whether a player who jumped off may be caught again). That is why they are in `aiming.cpp`'s class list.
- **Fast paths.** The hot hooks (every message, collision, actor update, nerve change) return early when nothing involves player 2. `aiming.cpp`'s `isNothingToAim` is that test for `LiveActor::movement`; `interaction.cpp`'s `receiveMessageQuick` and `attackSensorQuick` for messages and collisions. Since 2026-12-21 the bind test in them is per object: a message, collision or actor takes the slow path when one end is player 2 or the object player 2 is bound to (`mpIsBindHost` written out: a call would need a stack frame). `isNothingToAim` also sends player 2's pull star beam there, and every actor while player 2 holds something or swings a Bomb Boo (a quick test for the held object was left out: +160 bytes). Before, every actor and every message took the slow path while player 2 was bound to anything (about 200 instructions per actor per frame). Anything else that must run as player 2 has to be let through there, or it silently runs as player 1: Luigi's pull star beam broke this way after the size work of 2026-12-06 (it must run as player 2 before it holds him). Hooks below `LiveActor::movement` (the star bit nerves) or reached through `interaction.cpp` (a cannon's bind request) do not need it.
- **A scene's draw buffer groups have fixed room** (`SceneNameObjListExecutor`'s `cDrawBufferListInitTable`), and `DrawBufferGroup::registerDrawBuffer` writes past a full group's array unchecked. The mod loads the other character's power-up models, so a group meant for one model can get two: the Boo skin's (type 0x17) did, at every load of a stage with a Boo Mushroom, until `powerups.cpp` gave it room for two (2026-12-21). A model the mod adds needs room in its group; debug builds log `draw buffer group T overflows` (`debug_memory.cpp`).
- Objects that read Wii Remote 1's pointer name channel 0 and the game's camera directly: `MR::getWPad`'s swap does not cover the star pointer, which keeps its own controllers. Each such object needs its pointer calls redirected for player 2 (`cannon.cpp`, `bubbles.cpp`, `starbits.cpp`).
- Some objects give a power-up or start a camera a frame after the touch, from their own logic, when no player touches anything: they act on player 1 unless told the catcher (`lives.cpp`: the Rainbow Star and the Life Mushroom remember theirs) or the camera is player 2's another way (`interaction.cpp`: warp pads; `camera.cpp`: springy enemies).
- A bound object talks to the camera in two ways: event cameras (`CameraDirector::startEvent`...) and the camera's target (`CameraTargetArg::setTarget`: a launch star hands the camera "back to the player" after the flight). Both ask `MR::getCameraDirector`, which answers with player 2's while `MpState::p2Camera` is set. The ends of such cameras often come from the object's own logic after the player has left: `camera.cpp`'s `endEvent`, and for those whose start gives no such trace (a warp pad, a cannon's flight) the object is remembered (`warpPod2`, `cannon2`). To check one: every debug build logs `event cameras: p1 A p2 B, films its player: p1 C p2 D` on each change.
- `CubeCameraArea::sCubeCategory` is a global of the game's: which kind of camera area is looked for (walking, swimming...). Each camera sets it for its player: it is swapped around player 2's camera and player 2's movement (`MpState::camera2Category`).
- Gravity after a warp: a player who was just moved has the old place's (`getAirGravityVec`) until their next update. Code that runs in that frame works it out for the place (`camera.cpp`, `sameGravity`). Giving the player the new gravity in `mpWarpPlayer` was tried on 2026-12-23: every moved player then landed a little elsewhere and seven tests failed.
- Stale "on ground" flag for one frame after a warp. `mpWarpPlayer` resets the standing counter.
- `SubMeterLayout::requestAppear` calls `control()`. Set state before calling it or recurse forever.
- CodeWarrior GC/3.0a3 has no `__COUNTER__`. `kamek.h` uses `__LINE__`.
- Python heredocs turn `\n` in C strings into real newlines. Use an editor for string literals.
- Dolphin's Qt UI ignores `RenderWindowXPos/YPos`. `scripts/window.py` writes the window place into `Qt.ini`.
- Petari headers define nerve objects in headers. `include/petari.hpp` turns them into declarations. Include `mp.hpp` first.
