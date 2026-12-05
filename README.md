# smg-coop

Local 2-player co-op for Super Mario Galaxy (Wii, USA, RMGE01). Mario on Wii Remote 1. Luigi on Wii Remote 2. Side-by-side split screen. Runs on a real Wii (USB Loader GX) and in Dolphin.

No game files here. Bring your own disc image.

## What it does

- **Luigi plays.** Second full character in every stage. Flies in with Mario at stage start.
- **Split screen.** Off, 30 fps or 60 fps per half. Full screen in cutscenes.
- **Own HUD each.** Life meter, lives counter, air meter. Coins, star bits and stars shared.
- **Respawn at partner.** A death costs that player one life. Player returns above where partner last stood. Luigi out of lives sits out the stage.
- **Teleport.** Button 1 jumps to partner.
- **Solid players.** Mario and Luigi push each other. No walking through.
- **Enemies see both.** Enemies, bosses and hazards go for the nearer player.
- **Stage objects react to both.** Switches, collapsing tiles, invisible walls, black holes, power-ups.
- **Settings page.** In pause menu.

## Controls

| Input | Action |
|---|---|
| Wii Remote 1 + Nunchuk | Mario |
| Wii Remote 2 + Nunchuk | Luigi |
| Button 1 | Teleport to partner |
| D-pad left/right, Wii Remote 2 | Turn Luigi's camera |
| + then button 2, Wii Remote 1 | Multiplayer settings |

Settings (D-pad up/down picks, left/right changes):

| Setting | Values |
|---|---|
| Split screen | Off / 30 fps / 60 fps |
| Player 2 | Off / On |
| Respawn | Lose a life / At partner |

60 fps draws the scene twice per frame. Game slows down in a heavy galaxy? Pick 30 fps.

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

`wbfs` refuses debug options. Wii image is release only.

## Play

- **Wii:** copy the `Super Mario Galaxy Multiplayer [RMGEMP]` folder to the USB drive's `wbfs` folder. Start from USB Loader GX. Ocarina off. Video patch off.
- **Dolphin:** open the WBFS. Set up two emulated Wii Remotes with Nunchuks.

Game ID is RMGEMP. Save is separate from the original game's.

## Known limits

- Luigi cannot grab poles, vines, rides, launch stars or pipes. Mario uses one: Luigi rides along.
- Only Mario talks to characters. Luigi listens.
- Luigi touches a Power Star: Mario gets pulled onto it and takes it.
- Wii Remote 1's pointer aims through Mario's half only.
- Lens flares off while split. Bloom off while split.
- Luigi's half has no blue underwater tint yet.
- 60 fps: thin blue band can show at the split line on rippling water or ice.
- "Welcome to the Galaxy!" banner spans both halves.
- Untested: most bosses past Bowser 1, Dino Piranha and Kingfin. Bullet Bill homing on Luigi. Flip panels under Luigi. Bee flight meter.

Status and full checklist: [PLAN.md](PLAN.md).

## Layout

| Path | What |
|---|---|
| `src/` | The mod. C++, CodeWarrior GC/3.0a3, Petari headers. |
| `include/mp.hpp` | Shared state (`MpState`), memory layout, declarations. |
| `include/kamek.h` | Kamek hook macros. |
| `scripts/build.py` | Compile, link into `main.dol` with Kamek, pack WBFS. |
| `scripts/dolphin-test.sh` | Off-screen Dolphin test run. Log and frame dumps. |
| `scripts/sweep.sh` | Load galaxies one after another. |
| `scripts/sandbox.sh` | Separate workspace for a parallel test agent. |
| `docs/architecture.md` | How the mod works. |
| `docs/testing.md` | How to test. Log format. Pass rules. |
| `docs/test-recipes.md` | Test commands known to work. |
| `docs/research/` | Notes per game system. Addresses, risks. |

## Credits

- [Petari](https://github.com/SMGCommunity/Petari): Super Mario Galaxy decompilation. Headers and symbols.
- [Kamek](https://github.com/Treeki/Kamek): linker and hook macros (`include/kamek.h`).
- Nebula Co-Op: idea of aiming enemies at the nearer player.

Not affiliated with Nintendo. No Nintendo code or assets in this repo.
