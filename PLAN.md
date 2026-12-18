# Super Mario Galaxy (USA) 2-player co-op: plan

Local co-op for real Wii hardware (USB Loader GX) and Dolphin. Player 1 (Wii Remote 1) is the game's own Mario; player 2 (Wii Remote 2 + Nunchuk) is a second MarioActor playing Luigi. No PC or online parts.

This file says where we are and what is next. The main session owns it. What each session found: `docs/history.md`.

## Where we are (2026-12-12, session 10, on Windows)

Session 10 (the user: "fully complete the project as much as you can ... everything ... that does for mario also for luigi"), not committed yet:

- **Luigi has a Star Ball of his own** (`src/rides.cpp`): a second ball beside the stage's, his Wii Remote's tilt, a respawn brings his ball along, the first ball at the goal lets the star out (`r04`).
- **Luigi has a manta ray of his own while the race runs**; before and after it he rides along as before. A fall restarts the race for both (`r06b`). The race's time shows in each half.
- **A camera shake of a player's own shakes that player's half only** (`y-shake`).
- **New setting "When close: One screen"** (off by default): one picture while the two are together, split when apart (`y-together`).
- **Player 2's life meter hides and shows like player 1's** (it stayed on screen after the pause menu closed: `docs/WIP.md` row 61, closed). Mario's camera equals the game's at 30 fps too (`y-follow30`, `y-follow-slow`).
- **Wii Remote 2's speaker and rumble** get player 2's sounds and a Hungry Luma's feed (not hearable in Dolphin).
- **Code room: 80 KB for the release** (was 64 KB), 96 KB for debug builds.
- **Every boss fight runs to its end with Luigi attacking and taking the star**, Grand Stars included (`tests/fights.txt`). Two faults fixed on the way: a death loop on Bowser 3's planets (a respawn at a spot left far behind) and a hang at Fiery Dino Piranha (a cutscene held back while Mario was burnt elsewhere).
- **The untested rows are tested** (springs, coconuts, the Bee flower, the leaking pipe, 2D sections, the turning beam, signs, the split line, the bomb game: ten new tests). Three faults fixed: Luigi upside down in a 2D section, an electric death costing two lives, the bomb game's cutscene never ending when Luigi starts it far from Mario.
- **Open, found today:** Matter Splatter's picture with the players far apart (`docs/WIP.md` row 65).
- **Numbers (2026-12-12, 10:40), all on the committed code:** release code 66.9 KB of 80 KB (0x10BA0), SHA-1 of `build/main.dol` `824e058e7f98ed575f5af84661aea3595371fb8b`; with `MP_PROFILE` and `MP_DIAG` 69.3 KB (0x11500). 361 hooks, the 9 known flagged sites. The round (10:22): 121 tests, `PASS 123, FAIL 0`, 0 error lines but the hang test's own. The 12 boss fights of `tests/fights.txt` (10:37): all pass; the airship's run logs its 15 known error lines in the Observatory after the Grand Star, the game's own without a save. Wii-like settings on the committed code (11:24): the 23 talk, menu, feed and story tests, all pass, 0 error lines. The fights with player 1 attacking and taking the star (`tests/fights-p1.txt`, 12:05 and 12:45, the committed code): twelve of twelve pass. Before the last three small changes (the Hungry Luma's depth check, the balloon's beak, test fixes): the round with Auto fallen back to 30 fps (`MP_DEBUG_SLOW`): all pass but `x-default`, which checks the 60 fps start; Wii-like settings (interpreter, MMU, dirty memory): the 20 new and changed tests (rides, shake, one screen, the ten row tests, the regression, the pit and talk-drop tests), then the 14 pointer, feed, capsule, pull star and star bit tests with the regression, 0 error lines (the whole round was last run that way on 2026-12-11); random play, 0 errors: the five ride stages (seed 3), three tours of ten stages and twelve galaxies (seed 8). Summaries in `build/session10/` (not in git).
- **Committed and pushed on 2026-12-12 as 34abd57.** The Wii image in `out/` is built from it (`MP_PROFILE` and `MP_DIAG`, 69.3 KB of code); its map: `out/maps/mod-34abd57-profile-diag.map`.
- **After 34abd57 (2026-12-12, 13:15; committed 2026-12-18):** two mod changes and tests. (1) Races on a rail: the judge follows the player who has come further along, each player's progress tracked as the judge tracks it (`respawn.cpp`; on the penguins' ring course a player waiting at the start line read as being at the rail's end and held the judge: the other player's finish never counted). (2) Wii Remote 2's A turns the pages of a talk of player 1's while player 2 sits its cutscene out (`talk.cpp`; player 2 won the race and could not answer the coach's result talk). Release code 67.3 KB (0x10D40), SHA-1 of `build/main.dol` `db5743085aee693d0c7d79a7a85c4f9963eb69d4`; 69.6 KB (0x11680) with `MP_PROFILE` and `MP_DIAG`; 365 hooks (four new: the talk's page turns), the 9 known flagged sites. New tests: the penguin race to its finish, star and all, with either player (`p-race2`, `p-race1`); all twelve boss fights with player 1 attacking (`tests/fights-p1.txt`). Run on this code: the 18 talk, race and sign tests and the regression, all pass; judge over everything in `build/round/`: `PASS 149, FAIL 0`. **Not run on this code: the whole round, the fights, the Wii-like run.** The Wii image in `out/` is 34abd57's: it has neither change.
- **Session 11 (2026-12-18), the plan with subagents** (Opus 5.5 builders in sandboxes, Codex readers; the user: commit, push and build the image after each passed phase). On the code above: the whole round (123 tests), `tests/fights.txt` and `tests/fights-p1.txt`: `PASS 149, FAIL 0, NONE 0` (04:32; the known lines only: the airship's 15, the hang test's own, `m-epilogue` to its limit). **The mod's own save** (WIP 58, the user's decision): `python scripts/build.py wbfs` now writes `out/wbfs-own-save/... [RM1EMP]/RM1EMP.wbfs`, disc ID RM1EMP and title ID RM1E in ticket and TMD (`--modify=ALL`; no Wii game has that code), so a Wii keeps its save apart from the original game's (the game opens `GameData.bin` relative to the title's data folder: `NANDCore.c`, no hook needed). `wbfs-shared` writes the image as before (`out/wbfs/`, RMGEMP). Not yet tried on a Wii.
- **Session 11, builders `races` and `luma` merged (05:57).** Races (WIP 38): player 2, still parked until player 1 settles after a talk, joins as player 1 takes a Power Star (`mpRejoinForStar`, `player2.cpp`; seen too at the ends of boss fights with player 1 attacking); a lost penguin race, Ghostly's Boo race and Honeyhive's Cosmic Mario run needed no fix and have tests. Hungry Lumas (WIP 60): meter, counter and pointer guidance in the feeder's half (`starbits.cpp`, `banner.cpp`; hooks 0x8028FCC8 and 0x803571C0, the second a `li r3, 0` like the cannon's: 10th known flagged site of `check_hooks.py`). Release 68.0 KB (0x11020). On the merged code: 41 tests (regression, races, feeds, talks, menus, story) `PASS 156, FAIL 0`, and 21 of them as a Wii's CPU sees it, all pass, 0 error lines. The fights were not rerun on this code yet (the `bosses` builder's merge will).
- **Session 11, builder `bosses` merged (06:52).** Luigi could not pull Tarantox's sling pods (`SlingShooter` named Wii Remote 1's pointer: nine calls replaced in `slingpods.cpp`, the helpers `SpaceCocoon` already used; no new code, release still 68.0 KB). The fights of Tarantox, Megaleg, Bowser 3 and the airship now make the real attack with either player (`debug_bosses.cpp`). On the merged code: both fight lists (24 fights), the regression and the sling pod tests: `PASS 156, FAIL 0` (the airship's 15 known lines). 377 hooks, 11 flagged (the 9 known, the Luma meter's `li r3, 0`, one debug-only branch in `debug_bosses.cpp`). New WIP row 66 (two sling pod rules that ask only player 1; read, not seen).
- **Session 11, builder `rides` merged (07:38).** Two Star Balls at the goal hole: the hole took the second ball and left the first with its rider stuck and its collision off; it now refuses a second ball while it holds one (`rides.cpp`: `BallOpener`'s `receiveOtherMsg`, vtable 0x8057AF60), and a ball waiting for its rider gets its collision back. Rides to their goals by script in five courses with either player first (`r07` to `r09c`); the ray races' judge follows the leader. Release 68.1 KB (0x11060). On the merged code: 20 ride tests and the regression pass, 16 of them also as a Wii's CPU sees it; `PASS 163, FAIL 0`. New WIP row 67 (Loopdeeswoop's explanation window costs a leading player 2 the ray).

