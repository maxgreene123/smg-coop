# Super Mario Galaxy (USA) 2-player co-op: plan

Local co-op for real Wii hardware (USB Loader GX) and Dolphin. Player 1 (Wii Remote 1) is the game's own Mario. Player 2 (Wii Remote 2 + Nunchuk) is a second MarioActor playing Luigi. No PC or online parts.

This file says where we are and what is next. The main session owns it. Everything else has its own file: the table at the end.

## Where we are (2026-12-06, after the third session)
- Third session worked through `docs/WIP.md`: every "Not started" item is written, five of the six tested; of the "Broken" items the split-line band, the timers and counters, and pull stars (Luigi goes along) are done. Details: `docs/features.md` and "Session 3" in `docs/history.md`.
- Not done, with the reason in `docs/WIP.md`: Luigi using pull stars and cannons himself, water glow while split, two "A" prompts at once.
- Test runs are about twice as fast: the test Dolphin runs unthrottled with fast disc reads, debug builds skip the strap screen. Recipes and their seconds: `docs/test-recipes.md`.
- Debug builds have their own code room (80 KB); the release limit stays 64 KB (57.7 KB used).
- `build/smg1` holds the last build, whatever it was: a debug build after a test run. The WBFS in `out/` is older than the code: rebuild it (`python scripts/build.py wbfs`, always a release build) when the user asks for a Wii build.
- Start with `CLAUDE.md`, then this file, then `docs/WIP.md`. Map of the docs: `docs/README.md`.
- The user's Dolphin play profile is `play/dolphin-play`; their test session uses `play/testplay-disc` and `play/dolphin-testplay`. Hands off all three.

## Next steps (2026-12-06)
| # | Task | Who |
|---|---|---|
| 1 | Luigi on pull stars and in cannons by himself (Wii Remote 2's pointer with its own camera; the pull star beam and the cannon's aim view for player 2) | main session |
| 2 | Boss fights in the harness: find the real trigger for each (King Kaliente, Tarantox, Bugaboom, Kamella, Bowser Jr.'s airship, Bowser 2; Bouldergeist, Baron Brrr: the spots drop the players) | main session |
| 3 | Water glow (bloom) while split; two "A" prompts at once (`docs/WIP.md` says what each needs) | main session |
| 4 | Untested in the harness: Bomb Boos for Luigi, bomb timer, sling star, vine, Star Ball, manta ray, bubbles for Luigi; Bullet Bill homing; Bee meter running down; SearchBeamer, Tarantox's sensors, two players in one hazard | main session or user |
| 5 | Real Wii: boots, frame times (`-D MP_PROFILE`), Auto split, memory over a long session, Luigi's power-ups, a real pointer in both halves, Luigi's talks and star-get, rides | user |
| 6 | Code room: 57.7 KB of 64 KB (release) | watch |

Each task in detail, with how to test it: `docs/WIP.md`.

## Agents
Rules, sandbox commands and merge steps: `CLAUDE.md`, "Parallel agents". How a sandbox is built: `docs/testing.md`. Past agents and what they merged: `docs/history.md`.

Subagents started on 2026-12-06, 01:40, one sandbox each (a docs agent without a sandbox has finished: `docs/history.md`):

| Agent (sandbox) | Task | Status |
|---|---|---|
| `agents/bosses` | Find what starts the eight untested boss fights, test them with both players, Bomb Boos for Luigi | running |
| `agents/harness` | Test runs stop when the test is done (`UNTIL`), done markers in the scripted tests, other dead time | running |
| `agents/optimize` | Code size and per-frame cost, no behaviour change | running |
| `agents/pullstar` | Luigi uses pull stars himself, with Wii Remote 2's pointer | running |
| `agents/tests-a` | Feature tests: regression, players, cutscenes, areas, binds, pause; cause of the hazard test's invalid reads in Melty Molten | running |
| `agents/tests-b` | Feature tests: 2D camera, stars, talks, pull star, Auto split, timers, bosses, 30 fps split, eight galaxies at 60 fps | running |

After a merge: move the row to `docs/history.md` with what was merged and the test that passed in the main folder.

## Where things are
| Question | File |
|---|---|
| What is the mod, how do I build and play it? | `README.md` |
| What are the rules and commands for agents? | `CLAUDE.md` |
| What does each doc hold, in what order do I read them? | `docs/README.md` |
| How does the mod work, which module owns what? | `docs/architecture.md` |
| What is done, and how far was it tested? | `docs/features.md` |
| What is open, broken or untested? What does the real Wii still have to show? | `docs/WIP.md` |
| How do I build, run a test and judge it? Which build options exist? | `docs/testing.md` |
| Which test commands work, and what does a pass look like? | `docs/test-recipes.md` |
| Which game systems were tested with two players? Galaxy sweep results? | `docs/checklist.md` |
| What was found in each session? What did the user report? Past agents? | `docs/history.md` |
| Addresses and findings per game system from the first research | `docs/research/` |
