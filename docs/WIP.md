# Work in progress

Open work, most important first. Status and next steps: [PLAN.md](../PLAN.md). What is done: [features.md](features.md). Checklist by game system: [checklist.md](checklist.md). Debug options named below: [testing.md](testing.md).

Numbers stay with their item. A finished item leaves this file (its evidence goes to `features.md` and `checklist.md`); a new item takes the next free number.

## Broken or half done

| # | What | Where | Notes |
|---|---|---|---|
| 57 | **A black screen or crash on the real Wii that comes and goes.** Image of commit 7b482e9 with `MP_PROFILE`. 2026-12-09: a new file went black after the opening, and black again after picking that file on later starts that day. 2026-12-10: the same image and file worked (Star Festival, Luigi, split screen, Wii Remote 2 on from the start), so the fault is not tied to the file or the stage. The same day, a second crash: at the end of Rosalina's Luma hand-over in the Gateway Galaxy. Both crashes came at a cutscene's end, as player 2 rejoins and the screen splits again | Unknown | Clean in Dolphin: the real new-game path (`m-newgame`), strict emulation, Wii-like dirty memory and stack (`MP_DEBUG_DIRTY`), Wii Remote 2 without Nunchuk, Wii Remote 2 switched on at six moments of the opening (`MP_DEBUG_PAD2_FROM`), the Gateway story to the hand-over (`MP_DEBUG_GATEWAY`, `p-gateway`). Read for unsafe access while a stage loads or is torn down on its background thread (per-frame code in `frame.cpp`, `hud.cpp`, `lives.cpp`, `split.cpp`, `screenpos.cpp`): nothing found that must fail. 2026-12-11, also clean: the whole round on Dolphin's interpreter core with the MMU on and dirty memory (a Wii faults on a float access at an address that is no multiple of 4; the JIT does not; all 98 tests of that day pass, 0 error lines but the hang test's own); the two crash moments (`m-newgame`, `p-gateway`) with Auto falling back at once (`MP_DEBUG_SLOW`) and with the emulated CPU at 40% and 25% of its speed; random play in all 44 galaxies, several times (with visits to random objects, the rule checks, Wii Remote 2 dropping out), through a new game's opening and the Gateway's story, and in tours from galaxy to galaxy. An independent read of the release code found no certain cause; the two Wii-only defects it did find are fixed (Wii Remote callbacks through the remote swap; a null player 1 in a start without player 2). Random play with Wii Remote 2 dropping out found a third, also fixed: a null write when a talk Luigi started ended without him (he was parked in its middle, Mario closed it); Dolphin plays on after such a write, a Wii crashes (`m-talk-drop`). It is a candidate only if a talk of Luigi's was running when the Wii crashed, which the reports do not say. Next: the user plays an image built with `-D MP_PROFILE -D MP_DIAG`; when the fault comes back, the crash screen or the hang detector says where ([wii-first-session.md](wii-first-session.md), "If it crashes or hangs"). Not known yet: what differed on the day it failed (loader settings, Nunchuk on Wii Remote 2, how the Wii was started) |
| 59 | "Mario's camera rotates weird and does not auto orient" while running about in the Gateway Galaxy (the user, on the Wii, 2026-12-10) | Unknown | One cause found and fixed (2026-12-11): Luigi re-appearing after every cutscene pushed Mario 15 units, and the game's camera, at rest until then, started to follow. With that gone Mario's place and camera equal the unmodified game's to the unit over a whole run, also with Luigi running, jumping and turning his own camera (`y-follow0`, `y-follow`, `y-follow2`). Luigi's camera moving with Mario's was fixed the day before. Ask the user again once both fixes are on the Wii: Mario's half alone, what the camera does and when. What Dolphin cannot show: a real pointer, a real second player |
| 58 | The mod shares the original game's save data: `wit` changes the disc ID to RMGEMP, but ticket and TMD keep the title ID RMGE, and saves go by title ID | `scripts/build.py` (`wbfs`) | Decide with the user: leave it (and say so), or give the image its own title ID (`wit` can change ticket and TMD; the image is then fake-signed, which a USB loader with cIOS accepts; to be tried on the Wii) |
| 45 | GAME OVER's save window | `src/input.cpp` | After both players are out of lives the game's "Save your progress and quit?" window shows. The scripted pointer never got its button "pointed" with either remote (`u-menus1`), so nothing past it is tested. Play it once |
| 60 | Star bits and Hungry Lumas, small leftovers: no depth check for Wii Remote 2's pointer on a Hungry Luma; the Luma's meter and "Point at the screen" guidance stay full-screen layouts; the Luma's rumble goes to Wii Remote 1. (A loose star bit player 2 touches rumbles Wii Remote 2: the touch runs in player 2's scope, where remote 0 is theirs) | `src/starbits.cpp` | Minor. Not run |
| 61 | After the pause menu closed, player 1's life meter and the counters did not come back for idle players, while player 2's meter did. Maybe the game's own "show when standing" rule | `src/hud.cpp`, `src/banner.cpp` | Seen once in a gaps run (sandbox removed); not looked at again, and the counters have moved since |

