# Super Mario Galaxy (USA) 2-player co-op: plan

Local co-op for real Wii hardware (USB Loader GX) and Dolphin. Player 1 (Wii Remote 1) is the game's own Mario. Player 2 (Wii Remote 2 + Nunchuk) is a second MarioActor playing Luigi. No PC or online parts.

This file says where we are and what is next. The main session owns it. Everything else has its own file: the table at the end.

## Paused on 2026-12-07 (read this first)

The user asked for every WIP row under "Broken or half done" and every checklist row with a half mark or no mark, then asked to stop and finish later. All testing is stopped. State:

### Done in the main folder (committed with this note)
- **Sling pods for player 2** (`src/slingpods.cpp`, new; 11 `kmCall`s in `SpaceCocoon`): a pod Luigi sits in listens to Wii Remote 2's pointer through his half. Before, he pressed A while Wii Remote 1 had to aim. Tested: `-D MP_DEBUG_STAGE=CocoonExGalaxy -D MP_DEBUG_PODS` (and `-D MP_DEBUG_PODS_WHO=1` for the control), until `test done: pods`: the pod goes BindWait `0x806a1a70`, BindAim `0x806a1a74` (dragged 45 to 392 from rest), BindAttack `0x806a1a78`, the player is shot off; the other player and camera 1 do not move. Logs `build/test/fix/k-pods2.txt`, `k-pods1.txt`. No A/B run without the fix.
- **Luigi's camera and walls** (`src/split.cpp`, `keepNearPlaneClear`): the camera only kept its own point out of walls (one line from Luigi to the camera, stopping 40 units before a hit, measured along the line). Where that line met a wall at a shallow angle, the edge of the picture was inside the wall. Now four short lines from the near plane's centre (right, left, up, down, 75 units) move the camera clear. Mario's camera does not have this problem: it is the game's own, with camera places set by hand per stage. Tested at the function only: `-D MP_DEBUG_CAMERA_WALL` in Baron Brrr's arena (recipe in `src/debug/debug_camera.cpp`): a made-up camera 10 units from a wall ends 64 units clear (`build/test/fix/k-wall-on.txt`). The regression passed with it. **Not done:** the turn test, the 2D room, Beach Bowl and Kingfin frames with the change (the run was stopped), and a look at the real camera in play.
- **Ride ends with player 2 riding along** (test option `MP_DEBUG_BINDS_ENDMSG` in `src/debug/debug_binds.cpp`): the manta ray's race reset (message 0xEF) puts Mario off and Luigi joins 48 frames later, split back (`build/test/fix/e-ray-end.txt`). The Star Ball's end message (0xB3) puts Mario off; Luigi joins after the tutorial Luma's talk that starts there (`e-ball-end.txt`). The real goal of each course is still unplayed.
- Release code with these: 0xD700 = 55.0 KB of 64 KB.

### Left to do in the main folder
1. Rerun on the camera change: `w-turn`, `w-plane`, `x-beach60`, `w-kingfin` from `build/test/fix/list-final.txt`, then look at Luigi's camera in a tight place.
2. Docs for the three items above (features, architecture, test-recipes, checklist, WIP row 37).
3. Fluffs (`Fluff`, vtable 0x805BA978, Gusty Garden scenario 2) and jump branches (`JumpBranch`, 0x805BAC78, Deep Dark) for Luigi: both read Wii Remote 1 by channel for A, the stick and the shake; untested. Sling pods with a Toad on them (the aim cutscene) are untested.
4. Finish and merge the seven sandboxes below, one at a time (three-way against commit ced4cf8: `sh build/test/fix/mergeagent.sh NAME ced4cf8 FILE...`; several touch `split.cpp`, `binds.cpp`, `respawn.cpp`, `aiming.cpp`, `debug.cpp`, `mp.hpp`). Each one's unfinished and untested parts are in its `STATUS.md`: finish them in the sandbox first (a new agent can be started on a sandbox with its `STATUS.md` as the brief), or merge the tested parts only. After each merge: `python -I scripts/check_hooks.py --all`, the regression, that area's rows. Code size: the sandboxes add about 4.6 KB together to the main folder's 55.0 KB: about 59.6 KB of 64 KB.
5. Full round (`sh build/test/fix/t.sh build/test/fix/list-final.txt`, then `sh build/test/fix/judge.sh`), docs, push, remove the sandboxes with `sh scripts/sandbox.sh remove NAME`.

