# First session on a real Wii

What to check, in order, the first time the mod runs on the user's Wii. From the real-Wii audit of 2026-12-06 (agent `wii`; findings in [history.md](history.md), "Session 5", and [research/wii.md](research/wii.md)). Nothing here has run on a Wii yet. The shorter standing list is in [WIP.md](WIP.md), "Real Wii checks".

## The build

- `python scripts/build.py wbfs -D MP_PROFILE`: a release build with the frame times in the pause menu. Only when the user asks, and never while a Dolphin has the WBFS open (`CLAUDE.md`, hard rule 2).
- The release starts in "Split screen: Auto" (60 fps while the Wii keeps up, 30 fps for ten seconds after three slow frames).
- The build refuses a `build/main.orig.dol` that is not the USA revision 0 DOL (SHA-1 `9a71008ae1ee9010e267fa67d1f0b0d4f0e895dd`): every hook address is for that DOL.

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
