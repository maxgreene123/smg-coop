# Work in progress

Open work, most important first. Status and next steps: [PLAN.md](../PLAN.md). What is done: [features.md](features.md). Full checklist by game system: [checklist.md](checklist.md). The co-op gaps review, one row per gap: [gaps.md](gaps.md). Debug options named below: [testing.md](testing.md).

Numbers stay with their item. A finished item leaves this file (its evidence goes to `features.md` and `checklist.md`); a new item takes the next free number.

## Broken or half done

| # | What | Where | Notes |
|---|---|---|---|
| 57 | **A black screen on the real Wii that comes and goes.** First run (2026-12-09, image of commit 7b482e9 with `MP_PROFILE`): a new file went black after the opening, and black again after picking that file on later starts that day. **On 2026-12-10 the same image and the same file worked**: the Star Festival loaded, Luigi appeared, the screen was split, Wii Remote 2 on from the start. So the mod and its split screen run on a Wii, and the fault is not tied to the file or the stage | Unknown | Not reproduced in Dolphin: the real new-game path (`m-newgame`, new), strict emulation, Wii-like dirty memory and stack, Wii Remote 2 without Nunchuk all run clean. The Wii has to say where: the crash screen, the hang detector and the safer starts of [wii-first-session.md](wii-first-session.md), "If it crashes or hangs". **A second crash that day, with the old image: at the end of Rosalina's Luma hand-over in the Gateway Galaxy.** That cutscene, scripted (`MP_DEBUG_GATEWAY`: opening, tower, hand-over, spin explanation, player 2 rejoining), runs clean in Dolphin too. Both crashes came at a cutscene's end, when player 2 rejoins and the screen splits again. Also clean: Wii Remote 2 switched on at six different moments of the opening (`MP_DEBUG_PAD2_FROM`). Read for unsafe access while a stage loads or is torn down on its background thread (the per-frame code in `frame.cpp`, `hud.cpp`, `lives.cpp`, `split.cpp`, `screenpos.cpp`): nothing found that must fail. Next: the user plays with the `-D MP_PROFILE -D MP_DIAG` image (built 2026-12-10); when the black screen comes back, the crash screen or the hang detector says where. What was different on the day it failed (loader settings, Nunchuk on Wii Remote 2, how the Wii was started) is not known yet |
| 59 | "Mario's camera rotates weird and does not auto orient" while running about in the Gateway Galaxy (the user, on the Wii, 2026-12-10) | Unknown | Not reproduced: with the same stick script Mario's camera is the game's own to the unit, at 60 fps, 30 fps and split Off (`MP_DEBUG_FOLLOW` against `MP_DEBUG_NO_PLAYER2`; Luigi standing). What the user saw for certain, and what is fixed, is Luigi's camera moving with Mario's (features). Ask again once that fix is on the Wii: Mario's half alone, what the camera does and when (both players moving? Luigi near?) |
| 58 | The mod shares the original game's save data (found 2026-12-10): `wit` changes the disc ID to RMGEMP, but ticket and TMD keep the title ID RMGE, and saves go by title ID. `README.md` said the save was separate | `scripts/build.py` (`wbfs`) | Decide with the user: leave it (and say so), or give the image its own title ID (`wit` can change ticket and TMD; the image is then fake-signed, which a USB loader with cIOS accepts, to be tried on the Wii) |
| 44 | Daredevil comets: a hit costs a life and a respawn at the partner | `src/respawn.cpp` | Left as it is (gap 15). A stricter rule (a hit on either player is the game's miss) was tried on 2026-12-08 and dropped: the game's miss only runs from player 1's death, and killing player 1 along with player 2 left the stage stuck (no restart). Needs the game's miss request found and called for player 2's death. |
| 45 | GAME OVER's save window | `src/input.cpp` | After both players are out of lives the game's "Save your progress and quit?" window shows. The scripted pointer never got its button "pointed" with either remote (`u-menus1`), so nothing past it is tested. Play it once. |

## Test code

| # | What | Where | Notes |
|---|---|---|---|
| 12 | Area test 5 (invisible wall) in Melty Molten | `src/debug/debug_areas.cpp` | Not rerun. Area test 6 passes there and in `KoopaBattleVs1Galaxy`. |
| 49 | Sign test and Observatory Hungry Luma test find nothing to do | `src/debug/debug_talk.cpp`, `src/debug/debug_starbits.cpp` | `p-sign`: no talk started at the sign (its talk type differs). `u-feedastro`: the Observatory's Luma is not there without a save (`dead 1`, `near 0`). |
| 50 | Capsule planet test for player 1 | `src/debug/debug_binds.cpp` | The spot is below player 1's picture: no bind. Player 2's run passes. |

## Written, not tested

| # | What | How to test |
|---|---|---|
| 13 | Player 2 throws a Bomb Boo at Bouldergeist (`bosses.cpp`) | The scripted throw (`boo-p2` in the boss queue) did no damage: Bouldergeist stayed at `body hp 3`. Play it, or improve the script. |
| 14 | Bomb timer once per half (`banner.cpp`) | A bomb minigame (Battlerock or Dreadnought garbage room). |
| 17 | Bosses: later phases and defeats. Driven to the defeat by scripted attacks, with the star taken and the other player celebrating (2026-12-08, `build/agent-results/bossq/fight/`): Dino Piranha (each player attacking), Kamella, Kingfin, Major Burrows, Baron Brrr. Not finished by their scripts within five minutes of game time: King Kaliente, Bowser 1, 2 and 3, Bugaboom, Megaleg, Bowser Jr.'s airship, Topmaniac, Fiery Dino Piranha, the Undergrunt Gunner, Tarantox, Bouldergeist (the Bomb Boo throw did no damage in the script). All 18 runs: 0 error lines | `sh build/fight.sh ...` with the lines of `build/agent-results/bossq/queue.txt` (copy `fight.sh` into `build/`). A run longer than 17840 frames (five minutes of game time) is spoiled: the emulated Wii Remote 2 goes to sleep when idle that long (scripted input does not count), and the mod parks player 2 as for a remote that drops out. That was the "player 2 parked with no cutscene" the boss work had flagged: the harness, not the mod. To script longer fights the harness has to keep the remotes awake. |
| 20 | Luigi's talks that trigger events: Rosalina, the galaxy map Luma, a race's start, a Hungry Luma's talk. Windows from Wii Remote 2's A: letters, the storybook, the Hungry Luma's info window. (A shop Luma's yes/no is tested.) | Spots in `build/agent-results/status-2026-12-07/menus.md`; most need story state. |
| 21 | Grand Star taken by Luigi or Mario | No scripted Bowser fight reached its Grand Star (row 17). After a Bowser or Bowser Jr. fight. |
| 23 | BeamGoRoundBeam (the test's spot was moved, not rerun), Tarantox's sensors | `-D MP_DEBUG_HAZARD -D MP_DEBUG_HAZARD_ONLY=5` in CannonFleetGalaxy. |
| 24 | Indirect particles per half (Bowser's fire haze, lava steam) | No such particle was in view in any run. |
| 26 | Wii Remote 2 connect and disconnect in play | Harness cannot unplug a remote. |
| 28 | Auto split mode on a real Wii (the default) | Dolphin never misses a frame. |
| 29 | 2D sections: Melty Molten 3 (the test's spot was deadly), gravity-flip rooms, the dark-room 2D parts. Done: Bowser's Star Reactor, Dusty Dune, Dreadnought (Luigi alone, head-on) | `-D MP_DEBUG_AREAS=8` with `_FIND=0 _RANGE=3000` at the room. |
| 36 | Coconuts and springs for Luigi. The swimming screen box at 60 and 30 fps with both players in water | `MP_DEBUG_BINDS` with their vtables; frames in Beach Bowl. |
| 37 | Star Ball course and manta ray race played to their goals (only the ride's end message is tested) | Needs tilt input the scripts do not give. |
| 38 | Races: the judge follows the player further along (`respawn.cpp`, never run); a lost race's retry | A race starts from a talk with a yes/no: `MP_DEBUG_TALK_CHOOSE=1` at the penguin coach (OceanRingGalaxy scenario 2, (-10300 1550 8800)). |
| 39 | Fireball hit rumble felt; power-up music heard | Real Wii. The log says Wii Remote 2 rumbles. |
| 40 | Signs and compose talks in the second prompt slot | Two signs in EggStarGalaxy (spots in the menus status file). |
| 41 | Star bits: pointing exactly at the split line, player 2's spin pulling bits, reach beyond 15000 units | `MP_DEBUG_STARBITS` variants. |
| 51 | Bee flower and leaking pipe ask the form of the player on them (`powerups.cpp`) | Bee Luigi on a flower with Mario not a Bee; Ice Luigi at a leaking pipe. |
| 52 | Scenario select and galaxy map with Wii Remote 2's pointer (`input.cpp`) | Need a save. Sling pods with a Toad on them. The cannon's "2P" guidance in a half (frames of run `guide` not looked at). |
| 53 | Luigi's camera fix beside walls, judged by eye | Play in a tight place (a corridor, Baron Brrr's arena). The function test and the camera rows pass. |
| 55 | Luigi's camera in camera areas that fix the direction (`split.cpp`, 2026-12-09): walking into an area (the test turns the camera away instead), the first-person view inside one (the area is skipped there), a swimming Luigi (the lookup takes the areas for walking, not those for swimming), and its cost per frame on a Wii (one pass over the stage's camera areas each frame). Not handled, so Luigi's camera stays free there: cameras at a fixed eye point (`CAM_TYPE_EYEPOS_FIX`, 125 areas; the heading would be from that point to Luigi, an estimated 60 to 100 bytes more), towers (165 areas), fixed points (21), cameras set by the ground's camera code, the two areas where Mario may turn a fixed camera | Play stages with such areas (`python -I scripts/camareas.py` lists them). Frame times: `MP_PROFILE`. |
| 56 | The talk balloon's beak in Luigi's talks stays on for a speaker just left of Luigi's view (the game tests from the screen's left edge; `splitfx.cpp` only moves the right edge of the test) | Cosmetic. Look at it in a talk with the speaker off Luigi's half to the left. |

## Not started

Nothing.

## Real Wii checks (user)

The first session, in order, with the build and what to write down: [wii-first-session.md](wii-first-session.md). In short:

1. Boots from USB Loader GX (video "Disc default", video patch off, Ocarina off, IOS 249). Both remotes.
2. Frame times with `python scripts/build.py wbfs -D MP_PROFILE`: pause and read the 2P and 1P lines (cpu, draw, gpu in milliseconds; slow = frames that took too long) in Gusty Garden 1 and 3, Honeyhive, Gold Leaf, Toy Time 5, Beach Bowl, Bowser's Galaxy Reactor, at 60 fps, Auto (the default) and 30 fps.
3. Bloom areas (Star Festival, Beach Bowl under water): 60 fps held? At 30 fps the half not drawn must not creep or blur.
4. Mario's half at 60 fps: any model jumping for one frame. Luigi's half: refraction, the underwater filter and his see-through box near the water surface show his own picture.
5. Loopdeeloop, Bowser's Galaxy Reactor, Good Egg 1 to 5 load (the tightest memory).
6. Luigi takes each power-up: Bee, Boo, Spring, Ice, Rainbow. Bee: fly until the meter is empty.
7. HOME menu over the split: opens, closes, the picture comes back clean; Reset from it.
8. 4:3 and 16:9, 480p.
9. Wii Remote 2 sleeps and wakes: Luigi parks and rejoins.
10. 1 to 2 hours across many galaxies. Freeze on a stage load means out of memory.
11. Luigi alone on a launch star, a sling star, a pipe, a pole, a swing, a vine, a warp pad. Mario's picture must not move.
12. Luigi in a cannon: his half shows the aim view; he aims with Wii Remote 2 and fires with A.
13. Luigi takes a Power Star: both celebrate. Luigi talks to a Toad (A on Wii Remote 2); two players at two characters each get a prompt.
14. Star bits with each pointer in its own half: shooting and collecting.
15. Pull stars: Luigi points Wii Remote 2 at a pull star in his half and holds A. Mario on a pull star: Luigi stays. Both at once.
16. A dive in a deep sea (Kingfin's galaxy, Sea Slide): both halves show the scene; the sea's glow in the half of the player under water.
17. Rippling water or ice at the split line, 60 and 30 fps: no band in either half.
18. A speed-run comet and a purple coin comet: timer and counters in each half. A comet that runs out of time: one miss, then a retry.
19. Pause with Wii Remote 2's +.
20. Ghostly Galaxy 3: Luigi spins a Bomb Boo and swings it (lower priority: catching and holding one passed in Dolphin).

## Limits to watch

- Code room, release: 60.4 KB of 64 KB (0xEBC0; the build prints the exact size; 62.8 KB with `MP_PROFILE` and `MP_DIAG`, 0xF520: 1.2 KB left there). It was 59.8 KB (0xE9A0) before the camera and talk fixes of 2026-12-10; 61.8 KB with `MP_PROFILE` then (0xF160). It was 59.2 KB (0xE740) before the talk balloon's beak (256 bytes) and Luigi's camera in camera areas (352 bytes) on 2026-12-09. It was 60.3 KB before the release's log lines went behind `mpLog` (2026-12-08). Where the next kilobytes could come from, and why they are not easy: "Looked at and left" in `history.md`.
- How the code grew: 42.6 KB after the size work of 2026-12-06 morning; the merges of the evening (talk prompts, cannons, glow, star bits and feeding, rides, the audit's fixes, the nine gaps) added the rest. Debug builds have their own, larger room (80 KB: `MP_DEBUG_STATE_ADDR` in `include/mp.hpp`), so a scripted test does not have to fit under the release limit.
- `MpState`: 4 KB room.
- Memory per stage (Dolphin = Wii, measured by the audit): player 2 costs about 1 MB of MEM1 scene heap and 41-158 KB of MEM2. Least free: MEM1 in Loopdeeloop 1 (732 KB), Bowser's Galaxy Reactor (846 KB); MEM2 in Good Egg 1, 4, 5 and 6 (687 KB; 728 KB without the mod); file cache in Gusty Garden 1 (790 KB). Free memory does not shrink during play. The second "A" prompt costs 4.3 KB of heap in stages with characters.
- Bloom at 60 fps split costs about 2-5 ms of GPU time a frame on a Wii (the audit's estimate): bloom stages will likely drop to 30 fps under Auto. If `MP_PROFILE` shows that, skip bloom while both halves are drawn each frame, or make `MP_DEBUG_GLOW_OFF` a setting.
- The Star Bunny's balloon call in Gusty Garden (CosmosGardenGalaxy) logged `player 2 talks` when player 2 landed near it. Short talks no longer count as talks since the two-prompt work, so it should be gone; not checked in a run.
- By design: a respawn puts the player at the partner even when the partner is far outside a boss arena.
