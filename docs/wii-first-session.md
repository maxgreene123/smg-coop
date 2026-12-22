# First session on a real Wii

What to check, in order, the first time the mod runs on the user's Wii. From the real-Wii audit of 2026-12-06 (agent `wii`; findings in [history.md](history.md), "Session 5", and [wii-audit.md](wii-audit.md)). Nothing here has run on a Wii yet. The shorter standing list is in [WIP.md](WIP.md), "Real Wii checks".

## The build

- `python scripts/build.py wbfs -D MP_PROFILE`: a release build with the frame times in the pause menu. Only when the user asks, and never while a Dolphin has the WBFS open (`CLAUDE.md`, hard rule 2).
- Since 2026-12-18 `wbfs` writes `out/wbfs-own-save/Super Mario Galaxy Multiplayer [RM1EMP]/RM1EMP.wbfs`: disc ID RM1EMP, title ID RM1E, so the mod keeps a save of its own and starts with an empty file select. **Not yet tried on a Wii.** First check of the next session: it boots from USB Loader GX (a new ID: set the game's loader settings again, IOS 249, video patch off, Ocarina off), a new file saves, and after a restart the file is there and the original game's save is as it was. If it does not boot or does not save: `python scripts/build.py wbfs-shared -D MP_PROFILE -D MP_DIAG` writes the image as before (`out/wbfs/`, RMGEMP, the original game's save), which is known to boot.
- The release starts in "Split screen: Auto" (60 fps while the Wii keeps up, 30 fps for ten seconds after three slow frames).
- The build refuses a `build/main.orig.dol` that is not the USA revision 0 DOL (SHA-1 `9a71008ae1ee9010e267fa67d1f0b0d4f0e895dd`): every hook address is for that DOL.

## If it crashes or hangs

The first run on the user's Wii (2026-12-10, the image of commit 7b482e9) went black after the new file's opening cutscene, and again on every later start of that file. Dolphin does not show the fault, so the Wii has to say where it is. Three aids (`src/crash.cpp`):

1. **The crash screen.** The game has one of its own (white text on black: the kind of fault, `SRR0`, `DSISR`, `DAR`, the registers, a stack trace). On a normal copy of the game it only appears after a button code; the mod shows it at once. With an older image, enter the code at the black screen on either Wii Remote, one press after the other: D-pad up, down, left, right, A, then hold 1 and 2 together.
2. **The hang detector** (`-D MP_DIAG` builds only). When the game stops running frames for 8 seconds, the same screen appears, headed `SYSTEM RESET`. Do not keep the HOME menu open for longer than that in such a build.
3. **Safer starts** (`-D MP_DIAG` builds only). Buttons held on Wii Remote 1 from picking the file (or the star) until the stage shows: **1** = no player 2 at all, the game as it is; **2** = split screen Off; **B** = split screen at 30 fps.

Build for this: `python scripts/build.py wbfs -D MP_PROFILE -D MP_DIAG` (70.5 KB of code, 0x119E0, on the code of 2026-12-21).

What to do on the Wii, and what to write down or photograph:

| # | Do | Write down |
|---|---|---|
| a | Start the file as usual, both Wii Remotes on. Wait 15 seconds at a black or frozen picture. | Photos of the text screen from its top to its end: the text is longer than the screen, and a Wii Remote's D-pad up and down should scroll it (not tried on a Wii yet). No text after 15 seconds: say so |
| b | Start again holding **1** on Wii Remote 1 from the file select until the picture book or the stage shows. | Does play start (Mario alone)? Else a photo |
| c | Again holding **2**. | Does play start, both players on one screen? Else a photo |
| d | Again holding **B**. | Does play start, split at 30 fps? Else a photo |
| e | Again with Wii Remote 2 switched off until Mario can move, then switch it on. | Where it stops |

Reading the photo: `python -I scripts/where.py ADDRESS...` names the function at each address (`SRR0`, `LR`, and the stack trace's "LR Save" column). Addresses from `0x806C0000` up are the mod's and need the map of that very build: build the same commit with the same options first (`build/mod.map`). On a `SYSTEM RESET` screen `DSISR` and `DAR` hold the GPU's state (the header of `src/crash.cpp` says how to read them).

## USB Loader GX settings

- Video mode "Disc default". Video patch off. Ocarina off. Game IOS 249 (d2x).
- A forced video mode with a taller picture (480 EFB rows) leaves no room for the split-line patch on ripples: the mod then skips it and a few pixels of the other half can show at the split line on water. Keep "Disc default".
- Both Wii Remotes with Nunchuks.

## In order

| # | Check | What to write down |
|---|---|---|
| 1 | Boot from USB Loader GX with the settings above. Both Wii Remotes. | Boots or not; any freeze before the title |
| 2 | Frame times: in Gusty Garden 1 and 3, Honeyhive, Gold Leaf (CocoonEx), Toy Time 5, Beach Bowl and Bowser's Galaxy Reactor, pause and read the 2P and 1P lines, with Split screen set to 60 fps, Auto and 30 fps. | The three numbers (cpu, draw, gpu, in ms) and "slow" per galaxy and mode. If 30 fps is slow too, the logic (CPU) is the limit |
| 3 | A bloom area (Star Festival, Beach Bowl under water) at 60 fps; then at 30 fps. | Does it hold 60? At 30 fps, does the half not drawn this frame creep or blur? |
| 4 | At 60 fps: Mario's half, any model jumping for one frame. Luigi's half: water refraction, the underwater filter and Luigi's see-through box near the water surface show his own picture, not Mario's. | Where and what |
| 5 | Loopdeeloop and Bowser's Galaxy Reactor (least free MEM1), Good Egg 1 to 5 (least free MEM2): each loads. | A freeze while loading means out of memory: which stage |
| 6 | Luigi takes a Bee, Boo, Spring, Ice and Rainbow power-up. | His form changes; nothing freezes |
| 7 | HOME menu during the split: opens, closes, the picture comes back clean. Reset from the HOME menu restarts the game with default settings. | Opening is tested in Dolphin; closing could not be scripted |
| 8 | 4:3 and 480p on the TV. | Both halves and both HUDs in place |
| 9 | Wii Remote 2 idles into sleep, then wakes. | Luigi parks, then rejoins |
| 10 | One to two hours across many galaxies. | Any freeze on a stage load (out of memory) |

## Also worth a look (from WIP.md)

- Both pointers in their own halves: star bits, pull stars, cannons (Luigi aims with Wii Remote 2), bubbles.
- Luigi's talks that trigger events (shops, Hungry Lumas, Rosalina, Lubba).
- Pause from Wii Remote 2; A on Wii Remote 2 closes letters and the storybook.
- Fireball hits rumble the thrower's Wii Remote.
- Nunchuk 2 unplugged in play: the game's "connect the Nunchuk" window for about 2.5 seconds, the game held still, then play goes on without Luigi; plugged back in, Luigi comes back. Is the freeze's length right?
- Both players Boos at once (Boo's Boneyard's race): nothing freezes or flickers.
