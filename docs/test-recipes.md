# Test recipes that are known to work

Build with `python scripts/build.py -D MP_DEBUG -D MP_DEBUG_STAGE=<Galaxy> <options>`, then `UNTIL='<Until>' FRAMES=<Frames> sh scripts/dolphin-test.sh run LIMIT`.

- **Until**: the run stops one second after a log line matches it (`grep -E`). Every scripted test logs `[mp] test done: <name>` once its last step and its last log window are over; a row with no script gets `-D MP_DEBUG_END=N`, which logs `[mp] test done: t=N`. The script's last line says why it stopped: `stopped: a log line matched ...` is the normal end; `stopped: time limit` means the test did not get that far (rerun it longer, or it is stuck: read the log).
- **Limit**: seconds, only the upper limit. Generous on purpose: the run ends at the marker. With several other test Dolphins running, a run takes about half as long again as alone.
- **Frames**: `0` where the pass is judged from the log alone: about three times faster (the regression: 22 s instead of 64 s, same `[mp]` lines). `1` where the pass names frames (contact sheets).
- The test Dolphin runs unthrottled. With frame dumps, `t=0` is about dumped frame 175 (it was 400 before 2026-12-06, when the debug stage loaded 300 frames after the title screen instead of 60): frame ≈ t + 175.

How to read a run, the options and the log lines: [testing.md](testing.md). Each row: the stage goes in `-D MP_DEBUG_STAGE=`, the options after it. One row per build. When a test passes for the first time, add its row here, with its Until.

Example, the first row: `python scripts/build.py -D MP_DEBUG -D MP_DEBUG_STAGE=EggStarGalaxy -D MP_DEBUG_FEATURES`, then `UNTIL='test done: features' FRAMES=0 sh scripts/dolphin-test.sh run 100`.

## Players, lives, respawn

After any change to players, lives, respawn, input or the frame loop: the first row.

