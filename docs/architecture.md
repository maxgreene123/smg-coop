# How the mod works

For someone about to change `src/`. What is done and tested: [features.md](features.md). What is open: [WIP.md](WIP.md). Addresses and findings per game system, from the first research: [research/](research/).

Game has one player. `MarioHolder` holds one `MarioActor`. Every `MR::*Player*` call reads it. The mod adds a second `MarioActor` and makes the game answer for the right player at the right moment.

## Core ideas

1. **Player 2 is a normal actor.** Created right after player 1 in every stage (`player2.cpp`). Updated like any actor. `MarioHolder` keeps pointing at player 1.
2. **Swap "the player" for a moment.** `mpEnterPlayer2` / `mpLeavePlayer2` (`interaction.cpp`) swap `MarioHolder`'s actor, the Wii Remotes and the "is Luigi" flag. Game code inside the scope acts on player 2. Scopes nest.
3. **Fix at choke points.** One hook where all callers pass, not one patch per object. Examples:
   - `HitSensor::receiveMessage`: every message between actors.
   - `LiveActor::movement`: every enemy's own logic.
   - `GXSetViewport` / `GXSetProjection` / `GXSetScissor`: every draw.
4. **Parking.** Player 2 hidden, untouchable, not updated, kept at player 1. Used in stage intros, player 1's cannon rides, cutscenes, a star get player 2 cannot join (a Grand Star's; a Power Star's when player 2 is dead or respawning), player 1's miss, "Player 2: Off", no Wii Remote 2, out of lives. A parked player 2 lets go of what they hold first. Player 1 sits out the same way when player 2 takes a star and player 1 cannot join (`MpState::player1Parked`).
5. **Binds.** A player holding a pole, vine, swing, ride, launch star, sling star or pipe is "bound": the object drives "the player" from its own logic. The object player 2 is bound to runs with player 2 as "the player" (`binds.cpp`). Its camera calls are dropped: the game's camera is player 1's. One player per object. A Power Star is a bind too; its cameras are kept (the star get is full screen). Pull stars: the stage's one beam (`GCapture`) does the pulling for "the player", so player 2 has a second beam whose logic always runs as player 2; each player binds to their own beam.

## Memory