Session 9 (2026-12-11), committed as a147f29:

- **The Wii's crash is not found for sure** (`docs/WIP.md` row 57). Three crashes so far, all with the old image (7b482e9), all as a cutscene or a load ends and the screen splits. The Wii has to say where: the image with the crash screen and the hang detector has not been on it yet.
- **One crash a Wii shows and Dolphin does not is found and fixed.** A talk Luigi started that ended without him (Wii Remote 2 or its Nunchuk lost in the middle, Mario closes the talk) made the mod end Mario's talk state twice: a write through a null pointer. Dolphin plays on after it; with its MMU on, as on a Wii, the crash screen comes. Found by random play with Wii Remote 2 dropping out; scripted as `m-talk-drop`. A candidate for the Wii's crashes only if a talk of Luigi's was running then, which the reports do not say.
- **Also fixed today, found by tests and by an independent read of the code:**
  - Two more faults only a Wii can show: the game's Wii Remote callbacks went through the mod's remote swap (`input.cpp`); a start without player 2 read through a null player 1 (`powerups.cpp`).
  - Both players down on one frame with Luigi on no lives cost Mario two lives (`respawn.cpp`, `player2.cpp`; `g-pit-out1`, `g-pit-out2`).
  - Luigi coming back after a cutscene pushed Mario 15 units, which set Mario's camera moving (`player2.cpp`). Mario's place and camera now equal the unmodified game's to the unit, with Luigi standing or busy (`y-follow0`, `y-follow`, `y-follow2`).
  - Luigi flew in onto an electric rail at the start of Topmaniac's Daredevil Run (`flyin.cpp`).
