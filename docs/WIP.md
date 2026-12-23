# Work in progress

Open work, most important first. Status and next steps: [PLAN.md](../PLAN.md). What is done: [features.md](features.md). Checklist by game system: [checklist.md](checklist.md). Debug options named below: [testing.md](testing.md).

Numbers stay with their item. A finished item leaves this file (its evidence goes to `features.md` and `checklist.md`); a new item takes the next free number.

## Broken or half done

| # | What | Where | Notes |
|---|---|---|---|
| 58 | The mod's own save, to be tried on the Wii. `wbfs` gives the image its own title ID (disc ID RM1EMP; ticket and TMD RM1E, signed anew by `wit`), so its save is apart from the original game's. It is the only image the build makes: `wbfs-shared`, with the original game's save, was dropped on 2026-12-22 (the owner's decision) | `scripts/build.py` (`GAME_ID`) | The user: boots from USB Loader GX (loader settings again for the new ID), a new file saves and is there after a restart, the original save is untouched ([wii-first-session.md](wii-first-session.md), "The build") |

## Written, not tested

| # | What | How to test |
|---|---|---|
| 26 | Wii Remote 2 connect and disconnect in play | A real remote. In Dolphin the random-play test drops Wii Remote 2 out at random moments, for 2 frames to 4 seconds (`mpPadConnected` answers no): Luigi parks and comes back wherever he is; in the middle of his talk too (`m-talk-drop`). The game's own connect and extension callbacks, kept off the remote swap since 2026-12-11, only a Wii runs |
| 28 | Auto split mode on a real Wii (the default) | Dolphin never misses a frame |
| 37 | Star Ball courses and manta ray races with real tilt, each player on their own ride (`rides.cpp`). By script (2026-12-18; rides put along the course, the goal's own code fires): Rolling Green with both balls in the goal hole in either order, Rolling Gizmo, Melty Molten's ball, Loopdeeloop and Loopdeeswoop finished by either player first, each with the star taken (`r07` to `r09c`). A rider who goes down or drops out (Wii Remote 2 off) while the hole holds their ball: the hole lets it go and takes the other (`r07c-star-ball-goal-rider-down`, `r07d-star-ball-goal-rider-away`). Both rays raced through Loopdeeloop's whole course and most of Loopdeeswoop's by a script that tilts and presses A (`r06c-manta-ray-raced`, `r06d-loopdeeswoop-raced`): Luigi's camera stays behind him and he never leaves his picture | Needs real tilt: play them |
| 39 | Fireball hit rumble felt; power-up music heard | Real Wii. The log says Wii Remote 2 rumbles |
| 53 | Luigi's camera clear of walls, judged by eye | Play in a tight place (a corridor, Baron Brrr's arena). The function test and the camera rows pass. 24 pictures of random play in Baron Brrr's arena looked at on 2026-12-22: no wall cut open in his half; swimming right beside a wall that stands between him and his camera he fills the half for a moment (the camera is held 5 % of its distance away until it has turned) |
| 55 | Luigi's camera in camera areas (`split.cpp`), what is left. Two differences from the game's rule inside a tower area's room, left as they are unless they bother in play: the D-pad turns his camera smoothly (2.5 degrees a frame, as everywhere) where the game's goes in 45 degree steps, and C puts it behind him (then the edge holds it) where the game's eases to the line. Not taken over, because his own camera does as well there or no play reaches them: planet and follow cameras (`CAM_TYPE_FOLLOW`, `RAIL_FOLLOW`, planets), `FRONT_AND_BACK`, `RAIL_WATCH`, `OBJ_PARALLEL`, `GROUND`, `MEDIAN_PLANET`, the areas for flight and gravity capture, and the cameras named by a floor's code (`g:` chunks: the ones that differ from the area's hold the level tool's default). The first-person view works inside an area too (`y-camfp`: it starts, looks round, and his camera eases back to the area's line; Mario's is refused by the game where the area says so, Luigi's never). Also open: the cost per frame on a Wii (one pass over the stage's camera areas; a tower adds two matrix products, a sine and a cosine) | Play stages with such areas (`python -I scripts/camareas.py` lists them). Frame times: `MP_PROFILE` |
| 72 | Nunchuk 2 unplugged in play, for real. Since 2026-12-21 the game's own "connect the Nunchuk" window (CONT_01) shows from 90 to 240 frames after it went (about 2.5 s, the game held still for both, as the game does for Wii Remote 1's), then play goes on with player 2 parked until it is back (`input.cpp`). Dolphin's test remotes keep their Nunchuks: `m-nunchuk2` fakes the unplug by the remote's flag. The 2.5 s freeze is a judgement call the user may change (shorter, longer, none) | A real Wii: unplug Nunchuk 2 in play, plug it back in |
| 74 | The settings kept with the save file, on a Wii (`settings.cpp`, 2026-12-22). In Dolphin: the flag byte goes through the game's writer and reader (`m-settings`), is in `GameData.bin` after a save and gives the settings back on a later start (`MP_DEBUG_SETTINGS=2`, then `=3`). The file select's own load (a real file picked with the pointer) was not scripted: the test calls the function the file select calls | A real Wii: change a setting, take a star or save from the pause menu's "Quit", turn the console off; the setting is there after the file is picked again. A new file has the defaults. |

