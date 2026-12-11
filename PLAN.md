# Super Mario Galaxy (USA) 2-player co-op: plan

Local co-op for real Wii hardware (USB Loader GX) and Dolphin. Player 1 (Wii Remote 1) is the game's own Mario. Player 2 (Wii Remote 2 + Nunchuk) is a second MarioActor playing Luigi. No PC or online parts.

This file says where we are and what is next. The main session owns it. Everything else has its own file: the table at the end.

## Where we are (2026-12-10, session 8, evening, on Windows)

- **From the user's play on the Wii (the old image, 7b482e9):** the Star Festival and the Gateway Galaxy ran with both players and the split screen, through the bunny chase. Then a second crash, at the end of Rosalina's Luma hand-over. Three reports, two fixed:
  - Luigi's camera moved with Mario's: fixed (`split.cpp`: its distance and height come from Mario's camera only while Mario stands still beside Luigi; a wall-held camera turns round Luigi). Test `y-follow`.
  - Luigi could not start the bunnies' hide and seek: fixed (`talk.cpp`: either player near a character's talk starts its event). Test `p-bunny`.
  - "Mario's camera rotates weird and does not auto orient": not reproduced; in the test Mario's camera is the game's own to the unit (`docs/WIP.md` row 59).
- **The crashes are still open** (row 57): two so far, both as a cutscene ends and the screen splits again, both with the old image. The Gateway story to the hand-over runs clean in Dolphin (`p-gateway`). The image with the crash screen and the hang detector has not been on the Wii yet.
- **The Wii images are behind the code.** The test image in `out/` (source 8cff581, `MP_PROFILE` and `MP_DIAG`) has the crash screen and the hang detector but not today's two fixes. Build a new one when the user asks: `python scripts/build.py wbfs -D MP_PROFILE -D MP_DIAG`.
- The round: 94 tests (`y-follow`, `p-gateway`, `p-bunny` new today; `m-newgame`, `x-hang` from the morning). On this code: 94 of 94 pass, 0 error lines. `check_hooks.py --all`: 338 hooks, the 9 known flagged sites.
- Release code now: 60.4 KB of 64 KB (0xEBC0), SHA-1 of `build/main.dol` `e8d50541911d322cf8c41f1624f364181d8ab037`. With `MP_PROFILE` and `MP_DIAG`: 62.8 KB (0xF520).

## Earlier on 2026-12-10 (session 8)