- **New:** daredevil comets as in the game (a hit on either player is the miss; `u-menus6`); Luigi's camera stands at a camera area's fixed point (`y-campoint`); Luigi sits out while Wii Remote 2 has no Nunchuk.
- **New tools:** random play with rule checks, drop-outs of Wii Remote 2 at random moments and tours through galaxies (`sh scripts/fuzz.sh`, `docs/testing.md`); the round under Wii-like settings (`SCALE`, `EXTRA_C`, `EXTRA_D` of `tests/round.sh`).
- **Taken out:** 12 A/B switches of proven fixes, the call-site counter, the first research notes, the voice design, the gaps list (folded into `WIP.md` and `features.md`).
- **Numbers:** release code 60.8 KB of 64 KB (0xED60), SHA-1 of `build/main.dol` `c6b4c2cfa5f6c4ee0fb9b2246517619e644952de` (the pair a build on any system must reproduce: this source, that SHA-1); with `MP_PROFILE` and `MP_DIAG` 63.2 KB (0xF6C0). 342 hooks, the 9 known flagged sites. The round on the final code: 101 tests, all pass (`PASS 102, FAIL 0, NONE 0`), 0 error lines but the hang test's own. The round under Wii-like settings: all 98 tests of the morning pass (before the day's last fixes; the three new tests not run that way). Random play, 0 errors on the fixed code: 44 galaxies with seeds 1, 2 and 5; 50 runs with Wii Remote 2 dropping out at random moments (seeds 6 and 7, all 44 galaxies, some second and third scenarios); 17 tours of 8 to 16 galaxies; a new game's opening three times, the Gateway's story four times. Summaries in `build/session9/` (not in git).
- **The Wii image is 34abd57's (session 10).** The test image in `out/` is built from 34abd57 with `MP_PROFILE` and `MP_DIAG` (2026-12-12, 69.3 KB): crash screen, hang detector and every fix up to that commit. Its map for reading a crash screen: `out/maps/mod-34abd57-profile-diag.map` (`python -I scripts/where.py --map out/maps/mod-34abd57-profile-diag.map ADDRESS...`). (The image before it was a147f29's; its map is kept beside it.) The user's standing instruction since 2026-12-12: after each push of new code, build the image again (`python scripts/build.py wbfs -D MP_PROFILE -D MP_DIAG`, never while a Dolphin has it open) and save its map the same way.

