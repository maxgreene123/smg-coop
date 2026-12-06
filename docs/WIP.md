# Work in progress

Open work, most important first. Status and next steps: [PLAN.md](../PLAN.md). What is done: [features.md](features.md). Full checklist by game system: [checklist.md](checklist.md). Debug options named below: [testing.md](testing.md).

## Broken or half done

| # | What | Where | Notes |
|---|---|---|---|
| 1 | Luigi cannot use pull stars or cannons himself | `src/binds.cpp`, `src/screenpos.cpp`, `src/costar.cpp` | Both are aimed with Wii Remote 1's pointer. Luigi goes along instead (parked while Mario is in a cannon or on a pull star, back beside Mario when Mario stands). Own use needs: Wii Remote 2's pointer with its own camera in the star pointer director (it has one camera for all pointers), the pull star's beam (`GCapture`, one object per stage) run as player 2, and an aim view for the cannon in Luigi's half. |
| 2 | No water glow while split | `src/split.cpp` | Bloom copies and redraws the whole screen from small tiles drawn into the picture's corner. Per half it would bloom the other half twice (60 fps) or a stale picture (30 fps). Needs the effect's passes told apart: restore unclipped, glow clipped to the half. Water keeps its depth tint. |
| 3 | One "A" prompt at a time | `src/talk.cpp` | The talk director keeps one candidate and one prompt. Two players at two characters: one waits. Needs a second candidate slot and prompt layout. |
| 4 | Split line on rippling water: player 2's half, and the 30 fps mode | `src/splitfx.cpp` | Player 1's half at 60 fps is fixed (edge strip before the capture). Player 2's half samples player 1's finished picture across the line; at 30 fps each half samples the other's last picture. A few pixels, not blue. Cannot be drawn over. |

## Written, not tested

| # | What | How to test |
|---|---|---|
| 5 | Luigi catches and swings Bomb Boos (`bosses.cpp`) | Ghostly Galaxy 3 (Bouldergeist): Luigi spins near a Bomb Boo. It should hang from Luigi's hand and swing with Wii Remote 2. The harness found no awake Bomb Boo outside the fight (`MP_DEBUG_BINDS=0x80566BB4 -D MP_DEBUG_BINDS_BESIDE=150.0f` in PhantomGalaxy: the one in the nest zone sleeps). |
| 6 | Bomb timer once per half (`banner.cpp`) | Same code as the purple coin counter. A bomb minigame (Battlerock or Dreadnought garbage). |
| 7 | Luigi on sling stars, vines, ropes, Star Ball, manta ray, bubbles | `-D MP_DEBUG_BINDS=VTABLE` with the object's vtable (list in `docs/test-recipes.md`). Vines need `MP_DEBUG_BINDS_WALK`. |
| 8 | Bosses: King Kaliente, Tarantox, Bugaboom, Kamella, Bouldergeist, Bowser Jr.'s airship, Baron Brrr, Bowser 2; the fights of Major Burrows and Bowser 3 past their intros | Their warp spots in `docs/research/bosses.md` start nothing or drop the players. Find each fight's trigger, add it as `MP_DEBUG_BOSS2_*`. |
| 9 | Bullet Bill, Torpedo Ted homing on Luigi | Launchers fire only for a near player. `MP_DEBUG_AIMING=0x80568B60` waits for a live bullet; none came near Buoy Base's launchers. |
| 10 | Bee flight meter running down | Meter shows beside Luigi in the air (`MP_DEBUG_POWERUP`). Scripted flight does not take off. |
| 11 | Luigi's talks that trigger events: shops, Hungry Lumas, Rosalina, Lubba's map | Play them. |
| 12 | Grand Star taken by Luigi (Mario sits it out; no shared celebration) | After a boss. |
| 13 | Two players in one hazard take turns | No scripted test puts both in one hazard. |
| 14 | SearchBeamer, LavaProminenceTriple, BeamGoRoundBeam, moving crystal cages, Tarantox sensors | `MP_DEBUG_HAZARD` with `MP_DEBUG_HAZARD_ONLY=kind`. |
| 15 | Indirect particles per half (Bowser's fire haze, lava steam) | No such particle was in view in any run. |
| 16 | Skipped fly-in (A on a visited galaxy) | Needs a save. Test runs have none. |
| 17 | Wii Remote 2 connect and disconnect in play | Harness cannot unplug a remote. |
| 18 | Luigi's voice | Listen. |
| 19 | Auto split mode on a real Wii | Dolphin never misses a frame. Tested with forced slow frames (`-D MP_DEBUG_AUTO`). The threshold (three slow frames close together, then 30 fps for ten seconds) is a guess until a Wii shows real numbers. |
| 20 | 2D sections other than Bowser's Star Reactor's first room | Luigi's camera copies Mario's 2D view when Mario is in the section too. Mario elsewhere: head-on from the side the camera was on. Ghostly's 2D race, Melty Molten 3, Dusty Dune's quicksand. |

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
11. Mario on pull stars: Luigi vanishes and comes back beside Mario after the crossing.
12. Ghostly Galaxy 3: Luigi spins a Bomb Boo and swings it.
13. 1 to 2 hours across many galaxies. Freeze on a stage load means out of memory.
14. 4:3 and 16:9, 480p.

## Limits to watch

- Code room, release: 57.7 KB of 64 KB. Debug builds have their own, larger room (80 KB: `MP_DEBUG_STATE_ADDR` in `include/mp.hpp`), so a scripted test no longer has to fit under the release limit.
- `MpState`: 4 KB room.
