# Work in progress

Open work, most important first. Full checklist: [PLAN.md](../PLAN.md).

## Broken or half done

| # | What | Where | Notes |
|---|---|---|---|
| 1 | Blue band at the split line, 60 fps | `src/split.cpp` | Ripples sample the screen copy across the split line. Few pixels on the intro lake, about 20 on ice. Fix idea: copy each half on its own, or reorder the two passes. |
| 2 | Comet timer, purple coin counter, bomb timer span both halves | `src/banner.cpp` shows the way | Same trick as the Welcome banner: draw the layout once per half. |
| 3 | Cannons and pull stars are Mario's | `src/binds.cpp` (bind list), `src/screenpos.cpp` | Both are aimed with the pointer. Needs the pointer's plane and ray helpers per half and a view for the cannon's aim. |
| 4 | No water glow while split | `src/split.cpp` | Bloom works on the whole screen, so it is off. Water keeps its depth tint. |
| 5 | One "A" prompt at a time | `src/talk.cpp` | The talk director keeps one candidate. Two players at two characters: one waits. |

## Written, not tested

| # | What | How to test |
|---|---|---|
| 6 | Luigi on sling stars, vines, ropes, Star Ball, manta ray, bubbles | `-D MP_DEBUG_BINDS=VTABLE` with the object's vtable (list in `docs/test-recipes.md`). Vines need `MP_DEBUG_BINDS_WALK`. |
| 7 | Bosses: King Kaliente, Tarantox, Bugaboom, Kamella, Bouldergeist, Bowser Jr.'s airship, Baron Brrr, Bowser 2; the fights of Major Burrows and Bowser 3 past their intros | Their warp spots in `docs/research/bosses.md` start nothing or drop the players. Find each fight's trigger, add it as `MP_DEBUG_BOSS2_*`. Results so far: `docs/test-recipes.md`, notes. |
| 8 | Bullet Bill, Torpedo Ted homing on Luigi | Launchers fire only for a near player. `MP_DEBUG_AIMING=0x80568B60` waits for a live bullet; none came near Buoy Base's launchers. |
| 9 | Bee flight meter running down | Meter shows beside Luigi in the air (`MP_DEBUG_POWERUP`). Scripted flight does not take off. |
| 10 | Luigi's talks that trigger events: shops, Hungry Lumas, Rosalina, Lubba's map | Play them. |
| 11 | Grand Star taken by Luigi | After a boss. |
| 12 | Two players in one hazard take turns | No scripted test puts both in one hazard. |
| 13 | SearchBeamer, LavaProminenceTriple, BeamGoRoundBeam, moving crystal cages, Tarantox sensors | `MP_DEBUG_HAZARD` with `MP_DEBUG_HAZARD_ONLY=kind`. |
| 14 | Indirect particles per half (Bowser's fire haze, lava steam) | No such particle was in view in any run. |
| 15 | Skipped fly-in (A on a visited galaxy) | Needs a save. Test runs have none. |
| 16 | Wii Remote 2 connect and disconnect in play | Harness cannot unplug a remote. |
| 17 | Luigi's voice | Listen. |

## Not started

| # | What | Notes |
|---|---|---|
| 18 | On-screen frame timing for the Wii | Draft: `drafts/profile.cpp`, `-D MP_PROFILE`. Shows numbers in the pause menu. Needs `MpProfile` in `MpState`. |
| 19 | Memory watch per stage | Draft: `drafts/memwatch.cpp`. Logs free heap. A cIOS Wii has 2 MB less MEM2 than Dolphin. |
| 20 | Auto split mode: drop to 30 fps after missed frames | Sketch in `docs/research/wii.md` section 6.4. |
| 21 | Luigi's camera in 2D sections | Game camera views the plane head-on. Luigi's chase camera does not. Notes in `docs/research/areas.md`. |
| 22 | The other player celebrates the star too | Idea in `docs/research/story.md`. |
| 23 | Let Luigi use Bomb Boos | Now only Mario can. Fuller fix described in `docs/research/bosses.md`. |

## Real Wii checks (user)

1. Boots from USB Loader GX. Both remotes.
2. 60 fps split in heavy galaxies: Gusty Garden, Toy Time, Melty Molten, Bowser's Star Reactor. Slow? Use 30 fps, report the galaxy.
3. Mario's half at 60 fps: any model jumping for one frame.
4. Luigi takes each power-up: Bee, Boo, Spring, Ice, Rainbow. Bee: fly until the meter is empty.
5. Luigi alone on a launch star, a sling star, a pipe, a pole, a swing, a vine. Mario's picture must not move.
6. Luigi takes a Power Star. Luigi talks to a Toad (A on Wii Remote 2).
7. Star bits with the pointer in Mario's half and in Luigi's half.
8. A dive in a deep sea (Kingfin's galaxy, Sea Slide): both halves show the scene.
9. 1 to 2 hours across many galaxies. Freeze on a stage load means out of memory.
10. 4:3 and 16:9, 480p.

## Limits to watch

- Code room: 54.7 KB of 64 KB in release. One debug test per build fits (about 61 KB with the largest). All debug options at once does not.
- `MpState`: 4 KB room.