## Next steps

| # | Task | Who |
|---|---|---|
| 1 | The Wii's black screen and crashes (`docs/WIP.md` row 57): build `python scripts/build.py wbfs -D MP_PROFILE -D MP_DIAG` when the user asks; the user plays it; a crash screen is read with `python -I scripts/where.py ADDRESS...` and that build's `build/mod.map` (`docs/wii-first-session.md`, "If it crashes or hangs") | user, main session |
| 2 | Real-Wii checks: `docs/WIP.md`, "Real Wii checks", in the order of `docs/wii-first-session.md` | user |
| 3 | Ask the user about Mario's camera once the camera fixes are on the Wii (row 59); decide with the user whether the image gets its own save (row 58) | main session |
| 4 | Untested in the harness: Bomb Boo throw, bomb timer, boss defeats, events in Luigi's talks, letters and storybook from Wii Remote 2, Grand Star, lost races (`docs/WIP.md` rows 13, 14, 17, 20, 21, 38) | main session or user |
| 5 | Code room: 67.3 KB of 80 KB (release); 69.6 KB with `MP_PROFILE` and `MP_DIAG` | watch |
| 6 | The round under Wii-like settings again after larger changes (about four hours: `docs/testing.md`, "Wii-like runs"; in a sandbox it runs beside other work). Last whole run: 2026-12-11, 98 tests, all pass; 2026-12-12: the 20 new and changed tests, then the 14 pointer and feed tests on the final code, all pass. Also the boss fights (`tests/fights.txt`) that way once | main session |
| 7 | More random play: other seeds and scenarios, tours, the story paths (`EXTRA_D` of `sh scripts/fuzz.sh`); a find is a crash screen, a hang or a `fuzz BAD` line | main session |

Each task in detail, with how to test it: `docs/WIP.md`.

## Agents

Rules, sandbox commands and merge steps: `CLAUDE.md`, "Parallel agents"; how a sandbox is built: `docs/testing.md`.
Past agents and what they merged: `docs/history.md` ("Agents of session N"). Sandboxes in use: `ls agents/`.
Final reports and status files of past agents: `build/agent-results/` (not in git; on the Windows machine only).

## Where things are

| Question | File |
|---|---|
| What is the mod, how do I build and play it? | `README.md` |
| What are the rules and commands for agents? | `CLAUDE.md` |
| What does each doc hold, in what order do I read them? | `docs/README.md` |
| How does the mod work, which module owns what? | `docs/architecture.md` |
| How was a larger feature designed? | `docs/design/` |
| What is done, and how far was it tested? | `docs/features.md` |
| What is open, broken or untested? What was left as it is? What does the real Wii still have to show? | `docs/WIP.md` |
| What to do in the first session on a real Wii? | `docs/wii-first-session.md` |
| How do I build, run a test and judge it? Which build options exist? | `docs/testing.md` |
| Which test commands work, and what does a pass look like? | `docs/test-recipes.md` |
| Which game systems were tested with two players? Galaxy sweep results? | `docs/checklist.md` |
| What was found in each session? What did the user report? Past agents? | `docs/history.md` |
| Real-Wii audit: hardware differences, memory per galaxy | `docs/wii-audit.md` |
| How do I set up and work on Linux? | `docs/linux.md` |
