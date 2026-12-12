# Super Mario Galaxy (USA) 2-player co-op: plan

Local co-op for real Wii hardware (USB Loader GX) and Dolphin. Player 1 (Wii Remote 1) is the game's own Mario; player 2 (Wii Remote 2 + Nunchuk) is a second MarioActor playing Luigi. No PC or online parts.

This file says where we are and what is next. The main session owns it. What each session found: `docs/history.md`.

## Where we are (2026-12-11, session 9, on Windows)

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
- **The Wii images are behind the code.** The test image in `out/` (source 8cff581, `MP_PROFILE` and `MP_DIAG`) has the crash screen and the hang detector, but none of the fixes since (Luigi's own camera, the bunnies, today's). Build a new one when the user asks: `python scripts/build.py wbfs -D MP_PROFILE -D MP_DIAG`.

## Next steps

| # | Task | Who |
|---|---|---|
| 1 | The Wii's black screen and crashes (`docs/WIP.md` row 57): build `python scripts/build.py wbfs -D MP_PROFILE -D MP_DIAG` when the user asks; the user plays it; a crash screen is read with `python -I scripts/where.py ADDRESS...` and that build's `build/mod.map` (`docs/wii-first-session.md`, "If it crashes or hangs") | user, main session |
| 2 | Real-Wii checks: `docs/WIP.md`, "Real Wii checks", in the order of `docs/wii-first-session.md` | user |
| 3 | Ask the user about Mario's camera once the camera fixes are on the Wii (row 59); decide with the user whether the image gets its own save (row 58) | main session |
| 4 | Untested in the harness: Bomb Boo throw, bomb timer, boss defeats, events in Luigi's talks, letters and storybook from Wii Remote 2, Grand Star, lost races (`docs/WIP.md` rows 13, 14, 17, 20, 21, 38) | main session or user |
| 5 | Code room: 60.8 KB of 64 KB (release); 63.2 KB with `MP_PROFILE` and `MP_DIAG` | watch |
| 6 | The round under Wii-like settings again after larger changes (about four hours: `docs/testing.md`, "Wii-like runs"; in a sandbox it runs beside other work). Last whole run: 2026-12-11, 98 tests, all pass | main session |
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
