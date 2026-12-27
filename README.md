# smg-coop

Local 2-player co-op for Super Mario Galaxy (Wii, USA, RMGE01). Mario on Wii Remote 1. Luigi on Wii Remote 2. Side-by-side split screen. Runs on a real Wii (USB Loader GX) and in Dolphin.

No game files here. Bring your own disc image.

## What it does

- **Luigi plays.** Second full character in every stage. Flies in with Mario at stage start.
- **Split screen.** Off, 30 fps, 60 fps or Auto (the default: 60 fps, dropping to 30 for a while when frames run late). Full screen in cutscenes. Water glow (bloom) in each half.
- **Own HUD each.** Life meter, lives counter, air meter. Coins, star bits and stars shared, shown in each half.
- **One screen when close (setting, off by default).** With "When close: One screen" the picture is whole while the two are together and splits when they are not.
- **Respawn at partner.** A death costs that player one life. Player returns above where partner last stood. Luigi out of lives sits out the stage.
- **Solid players.** Mario and Luigi push each other. No walking through.
- **Enemies see both.** Enemies, bosses and hazards go for the nearer player.
- **Stage objects react to both.** Switches, collapsing tiles, seesaws, palm leaves, snow, invisible walls, black holes, power-ups.
- **Either player catches the rabbits.** The Gateway's Star Bunnies, Snow Cap's rabbits and the others run from the nearer player and can be caught by either.
- **Each player rides alone.** Launch stars, sling stars, sling pods, pipes, poles, swings, vines, ropes, warp pads, bubbles: Mario and Luigi each use them on their own. One player per object at a time. Luigi carries shells and Bob-ombs too.
- **Star Ball and manta ray.** Each player has a Star Ball of their own (tilt, jump and rumble on their own Wii Remote); a player who falls comes back with their ball at the partner's. In the manta ray's race Luigi has a ray of his own beside Mario's; before and after the race he rides along with Mario. A fall from a ray restarts the race, as in the game.
- **Either player takes the star.** Luigi touches a Power Star: Luigi gets the star-get. The other player celebrates beside them. (Grand Stars: the other player sits it out.)
- **Either player talks.** The player nearer to a character talks to it, with their own Wii Remote. The other one stands and listens. At two different characters, each player gets their own "A" prompt. Either player walking up to a character starts its event (the Gateway bunnies' chase, Rosalina there).
- **Pointer in both halves.** Each Wii Remote's pointer aims through the camera of the half it is in.
- **Luigi's camera acts like Mario's.** It is a second set of the game's own camera: the same rules on the same stage data, for Luigi. It follows, turns, zooms and stands as Mario's would in the same place, films his launch stars, pipes, vines, poles, cannons and talks, and Mario running about does not move it.
- **Fixed cameras.** Where a stage fixes Mario's camera, it fixes Luigi's the same way. In boss fights where the boss takes the camera (Bowser), both halves follow.
- **Daredevil comets as in the game.** One hit on either player and the stage starts again.
- **Timers and counters in both halves.** Comet timer, purple coin counter, coins, star bits, stars.
- **Pull stars for both.** Each player points their own Wii Remote at a pull star and holds A. Both can be pulled at once. Capsule planets' pull points too.
- **Star bits for both.** Each player shoots and collects star bits with their own Wii Remote's pointer, in their own half, and feeds Hungry Lumas. The count is shared.
- **Cannons for both.** Either player, also both at once in two cannons. Luigi aims with Wii Remote 2 in his own half; B leaves the cannon. With split screen "Off", Mario's cannon takes Luigi along, and the screen splits while Luigi is in one.
- **Power-ups.** Whoever takes the item gets the form, the Rainbow Star and Life Mushroom included. Luigi's first transformation shows in his half.
- **Pause and windows from either remote.** Wii Remote 2's + pauses too, and its pointer works on the pause menu's buttons. A on either Wii Remote closes letters, explanations and result screens. A yes/no question in a talk is answered by the player who talks.
- **First-person view for Luigi.** D-pad up on Wii Remote 2, in his half only. Either player can look around also while the two touch.
- **Bosses with two.** Boss fights run in both halves; the boss goes for either player. Luigi can catch Bouldergeist's Bomb Boos, and his ground pound counts against Major Burrows.
- **Settings page.** In the pause menu, which says so ("Press 2: Multiplayer"); either Wii Remote works it. The settings are kept with the save file.

## Controls

| Input | Action |
|---|---|
| Wii Remote 1 + Nunchuk | Mario |
| Wii Remote 2 + Nunchuk | Luigi (without the Nunchuk, or with the remote off, Luigi sits out) |
| D-pad left/right, Wii Remote 2 | Turn Luigi's camera, as Wii Remote 1's turns Mario's (where the stage lets it turn) |
| C, Nunchuk 2 | Put Luigi's camera behind him |
| D-pad up, Wii Remote 2 | Luigi's first-person view, where the stage lets Mario have his (Nunchuk 2's stick looks around; D-pad down or A leaves) |
| Wii Remote 2 pointer on a pull star, hold A | Luigi is pulled to it |
| Wii Remote 2 pointer and B | Luigi shoots star bits; pointing at loose bits collects them for Luigi |
| Wii Remote 2 pointer and A, in a cannon | Luigi aims and fires |
| + on either Wii Remote | Pause |
| + then button 2, either Wii Remote | Multiplayer settings (button 2 again: back to the titles) |

