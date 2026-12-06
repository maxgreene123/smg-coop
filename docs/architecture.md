# How the mod works

Game has one player. `MarioHolder` holds one `MarioActor`. Every `MR::*Player*` call reads it. The mod adds a second `MarioActor` and makes the game answer for the right player at the right moment.

## Core ideas

1. **Player 2 is a normal actor.** Created right after player 1 in every stage (`player2.cpp`). Updated like any actor. `MarioHolder` keeps pointing at player 1.
2. **Swap "the player" for a moment.** `mpEnterPlayer2` / `mpLeavePlayer2` (`interaction.cpp`) swap `MarioHolder`'s actor, the Wii Remotes and the "is Luigi" flag. Game code inside the scope acts on player 2. Scopes nest.
3. **Fix at choke points.** One hook where all callers pass, not one patch per object. Examples:
   - `HitSensor::receiveMessage`: every message between actors.
   - `LiveActor::movement`: every enemy's own logic.
   - `GXSetViewport` / `GXSetProjection` / `GXSetScissor`: every draw.
4. **Parking.** Player 2 hidden, untouchable, not updated, kept at player 1. Used in stage intros, player 1's cannon rides, cutscenes, star get, "Player 2: Off", no Wii Remote 2, out of lives. A parked player 2 lets go of what they hold first.
5. **Binds.** A player holding a pole, vine, swing, ride, launch star or pipe is "bound": the object drives "the player" from its own logic. The object player 2 is bound to runs with player 2 as "the player" (`binds.cpp`). Its camera calls are dropped: the game's camera is player 1's. One player per object.

## Memory

| Range | Use |
|---|---|
| 0x806C0000 – 0x806D0000 | Mod code and constants. 64 KB room. 55 KB used (release). |
| 0x806D0000 – 0x806D1000 | `MpState`: all mutable data. |
| 0x806D1000 – | Game heap. `boot.cpp` moves its start up. |

Rules:
- No globals, no statics, no file-scope objects with constructors. Kamek runs no static initializers. A real Wii does not clear this memory.
- `boot.cpp` zeroes `MpState` in `OSInit`.
- `build.py` rejects `.bss`, `.sdata`, `.ctors`, and code past the state block.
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
| `player2.cpp` | Create player 2. Park and unpark. Teleport (debug and test builds only). Players push each other apart. Player 2 rides along in player 1's cannon. |
| `binds.cpp` | Player 2 binds to objects, Power Stars included: which ones, scope for the object's logic, no event cameras or camera target changes for player 2 (except a star's), letting go. |
| `flyin.cpp` | Player 2 flies in beside player 1 at stage start. |
| `interaction.cpp` | Player 2 is "the player" during any message or collision that involves player 2 or the object player 2 is bound to. Refuses a bind to an object the other player holds. |
| `targeting.cpp` | Game's movement helpers aim at the nearer player. |
| `aiming.cpp` | Enemy, boss and ride logic that reads the player directly sees the nearer player (a free pole or swing puts its grab point beside whoever is nearer). Owns the `LiveActor::movement` hooks (`binds.cpp` enters its scope there). |
| `areas.cpp` | Switch areas, stood-on objects, invisible walls, death floors, player light. |
| `hazards.cpp` | Long hazards and electric rails hit either player. Turn-taking when both touch one. Black holes survive a respawn. |
| `bosses.cpp` | Per-boss fixes: Major Burrows, Bomb Boos, airship cannon shells. |
| `cutscenes.cpp` | Player 2 sits out cutscenes and player 1's star get. Player 1 sits out player 2's star get. Each listens in the other's conversations. |
| `talk.cpp` | Either player talks to characters: the talk director runs each talk as the player it is with. |
| `banner.cpp` | "Welcome to the Galaxy!" drawn once per half. |
| `respawn.cpp` | Catch a death, spend a life, respawn above partner's last safe spot. Pits check player 2. |
| `lives.cpp` | Player 2's lives and counter. Shared refills. Power-ups go to the toucher. |
| `powerups.cpp` | Load both characters' power-up models. |
| `hud.cpp` | Second life meter. Second air and Bee meter. Positions per half. |
| `settings.cpp` | Pause-menu settings page. Test builds: Warp row. |
| `costar.cpp` | Co-star pointer powers off while player 2 plays. |
| `split.cpp` | Split screen, player 2's camera, viewport rules, water and mirror mapping. No image effect while split. |
| `splitfx.cpp` | Screen effects per half: flares, Mario's own effects, underwater filter and tint, "camera under water" per half. |
| `screenpos.cpp` | World-to-screen and back, per half. Wii Remote 1's pointer through the half it is in. |
| `clipping.cpp` | Actor stays alive and drawn if either camera sees it. |
| `debug*.cpp` | Scripted tests. Debug builds only. |

## Split screen

Left half: player 1, game's own camera. Right half: player 2, chase camera from `split.cpp`.

Two modes:
- **60 fps:** draw 3D scene twice per frame. Half 0, recompute every model's view for player 2, half 1. HUD once.
- **30 fps:** one half per frame, alternating. Undrawn half keeps old pixels.

Viewport rule while split:
- Perspective projection (3D): the half being drawn.
- Orthographic projection (2D screen passes: HUD, silhouette fill, screen clear): whole screen.
- Scissor keeps everything inside the half.
- Custom viewports (texture passes in an EFB corner) left alone.

Screen stays split in player 2's conversations (`talk.cpp`). Full screen in every other cutscene and in the star get.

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