| Test | Stage | Options | Until | Frames | Limit | What a pass shows |
|---|---|---|---|---|---|---|
| Regression | EggStarGalaxy | `-D MP_DEBUG_FEATURES` | `test done: features` | 0 | 100 | The six steps in `docs/testing.md` |
| Players are solid | EggStarGalaxy | `-D MP_DEBUG_COLLIDE` | `test done: collide` | 0 | 100 | `collide: 80 apart` within 10 frames of `put inside`; walking in: never under about 69 apart, player 1's position changes |
| Both fall in a pit | EggStarGalaxy | `-D MP_DEBUG_PIT` | `test done: pit` | 0 | 100 | t=1106: player 1 about 250 above the ground where player 2 stood (y≈-12838), t=1111: player 2 likewise; lives 3/3; no further `down` lines |
| Fly-in landing on a small platform | HellProminenceGalaxy | `-D MP_DEBUG_SPLIT=2 -D MP_DEBUG_END=1200` | `test done: t=1200` | 0 | 100 | `player 2 joins` (t≈914), then `player 2 missed the landing spot: put above player 1`; no `p2 life 2` line after it (before 2026-12-06: `p2 life 2` t≈984, `life 1` t≈1003, `player 2 down`: Luigi came down past the platform's edge into the lava) |

## Cutscenes, stars, talk

| Test | Stage | Options | Until | Frames | Limit | What a pass shows |
|---|---|---|---|---|---|---|
| Cutscene | EggStarGalaxy | `-D MP_DEBUG_STORY=1` | `test done: story 1` | 0 | 100 | `player 2 sits out the cutscene`, parked t=1200-1320, `player 2 joins` about 30 frames after |
| Conversation | EggStarGalaxy | `-D MP_DEBUG_STORY=2` | `test done: story 2` | 0 | 100 | player 2 stays put while the stick is pushed (t=1240-1360), jumps at t=1420 |
| Mario takes the star | EggStarGalaxy | `-D MP_DEBUG_STORY=3 -D MP_DEBUG_STORY_STAR_HERE -D MP_DEBUG_STORY_WHO=1` | `test done: story 3` | 1 | 150 | `player 2 celebrates the star too`, `star get started`, then the dome (the marker comes 2 seconds into it); frames: full screen, Mario with the star and Luigi beside him in the same pose, "You got a Star!" |
| Luigi takes the star | EggStarGalaxy | `-D MP_DEBUG_STORY=3 -D MP_DEBUG_STORY_STAR_HERE` | `test done: story 3` | 1 | 150 | `player 1 celebrates the star too`, `star get started`; frames: full screen, Luigi with the star, Mario beside him, "You got a Star!"; then the dome |
| Luigi talks | HoneyBeeKingdomGalaxy | `-D MP_DEBUG_TALK` (add `-D MP_DEBUG_TALK_WHO=1` for player 1) | `test done: talk` | 1 | 130 | `player 2 talks`, `busy 1 p2talk 1 \| p2 pose 1 \| p1 pose 1 listening 1 \| demo 1 split 1`, back to all 0 between talks; frames: split stays, text window on top, no "A Talk" prompt over Mario. With `_WHO=1`: no `player 2 talks`, `busy 1 p2talk 0 ... demo 1 split 0` while player 1 talks (the game's full-screen talk camera), `split 1` again between talks |

## Binds: launch stars, pipes, poles, swings, pull stars

Notes on bind tests and the vtable list: below, under "Binds". The bind test is over at t=2001, 300 frames after its last scripted step; for its log up to t=2400, add `-D MP_DEBUG_END=2401` and wait for `test done: t=2401`.

| Test | Stage | Options | Until | Frames | Limit | What a pass shows |
|---|---|---|---|---|---|---|
| Luigi binds: launch star | EggStarGalaxy | `-D MP_DEBUG_BINDS=0x8058FF8C -D MP_DEBUG_BINDS_X=-4631.0f -D MP_DEBUG_BINDS_Y=-17641.0f -D MP_DEBUG_BINDS_Z=-16400.0f` (add `-D MP_DEBUG_BINDS_WHO=1` for player 1) | `test done: binds` | 0 | 100 | `p2 ... bound 1` from t=1220, flight to (-9119 -15463 -2140), `bound 0` by t=1640; `p1` never moves, `bound 0 cam 0`; never `parked 1` |
| Luigi binds: pipe | EggStarGalaxy | `-D MP_DEBUG_BINDS=0x8057EFCC -D MP_DEBUG_BINDS_X=-5551.0f -D MP_DEBUG_BINDS_Y=-12109.0f -D MP_DEBUG_BINDS_Z=-17737.0f -D MP_DEBUG_BINDS_UP=250.0f` | `test done: binds` | 0 | 100 | `p2 ... bound 1` by t=1320, at (89384 -126008 -122807) by t=1440 (the paired pipe), `bound 0` by t=1500; `p1` as above |
| Luigi binds: swing | HoneyBeeKingdomGalaxy | `-D MP_DEBUG_BINDS=0x805BCE3C -D MP_DEBUG_BINDS_X=2860.0f -D MP_DEBUG_BINDS_Y=-3170.0f -D MP_DEBUG_BINDS_Z=2440.0f` | `test done: binds` | 0 | 100 | `p2 ... bound 1` by t=1320, z swinging around 2440; `p1` as above |
| Luigi binds: pole | KoopaJrShipLv1Galaxy | `-D MP_DEBUG_BINDS=0x805BB430 -D MP_DEBUG_BINDS_X=-20250.0f -D MP_DEBUG_BINDS_Y=4600.0f -D MP_DEBUG_BINDS_Z=-40250.0f -D MP_DEBUG_BINDS_UP=100.0f -D MP_DEBUG_BINDS_WALK=350.0f` | `test done: binds` | 0 | 100 | `bind request t=1250 ... : 1`, `p2 ... bound 1` at (-20250 4833 -40250) until t=1500, then `bound 0` on the far side; requests at t=1500-1501 answered `0` (no instant re-catch) |
| Pull star: player 2 alone | StarDustGalaxy | `-D MP_DEBUG_BINDS=0x80580AB0 -D MP_DEBUG_BINDS_BESIDE=700.0f -D MP_DEBUG_BINDS_POINT` | `test done: binds` | 0 | 110 | `p2 ... bound 1` from about t=1280, player 2 at the star (-1602 -20935 -19707) by t=1400, `bound 0` by t=1700, lands near (-3141 -20580 -19379); `p1` in place with `bound 0 cam 0`; player 2 never `parked 1` after `player 2 joins`. Passed in `agents/pullstar`; a main-folder run did not bind (notes, "Binds") |
| Pull star: player 1 alone | StarDustGalaxy | the row above and `-D MP_DEBUG_BINDS_WHO=1` | `test done: binds` | 0 | 110 | `p1 ... bound 1` from about t=1280, at the star by t=1400, `bound 0` by t=1700, lands near (-3138 -20552 -19405); player 2 stays on the start planet with `parked 0` (no second `player 2 joins`) |
| Pull star: both at once | StarDustGalaxy | the first pull star row and `-D MP_DEBUG_BINDS_WHO=3` | `test done: binds` | 0 | 110 | `p1 ... bound 1` and `p2 ... bound 1` at t=1280, both at the star at t=1400 (each 1 unit from it), both `bound 0` by t=1700, landed by t=1800 near (-3121 -20503 -19403) and (-3148 -20579 -19409); never `parked 1` (passed in the main folder too) |

## Enemies and bosses

The boss fights themselves: the group "Bosses" below. A boss test (`MP_DEBUG_BOSS_X/Y/Z` with no other scripted test) is over once both players have been in play for 1200 frames in a row (no cutscene, player 2 not parked) after the last spot: `test done: boss`.

| Test | Stage | Options | Until | Frames | Limit | What a pass shows |
|---|---|---|---|---|---|---|
| Enemy aiming | EggStarGalaxy (Octoomba) / KoopaJrShipLv1Galaxy (Magikoopa) | `-D MP_DEBUG_AIMING=0x80570B6C` / `=0x8056A510` (add `-D MP_DEBUG_AIMING_OFF` for the A/B run) | `test done: aiming` | 0 | 160 | phase 1 (t=1200+): `aimed p1 0 p2 40`, `face2` near 99; phase 2 (t=1800+): the other way round. On 2026-12-06 the count was 60 per line, same pattern. The `aim` lines hold " nrv ": grep `\[mp\] aim` in the whole log, not the filtered lines |
| Dino Piranha | EggStarGalaxy | `-D MP_DEBUG_BOSS_X=-8400.0f -D MP_DEBUG_BOSS_Y=-2559.0f -D MP_DEBUG_BOSS_Z=-37800.0f` | `test done: boss` | 0 | 150 | cutscene t≈1082-1442, player 2 joins after, `split 1` through the fight |
| Bowser | KoopaBattleVs1Galaxy | `-D MP_DEBUG_BOSS_X=1535.0f -D MP_DEBUG_BOSS_Y=-950.0f -D MP_DEBUG_BOSS_Z=-8702.0f -D MP_DEBUG_BOSS2_X=2288.0f -D MP_DEBUG_BOSS2_Y=700.0f -D MP_DEBUG_BOSS2_Z=-5913.0f -D MP_DEBUG_BOSS_P2_X=3595.0f -D MP_DEBUG_BOSS_P2_Y=5589.0f -D MP_DEBUG_BOSS_P2_Z=-5913.0f` | `test done: boss` | 0 | 200 | two cutscenes (player 2 sits out both), player 2 joins on Bowser's planet, `split 1` through the fight; `player 2 put apart, ~1800 units` then a `p2 life` drop about 1750 from player 1 (a shock wave) |
| Kingfin | SkullSharkGalaxy | `-D MP_DEBUG_BOSS_X=20.0f -D MP_DEBUG_BOSS_Y=5940.0f -D MP_DEBUG_BOSS_Z=20.0f -D MP_DEBUG_BOSS2_X=0.0f -D MP_DEBUG_BOSS2_Y=2900.0f -D MP_DEBUG_BOSS2_Z=100.0f` | `test done: boss` | 0 | 180 | cutscene t≈1023-1976, player 2 joins while both swim. With `FRAMES=1`: the split's first frames (about frame 2180) show both halves normal; before 2026-12-06 a still blue picture in player 1's half and a white one in player 2's, fading over 16 frames (notes, "Bosses") |

## Bosses

Recipes of the bosses agent (2026-12-06). All need a scenario: `-D MP_DEBUG_SCENARIO=N` after the stage. Frame numbers are for new runs (t=0 is about dumped frame 175). Where the pass needs more of the fight than `test done: boss` waits for, the row ends the run with `MP_DEBUG_END`. Players are idle: nobody damages a boss, so no later phase or defeat is tested. What starts each fight, the vtables and more: notes below, under "Bosses".

| Test | Stage | Options | Until | Frames | Limit | What a pass shows |
|---|---|---|---|---|---|---|
| King Kaliente | EggStarGalaxy, `-D MP_DEBUG_SCENARIO=3` | `-D MP_DEBUG_BOSS_X=30949.0f -D MP_DEBUG_BOSS_Y=22400.0f -D MP_DEBUG_BOSS_Z=-33723.0f` | `test done: boss` | 1 | 150 | `players put at the boss` t≈1026, `player 2 sits out the cutscene`, cutscene t≈1077-1502 (type 1), `player 2 joins`, `split 1` from t≈1532 to the end; frames from about 1700: King Kaliente in the lava in both halves, fireballs and coconuts |
| Bugaboom | HoneyBeeKingdomGalaxy, `-D MP_DEBUG_SCENARIO=3` | `-D MP_DEBUG_BOSS_X=-28810.0f -D MP_DEBUG_BOSS_Y=11000.0f -D MP_DEBUG_BOSS_Z=-26645.0f -D MP_DEBUG_END=2500` | `test done: t=2500` | 1 | 150 | cutscene t≈919-1158 (type 2), `player 2 joins` t≈1187, `split 1`; `p2 life` 2, 1, 0 (t≈1396, 1989, 2308) as Bugaboom walks over the idle players, `player 2 down: respawning at partner`, `life 3` (t≈2432); frames: Bugaboom in both halves |
| Kamella | StarDustGalaxy, `-D MP_DEBUG_SCENARIO=2` | `-D MP_DEBUG_BOSS_X=-23983.0f -D MP_DEBUG_BOSS_Y=-11010.0f -D MP_DEBUG_BOSS_Z=-44330.0f -D MP_DEBUG_END=3300` | `test done: t=3300` | 1 | 180 | cutscene t≈979-1641 (type 2), `player 2 joins` t≈1671 on the ship's deck near (-23305 -11083 -44269), `split 1`; `p2 life` 2, 1, 0 (t≈2005, 2637, 3256) from her magic, `player 2 down: respawning at partner`; frames: Kamella above the deck in both halves |
| Bowser Jr.'s airship | KoopaJrShipLv1Galaxy, `-D MP_DEBUG_SCENARIO=1` | `-D MP_DEBUG_BOSS_X=-454.0f -D MP_DEBUG_BOSS_Y=5800.0f -D MP_DEBUG_BOSS_Z=-47711.0f -D MP_DEBUG_END=3600` | `test done: t=3600` | 1 | 180 | cutscene t≈946-1645 (type 2, Bowser Jr.'s talk: A is pressed), `player 2 joins` t≈1674, `split 1`; frames from about 1875: the deck with Koopas in both halves, Bowser Jr.'s ship and its cannonballs in player 1's half; player 1's life 2 by about t=3500 |
| Bowser 2 | KoopaBattleVs2Galaxy, `-D MP_DEBUG_SCENARIO=1` | `-D MP_DEBUG_BOSS_X=-39300.0f -D MP_DEBUG_BOSS_Y=14850.0f -D MP_DEBUG_BOSS_Z=8150.0f -D MP_DEBUG_END=3700` | `test done: t=3700` | 1 | 200 | cutscene t≈917-1759 (type 2), `player 2 joins` t≈1899 on Bowser's planet (y≈18400), `split 1`; both lose health and respawn at the partner (`player 2 down` t≈2511 and t≈3500, `player 1 down` once between), no second `created` line; frames from about 2175: Bowser on the planet in both halves |
| Bouldergeist, and player 2 catches one of his Bomb Boos | PhantomGalaxy, `-D MP_DEBUG_SCENARIO=3` | `-D MP_DEBUG_BOSS_X=-35556.0f -D MP_DEBUG_BOSS_Y=-41650.0f -D MP_DEBUG_BOSS_Z=-18573.0f -D MP_DEBUG_BOSS_ACTOR=0x8055B204 -D MP_DEBUG_BINDS=0x80566BB4 -D MP_DEBUG_BINDS_BESIDE=150.0f -D MP_DEBUG_BINDS_FRAME=1700 -D MP_DEBUG_BINDS_NERVE=0x8069F3C4 -D MP_DEBUG_BINDS_NEAR=4000.0f -D MP_DEBUG_END=2400` | `test done: t=2400` | 1 | 240 | cutscene t=973-1404 (type 2), `player 2 joins` t=1433, `split 1`; `p2 life 2` t=1758 (his rocks); `bind: target ... at (-35549 -41628 -18775)` (an arena Boo, t≈1856), `bind t=1906: player 2 put on the target`, `bind t=1948: target caught (nerve 8069f3c4), 338 from player 1, 143 from player 2`; `nrv 0x8069f3c4` (Drift) in every `bind` line t=1966-2206 (about 260 frames); the Boo circles player 2 (centre of its positions 12 units from player 2, 406 from player 1), then Explosion `0x8069f3d0` and `p2 life 1` t=2213; frames about 2215-2415: the Boo's tongue runs from Luigi's hand, in both halves. Without `MP_DEBUG_END` the bind test's own marker comes at t=2001, before the catch is over |
| Tarantox | StarDustGalaxy, `-D MP_DEBUG_SCENARIO=3` | `-D MP_DEBUG_BOSS_X=-54513.0f -D MP_DEBUG_BOSS_Y=-27654.0f -D MP_DEBUG_BOSS_Z=-35278.0f -D MP_DEBUG_BOSS_ACTOR=0x8055D624 -D MP_DEBUG_BOSS_COCOON -D MP_DEBUG_END=2600` | `test done: t=2600` | 1 | 200 | gate cutscene t=932-1113 (type 2), `player 2 joins` t=1143 inside the planet (y≈-29450, 77 from player 1), `debug: Tarantox's cocoon breaks` t=1322, cutscene t=1326-1638 (boss nerves DemoBattle1stStart, ...JumpToPlayer, then Action1st `0x8069ee38` at t=1638), `player 2 joins` t=1688, `split 1`; `p2 life` 2 (t=1859), 1 (t=2248) from Tarantox's attacks; frames about 1420-2775: the web and Tarantox in both halves. At t≈2597 both players went down within a frame and the stage restarted (WIP): judge up to there |
| Bowser 3, from the restart point | KoopaBattleVs3Galaxy, `-D MP_DEBUG_SCENARIO=1` | `-D MP_DEBUG_BOSS_X=51781.0f -D MP_DEBUG_BOSS_Y=33557.0f -D MP_DEBUG_BOSS_Z=129950.0f -D MP_DEBUG_BOSS2_X=54369.0f -D MP_DEBUG_BOSS2_Y=34400.0f -D MP_DEBUG_BOSS2_Z=129950.0f -D MP_DEBUG_BOSS3_X=60300.0f -D MP_DEBUG_BOSS3_Y=35600.0f -D MP_DEBUG_BOSS3_Z=129950.0f -D MP_DEBUG_BOSS_ACTOR=0x80557874 -D MP_DEBUG_END=5200` | `test done: t=5200` | 1 | 260 | spots 0 (t=900), 1 (t=1020); stairs cutscene t=1058-1258 (type 1), `player 2 joins` t=1288; spot 2, battle cutscene t=1290-3205 (type 2, Bowser's talk), `player 2 joins` t=3378 on the first planet (71930 41521 123997), `split 1`; both lose health and respawn at the partner (`player 1 down` twice, `player 2 down` once), no second `created` line; frames about 3475-5375: the planet and Bowser in both halves |
| Major Burrows: player 2's ground pound counts | CosmosGardenGalaxy, `-D MP_DEBUG_SCENARIO=2` | `-D MP_DEBUG_BOSS_X=19817.0f -D MP_DEBUG_BOSS_Y=4903.0f -D MP_DEBUG_BOSS_Z=450.0f -D MP_DEBUG_BOSS_ACTOR=0x805566A8 -D MP_DEBUG_BOSS_POUND -D MP_DEBUG_END=4200` | `test done: t=4200` | 0 | 200 | cutscene t=1002-1302, `player 2 joins` t=1332, `split 1`; 10 `player 2 put 500 above the boss` lines; 4 `player 2's ground pound lands` (t=1370, 2270, 3170, 4070). The three that land while he is in AppearSign (`0x8069e92c`) turn his nerve to Hide (`0x8069e928`) on the landing frame (t=2264→2270, 3147→3170, 4064→4070): his hip-drop reaction. Without a ground pound AppearSign always runs about 31 frames into AppearStart `0x8069e930`. Player 1 stood 1450-2330 away and pressed nothing |

Partly passes (open bug in [WIP.md](WIP.md)):

| Test | Stage | Options | Until | Frames | Limit | What happens |
|---|---|---|---|---|---|---|
| Baron Brrr | IceVolcanoGalaxy, `-D MP_DEBUG_SCENARIO=1` | `-D MP_DEBUG_BOSS_X=15017.0f -D MP_DEBUG_BOSS_Y=-11719.0f -D MP_DEBUG_BOSS_Z=1215.0f -D MP_DEBUG_BOSS_ACTOR=0x80569074` (add `-D MP_DEBUG_CAMERA` for the camera lines) | `test done: boss` | 1 | 165 | Pass: cutscene t=904-1160 (type 2, the opening), `player 2 joins` t=1189, `split 1` to the end, boss nerve Search `0x8069f608` / Throw `0x8069f610` every 180 frames; player 1's half shows Baron Brrr throwing ice over the arena. Fail: player 2's half shows a close-up of Luigi's head for the whole fight (frames from about 1550): `p2 camera ... back 1738 height 805 ... pull 5%` in every camera line from t=1260 on. Throw2nd `0x8069f614` never came and nobody was hurt: idle players at the arena's edge; how he treats player 2 is not shown |

## Areas, hazards, power-ups

`MP_DEBUG_HAZARD`'s options are in [testing.md](testing.md). It ends with `test done: hazard` (after the last kind's window, at once when the stage has none, or after the shock-wave test). The first result line seen in the main folder (Bowser's shock waves) is in [history.md](history.md) (agent table, Hazards).

| Test | Stage | Options | Until | Frames | Limit | What a pass shows |
|---|---|---|---|---|---|---|
| Area tests | see `src/debug_areas.cpp` | `-D MP_DEBUG_AREAS=1..7` | `test done: areas N` | 0 | 110 | the `[mp] areas` lines say what to expect |
| Flip panel | EggStarGalaxy | `-D MP_DEBUG_AREAS=4` | `test done: areas 4` | 0 | 100 | `flip panel ... p2 on it 1, nerve changed 1`; later `collapsing tile ... nerve changed 1` |
| Fire bar | KoopaBattleVs1Galaxy or HellProminenceGalaxy | `-D MP_DEBUG_AREAS=6` | `test done: areas 6` | 0 | 110 | `areas: 16 fire bars` (1 in HellProminenceGalaxy); `p2 life 2` within a few frames of t=1000 (t=1002, 12368 from player 1; t=1003 in HellProminenceGalaxy), p2 `life 2` and p1 `life 3 pending 0` on every `areas` line to t=1140. In HellProminenceGalaxy only since the fly-in landing fix (2026-12-06): before it, player 2 fell into the lava on joining and was still invincible at t=1000 |
| Hazards in Melty Molten | HellProminenceGalaxy | `-D MP_DEBUG_HAZARD` | `test done: hazard` | 0 | 210 | `hazard: FireBar ...`, `hazard: LavaGeyser ...` (no LavaProminenceTriple: none in this stage has its "attack" sensor); `hazard RESULT FireBar: held p2 touched 174 frames, hit 2 ... \| other p1 touched 0, hit 0`; `hazard RESULT LavaGeyser: held p2 touched 269 frames, hit 2, down 1 ... \| other p1 touched 0, hit 0`; `hazard t=2440: all hazards tested`; errors 0. Run before the fly-in landing fix (player 2 began at life 2); the FireBar line's `down 0` misses a death (WIP) |
| Bee meter | HoneyBeeKingdomGalaxy | `-D MP_DEBUG_POWERUP` | `test done: powerup` | 1 | 130 | `p2 mode 4`, `sub meter 2` from t=1920; frames: the green meter beside Luigi while he is in the air. The scripted flight does not take off (meter running down: untested) |

## Split screen and picture

| Test | Stage | Options | Until | Frames | Limit | What a pass shows |
|---|---|---|---|---|---|---|
| Pointer per half | EggStarGalaxy | `-D MP_DEBUG_POINTER` | `test done: pointer` | 0 | 110 | t=1260-1470: `half 1`, about 25 `from the player` (player 2); t=1560-1770: `half 0`, about 25 (player 1) |
| 2D section camera | KoopaBattleVs1Galaxy | `-D MP_DEBUG_CAMERA -D MP_DEBUG_BOSS_X=-2400.0f -D MP_DEBUG_BOSS_Y=-3900.0f -D MP_DEBUG_BOSS_Z=-1600.0f` | `test done: boss` | 1 | 120 | `p2 camera ... plane 1 forward (0 -8 99)/100`, `pull 100%`; frames: both halves show the wall of arrows head-on, the same way up |
| Auto split mode | EggStarGalaxy | `-D MP_DEBUG_SPLIT=3 -D MP_DEBUG_AUTO` | `test done: auto` | 0 | 110 | `split: slow frames, 30 fps for a while` at t=1302, five `cpu per frame` lines with `every frame 0`, `split: back to 60 fps` at t=1902 |
| Split-line band | HeavenlyBeachGalaxy | `-D MP_DEBUG_SPLIT=2 -D MP_DEBUG_END=1700` (add `-D MP_DEBUG_BAND_OFF` for the A/B run) | `test done: t=1700` | 1 | 110 | full-size frames about 1800: no dark blue dots along the split line on the sea in player 1's half (with `_OFF`: there) |
| Deep sea picture | SkullSharkGalaxy | the Kingfin row's options and `-D MP_DEBUG_END=4000` | `test done: t=4000` | 1 | 200 | frames from 3900: both halves show the scene, same blue (a white right half: bloom got through while split) |
| Comet timer per half | EggStarGalaxy, `-D MP_DEBUG_SCENARIO=4` | `-D MP_DEBUG_END=1500` | `test done: t=1500` | 1 | 100 | frames: `Time: 0x:xx` at the bottom of each half |
| Purple coin counter per half | EggStarGalaxy, `-D MP_DEBUG_SCENARIO=5` | `-D MP_DEBUG_END=1500` | `test done: t=1500` | 1 | 100 | frames: the purple counter at the left of each half |
| 30 fps split, screen positions | EggStarGalaxy | `-D MP_DEBUG_SPLIT=1 -D MP_DEBUG_SCREEN` | `test done: screen` | 0 | 100 | `cpu per frame ... (split 1, every frame 0)`; `p1 camera: p1 at (208 260) ... p2 at (167 260)`, `p2 camera: p1 at (665 266) ... p2 at (624 266)`, all `visible 1`, `screen width 832, split 1`, back off by 0-3. With `FRAMES=1`: the halves change on alternate frames, both keep moving |
| Pause menu, split settings | EggStarGalaxy | `-D MP_DEBUG_PAUSE` | `test done: pause` | 1 | 130 | `t=1491 p2 ... split 0` (right twice: 60 fps, Auto, Off), `t=1761 ... split 1` (right: 30 fps), last `cpu per frame ... (split 1, every frame 0)`; frames: `Split screen: < 60 fps >`, `< Auto >`, `Player 2: < On >` with full screen behind, `< Off >`, `< On >`, `Split screen: < Off >`, `< 30 fps >`, then play in split. Positions unchanged through the pause |
| Star bit counter in the Comet Observatory | AstroGalaxy | `-D MP_DEBUG_SPLIT=2 -D MP_DEBUG_END=1900` | `test done: t=1900` | 1 | 90 | frames about 1900: the star bit counter left of the split line in player 1's half, clear of Luigi's lives counter (before 2026-12-06 it ran over the line into Luigi's lives icon) |

## Real Wii tools

| Test | Stage | Options | Until | Frames | Limit | What a pass shows |
|---|---|---|---|---|---|---|
| Frame timing text | EggStarGalaxy | `-D MP_PROFILE -D MP_DEBUG_PAUSE` (`-D MP_DEBUG_MEMORY` adds the heap log) | `test done: pause` | 1 | 110 | `[mp] profile 2P: ...` lines; frames: three lines under the galaxy name in the pause menu |

## Notes

### Harness

- `MP_DEBUG_SPLIT=1|2|3` picks 30 fps, 60 fps or Auto split for any test; `=0` turns it off.
- Every debug build skips the Wii strap screen and loads `MP_DEBUG_STAGE` 60 frames after the title screen's stage is set up (`-D MP_DEBUG_STAGE_DELAY=N`), and not before the title scene runs with no scene change under way (the game's scene controller in its normal nerve): asked for earlier, the request is dropped. The scene runs from about 37 frames; 60 loaded at once in all 10 galaxies and scenarios tried (2026-12-06). Until then the delay was 300 frames, about 8 seconds longer per run. A fixed early frame crashes: the game loads its system files while the strap screen would show.
- Look at a stage without a script: `-D MP_DEBUG_END=N` and `UNTIL='test done'`: the run stops at t=N. With a scripted test it replaces the test's own marker (to watch it for longer).
- `scripts/sweep.sh` stops each galaxy at t=2400 (`END=N sh scripts/sweep.sh ...` for another t), its SECONDS is the limit (default 150).
- Two test runs at once: `sh scripts/sandbox.sh NAME`, copy `src/` and `include/` into it, build and run there. The main folder stays free for editing and `--check` builds.
- A run over about 170 seconds does not fit one foreground tool call: start it in the background and wait for it.
- Lines that hold " nrv " (the `bind` and `aim` lines among them) are left out by the usual filter (`grep -v " nrv "`): grep the whole log for them.
- `MP_DEBUG_INPUT` holds Wii Remote 2's stick t=1000-1060 and presses A at t=1080 (until 2026-12-06 the stick was held t=900-1020, mostly before player 2 joined). A main-folder run after the change: the jump shows (`ground 0` t=1100-1120), the walk does not (player 2 at the same spot at t=1020 and t=1080; `build/test/fix/m-input.txt`). No row until the walk shows.

### Bosses

- Bowser's fight starts from the staircase switch (spot 0), then the arena-centre cylinder (spot 1). A warp to the arena alone starts nothing. Its talk needs A held: debug builds press Wii Remote 1's A through cutscenes.
- The boss warp waits for t>=900 with player 1 on the ground; each later spot comes 120 frames after.
- Before 2026-12-06 (the rows in "Bosses" replace this for the fights they cover): boss warp spots (`docs/research/bosses.md`, run 165 s each, 2026-12-05). Start their fight: Major Burrows (cutscene t=1003-1303, player 2 joins after), Topmaniac (cutscene, then the fight in both halves; idle players lose every life: game over by frame 5700), Fiery Dino Piranha (cutscene t=1012-1372, fight in both halves, player 2 hit and respawned), Bowser 3 (cutscene t=901-2076, player 2 joins after). Start nothing: King Kaliente, Tarantox, Bugaboom, Kamella, Bowser Jr.'s airship, Bowser 2. Kill the players: Bouldergeist, Baron Brrr. Those need the fight's real trigger (a second spot with `MP_DEBUG_BOSS2_*`, as Bowser 1 and Kingfin have).
- What starts each fight (galaxy coordinates; found by the bosses agent, 2026-12-06):
  - King Kaliente: `SwitchCylinder` at (28699, 21823, -33723), radius and height 2360, switch 61; a `TimerSwitch` turns switch 62 on 50 frames later; `OtaKing` listens to 62. The rim's ground is at y≈22115, about 2100 from the centre. The old spot was the zone's start point on the planet's underside (y=20277).
  - Bugaboom: `SwitchCylinder` at (-29520, 10700, -27760), radius 4000, height 2600, zone switch 0; `BossStinkBug` listens to it. Ground at y=10860.
  - Kamella: `SwitchCube` at (-24039, -11225, -44186), 1750 x 1000 x 6875 from its base, switch 73; `BossKameck` listens to it. The deck is at y≈-11130; the old spot, the cube's base, is under the deck.
  - Bowser Jr.'s airship: `SwitchCube` at (-716, 5450, -47711), a line across the deck (x ±3562, z ±437), zone switch 15; the `DemoGroup` "KoopaJrShipBattle" appears on it. Deck at y≈5450-5670.
  - Bowser 2: `SwitchCube` at (-39015, 14732, 8194), 2500 x 1250 x 2500 from its base, zone switch 0 = `KoopaVs2`'s appear switch; the sequencer starts the cutscene as soon as he has appeared. The old spot was the zone start, 1870 away and 10 under the cube's base.
  - Bouldergeist: `SwitchCylinder` at (-34400, -41850, -17900), radius 2700, height 250 (y -41850 to -41600), switch 50; `Polta` listens to it. Ground at y≈-41750; the old spot at y=-41850 was under it, over the black hole.
  - Baron Brrr: three `SwitchCube`s with switch 50; the `DemoGroup` "MeraKingOpening" appears on it. The mountain is turned: "up" is (-0.423, 0.801, -0.423). The spot is 100 above the named position the cutscene leaves the player at (15059, -11799, 1257). The old spot (switch 19's cube base) was 250 under the ground; switch 19 only turns the boss's clipping off.
  - Tarantox: no switch. `TombSpider` starts the gate cutscene when player 1 is within 6000 of it (-54513, -27654, -40778); the cutscene carries the player in. Then it waits in its cocoon for a sling pod shot (pointer): `MP_DEBUG_BOSS_COCOON` breaks the cocoon instead.
  - Bowser 3: `SwitchCube` switch 4 at (51705, 33256, 129950) is the restart point's (it shows Bowser, as after a lost life); switch 12 at (54369, 33367, 129950) starts the stairs fight (the stairs break from 200 frames on); switch 2 at (60630, 35388, 129952) starts the battle cutscene. The old spot (50256, 33457, 129945) is the Peach cutscene's cube (switch 0).
- A warp from moving ground does nothing unless the player's hold on the ground is dropped (`Mario::invalidateRelativePosition`): Space Junk's start planet turns, and the players were back on it by the next log line. The boss warp and `MP_DEBUG_BINDS_BESIDE` do this now. This is also why a player put beside the sleeping Bomb Boo "snapped back".
- `MP_DEBUG_BOSS_ACTOR=VTABLE` logs the boss's nerve at each change and once a second. Vtables: King Kaliente `0x8055ABF8`, Bugaboom `0x80553524`, Kamella `0x8055292C`, Bowser `0x80557874`, Bouldergeist `0x8055B204`, Tarantox `0x8055D624`, Major Burrows `0x805566A8`, Baron Brrr `0x80569074`, Bowser Jr.'s ship `0x8056BC84`. It logs `nrv 0x00000000` for Bouldergeist and Bowser: they run their states through a sequencer, not their own nerve.
- `MP_DEBUG_BINDS_FRAME=T` moves the bind test's times; with `MP_DEBUG_BINDS_NERVE=ADDRESS` it waits for a live target and stops holding and shaking once the target has that nerve. `MP_DEBUG_BINDS_NEAR=d`: only a target within d units of the spot counts. Without it the Bomb Boo test in PhantomGalaxy 3 picks a Bomb Boo about 11000 units below the arena (an earlier run: caught t=1792 with player 1 10952 away, Drift about 190 frames, then it exploded on player 2; player 1, alone in the arena, was killed and respawned down there). `NEAR=4000` waits for Bouldergeist's own Boos (out about t=1850).
- A caught Bomb Boo does not hang still: in Drift it swings round the holder on its tongue, up to about 600 units out. Judge it by the centre of its positions and by the frames (the tongue), not by a fixed distance.
- Tarantox: at t≈2597 `player 1 down: respawning at partner`, and on the next frame `p2 life 0 ... free 0` with no `player 2 down` line: player 2 went down while player 1's respawn at player 2 was pending, so respawn.cpp let the game's miss run (partner down too), and the stage restarted (`player 2 ... created` again at t≈2820). Not a crash; open in [WIP.md](WIP.md).
- Major Burrows: `player 2 talks` after most of the puts: the Star Bunny's balloon calls start as player 2's talk when player 2 lands near it. Nothing hung. Only one put in three ends in `ground pound lands`: in the other two he is coming up under player 2, who is hit before landing, so his reaction to a ground pound while he comes up (JumpOut `0x8069e93c`) was not reached.
- Baron Brrr: the players stand where the opening leaves them, at the arena's edge; Mario's half has a fixed camera on the arena. Luigi's chase camera wants 1738 back and 805 up, a wall is in the way, and it stays pulled in to 5% (on Luigi's head) as long as Luigi stands there.
- Split coming back after a cutscene (Bowser, Kingfin): for 16 frames player 1's half showed a still, blue-tinted picture and player 2's half started white and faded (an image effect left on by the cutscene faded out over half-pictures). Fixed 2026-12-06 (split.cpp switches it off at once); checked on Kingfin.

### Binds

- `MP_DEBUG_TRAVEL` (EggStarGalaxy) captures player 1 on a launch star but the star never fires: it shakes the Wii Remote before the game reads the remotes, so the shake is overwritten. `MP_DEBUG_BINDS` shakes after the read (debug.cpp's `debugInput`) and replaces it: with `-D MP_DEBUG_BINDS_WHO=1` it is the player 1 launch star test.
- Bind tests: a pole or vine only takes a player moving at it. Use `-D MP_DEBUG_BINDS_WALK=350.0f` (thrown at the target), not the default hold-in-place.
- Object vtables for `MP_DEBUG_BINDS`: launch star `0x8058FF8C`, sling star `0x8058C5AC`, pipe `0x8057EFCC`, pole `0x805BB430`, swing (Trapeze) `0x805BCE3C`, vine (Plant) `0x805BAEB0`, Creeper `0x805BA688`, SwingRope `0x805BC454`. Find placements with `python -I scripts/stageobjects.py NAME --galaxy GALAXY --scenario N`.
- Bomb Boos: `-D MP_DEBUG_BINDS=0x80566BB4 -D MP_DEBUG_BINDS_BESIDE=150.0f` in PhantomGalaxy finds one in the nest zone, but it sleeps (its nerve never changes) and a player put there snaps back to where they stood. No pass yet. Since 2026-12-06: Bouldergeist's own Bomb Boos, in his fight, pass (group "Bosses").
- Good Egg's pull stars (BlueStarZone) are dead until their switch: use Space Junk's.
- Pull star tests (`MP_DEBUG_BINDS_POINT`): t=1160-1199 the `depth` lines check each pointer's depth on player 1; from t=1210 the `point` lines give the pointer, the depth under it, where the target shows in that player's half and whether it is `visible`. The player 2 row passed in `agents/pullstar` (stage delay 300). A main-folder run after the merge (delay 60, `build/test/fix/m-pull-p2.txt`) did not bind: `point ... target at (388 495) visible 0`, the pointer below the picture (y 465-529 of 456), so player 2's camera did not show the pull star, and player 2 fell to the next planet unbound. The "both" row passed in the same round. Rerun the player 2 row before trusting it.

### Enemies

- Bullet Bills and Torpedo Teds are launched by `HomingKillerLauncher` objects; the bullets stay dead until fired. `MP_DEBUG_AIMING=0x80568B60` waits for a live one until t=1199. Near Buoy Base's launchers (OceanFloaterLandGalaxy, warp to -1897, -3917, -1973) none fired in a run.

### Places and looks

- Bowser's Star Reactor: the first 2D room's floor is around (-2400, -4080, -1650). The PlaneModeCube's own position (-1101, -5250, -1698) is over a gap.
- The only MirrorArea in the game is in Beach Bowl (HeavenlyBeachGalaxy), around (-1303, 13842, 32543).
- Underwater in Beach Bowl's lagoon looks grey with and without split: the blue comes with depth (and with bloom, which is off while split).