## Not started

| # | What | Notes |
|---|---|---|
| 63 | Wii Remote 2's speaker sounds: since 2026-12-12 the speaker sounds played for player 2 go to Wii Remote 2 (`input.cpp`). Never heard: Dolphin's test remotes have no speaker | A real Wii: Luigi's spin chimes from Wii Remote 2, Mario's from Wii Remote 1 |

## Left as they are (decided)

- The faults reported from the Wii on 2026-12-09 and 10 (old rows 57, a black screen or crash as the screen splits after a cutscene, and 59, Mario's camera "rotates weird") are dropped: the owner said on 2026-12-22 that those sessions were not a valid test. Neither was ever reproduced in Dolphin. The fixes made while looking for them stay. What was checked and ruled out: `git show b82c80c:docs/WIP.md`. A new report from a valid session gets a new row.
- Luigi has no voice of his own, by the owner's decision (2026-12-06, repeated 2026-12-08); his talks show their dialogue boxes. A second voice does not fit the audio memory (ARAM) in most stages: the stage hangs while loading. Closed: do not reopen.
- Single player with the mod is not the original byte for byte: player 2 and both characters' power-up archives are always loaded. The real-Wii audit found room in every stage ([wii-audit.md](wii-audit.md), section 1.4).
- Bloom in player 2's half is the effect of the bloom area player 1 is in, except the sea's underwater bloom: player 2's own area was cut for code size ([design/glow.md](design/glow.md)).
- A Hungry Luma enters feeding mode only near player 1 or in its guidance area: the game's rule.
- A race judge's place check differs a little from the game's: the mod tracks the feet and has no off-rail rule (2026-12-21, builder `races`). The game's rule (`PlayerRacer::updateRacer`) uses the body's centre, refuses a step over 10000 unless the rail points' `point_arg0` match, and counts the goal only within 100 of the end with the centre crossing the goal's plane. On the penguins' ring (start and end 14 apart) a centre 10 past the end reads as the rail's start, so a jump into the finish never counts. A faithful version needs the game's own run once per player in that player's scope (+24 bytes of state) and scripts that come to the finish in steps of 50. None was seen to break play.

## Real Wii checks (user)

The first session, in order, with the build and what to write down: [wii-first-session.md](wii-first-session.md). In short:

1. Boots from USB Loader GX (video "Disc default", video patch off, Ocarina off, IOS 249). Both remotes.
2. Frame times with `python scripts/build.py wbfs -D MP_PROFILE`: pause and read the 2P and 1P lines (cpu, draw, gpu in milliseconds; slow = frames that took too long) in Gusty Garden 1 and 3, Honeyhive, Gold Leaf, Toy Time 5, Beach Bowl, Bowser's Galaxy Reactor, at 60 fps, Auto (the default) and 30 fps.
3. Bloom areas (Star Festival, Beach Bowl under water): 60 fps held? At 30 fps the half not drawn must not creep or blur.
4. Mario's half at 60 fps: any model jumping for one frame. Luigi's half: refraction, the underwater filter and his see-through box near the water surface show his own picture.
5. Loopdeeloop, Bowser's Galaxy Reactor, Good Egg 1 to 5 load (the tightest memory).
6. Luigi takes each power-up: Bee, Boo, Spring, Ice, Rainbow. Bee: fly until the meter is empty. Both players Boos at once (Boo's Boneyard's race): nothing freezes or flickers (until 2026-12-21 the Boo skin's draw buffer had room for one model: a silent heap write on a Wii).
7. HOME menu over the split: opens, closes, the picture comes back clean; Reset from it.
8. 4:3 and 16:9, 480p.
9. Wii Remote 2 sleeps and wakes: Luigi parks and rejoins.
10. 1 to 2 hours across many galaxies. Freeze on a stage load means out of memory.
11. Luigi alone on a launch star, a sling star, a pipe, a pole, a swing, a vine, a warp pad. Mario's picture must not move.
12. Luigi in a cannon: his half shows the aim view; he aims with Wii Remote 2 and fires with A.
13. Luigi takes a Power Star: both celebrate. Luigi talks to a Toad (A on Wii Remote 2); two players at two characters each get a prompt.
14. Star bits with each pointer in its own half: shooting and collecting.
15. Pull stars: Luigi points Wii Remote 2 at a pull star in his half and holds A. Mario on a pull star: Luigi stays. Both at once.
16. A dive in a deep sea (Kingfin's galaxy, Sea Slide): both halves show the scene; the sea's glow in the half of the player under water.
17. Rippling water or ice at the split line, 60 and 30 fps: no band in either half.
18. A speed-run comet and a purple coin comet: timer and counters in each half. A comet that runs out of time: one miss, then a retry.
19. Pause with Wii Remote 2's +.
20. Ghostly Galaxy 3: Luigi spins a Bomb Boo and swings it (lower priority: catching and holding one passed in Dolphin).
21. Rolling Green: each player on a Star Ball of their own. Tilting Wii Remote 2 moves only Luigi's ball. A player who falls comes back above their ball at the partner's and rides on. The first ball in the goal hole lets the star out.
22. Loopdeeloop: Luigi rides along through the coach's talk and the count-down; when the race starts he has a ray beside Mario's (Wii Remote 2: A, roll, shake to jump). Frame times there (`MP_PROFILE`): two rays at speed in a split picture. A fall starts the race again.
23. Wii Remote 2's speaker: Luigi's spin chimes from it, Mario's from Wii Remote 1's. A Hungry Luma fed with Wii Remote 2 rumbles Wii Remote 2.
24. Setting "When close: One screen" (pause, button 2): one picture while the two are together, split when they part or Luigi turns his camera. Do the cuts feel right? Frame times together against split.
25. A ground pound shakes only the half of the player who made it.
26. Nunchuk 2 unplugged in play: the game's "connect the Nunchuk" window for about 2.5 s, the game held still, then play goes on without Luigi; plugged back in, Luigi comes back (row 72). Is the freeze's length right?
27. The settings (pause, button 2 on either Wii Remote; the pause menu shows "Press 2: Multiplayer"): change one, save (a star, or "Quit" and save), power off; the setting is back after picking the file (row 74).
28. Luigi's camera in the Comet Observatory (tower areas with room): it stays where it is while he walks a part of the way round, the D-pad turns it, and it follows round once he is far enough to the side (row 55). Does it feel like Mario's there?

## Limits to watch

- Code room, release: 71.8 KB of 80 KB (0x11F60 of 0x14000, 2026-12-22 evening; the build prints the exact size). It was 69.9 KB (0x11780) at commit 07c7099; the size pass of 2026-12-21 took 3264 bytes off (0x10AC0), that day's WIP work added 1.5 KB back (0x11180 at bbf21dc), and the settings in the save file and the tower camera's room 384 bytes each, the two fixes of that afternoon 64 more (0x114C0 at b82c80c); the evening's rarer camera areas, Wii Remote 2 in the Library and result screens, the squash and the pulled camera 2.7 KB. With `MP_PROFILE` and `MP_DIAG`: 74.1 KB (0x12880). The room was 64 KB until 2026-12-12 (the state block moved up 16 KB: that much less MEM1 heap for the game, against 732 KB free in the tightest stage); debug builds have 96 KB. Where the next kilobytes could come from, and why they are not easy: "Looked at and left" in `history.md`.
- How the code grew: 42.6 KB after the size work of 2026-12-06 morning; the merges of the evening (talk prompts, cannons, glow, star bits and feeding, rides, the audit's fixes, the nine gaps) added the rest. Debug builds have their own, larger room (80 KB: `MP_DEBUG_STATE_ADDR` in `include/mp.hpp`), so a scripted test does not have to fit under the release limit.
- `MpState`: 4 KB room.
- Memory per stage (Dolphin = Wii, measured by the audit): player 2 costs about 1 MB of MEM1 scene heap and 41-158 KB of MEM2. Least free: MEM1 in Loopdeeloop 1 (732 KB), Bowser's Galaxy Reactor (846 KB); MEM2 in Good Egg 1, 4, 5 and 6 (687 KB; 728 KB without the mod); file cache in Gusty Garden 1 (790 KB). Free memory does not shrink during play. The second "A" prompt costs 4.3 KB of heap in stages with characters. Player 2's manta ray costs 20 KB of MEM1 (Loopdeeloop then has 691 KB free in a debug build, whose code room takes 32 KB more than the release's), player 2's Star Ball 10 KB (measured 2026-12-12).
- Bloom at 60 fps split costs about 2-5 ms of GPU time a frame on a Wii (the audit's estimate): bloom stages will likely drop to 30 fps under Auto. If `MP_PROFILE` shows that, skip bloom while both halves are drawn each frame, or make `MP_DEBUG_GLOW_OFF` a setting.
- By design: a respawn puts the player at the partner even when the partner is far outside a boss arena.