| Range | Use |
|---|---|
| 0x806C0000 – 0x806D0000 | Mod code and constants. 64 KB room. 42.6 KB used (release; the build prints the size). |
| 0x806D0000 – 0x806D1000 | `MpState`: all mutable data. 4 KB room. |
| 0x806D1000 – | Game heap. `boot.cpp` moves its start up (the game's own start was 0x806BFFA0). |

Debug builds (`-D MP_DEBUG`, Dolphin test runs only): 80 KB of code room, so state at 0x806D4000 and heap from 0x806D5000 (`MP_DEBUG_STATE_ADDR`).

Rules:
- No globals, no statics, no file-scope objects with constructors. Kamek runs no static initializers. A real Wii does not clear this memory.
- `boot.cpp` zeroes `MpState` and sets the default settings in `OSInit`, before any game code runs. It fails to compile if `MpState` outgrows its 4 KB.
- `build.py` rejects `.bss`, `.sbss`, `.sdata` and `.ctors` sections, changing data in `.data`, code past the state block, and a DOL section that ends above 0x80900000 (a retail Wii's disc loader refuses it).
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

Need the original function after a `kmBranch`? Trampoline: replay its first instruction, jump to original + 4. See `split.cpp`.

## Modules

| File | Job |
|---|---|
| `boot.cpp` | Reserve memory. Zero `MpState`. |
| `frame.cpp` | Frame-loop hooks: before update, before calcAnim. |
| `input.cpp` | `MR::getWPad` swaps remotes 1 and 2 inside player 2's scope. Raw button reads. |
| `player2.cpp` | Create player 2. Park and unpark (a parked player 2's pull star beam lets go). Teleport (debug and test builds only). Players push each other apart. Player 2 goes along, parked, while player 1 is in a cannon (not on a pull star: player 2 stays free). |
| `binds.cpp` | Player 2 binds to objects, Power Stars included: which ones, scope for the object's logic, no event cameras or camera target changes for player 2 (except a star's), letting go. Pull stars: player 2's own beam (a second `GCapture`, made with the stage's, always run as player 2), each player binds only to their own beam, a pull star asks the beam of the player who points at it, Wii Remote 1's "hand" cursor only for player 1. |
| `flyin.cpp` | Player 2 flies in beside player 1 at stage start. For 180 frames after it, a player 2 in the air more than 250 units below a standing player 1 is put above player 1 (missed the landing spot). |
| `interaction.cpp` | Player 2 is "the player" during any message or collision that involves player 2 or the object player 2 is bound to. Refuses a bind to an object the other player holds. |
| `targeting.cpp` | Game's movement helpers aim at the nearer player. |
| `aiming.cpp` | Enemy, boss and ride logic that reads the player directly sees the nearer player (a free pole or swing puts its grab point beside whoever is nearer). Owns the `LiveActor::movement` hooks (`binds.cpp` enters its scope there). |
| `areas.cpp` | Switch areas, stood-on objects, invisible walls, death floors, player light. |
| `hazards.cpp` | Long hazards and electric rails hit either player. Turn-taking when both touch one. Black holes survive a respawn. |
| `bosses.cpp` | Per-boss fixes: Major Burrows, Bomb Boos (the ones player 2 catches run as player 2's), airship cannon shells. |
| `cutscenes.cpp` | Player 2 sits out cutscenes. Star get: the other player celebrates beside the one with a Power Star (the game's remote-demo state, same animation), sits out a Grand Star. Each listens in the other's conversations. |
| `talk.cpp` | Either player talks to characters: the talk director runs each talk as the player it is with. |
| `banner.cpp` | Layouts drawn once per half: "Welcome to the Galaxy!", comet timer, purple coin counter, bomb timer. The Comet Observatory's star bit counter moved left of the split line while split. |
| `respawn.cpp` | Catch a death, spend a life, respawn above partner's last safe spot. Pits check player 2. |
| `lives.cpp` | Player 2's lives and counter. Shared refills. Power-ups go to the toucher. |
| `powerups.cpp` | Load both characters' power-up models. |
| `hud.cpp` | Second life meter. Second air and Bee meter. Positions per half. |
| `settings.cpp` | Pause-menu settings page. Test builds: Warp row. |
| `costar.cpp` | Co-star pointer powers off while player 2 plays. `mpPlayer2Pointing`: the game's own Wii Remote 2 pointing check, through the camera of the half that pointer is in (pull stars). |
| `split.cpp` | Split screen and its modes (30 fps, 60 fps, Auto). Player 2's camera, head-on in 2D sections. Viewport rules, water and mirror mapping. No image effect while split, and one still on when the split starts (after a cutscene) is switched off at once. |
| `splitfx.cpp` | Screen effects per half: flares, Mario's own effects, underwater filter and tint, "camera under water" per half. Edge strip across the split line before player 1's half is captured for ripples (60 fps). |
| `screenpos.cpp` | World-to-screen and back, per half. Wii Remote 1's pointer through the half it is in. Wii Remote 2's pointer through its half for one pointing test at a time (`mpPointerCamera`); its depth is not read on its own. |
| `clipping.cpp` | Actor stays alive and drawn if either camera sees it. |
| `profile.cpp` | `-D MP_PROFILE`: frame times in the pause menu, for a real Wii. Not in release. |
| `debug*.cpp` | Scripted tests. Debug builds only. Table below. |

Debug files (options and what each test does: [testing.md](testing.md)):

| File | Job |
|---|---|
| `debug.cpp` | Called every frame (`mpDebugFrame`) and after the Wii Remotes are read (`debugInput`: scripted input goes there). Stage jump, strap screen skipped at boot, standing logs, the smaller tests (FEATURES, INPUT, PAUSE, COLLIDE, PIT, POWERUP, STORY, BOSS spots...). Its header lists the options. |
| `debug_binds.cpp` | `MP_DEBUG_BINDS`: a player binds to an object. |
| `debug_aiming.cpp` | `MP_DEBUG_AIMING`: which player an enemy goes for. |
| `debug_areas.cpp` | `MP_DEBUG_AREAS=1..7`: areas, stood-on objects, air meter. |
| `debug_hazards.cpp` | `MP_DEBUG_HAZARD`: long hazards on either player. |
| `debug_pointer.cpp` | `MP_DEBUG_POINTER`: Wii Remote 1's pointer through each half's camera. |
| `debug_talk.cpp` | `MP_DEBUG_TALK`: a player talks to a character. |
| `debug_memory.cpp` | `MP_DEBUG_MEMORY`: free heap and file requests per stage. `MP_DEBUG_CIOS_MEM2`: a Wii-sized MEM2. |

All debug state is `MpState::debug`.

Headers (`include/`):

| File | Job |
|---|---|
| `mp.hpp` | Memory layout, `MpState` and its parts, every function shared between modules. Include it first. |
| `kamek.h` | Kamek's hook macros, adapted: hooks are named by `__LINE__`. |
| `petari.hpp` | Turns Petari's header-defined nerve objects into declarations. `mp.hpp` includes it. |

## Split screen

Left half: player 1, game's own camera. Right half: player 2, chase camera from `split.cpp`.

Three modes (setting "Split screen"; "Off" is the fourth value):
- **60 fps:** draw 3D scene twice per frame. Half 0, recompute every model's view for player 2, half 1. HUD once.
- **30 fps:** one half per frame, alternating. Undrawn half keeps old pixels.
- **Auto:** 60 fps while frames keep up with the TV. Three slow frames close together: 30 fps for 600 frames (ten seconds), then 60 fps again.

Viewport rule while split:
- Perspective projection (3D): the half being drawn.
- Orthographic projection (2D screen passes: HUD, silhouette fill, screen clear): whole screen.
- Scissor keeps everything inside the half.
- Custom viewports (texture passes in an EFB corner) left alone.

Screen stays split in player 2's conversations (`talk.cpp`). Full screen in every other cutscene, in the star get, and while player 2 is parked or absent.

Image effects (bloom, blur, depth of field) work on the whole screen: none is applied while split. The director keeps its own state, so the effect is back when the screen is whole. Mind the two ways an effect gets turned on: by the area player 1 is in (automatic) and by hand (the sea turns bloom on when player 1's camera dives). The hook sits where the director applies the state, after both.

Anything that samples the screen copy with screen-space coordinates assumes one camera filling the screen. Fixed per case:
- `MR::loadTexProjectionMtx` (sea, water roads, whirlpools).
- Model materials in ViewProjmap mode (lakes, crystals, ice): baked matrix reloaded at draw time.
- Mirror camera (Beach Bowl's lake).

Player 2's camera:
- "Up" from `getAirGravityVec()`. Not `getGravityVec()`: that one follows the floor's slope.
- Distance and height copied from player 1's camera, eased.
- Walls pull it in at once. It eases back out.

## Gotchas

- `LiveActor::mGravity` is not updated for Mario.
- `MarioHolder`'s actor is player 2 inside a scope. Mod code that needs player 1 for sure reads `MpState::player1`.
- The star pointer is a system object: it reads the Wii Remotes inside `GameSystemObjHolder::update`. A test that writes pointer samples after that call is a frame late and gets overwritten. Write the pointer controller's position instead (`debug_pointer.cpp`).
- A held button in a scripted test needs both words: `[1]` held every frame, `[2]` on the first.
- Rides decide things by "the player" while nobody holds them (where the grab point sits, whether a player who jumped off may be caught again). That is why they are in `aiming.cpp`'s class list.
- A bound object talks to the camera in two ways: event cameras (`CameraDirector::startEvent`...) and the game camera's target (`CameraTargetArg::setTarget`: a launch star hands the camera "back to the player" after the flight). Both are dropped while `MpState::p2NoCamera` is set.
- Stale "on ground" flag for one frame after a warp. `mpWarpPlayer` resets the standing counter.
- `SubMeterLayout::requestAppear` calls `control()`. Set state before calling it or recurse forever.
- CodeWarrior GC/3.0a3 has no `__COUNTER__`. `kamek.h` uses `__LINE__`.
- Python heredocs turn `\n` in C strings into real newlines. Use an editor for string literals.
- Dolphin's Qt UI ignores `RenderWindowXPos/YPos`. `scripts/window.py` writes the window place into `Qt.ini`.
- Petari headers define nerve objects in headers. `include/petari.hpp` turns them into declarations. Include `mp.hpp` first.