### The seven agents (stopped; each sandbox `agents/NAME` has a `STATUS.md` with done, half done and not started, its hooks, fields and test commands; copies are in `docs/paused/NAME.md`. The sandboxes hold the agents' code: it is not in git, so do not remove them before merging)
| Sandbox | Done and tested | Written, not tested / not started | Release size |
|---|---|---|---|
| `agents/pointer2` | The "P2" star at the split line (WIP 5) is not a mod bug: the test Dolphin's Wii Remote 2 pointer sat at the screen centre whenever the mouse was over the window; `scripts/dolphin-test.sh` now hides it. Wii Remote 2's cursor becomes the hand on a pull star. Wii Remote 1 no longer spins player 2's beam (A/B tested) | **Real bug, not fixed:** player 2 can grab a pull star hidden behind the ground (on the first frame Wii Remote 2's pointer comes on screen its depth reads "far"). Capsule planets (likely fail for player 2 alone: `BlueStarCupsulePlanet::isPointable` reads player 1), 30 fps, dying on the beam (option written), star bit edge cases: not run | +0.1 KB |
| `agents/cannon2` | A missed shot ends with the player standing beside the partner (no second death). With split "Off" the screen splits while player 2 is in a cannon. Player 2's aim view has the game's 40 degree field of view (same pointer spot, same shot as player 1). Both players in two cannons at once. **Design change:** with split on, player 1's cannon no longer parks player 2 | The "2P" guidance in a half (frames not looked at), B to leave, an "Up" cannon, 30 fps: not run. The recipe value `_CANNON_Y=107` needs a new value (about 122-125) with the new field of view | +0.7 KB |
| `agents/forms` | The first transformation no longer zooms player 1's camera, and its window names the right character ("Bee Luigi"). A shell Luigi holds follows Luigi's water state. Red Star for Luigi (new option `MP_DEBUG_POWERUP_FLY`). Boo, Ice, Spring rows. Fire Luigi lights a torch; the fireball hit rumbles Wii Remote 2 (log) | Bee flower and leaking pipe checks written, not tested. One hook (the fireball's movement) is probably not needed: drop it. Coconuts, springs, the swimming screen box at 60 and 30 fps: not started | +1.0 KB |
| `agents/enemies` | Goomba and Li'l Cinder chase the nearer player; Luigi's stomp, spin, kick, ground pound and star bit on Goombas; Bullet Bill homes on each player. **Bugs fixed:** a Koopa shell Luigi touched flew to Mario; Karikari that bit Luigi clung to Mario and could not be shaken off; Luigi's ground pound beside a Poihana did nothing | Piranha plant partly, Boo and Chomps not reached. It changed six lines in `bosses.cpp` (Major Burrows) and one in `respawn.cpp` | +0.9 KB |
| `agents/bosses2` | Dino Piranha to the end with Luigi attacking (star taken, both celebrate). Debug code only, no release change | Bowser 1 and Bugaboom reached two of three hits; King Kaliente not reached; 13 other bosses, the Bomb Boo throw and Grand Stars written but never run. **Check first:** in one Bowser 1 run both players stopped moving for about 9000 frames and player 2 was parked with no cutscene | 0 |
| `agents/hazards` | Lava, cold water and quicksand hurt and kill only the player in them (both ways round); a black hole on Luigi alone; swimming: air and the underwater picture are per player; two players in one fire bar take turns; search beams and electric rails hit Luigi only. **Fix (release, one call in `respawn.cpp`):** a player who died in mid lava-hop no longer shoots up after the respawn | 2D sections: Dusty Dune passes, Dreadnought and Melty Molten 3 to rerun, gravity-flip rooms not run. LavaProminenceTriple touches Luigi but does no damage (cause unknown). Camera areas and the talk balloon's beak in Luigi's half: fix sketches only. Lens flares stay off while split (a flare per half is over budget). Haze particles per half: not started | 0 |
| `agents/menus` | Lives: player 1 at 0 lives uses one of player 2's; player 2 at 0 sits out; a 1-up brings him back, now with full health (fix in `lives.cpp`); both out: GAME OVER and the game's save window | Open: Wii Remote 2's A did not choose a button in that window (rerun the last test). Written, never run: Wii Remote 2's pointer and A in pointer menus (`input.cpp`), first-person view for player 2 (`split.cpp`), a daredevil comet hit is the game's miss for both, races won by either player (`respawn.cpp`), the pause test starting at 60 fps by itself. Not started: Observatory domes (locked without a save), prologue and ending runs, bomb timer | +1.9 KB |

No agent ran its closing reruns (regression and its own area's rows): they have to pass on each sandbox's sources before or right after its merge.

Left as they are by the user's decision or because only a real Wii can show them: Luigi's own voice (not wanted), the HOME menu closing, Wii Remote 2 connect and disconnect, Auto split on real hardware.

## Where we are (2026-12-06, after the fifth session)
- Merged and pushed: two "A" talk prompts; comet time-up and lost races retry; lives shared at the end; Luigi uses cannons himself, with his own aim view; camera reset on Nunchuk 2's C; bloom per half while split and the split line on ripples clean in both halves at 60 and 30 fps; star bits for player 2, feeding Hungry Lumas with Wii Remote 2 included; Star Ball and manta ray are player 1's (player 2 rides along); bubbles, warp pads, Rainbow Star and Life Mushroom for player 2; the real-Wii audit's fixes (Auto split by default, texture cache, SHA-1 check of the original DOL); nine co-op gaps (pause and windows from Wii Remote 2, counters in each half, player 2's first transformation in his half, no player 2 in the ending, the domes or the Library, Luigi saves, spin, talk names, rumble and music).
- Tested in the main folder after the merges, all 0 error lines: the regression, every rides recipe, star bits, feeding a Hungry Luma with either remote, pull stars, cannon, pointer, launch star, both talk tests, star-gets, Auto, the default mode, Beach Bowl at 60 fps, HOME menu, memory, gaps, first transformation, Bee flight, pause, HUD at 60 and 30 fps, comet timer, purple coins, Observatory, Luigi save, ending, prologue. Logs: `build/test/fix/`.
- The real-Wii audit found no blocker. The "2 MB less MEM2 on a Wii" alarm was wrong: Dolphin's memory is the Wii's, and every galaxy has room. Luigi's voice is not safe to add (audio memory). The user decided on 2026-12-06: no own voice for Luigi; the text boxes of his talks are enough (they show in his conversations, with the screen split).
- Last full round (65 scripted tests, `build/test/fix/list-final.txt`): all pass, 0 error lines; all 264 hooks pass `python -I scripts/check_hooks.py --all`. The debug sources are in `src/debug/`.
- Release code: 54.0 KB of 64 KB (0xD300; the build prints the size). Debug builds have 80 KB.
- Default split mode is Auto. Tests that need a 60 fps start pass `-D MP_DEBUG_SPLIT=2` (the pause test). The regression takes about 12 s (`UNTIL='test done' FRAMES=0 sh scripts/dolphin-test.sh run 100`). `t=0` is about dumped frame 175.
- `build/smg1` holds the last build, whatever it was: a debug build after a test run. The WBFS in `out/` was built on 2026-12-06 from commit 07fbb97 with `-D MP_PROFILE` (the build `docs/wii-first-session.md` uses; frame times in the pause menu; 56.0 KB of code). Rebuild it (`python scripts/build.py wbfs`, a release build) only when the user asks.
- Start with `CLAUDE.md`, then this file, then `docs/WIP.md`. Map of the docs: `docs/README.md`. What was found this session: "Session 5" in `docs/history.md`. The gaps review: `docs/gaps.md`.
- The user's Dolphin play profile is `play/dolphin-play`; their test session uses `play/testplay-disc` and `play/dolphin-testplay`. Hands off all three.

## Next steps (2026-12-06, evening)
| # | Task | Who |
|---|---|---|
| 2 | First real-Wii session: `docs/wii-first-session.md` (build `python scripts/build.py wbfs -D MP_PROFILE` when the user asks) | user |
| 4 | Smaller open items: first transformation's camera zoom, the shell's look, cannon limits, the "P2" cursor at the split line, first-person view for player 2 (`docs/WIP.md`) | main session |
| 5 | Untested in the harness: Red Star, Bomb Boo throw, bomb timer, Grand Star by Luigi, lost races, events in Luigi's talks, letters and storybook from Wii Remote 2, boss defeats, two players in one hazard | main session or user |
| 6 | Code room: 54.0 KB of 64 KB (release) | watch |

Each task in detail, with how to test it: `docs/WIP.md`.

## Agents
Rules, sandbox commands and merge steps: `CLAUDE.md`, "Parallel agents". How a sandbox is built: `docs/testing.md`. Past agents and what they merged: `docs/history.md` (session 4: docs, harness, tests-a, tests-b, bosses, pullstar, optimize; session 5: cannon, prompts, glow, rides, gaps, wii, pointer, voice, gapfix).

Started on 2026-12-07 and stopped the same day at the user's request: see "Paused on 2026-12-07" at the top (the user asked for every WIP row under "Broken or half done" and every checklist row with a half mark or no mark; all sandboxes made from commit ced4cf8):

| Agent (sandbox) | Task | Status |
|---|---|---|
| `agents/pointer2` | "P2" cursor at the split line (WIP 5), pull star limits and untested cases (WIP 9, 16), star bit edge cases (WIP 41) | stopped: `docs/paused/` |
| `agents/cannon2` | Cannon limits and untested cases for player 2 (WIP 34, 42) | stopped: `docs/paused/` |
| `agents/forms` | First transformation leftovers (WIP 32), held shell (WIP 33), Red Star, Boo/Ice/Spring, coconuts, springs, transparent forms, fireball rumble (WIP 36, 39) | stopped: `docs/paused/` |
| `agents/enemies` | Walking enemies, Luigi's stomps and spins, Bullet Bills, enemies that grab the player | stopped: `docs/paused/` |
| `agents/hazards` | Lava, freezing water, quicksand, swimming, 2D sections, camera and gravity areas, untested long hazards, lens flares (WIP 11, 12, 22, 23, 24, 29) | stopped: `docs/paused/` |
| `agents/bosses2` | Boss fights to their end, Bomb Boo throw, Grand Stars (WIP 13, 17, 21) | stopped: `docs/paused/` |
| `agents/menus` | Event talks, the Observatory, game over, comets and races, prologue and ending, skipped fly-in, first-person view (WIP 14, 20, 25, 35, 38, 40, 43) | stopped: `docs/paused/` |
| main session | Star Ball course and manta ray race with player 2 riding along (WIP 37); fluffs, sling pods, cocoons | paused: sling pods and ride ends done |

After a merge: move the row to `docs/history.md`. Final reports are kept in `build/agent-results/reports/` (not in git).

## Where things are
| Question | File |
|---|---|
| What is the mod, how do I build and play it? | `README.md` |
| What are the rules and commands for agents? | `CLAUDE.md` |
| What does each doc hold, in what order do I read them? | `docs/README.md` |
| How does the mod work, which module owns what? | `docs/architecture.md` |
| How was a larger feature designed? | `docs/design/` |
| What is done, and how far was it tested? | `docs/features.md` |
| What is open, broken or untested? What does the real Wii still have to show? | `docs/WIP.md` |
| What did the co-op gaps review find, and what became of each gap? | `docs/gaps.md` |
| What to do in the first session on a real Wii? | `docs/wii-first-session.md` |
| How do I build, run a test and judge it? Which build options exist? | `docs/testing.md` |
| Which test commands work, and what does a pass look like? | `docs/test-recipes.md` |
| Which game systems were tested with two players? Galaxy sweep results? | `docs/checklist.md` |
| What was found in each session? What did the user report? Past agents? | `docs/history.md` |
| Addresses and findings per game system from the first research; real-Wii memory per galaxy | `docs/research/` |
