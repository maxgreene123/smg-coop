# Super Mario Galaxy (USA) 2-player co-op: plan

Local co-op for real Wii hardware (USB Loader GX) and Dolphin. Player 1 (Wii Remote 1) is the game's own Mario. Player 2 (Wii Remote 2 + Nunchuk) is a second MarioActor playing Luigi. No PC or online parts.

This file says where we are and what is next. The main session owns it. Everything else has its own file: the table at the end.

## Where we are (2026-12-06, after the fourth session)
- Luigi uses pull stars himself with Wii Remote 2's pointer; Mario's pulls no longer park him; both can be pulled at once. Cannons are still Mario's (Luigi rides along).
- Boss fights tested from their real triggers: King Kaliente, Bugaboom, Kamella, Bowser Jr.'s airship, Bowser 2, Bouldergeist, Tarantox, Bowser 3, Major Burrows; Baron Brrr partly. Luigi's Bomb Boo catch and his ground pound on Major Burrows pass.
- Fixed: the flash when the split returns after a cutscene, Luigi's lava fall after Melty Molten's fly-in, the Comet Observatory's star bit counter on the split line.
- Test runs stop at the test's own `test done` line: `UNTIL='test done' FRAMES=0 sh scripts/dolphin-test.sh run 100`. The regression takes about 22 s. Frames only when a pass is judged from pictures. `t=0` is about dumped frame 175.
- Fixed after the test rounds: Luigi's camera held on his head by a wall (Baron Brrr's arena) now turns to where Mario's camera looks from; both players going down within one frame both respawn (it restarted the stage); the pull star and input tests' set-up. The size work is merged: three Petari headers no longer compile unused static functions into every object, and the hot hooks have short fast paths.
- Release code: 42.6 KB of 64 KB (the build prints the size). Debug builds have 80 KB.
- `build/smg1` holds the last build, whatever it was: a debug build after a test run. The WBFS in `out/` is older than the code: rebuild it (`python scripts/build.py wbfs`, always a release build) when the user asks for a Wii build.
- Start with `CLAUDE.md`, then this file, then `docs/WIP.md`. Map of the docs: `docs/README.md`. What was found this session: "Session 4" in `docs/history.md`.
- The user's Dolphin play profile is `play/dolphin-play`; their test session uses `play/testplay-disc` and `play/dolphin-testplay`. Hands off all three.

## Next steps (2026-12-06)
| # | Task | Who |
|---|---|---|
| 1 | Running as subagents (table below): cannons for Luigi, two talk prompts, water glow while split, untested rides and power-ups, a review of what a full co-op game still lacks, a real-Wii soundness audit with memory figures per galaxy | subagents, then main session |
| 2 | Merge their results, rerun the feature tests on the merged code, build the release | main session |
| 3 | Merge the optimisation agent's result once it reports (review, regression) | main session |
| 4 | Luigi in cannons by himself (aim view in his half, Wii Remote 2's pointer world position); the "P2" pointer star in Mario's half | main session |
| 5 | Water glow (bloom) while split; two "A" prompts at once (`docs/WIP.md` says what each needs) | main session |
| 6 | Untested in the harness: bomb timer, sling star, vine, Star Ball, manta ray, bubbles for Luigi; pull stars at 30 fps and on capsule planets; Bullet Bill homing; Bee meter running down; boss defeats; SearchBeamer, LavaProminenceTriple, two players in one hazard | main session or user |
| 7 | Real Wii: boots, frame times (`-D MP_PROFILE`), Auto split, memory over a long session, Luigi's power-ups, a real pointer in both halves, Luigi on pull stars with Wii Remote 2, Luigi's talks and star-get, rides | user |
| 8 | Code room: 42.6 KB of 64 KB (release) | watch |

Each task in detail, with how to test it: `docs/WIP.md`.

## Agents
Rules, sandbox commands and merge steps: `CLAUDE.md`, "Parallel agents". How a sandbox is built: `docs/testing.md`. Past agents and what they merged: `docs/history.md` (session 4: docs, harness, tests-a, tests-b, bosses, pullstar).

| Agent (sandbox) | Task | Status |
|---|---|---|
| `agents/cannon` | Luigi uses cannons himself (aim view in his half, Wii Remote 2's pointer) | running |
| `agents/prompts` | Each player their own "A" talk prompt | running |
| `agents/glow` | Bloom per half while split; the split line on ripples in Luigi's half and at 30 fps | running |
| `agents/rides` | Tests and fixes: sling star, vine, ropes, Star Ball, manta ray, bubbles, held objects, Bullet Bills, Bee flight, the other power-ups | running |
| `agents/gaps` | Review: what is still missing for a full co-op game, from the file select to the credits | running |
| `agents/wii` | Real-Wii soundness audit of the code and build; free memory per galaxy under a cIOS-sized MEM2 | running |

After a merge: move the row to `docs/history.md` with what was merged and the test that passed in the main folder. The sandboxes of the finished agents (`agents/bosses`, `harness`, `pullstar`, `tests-a`, `tests-b`) are still on disk with their logs and notes: remove each with `sh scripts/sandbox.sh remove NAME` once nothing in it is needed.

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
