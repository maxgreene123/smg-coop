# How the mod works

Game has one player. `MarioHolder` holds one `MarioActor`. Every `MR::*Player*` call reads it. The mod adds a second `MarioActor` and makes the game answer for the right player at the right moment.

## Core ideas

1. **Player 2 is a normal actor.** Created right after player 1 in every stage (`player2.cpp`). Updated like any actor. `MarioHolder` keeps pointing at player 1.
2. **Swap "the player" for a moment.** `mpEnterPlayer2` / `mpLeavePlayer2` (`interaction.cpp`) swap `MarioHolder`'s actor, the Wii Remotes and the "is Luigi" flag. Game code inside the scope acts on player 2. Scopes nest.
3. **Fix at choke points.** One hook where all callers pass, not one patch per object. Examples:
   - `HitSensor::receiveMessage`: every message between actors.
   - `LiveActor::movement`: every enemy's own logic.
   - `GXSetViewport` / `GXSetProjection` / `GXSetScissor`: every draw.
4. **Parking.** Player 2 hidden, untouchable, not updated, kept at player 1. Used in stage intros, travel (launch stars, pipes), cutscenes, star get, "Player 2: Off", no Wii Remote 2, out of lives.

## Memory

| Range | Use |
|---|---|
| 0x806C0000 – 0x806D0000 | Mod code and constants. 64 KB room. 48 KB used (release). |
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
| `player2.cpp` | Create player 2. Park and unpark. Teleport (debug and test builds only). Players push each other apart. No binding to objects for player 2. Star handoff. |
| `flyin.cpp` | Player 2 flies in beside player 1 at stage start. |
| `interaction.cpp` | Player 2 is "the player" during any message or collision that involves player 2. |
| `targeting.cpp` | Game's movement helpers aim at the nearer player. |
| `aiming.cpp` | Enemy and boss logic that reads the player directly sees the nearer player. |
| `areas.cpp` | Switch areas, stood-on objects, invisible walls, death floors, player light. |
| `hazards.cpp` | Long hazards and electric rails hit either player. Turn-taking when both touch one. Black holes survive a respawn. |
| `bosses.cpp` | Per-boss fixes: Major Burrows, Bomb Boos, airship cannon shells. |
| `cutscenes.cpp` | Player 2 sits out cutscenes and the star get. Listens in conversations. |
| `respawn.cpp` | Catch a death, spend a life, respawn above partner's last safe spot. Pits check player 2. |
| `lives.cpp` | Player 2's lives and counter. Shared refills. Power-ups go to the toucher. |
| `powerups.cpp` | Load both characters' power-up models. |
| `hud.cpp` | Second life meter. Second air and Bee meter. Positions per half. |
| `settings.cpp` | Pause-menu settings page. Test builds: Warp row. |
| `costar.cpp` | Co-star pointer powers off while player 2 plays. |
| `split.cpp` | Split screen, player 2's camera, viewport rules, water and mirror mapping. |
| `splitfx.cpp` | Screen effects per half: flares, Mario's own effects, underwater filter. |
| `screenpos.cpp` | World-to-screen and back, per half. Pointer targets. |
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
- Stale "on ground" flag for one frame after a warp. `mpWarpPlayer` resets the standing counter.
- `SubMeterLayout::requestAppear` calls `control()`. Set state before calling it or recurse forever.
- CodeWarrior GC/3.0a3 has no `__COUNTER__`. `kamek.h` uses `__LINE__`.
- Python heredocs turn `\n` in C strings into real newlines. Use an editor for string literals.
- Dolphin's Qt UI ignores `RenderWindowXPos/YPos`. `scripts/window.py` writes the window place into `Qt.ini`.
- Petari headers define nerve objects in headers. `include/petari.hpp` turns them into declarations. Include `mp.hpp` first.