- **The mod runs on the user's Wii, with a fault that comes and goes.** First run (2026-12-09, the Linux-built image, commit 7b482e9, `MP_PROFILE`): black screen after a new file's opening, and after picking that file on later starts that day. On 2026-12-10 the same image and file worked: Star Festival, Luigi, split screen. Not reproduced in Dolphin. Open as `docs/WIP.md` row 57; what was tried: "Session 8" in `docs/history.md`.
- **Next: the Wii has to say where it stops.** `docs/wii-first-session.md`, "If it crashes or hangs": steps a to e with an image built by `python scripts/build.py wbfs -D MP_PROFILE -D MP_DIAG` (when the user asks for it). The user photographs the crash screen; `python -I scripts/where.py ADDRESS...` names the code (the mod's addresses need `build/mod.map` of that very build).
- New for that: every build shows the game's own crash screen at once on a crash (`src/crash.cpp`; it was behind a button code: D-pad up, down, left, right, A, then 1 and 2 together). `-D MP_DIAG` adds a hang detector and safer starts by held buttons. The real new-game path has a test (`m-newgame`); `MP_DEBUG_DIRTY` gives Dolphin Wii-like memory.
- Release code: 59.8 KB of 64 KB (0xE9A0, unchanged in size), SHA-1 of `build/main.dol` `0b0bc5da35222ab58ebb1da00f838f0d2c732699`. With `MP_PROFILE` and `MP_DIAG`: 62.2 KB (0xF300). `check_hooks.py --all`: 337 hooks, the 9 known flagged sites.
- The round: 91 tests (`m-newgame`, `x-hang` new). Run on this code: those two, the regression and five others pass, 0 error lines. The full round was last run on Linux on 7b482e9 (89 of 89).
- The WBFS in `out/` on the Windows machine was built on 2026-12-10 from source 8cff581 with `-D MP_PROFILE -D MP_DIAG` (62.2 KB of code, 0xF300; `wit verify` OK; its `sys/main.dol` has SHA-1 `ae5234f81ec71d9daa5a2e2bb7587b99da253c7c`): the Wii test image for row 57. Its symbol map is kept as `out/maps/mod-0349c03-profile-diag.map` (any machine gets the same map by building that source with those two options: `python scripts/build.py --check DIR -D MP_PROFILE -D MP_DIAG`, then `DIR/mod.map`). Not yet run on a Wii or in Dolphin. The Arch machine's WBFS is from 7b482e9, the one that crashed.

## Session 7 (2026-12-09, on Linux)

- **Work is on Linux now** (the user's Arch system, Hyprland). Set up from a fresh clone as `docs/linux.md` says; everything in it has run there except the Wii image. Test windows open on Hyprland workspace 12 (`build/dolphin-user/Config/workspace`), without taking the focus.
- Release code: 59.8 KB of 64 KB (0xE9A0), SHA-1 of `build/main.dol` `720d157fa5c9cd0533a3cd7235ae8019e7d0cb35` (source 7b482e9: the pair any system's build must reproduce). With `MP_PROFILE`: 61.8 KB (0xF160). 335 hooks, the 9 known flagged sites.
- The round: 89 tests (`y-camarea` is new), all pass, 0 error lines, on this code on Linux (`sh tests/round.sh`, then `sh tests/judge.sh`; about 45 minutes).
- New since session 6: the talk balloon's beak points at the speaker in Luigi's half in Luigi's talks; Luigi's camera takes the heading of camera areas that fix the camera's direction; the test harness works under Hyprland (window on a workspace of its own; a stopped Dolphin is waited for).
- Closed without a change: WIP row 46 (the lava prominence hits Luigi as it hits Mario; the "no damage" was the test's order).
- Open: `docs/WIP.md`. "Broken or half done" holds rows 44 (daredevil comets) and 45 (GAME OVER's save window: play it once). New rows 55 and 56 list what the two new features leave untested.
- The WBFS in `out/` was built on this machine on 2026-12-09 from commit 7b482e9 with `-D MP_PROFILE` (61.8 KB of code, 0xF160; `wit verify` OK; its `sys/main.dol` is the build's, SHA-1 `6f052bf1542910953f14739be973cb85615b7d6c`): it holds this code, both new features included. Not yet run on a Wii or in Dolphin. The one on the Windows machine holds commit ea91770, without them. Rebuild only when the user asks (`python scripts/build.py wbfs -D MP_PROFILE`).
- Not installed here: Pillow (`sudo pacman -S --needed python-pillow`), so `scripts/frames.py` (contact sheets) does not run; single dumped frames can be looked at as they are.
- What was found: "Session 7" in `docs/history.md`. The agents' status files that older WIP rows name (`build/agent-results/`) are on the Windows machine.

## Session 6, afternoon (2026-12-08)

- The next session was expected on Linux: `docs/linux.md` was written for it, on Windows.
- Release code: 59.2 KB of 64 KB (0xE740), source e174d9e, SHA-1 of `build/main.dol` `82329eac6dbc4ad93942df927ab588ff8bcccb48` (the pair a Linux build must reproduce). With `MP_PROFILE`: 61.2 KB (0xEEE0). A release build logs nothing now (`mpLog`; `-D MP_LOG` for a release that logs).
- The round is in git: `sh tests/round.sh`, then `sh tests/judge.sh` (`tests/round.txt`, 88 tests; logs in `build/round/`). On this code: 88 of 88 pass, 0 error lines. 333 hooks, the 9 known flagged sites.
- `dolphin-test.sh run` refuses while a Dolphin of the user's runs; `sh scripts/dolphin-test.sh busy` lists them.
- The WBFS in `out/` was rebuilt on 2026-12-08 from commit ea91770 with `-D MP_PROFILE` (61.2 KB of code, 0xEEE0; `wit verify` OK): it holds this code. Not yet run on a Wii or in Dolphin. Rebuild only when the user asks.
- What was found: "Session 6, afternoon" in `docs/history.md`.

## Earlier on 2026-12-08 (session 6)

- All seven sandboxes of 2026-12-07 are merged, tested and removed. What each brought, what was dropped and what was found: "Session 6" in `docs/history.md`.
- New since session 5: sling pods, capsule planets, fluffs and jump branches for Luigi; Luigi's camera clear of walls; hand cursor, depth guard and spin for his pull stars; cannons (missed shot, aim field of view, both players at once, B, "Up" cannons); first-person view for Luigi; Wii Remote 2 in pointer menus and the yes/no of his own talks; held objects, Koopa shells and Karikari go to the right player; Red Star; lives to GAME OVER; skipped fly-in.
- Release code then: 60.3 KB of 64 KB (0xEB80).
- Last full round (88 scripted tests, `build/test/fix/list-final2.txt`, judged by `judge.sh`): all pass, 0 error lines. Boss fights with scripted attacks: five go to their defeat, the others are not finished by their scripts (`docs/WIP.md` row 17).
- Open work: `docs/WIP.md` (rows 44 to 53 are new). Closed by the user's decision (2026-12-06, said again 2026-12-08): no own voice for Luigi; his talks show their dialogue boxes, which is enough. Real Wii only: HOME menu closing, Wii Remote 2 connect and disconnect, Auto split, rumble and music.

## Before that (2026-12-06, after the fifth session)
- Merged and pushed: two "A" talk prompts; comet time-up and lost races retry; lives shared at the end; Luigi uses cannons himself, with his own aim view; camera reset on Nunchuk 2's C; bloom per half while split and the split line on ripples clean in both halves at 60 and 30 fps; star bits for player 2, feeding Hungry Lumas with Wii Remote 2 included; Star Ball and manta ray are player 1's (player 2 rides along); bubbles, warp pads, Rainbow Star and Life Mushroom for player 2; the real-Wii audit's fixes (Auto split by default, texture cache, SHA-1 check of the original DOL); nine co-op gaps (pause and windows from Wii Remote 2, counters in each half, player 2's first transformation in his half, no player 2 in the ending, the domes or the Library, Luigi saves, spin, talk names, rumble and music).
- Tested in the main folder after the merges, all 0 error lines: the regression, every rides recipe, star bits, feeding a Hungry Luma with either remote, pull stars, cannon, pointer, launch star, both talk tests, star-gets, Auto, the default mode, Beach Bowl at 60 fps, HOME menu, memory, gaps, first transformation, Bee flight, pause, HUD at 60 and 30 fps, comet timer, purple coins, Observatory, Luigi save, ending, prologue. Logs: `build/test/fix/`.
- The real-Wii audit found no blocker. The "2 MB less MEM2 on a Wii" alarm was wrong: Dolphin's memory is the Wii's, and every galaxy has room. Luigi's voice is not safe to add (audio memory). The user decided on 2026-12-06: no own voice for Luigi; the text boxes of his talks are enough (they show in his conversations, with the screen split).
- Last full round (65 scripted tests, `build/test/fix/list-final.txt`): all pass, 0 error lines; all 264 hooks pass `python -I scripts/check_hooks.py --all`. The debug sources are in `src/debug/`.
- Release code: 54.0 KB of 64 KB (0xD300; the build prints the size). Debug builds have 80 KB.
- Default split mode is Auto. Tests that need a 60 fps start pass `-D MP_DEBUG_SPLIT=2` (the pause test). The regression takes about 12 s (`UNTIL='test done' FRAMES=0 sh scripts/dolphin-test.sh run 100`). `t=0` is about dumped frame 175.
- `build/smg1` holds the last build, whatever it was: a debug build after a test run. The WBFS in `out/` is built with `-D MP_PROFILE` (the build `docs/wii-first-session.md` uses; frame times in the pause menu); which commit it holds: "Where we are" above. Rebuild it (`python scripts/build.py wbfs -D MP_PROFILE`, or without the option for a plain release build) only when the user asks.
- Start with `CLAUDE.md`, then this file, then `docs/WIP.md`. Map of the docs: `docs/README.md`. What was found this session: "Session 5" in `docs/history.md`. The gaps review: `docs/gaps.md`.
- The user's Dolphin play profile is `play/dolphin-play`; their test session uses `play/testplay-disc` and `play/dolphin-testplay`. Hands off all three.

## Next steps (2026-12-06, evening)
| # | Task | Who |
|---|---|---|
| 2 | First real-Wii session: `docs/wii-first-session.md` (build `python scripts/build.py wbfs -D MP_PROFILE` when the user asks) | user |
| 4 | Smaller open items: first transformation's camera zoom, the shell's look, cannon limits, the "P2" cursor at the split line, first-person view for player 2 (`docs/WIP.md`) | main session |
| 5 | Untested in the harness: Red Star, Bomb Boo throw, bomb timer, Grand Star by Luigi, lost races, events in Luigi's talks, letters and storybook from Wii Remote 2, boss defeats, two players in one hazard | main session or user |
| 6 | Code room: 60.3 KB of 64 KB (release) | watch |

Each task in detail, with how to test it: `docs/WIP.md`.

## Agents
Rules, sandbox commands and merge steps: `CLAUDE.md`, "Parallel agents". How a sandbox is built: `docs/testing.md`. Past agents and what they merged: `docs/history.md` (session 4: docs, harness, tests-a, tests-b, bosses, pullstar, optimize; session 5: cannon, prompts, glow, rides, gaps, wii, pointer, voice, gapfix).

No agent is running and no sandbox is left. Final reports and status files of past agents: `build/agent-results/` (not in git; on the Windows machine only). Session 7: `camarea` (`docs/history.md`).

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
