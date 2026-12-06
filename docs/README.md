# Docs: what each file is for

Start outside this folder: `README.md` (what the mod is, how to build and play it), then `CLAUDE.md` (rules and commands for coding agents), then `PLAN.md` (where we are, what is next).

## Read in this order

| # | File | What it is | Read it when |
|---|---|---|---|
| 1 | [architecture.md](architecture.md) | How the mod works: core ideas, memory, hooks, the module table, split screen, gotchas. | Before changing `src/`. |
| 2 | [features.md](features.md) | Every feature that is done, its module, what was tested. | To know whether something exists and how far it was tested. |
| 3 | [WIP.md](WIP.md) | Open work, most important first: broken or half done, written but untested, real Wii checks, limits. | To pick a task. |
| 4 | [testing.md](testing.md) | Build and run commands, the test Dolphin, every build option, the log lines, the regression test and its pass steps, sandboxes. | Before the first test run. |
| 5 | [test-recipes.md](test-recipes.md) | Test commands known to work, grouped by area (bosses included), with the end marker to wait for, frames or not, the time limit, and pass lines. | To run or copy a test. |
| 6 | [checklist.md](checklist.md) | One row per game system with a status mark; the galaxy sweep results; how to test a row. | To find what is untested in a system. |
| 7 | [history.md](history.md) | Findings per session, the user's bug reports and their causes, past agents, old notes. | To learn why something is the way it is. |

## Reference

| Path | What it is |
|---|---|
| [player-sites.md](player-sites.md) | Generated: counts of the game's single-player calls per system and file. Do not edit; run `python scripts/player_sites.py > docs/player-sites.md`. |
| [research/](research/) | Notes of the first session's research agents, one file per area: [areas](research/areas.md), [bosses](research/bosses.md), [split screen](research/split.md), [story](research/story.md) (stars, cutscenes, NPCs, hub), [real Wii](research/wii.md). Addresses, findings, risks. Snapshots of 2026-12-05: the drafts they describe are merged into `src/` since, under other file names (each file says which). |
| [log-samples/](log-samples/) | Real `[mp]` logs of the regression test: one pass, one fail. `testing.md` walks through both. |

## Which file to update

| When | Update |
|---|---|
| A feature is merged | `features.md` (new row or new test evidence), `architecture.md` (module table, if a file or a job changed), `PLAN.md` (status, next steps) |
| A task is found, finished or dropped | `WIP.md` |
| A checklist row is tested | `checklist.md` (mark and note), `test-recipes.md` (the command and its pass lines) |
| A debug option is added or changed | The header of `src/debug.cpp` or of its `src/debug_*.cpp`, and the option table in `testing.md` |
| A session ends | `PLAN.md` ("Where we are"), `history.md` (a section with what was found) |
| The user reports a bug | `history.md` ("Reported by the user"), and `WIP.md` while it is open |

## Conventions

- Short plain sentences. No emoji.
- File names of the mod without a path mean `src/` (`split.cpp` is `src/split.cpp`).
- `t=` is always `MpState::debug.stageFrames`: frames since player 2 exists in the stage. Dumped frame numbers: frame ≈ t + 175 since 2026-12-06 (≈ t + 400 before; frame numbers written before then are about 225 too high for new runs).
- Galaxy names in commands are the game's stage names (`EggStarGalaxy` is Good Egg). `research/bosses.md` has a list for the boss stages.
- Status marks: ☐ untested, ✔ works, ✘ broken, ◐ partly.
- Nothing is deleted from these docs. Text that is out of date moves to "Old notes" in `history.md`.
