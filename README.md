# smg-coop

Local 2-player co-op for Super Mario Galaxy (Wii, USA, RMGE01). Mario on Wii Remote 1. Luigi on Wii Remote 2. Side-by-side split screen. Runs on a real Wii (USB Loader GX) and in Dolphin.

No game files here. Bring your own disc image.

## What it does

- **Luigi plays.** Second full character in every stage. Flies in with Mario at stage start.
- **Split screen.** Off, 30 fps, 60 fps or Auto (60 fps, dropping to 30 for a while when frames run late). Full screen in cutscenes.
- **Own HUD each.** Life meter, lives counter, air meter. Coins, star bits and stars shared.
- **Respawn at partner.** A death costs that player one life. Player returns above where partner last stood. Luigi out of lives sits out the stage.
- **Solid players.** Mario and Luigi push each other. No walking through.
- **Enemies see both.** Enemies, bosses and hazards go for the nearer player.
- **Stage objects react to both.** Switches, collapsing tiles, invisible walls, black holes, power-ups.
- **Each player rides alone.** Launch stars, sling stars, pipes, poles, swings, vines: Mario and Luigi each use them on their own. One player per object at a time.
- **Either player takes the star.** Luigi touches a Power Star: Luigi gets the star-get. The other player celebrates beside them. (Grand Stars: the other player sits it out.)
- **Either player talks.** The player nearer to a character talks to it, with their own Wii Remote. The other one stands and listens.
- **Pointer in both halves.** Wii Remote 1's pointer aims through the camera of the half it is in.
- **2D sections.** Luigi's camera views them head-on, like Mario's.
- **Timers and counters in both halves.** Comet timer, purple coin counter.
- **Pull stars and cannons.** Mario aims; Luigi goes along and reappears beside Mario.
- **Settings page.** In pause menu.

## Controls

| Input | Action |
|---|---|
| Wii Remote 1 + Nunchuk | Mario |
| Wii Remote 2 + Nunchuk | Luigi |
| D-pad left/right, Wii Remote 2 | Turn Luigi's camera |
| + then button 2, Wii Remote 1 | Multiplayer settings |

Settings (D-pad up/down picks, left/right changes):

| Setting | Values |
|---|---|
| Split screen | Off / 30 fps / 60 fps / Auto |
| Player 2 | Off / On |
| Respawn | Lose a life / At partner |

60 fps draws the scene twice per frame. Game slows down in a heavy galaxy? Pick 30 fps, or Auto: 60 fps until three frames run late close together, then 30 fps for ten seconds.

Frame times on a real Wii: build with `python scripts/build.py wbfs -D MP_PROFILE`. The pause menu then shows CPU, drawing and GPU wait per frame, with and without player 2.

## Build

Windows, Git Bash, Python 3.

