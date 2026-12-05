# Work in progress

Open work, most important first. Full checklist: [PLAN.md](../PLAN.md).

## Broken or half done

| # | What | Where | Notes |
|---|---|---|---|
| 1 | Luigi's half has no underwater tint | `src/splitfx.cpp` (water filter) | Merged, runs clean, filter does not show. Test: `-D MP_DEBUG_STAGE=HeavenlyBeachGalaxy -D MP_DEBUG_AREAS=7`. Right half stays grey. |
| 2 | Blue band at the split line, 60 fps | `src/split.cpp` | Ripples sample the screen copy across the split line. Few pixels on the intro lake, about 20 on ice. Fix idea: copy each half on its own, or reorder the two passes. |
| 3 | "Welcome to the Galaxy!" banner spans both halves | draft: `drafts/banner.cpp` | Same for comet timer, purple coin counter, bomb timer. |
| 4 | Pointer in Luigi's half aims through Mario's camera | `src/screenpos.cpp` | By design so far. Wii Remote 1 belongs to Mario. |

## Written, not tested

| # | What | How to test |
|---|---|---|
| 5 | Flip panels under Luigi | `-D MP_DEBUG_AREAS=4`. Test drops Luigi beside the panel: fix `dropOnto` in `src/debug_areas.cpp` first. |
| 6 | Bullet Bill, Torpedo Ted homing on Luigi | All launchers sit behind switches. Needs a spot with the switch on. |
| 7 | Bosses past Bowser 1, Dino Piranha, Kingfin | Warp spots in `docs/research/bosses.md`. Tarantox and Bugaboom first: enemy logic there may steer player 1. |
| 8 | Bee flight meter for Luigi | `MP_DEBUG_POWERUP` in `HoneyBeeKingdomGalaxy`, then make Luigi fly. |
| 9 | Two players in one hazard take turns | No scripted test puts both in one hazard. |
| 10 | SearchBeamer, LavaProminenceTriple, BeamGoRoundBeam, moving crystal cages, Tarantox sensors | `MP_DEBUG_HAZARD` with `MP_DEBUG_HAZARD_ONLY=kind`. |
| 11 | Indirect particles per half (Bowser's fire haze, lava steam) | No such particle was in view in any run. |
| 12 | Skipped fly-in (A on a visited galaxy) | Needs a save. Test runs have none. |
| 13 | Wii Remote 2 connect and disconnect in play | Harness cannot unplug a remote. |
| 14 | Luigi's voice | Listen. |

## Not started

| # | What | Notes |
|---|---|---|
| 15 | On-screen frame timing for the Wii | Draft: `drafts/profile.cpp`, `-D MP_PROFILE`. Shows numbers in the pause menu. Needs `MpProfile` in `MpState`. |
| 16 | Memory watch per stage | Draft: `drafts/memwatch.cpp`. Logs free heap. A cIOS Wii has 2 MB less MEM2 than Dolphin. |
| 17 | Auto split mode: drop to 30 fps after missed frames | Sketch in `docs/research/wii.md` section 6.4. |
| 18 | Luigi's camera in 2D sections | Game camera views the plane head-on. Luigi's chase camera does not. Notes in `docs/research/areas.md`. |
| 19 | Luigi celebrates the star with Mario | Idea in `docs/research/story.md`. |
| 20 | Let Luigi use Bomb Boos | Now only Mario can. Fuller fix described in `docs/research/bosses.md`. |

## Real Wii checks (user)

1. Boots from USB Loader GX. Both remotes.
2. 60 fps split in heavy galaxies: Gusty Garden, Toy Time, Melty Molten, Bowser's Star Reactor. Slow? Use 30 fps, report the galaxy.
3. Mario's half at 60 fps: any model jumping for one frame.
4. Luigi takes each power-up: Bee, Boo, Spring, Ice, Rainbow.
5. Star bits and pull stars with the pointer in Mario's half.
6. 1 to 2 hours across many galaxies. Freeze on a stage load means out of memory.
7. 4:3 and 16:9, 480p.

## Limits to watch

- Code room: 48 KB of 64 KB in release. One debug test per build fits (59 KB). All debug options at once does not.
- `MpState`: 4 KB room.