## Test code

| # | What | Where | Notes |
|---|---|---|---|
| 12 | Area test 5 (invisible wall) in Melty Molten | `src/debug/debug_areas.cpp` | Not rerun. Area test 6 passes there and in `KoopaBattleVs1Galaxy` |
| 49 | Sign test and Observatory Hungry Luma test find nothing to do | `src/debug/debug_talk.cpp`, `src/debug/debug_starbits.cpp` | `p-sign`: no talk started at the sign (its talk type differs). `u-feedastro`: the Observatory's Luma is not there without a save (`dead 1`, `near 0`) |
| 50 | Capsule planet test for player 1 | `src/debug/debug_binds.cpp` | The spot is below player 1's picture: no bind. Player 2's run passes |

## Written, not tested

| # | What | How to test |
|---|---|---|
| 13 | Player 2 throws a Bomb Boo at Bouldergeist (`bosses.cpp`) | The scripted throw (`boo-p2` in the boss queue) did no damage: Bouldergeist stayed at `body hp 3`. Play it, or improve the script |
| 14 | Bomb timer once per half (`banner.cpp`) | A bomb minigame (Battlerock or Dreadnought garbage room) |
| 17 | Bosses: later phases and defeats. Scripted attacks (2026-12-08, `build/agent-results/bossq/fight/`) take Dino Piranha (each player attacking), Kamella, Kingfin, Major Burrows and Baron Brrr to the defeat, the star taken and the other player celebrating. Not finished by their scripts within five minutes of game time: King Kaliente, Bowser 1, 2 and 3, Bugaboom, Megaleg, Bowser Jr.'s airship, Topmaniac, Fiery Dino Piranha, the Undergrunt Gunner, Tarantox, Bouldergeist. All 18 runs: 0 error lines | `sh build/fight.sh ...` with the lines of `build/agent-results/bossq/queue.txt` (copy `fight.sh` into `build/`). Since 2026-12-11 debug builds keep the Wii Remotes awake (a run longer than five minutes of game time used to lose both: the remotes' idle timers do not see scripted input), so the unfinished fights can be scripted to their ends now |
| 20 | Luigi's talks that trigger events: Rosalina, the galaxy map Luma, a race's start, a Hungry Luma's talk. Windows from Wii Remote 2's A: letters, the storybook, the Hungry Luma's info window, result screens. (A shop Luma's yes/no is tested) | Spots in `build/agent-results/status-2026-12-07/menus.md`; most need story state |
| 21 | Grand Star taken by Luigi or Mario | No scripted Bowser fight reached its Grand Star (row 17). After a Bowser or Bowser Jr. fight |
| 23 | BeamGoRoundBeam (the test's spot was moved, not rerun), Tarantox's sensors | `-D MP_DEBUG_HAZARD -D MP_DEBUG_HAZARD_ONLY=5` in CannonFleetGalaxy |
| 24 | Indirect particles per half (Bowser's fire haze, lava steam) | No such particle was in view in any run |
| 26 | Wii Remote 2 connect and disconnect in play | A real remote. In Dolphin the random-play test drops Wii Remote 2 out at random moments, for 2 frames to 4 seconds (`mpPadConnected` answers no): Luigi parks and comes back wherever he is; in the middle of his talk too (`m-talk-drop`). The game's own connect and extension callbacks, kept off the remote swap since 2026-12-11, only a Wii runs |
| 28 | Auto split mode on a real Wii (the default) | Dolphin never misses a frame |
| 29 | 2D sections: Melty Molten 3 (the test's spot was deadly), gravity-flip rooms, the dark-room 2D parts. Done: Bowser's Star Reactor, Dusty Dune, Dreadnought (Luigi alone, head-on) | `-D MP_DEBUG_AREAS=8` with `_FIND=0 _RANGE=3000` at the room |
| 36 | Coconuts and springs for Luigi. The swimming screen box at 60 and 30 fps with both players in water | `MP_DEBUG_BINDS` with their vtables; frames in Beach Bowl |
| 37 | Star Ball course and manta ray race played to their goals (only the ride's end message is tested) | Needs tilt input the scripts do not give |
| 38 | Races: the judge follows the player further along (`respawn.cpp`, never run to a finish); a lost race's retry. Done (2026-12-11): Luigi starts the penguin race with his yes, the race's cutscene runs, both play on | A race starts from a talk with a yes/no: `-D MP_DEBUG_SCENARIO=2 -D MP_DEBUG_TALK -D MP_DEBUG_TALK_AT_X=-10300.0f -D MP_DEBUG_TALK_AT_Y=1550.0f -D MP_DEBUG_TALK_AT_Z=8800.0f -D MP_DEBUG_TALK_CHOOSE=1 -D MP_DEBUG_TALK_END=3200` in OceanRingGalaxy. To do: swim it to the goal with either player |
| 39 | Fireball hit rumble felt; power-up music heard | Real Wii. The log says Wii Remote 2 rumbles |
| 40 | Signs and compose talks in the second prompt slot | Two signs in EggStarGalaxy (spots in the menus status file) |
| 41 | Star bits: pointing exactly at the split line, player 2's spin pulling bits, reach beyond 15000 units | `MP_DEBUG_STARBITS` variants |
| 51 | Bee flower and leaking pipe ask the form of the player on them (`powerups.cpp`) | Bee Luigi on a flower with Mario not a Bee; Ice Luigi at a leaking pipe |
| 52 | Scenario select and galaxy map with Wii Remote 2's pointer (`input.cpp`). Sling pods with a Toad on them. The cannon's "2P" guidance in a half | Need a save. The guidance: frames of run `guide`, not looked at |
| 53 | Luigi's camera clear of walls, judged by eye | Play in a tight place (a corridor, Baron Brrr's arena). The function test and the camera rows pass |
| 55 | Luigi's camera in camera areas (`split.cpp`): walking into an area (the tests put Luigi there or turn the camera away), the first-person view inside one (the area is skipped there), a swimming Luigi (the lookup takes the areas for walking, not those for swimming), and its cost per frame on a Wii (one pass over the stage's camera areas each frame). Handled: fixed directions (`CAM_TYPE_XZ_PARA`, 970 areas) and fixed eye points (`CAM_TYPE_EYEPOS_FIX`, 125). Not handled, so Luigi's camera stays free there: towers (165 areas), fixed points of other kinds (21), cameras set by the ground's camera code, the two areas where Mario may turn a fixed camera | Play stages with such areas (`python -I scripts/camareas.py` lists them). Frame times: `MP_PROFILE` |
| 56 | The talk balloon's beak in Luigi's talks stays on for a speaker just left of Luigi's view (the game tests from the screen's left edge; `splitfx.cpp` only moves the right edge of the test) | Cosmetic. Look at it in a talk with the speaker off Luigi's half to the left |

## Not started

| # | What | Notes |
|---|---|---|
| 62 | Nunchuk 2 unplugged or missing: Luigi sits out until it is plugged in (`mpPadConnected`, 2026-12-11), with no message on screen (`GameSystemErrorWatcher` checks channel 0 only) | A real Wii Remote: unplug Nunchuk 2 in play, plug it back. In Dolphin only the drop-out of the whole remote is tested (random play) |
| 63 | Wii Remote 2's speaker sounds | Not looked at |

## Left as they are (decided)

- Luigi has no voice of his own, by the owner's decision (2026-12-06, repeated 2026-12-08); his talks show their dialogue boxes. A second voice does not fit the audio memory (ARAM) in most stages: the stage hangs while loading. Closed: do not reopen.
- Single player with the mod is not the original byte for byte: player 2 and both characters' power-up archives are always loaded. The real-Wii audit found room in every stage ([wii-audit.md](wii-audit.md), section 1.4).
- Bloom in player 2's half is the effect of the bloom area player 1 is in, except the sea's underwater bloom: player 2's own area was cut for code size ([design/glow.md](design/glow.md)).
- A Hungry Luma enters feeding mode only near player 1 or in its guidance area: the game's rule.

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

- Code room, release: 60.8 KB of 64 KB (0xED60; the build prints the exact size). With `MP_PROFILE` and `MP_DIAG`: 63.2 KB (0xF6C0), 0.8 KB left there. Where the next kilobytes could come from, and why they are not easy: "Looked at and left" in `history.md`.
- How the code grew: 42.6 KB after the size work of 2026-12-06 morning; the merges of the evening (talk prompts, cannons, glow, star bits and feeding, rides, the audit's fixes, the nine gaps) added the rest. Debug builds have their own, larger room (80 KB: `MP_DEBUG_STATE_ADDR` in `include/mp.hpp`), so a scripted test does not have to fit under the release limit.
- `MpState`: 4 KB room.
- Memory per stage (Dolphin = Wii, measured by the audit): player 2 costs about 1 MB of MEM1 scene heap and 41-158 KB of MEM2. Least free: MEM1 in Loopdeeloop 1 (732 KB), Bowser's Galaxy Reactor (846 KB); MEM2 in Good Egg 1, 4, 5 and 6 (687 KB; 728 KB without the mod); file cache in Gusty Garden 1 (790 KB). Free memory does not shrink during play. The second "A" prompt costs 4.3 KB of heap in stages with characters.
- Bloom at 60 fps split costs about 2-5 ms of GPU time a frame on a Wii (the audit's estimate): bloom stages will likely drop to 30 fps under Auto. If `MP_PROFILE` shows that, skip bloom while both halves are drawn each frame, or make `MP_DEBUG_GLOW_OFF` a setting.
- The Star Bunny's balloon call in Gusty Garden (CosmosGardenGalaxy) logged `player 2 talks` when player 2 landed near it. Short talks no longer count as talks since the two-prompt work, so it should be gone; not checked in a run.
- By design: a respawn puts the player at the partner even when the partner is far outside a boss arena.