Settings (D-pad up/down picks, left/right changes, on either Wii Remote). They are saved with the file at the game's next save (a Power Star, or "Quit" and save) and come back when the file is picked; a new file starts with the defaults:

| Setting | Values |
|---|---|
| Split screen | Off / 30 fps / 60 fps / Auto (default) |
| Player 2 | Off / On |
| Respawn | Lose a life / At partner |
| When close | Stay split (default) / One screen: the two share Mario's picture while they are close together and Luigi is in it; the screen splits when they move apart or Luigi turns his camera |

60 fps draws the scene twice per frame. Auto, the default: 60 fps until three frames run late close together, then 30 fps for ten seconds. Game still slow in a heavy galaxy? Pick 30 fps.

Frame times on a real Wii: build with `python scripts/build.py wbfs -D MP_PROFILE`. The pause menu then shows CPU, drawing and GPU wait per frame, with and without player 2.

## Build

Windows (Git Bash) or Linux, Python 3. The steps below name the Windows files; Linux, step by step from a fresh clone: [docs/linux.md](docs/linux.md) (run on Arch Linux).

Need:
1. Super Mario Galaxy USA image (RMGE01). Yours.
2. [Petari](https://github.com/SMGCommunity/Petari) cloned to `Petari/`. Build once: `python configure.py --version RMGE01`, then `ninja`. Gives compiler, headers, symbols.
3. [Kamek](https://github.com/Treeki/Kamek) at `tools/kamek/Kamek.exe`.
4. [wit](https://wit.wiimm.de/) under `tools/wit/`.
5. Game DATA partition extracted to `build/smg1`. Copy its untouched `sys/main.dol` to `build/main.orig.dol`. The build checks it: it must be the USA revision 0 DOL.

Then:

```sh
python scripts/build.py          # build/main.dol, also copied into build/smg1
python scripts/build.py wbfs     # out/wbfs-own-save/Super Mario Galaxy Multiplayer [RM1EMP]/RM1EMP.wbfs
```

`wbfs` refuses debug options. Wii image is release only (or `-D MP_PROFILE`).

## Play

- **Wii:** copy the `Super Mario Galaxy Multiplayer [RM1EMP]` folder to the USB drive's `wbfs` folder. Start from USB Loader GX. Video mode "Disc default". Ocarina off. Video patch off. First time on a Wii: [docs/wii-first-session.md](docs/wii-first-session.md).
- **Dolphin:** open the WBFS. Set up two emulated Wii Remotes with Nunchuks.

Disc ID is RM1EMP (how loaders list it), title ID RM1E. **The mod has a save of its own** (since 2026-12-18): a Wii and Dolphin keep saves by title ID, so the mod starts with an empty file select and the original game's save stays untouched. The loader's settings per game go by the disc ID: set them again for the new ID. Not yet tried on a real Wii. An image from before that date (disc ID RMGEMP) uses the original game's save: do not play it any more.

## Known limits

- Luigi has no voice of his own, by decision: he speaks with the save character's voice (Mario's), and his talks show their dialogue boxes like Mario's. (A second voice does not fit the game's audio memory in most stages.)
- The screen stays split while Luigi talks: the talk's camera shows in his half. While Mario talks, the whole screen shows it.
- The manta ray's tutorial and the talks around its race are Mario's: Luigi gets his own ray once the race runs.
- A race's judge places each player a little differently from the game's own rule (by the feet, with no off-rail rule); races run to their finish with either player, and a lost race is the game's retry for both.
- Lens flares off while split. Screen blur and depth of field off while split.
- Every boss fight has been run to its end in a test, Grand Stars included, with either player attacking and taking the star.
- Not yet shown on a real Wii in a valid test (the sessions of December 2026 do not count). To check there ([docs/WIP.md](docs/WIP.md), "Real Wii checks"): boot and play, frame rate, memory over a long session, the HOME menu closing.

Status and next steps: [PLAN.md](PLAN.md). What works and how far it is tested: [docs/features.md](docs/features.md). Open work: [docs/WIP.md](docs/WIP.md).

## Layout

In the repository:

| Path | What |
|---|---|
| `src/` | The mod. C++, CodeWarrior GC/3.0a3, Petari headers. One file per behaviour (table in `docs/architecture.md`). `src/debug/`: scripted tests and other debug-only code (debug builds only). |
| `include/mp.hpp` | Shared state (`MpState`), memory layout, declarations. |
| `include/kamek.h` | Kamek hook macros. |
| `include/petari.hpp` | Makes Petari's headers fit the mod (nerve objects declared, not defined). |
| `scripts/build.py` | Compile, link into `main.dol` with Kamek, pack WBFS. |
| `scripts/dolphin-test.sh` | Test run in a Dolphin with its own profile. Log and frame dumps. |
| `scripts/window.py` | Puts the test Dolphin's window on the biggest display. Called by `dolphin-test.sh`. |
| `scripts/frames.py` | Contact sheet of dumped frames. |
| `scripts/sweep.sh` | Load galaxies one after another. |
| `scripts/fuzz.sh` | Both players play at random in each galaxy named: a search for crashes and broken two-player rules. |
| `scripts/check_hooks.py` | Checks every hook against the untouched `main.dol`. |
| `tests/round.sh`, `tests/judge.sh` | Run the list of scripted tests (`tests/round.txt`: one build and one Dolphin run each), then judge each by its log lines. |
| `scripts/sandbox.sh` | Separate workspace for a parallel test agent. |
| `scripts/agent-watch.sh` | Says when a sandbox has gone quiet. |
| `scripts/stagedata.py`, `stageobjects.py`, `stagesurvey.py`, `camareas.py`, `collision.py` | Read the game's stage archives: what a galaxy places, where an object appears, counts over all stages, camera areas, a model's collision by kind of floor and wall. |
| `docs/README.md` | Index of the docs and reading order. |
| `docs/architecture.md` | How the mod works. |
| `docs/features.md` | What is done and what was tested. |
| `docs/WIP.md` | Open work, and what was left as it is (decided). |
| `docs/testing.md` | How to test. Build options. Log format. Pass rules. |
| `docs/test-recipes.md` | Test commands known to work. |
| `docs/checklist.md` | Test checklist per game system. Galaxy sweep results. |
| `docs/history.md` | Findings per session, user reports, past agents. |
| `docs/wii-first-session.md` | What to check, in order, the first time on a real Wii. |
| `docs/linux.md` | Setting the project up on Linux, from a fresh clone, and working on it there. |
| `docs/design/` | Designs of the larger features (cannon, glow, star bits, talk prompts). |
| `docs/wii-audit.md` | Real-Wii audit: hardware differences, memory per galaxy, frame time. |
| `PLAN.md` | Where we are, next steps. |
| `CLAUDE.md` | Rules and commands for coding agents. |

Not in the repository (set up per machine, see "Build" and `CLAUDE.md`):

| Path | What |
|---|---|
| `Petari/` | Decompilation: compiler, headers, symbols. |
| `tools/` | Kamek and wit. |
| `Game/` | Your disc image. |
| `build/` | Extracted game (`build/smg1`), build output, Dolphin test profile, test results. |
| `out/wbfs-own-save/` | The Wii image. |
| `agents/` | Sandboxes of parallel agents. |

## Credits

- [Petari](https://github.com/SMGCommunity/Petari): Super Mario Galaxy decompilation. Headers and symbols.
- [Kamek](https://github.com/Treeki/Kamek): linker and hook macros (`include/kamek.h`).

Not affiliated with Nintendo. No Nintendo code or assets in this repo.

## License

Copyright (C) 2026 Max Greene. smg-coop is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version. See [LICENSE](LICENSE).

`include/kamek.h` is adapted from [Kamek](https://github.com/Treeki/Kamek), which is under the MIT license in [LICENSE-MIT](LICENSE-MIT). Super Mario Galaxy, which every built `main.dol` and image contains, is Nintendo's and is not covered.