Need:
1. Super Mario Galaxy USA image (RMGE01). Yours.
2. [Petari](https://github.com/SMGCommunity/Petari) cloned to `Petari/`. Build once: `python configure.py --version RMGE01`, then `ninja`. Gives compiler, headers, symbols.
3. [Kamek](https://github.com/Treeki/Kamek) at `tools/kamek/Kamek.exe`.
4. [wit](https://wit.wiimm.de/) under `tools/wit/`.
5. Game DATA partition extracted to `build/smg1`. Copy its untouched `sys/main.dol` to `build/main.orig.dol`.

Then:

```sh
python scripts/build.py          # build/main.dol, also copied into build/smg1
python scripts/build.py wbfs     # out/wbfs/Super Mario Galaxy Multiplayer [RMGEMP]/RMGEMP.wbfs
```

`wbfs` refuses debug options. Wii image is release only (or `-D MP_PROFILE`).

## Play

- **Wii:** copy the `Super Mario Galaxy Multiplayer [RMGEMP]` folder to the USB drive's `wbfs` folder. Start from USB Loader GX. Ocarina off. Video patch off.
- **Dolphin:** open the WBFS. Set up two emulated Wii Remotes with Nunchuks.

Game ID is RMGEMP. Save is separate from the original game's.

## Known limits

- Cannons and pull stars are Mario's (aimed with Wii Remote 1's pointer). Luigi goes along: hidden while Mario travels, back beside Mario when Mario stands.
- Luigi on a ride or in a talk sees it through his own chase camera, not the ride's or the talk's camera. The screen stays split while Luigi talks.
- Two players at two different characters: only one gets the "A" prompt at a time.
- Pull stars and bubbles follow Wii Remote 1's pointer through Mario's camera only.
- Untested for Luigi: sling stars, vines, Star Ball, manta ray, bubbles, sling pods.
- Lens flares off while split. Bloom off while split: water has its blue tint by depth, not its glow.
- Rippling water or ice at the split line: a few pixels of the other half's picture can show in Luigi's half, and in both halves at 30 fps.
- Luigi can catch Bomb Boos (written, untested). The bomb timer per half is untested.
- Bosses tested: Bowser 1, Dino Piranha, Fiery Dino Piranha, Kingfin, Topmaniac; intros of Major Burrows and Bowser 3. The others are untested. So are Bullet Bill homing on Luigi and the Bee flight meter running down.

Status and next steps: [PLAN.md](PLAN.md). What works and how far it is tested: [docs/features.md](docs/features.md). Open work: [docs/WIP.md](docs/WIP.md).

## Layout

In the repository:

| Path | What |
|---|---|
| `src/` | The mod. C++, CodeWarrior GC/3.0a3, Petari headers. One file per behaviour (table in `docs/architecture.md`). `debug*.cpp`: scripted tests, debug builds only. |
| `include/mp.hpp` | Shared state (`MpState`), memory layout, declarations. |
| `include/kamek.h` | Kamek hook macros. |
| `include/petari.hpp` | Makes Petari's headers fit the mod (nerve objects declared, not defined). |
| `scripts/build.py` | Compile, link into `main.dol` with Kamek, pack WBFS. |
| `scripts/dolphin-test.sh` | Test run in a Dolphin with its own profile. Log and frame dumps. |
| `scripts/window.py` | Puts the test Dolphin's window on the biggest display. Called by `dolphin-test.sh`. |
| `scripts/frames.py` | Contact sheet of dumped frames. |
| `scripts/sweep.sh` | Load galaxies one after another. |
| `scripts/sandbox.sh` | Separate workspace for a parallel test agent. |
| `scripts/agent-watch.sh` | Says when a sandbox has gone quiet. |
| `scripts/stagedata.py`, `stageobjects.py`, `stagesurvey.py` | Read the game's stage archives: what a galaxy places, where an object appears, counts over all stages. |
| `scripts/player_sites.py` | Counts the game's single-player calls. Writes `docs/player-sites.md`. |
| `docs/README.md` | Index of the docs and reading order. |
| `docs/architecture.md` | How the mod works. |
| `docs/features.md` | What is done and what was tested. |
| `docs/WIP.md` | Open work. |
| `docs/testing.md` | How to test. Build options. Log format. Pass rules. |
| `docs/test-recipes.md` | Test commands known to work. |
| `docs/checklist.md` | Test checklist per game system. Galaxy sweep results. |
| `docs/history.md` | Findings per session, user reports, past agents. |
| `docs/research/` | Notes per game system. Addresses, risks. |
| `PLAN.md` | Where we are, next steps. |
| `CLAUDE.md` | Rules and commands for coding agents. |

Not in the repository (set up per machine, see "Build" and `CLAUDE.md`):

| Path | What |
|---|---|
| `Petari/` | Decompilation: compiler, headers, symbols. |
| `tools/` | Kamek and wit. |
| `Game/` | Your disc image. |
| `build/` | Extracted game (`build/smg1`), build output, Dolphin test profile, test results. |
| `out/wbfs/` | The Wii image. |
| `agents/` | Sandboxes of parallel agents. |

## Credits

- [Petari](https://github.com/SMGCommunity/Petari): Super Mario Galaxy decompilation. Headers and symbols.
- [Kamek](https://github.com/Treeki/Kamek): linker and hook macros (`include/kamek.h`).

Not affiliated with Nintendo. No Nintendo code or assets in this repo.
