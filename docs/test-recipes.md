# Test recipes that are known to work

Build with `python scripts/build.py -D MP_DEBUG -D MP_DEBUG_STAGE=<Galaxy> <options>`, then `FRAMES=1 sh scripts/dolphin-test.sh run SECONDS`. Seconds are for an otherwise idle machine; give half as much again when other test runs are going. The test Dolphin runs unthrottled (about 45 game frames a second with frame dumps); `t=0` is about dumped frame 400.

How to read a run, the options and the log lines: [testing.md](testing.md). Each row: the stage goes in `-D MP_DEBUG_STAGE=`, the options after it. One row per build. When a test passes for the first time, add its row here.

Example, the first row: `python scripts/build.py -D MP_DEBUG -D MP_DEBUG_STAGE=EggStarGalaxy -D MP_DEBUG_FEATURES`, then `FRAMES=1 sh scripts/dolphin-test.sh run 65`.

## Players, lives, respawn

After any change to players, lives, respawn, input or the frame loop: the first row.

| Test | Stage | Options | Seconds | What a pass shows |
|---|---|---|---|---|
| Regression | EggStarGalaxy | `-D MP_DEBUG_FEATURES` | 65 | The six steps in `docs/testing.md` |
| Players are solid | EggStarGalaxy | `-D MP_DEBUG_COLLIDE` | 70 | `collide: 80 apart` within 10 frames of `put inside`; walking in: never under about 69 apart, player 1's position changes |
| Both fall in a pit | EggStarGalaxy | `-D MP_DEBUG_PIT` | 70 | t=1106: player 1 about 250 above the ground where player 2 stood (y≈-12838), t=1111: player 2 likewise; lives 3/3; no further `down` lines |

## Cutscenes, stars, talk

| Test | Stage | Options | Seconds | What a pass shows |
|---|---|---|---|---|
| Cutscene | EggStarGalaxy | `-D MP_DEBUG_STORY=1` | 65 | `player 2 sits out the cutscene`, parked t=1200-1320, `player 2 joins` about 30 frames after |
| Conversation | EggStarGalaxy | `-D MP_DEBUG_STORY=2` | 60 | player 2 stays put while the stick is pushed (t=1240-1360), jumps at t=1420 |
| Mario takes the star | EggStarGalaxy | `-D MP_DEBUG_STORY=3 -D MP_DEBUG_STORY_STAR_HERE -D MP_DEBUG_STORY_WHO=1` | 90 | `player 2 celebrates the star too`, `star get started`, then the dome; frames: full screen, Mario with the star and Luigi beside him in the same pose, "You got a Star!" |
| Luigi takes the star | EggStarGalaxy | `-D MP_DEBUG_STORY=3 -D MP_DEBUG_STORY_STAR_HERE` | 90 | `player 1 celebrates the star too`, `star get started`; frames: full screen, Luigi with the star, Mario beside him, "You got a Star!"; then the dome |
| Luigi talks | HoneyBeeKingdomGalaxy | `-D MP_DEBUG_TALK` (add `-D MP_DEBUG_TALK_WHO=1` for player 1) | 80 | `player 2 talks`, `busy 1 p2talk 1 \| p2 pose 1 \| p1 pose 1 listening 1 \| demo 1 split 1`, back to all 0 between talks; frames: split stays, text window on top, no "A Talk" prompt over Mario |

## Binds: launch stars, pipes, poles, swings, pull stars

Notes on bind tests and the vtable list: below, under "Binds".

| Test | Stage | Options | Seconds | What a pass shows |
|---|---|---|---|---|
| Luigi binds: launch star | EggStarGalaxy | `-D MP_DEBUG_BINDS=0x8058FF8C -D MP_DEBUG_BINDS_X=-4631.0f -D MP_DEBUG_BINDS_Y=-17641.0f -D MP_DEBUG_BINDS_Z=-16400.0f` (add `-D MP_DEBUG_BINDS_WHO=1` for player 1) | 55 | `p2 ... bound 1` from t=1220, flight to (-9119 -15463 -2140), `bound 0` by t=1640; `p1` never moves, `bound 0 cam 0`; never `parked 1` |
| Luigi binds: pipe | EggStarGalaxy | `-D MP_DEBUG_BINDS=0x8057EFCC -D MP_DEBUG_BINDS_X=-5551.0f -D MP_DEBUG_BINDS_Y=-12109.0f -D MP_DEBUG_BINDS_Z=-17737.0f -D MP_DEBUG_BINDS_UP=250.0f` | 60 | `p2 ... bound 1` by t=1320, at (89384 -126008 -122807) by t=1440 (the paired pipe), `bound 0` by t=1500; `p1` as above |
| Luigi binds: swing | HoneyBeeKingdomGalaxy | `-D MP_DEBUG_BINDS=0x805BCE3C -D MP_DEBUG_BINDS_X=2860.0f -D MP_DEBUG_BINDS_Y=-3170.0f -D MP_DEBUG_BINDS_Z=2440.0f` | 60 | `p2 ... bound 1` by t=1320, z swinging around 2440; `p1` as above |
| Luigi binds: pole | KoopaJrShipLv1Galaxy | `-D MP_DEBUG_BINDS=0x805BB430 -D MP_DEBUG_BINDS_X=-20250.0f -D MP_DEBUG_BINDS_Y=4600.0f -D MP_DEBUG_BINDS_Z=-40250.0f -D MP_DEBUG_BINDS_UP=100.0f -D MP_DEBUG_BINDS_WALK=350.0f` | 55 | `bind request t=1250 ... : 1`, `p2 ... bound 1` at (-20250 4833 -40250) until t=1500, then `bound 0` on the far side; requests at t=1500-1501 answered `0` (no instant re-catch) |
| Pull star: Luigi goes along | StarDustGalaxy | `-D MP_DEBUG_BINDS=0x80580AB0 -D MP_DEBUG_BINDS_BESIDE=700.0f -D MP_DEBUG_BINDS_POINT -D MP_DEBUG_BINDS_WHO=1` | 65 | `p2 ... hidden 1 parked 1` about t=1273 (player 1 pulled), a second `player 2 joins` about t=1790 with player 1 near (-3137 -20540 -19417) |

## Enemies and bosses

Bosses with no working recipe yet: notes below, under "Bosses".

| Test | Stage | Options | Seconds | What a pass shows |
|---|---|---|---|---|
| Enemy aiming | EggStarGalaxy (Octoomba) / KoopaJrShipLv1Galaxy (Magikoopa) | `-D MP_DEBUG_AIMING=0x80570B6C` / `=0x8056A510` (add `-D MP_DEBUG_AIMING_OFF` for the A/B run) | 110 | phase 1 (t=1200+): `aimed p1 0 p2 40`, `face2` near 99; phase 2 (t=1800+): the other way round |
| Dino Piranha | EggStarGalaxy | `-D MP_DEBUG_BOSS_X=-8400.0f -D MP_DEBUG_BOSS_Y=-2559.0f -D MP_DEBUG_BOSS_Z=-37800.0f` | 90 | cutscene t≈1082-1442, player 2 joins after, `split 1` through the fight |
| Bowser | KoopaBattleVs1Galaxy | `-D MP_DEBUG_BOSS_X=1535.0f -D MP_DEBUG_BOSS_Y=-950.0f -D MP_DEBUG_BOSS_Z=-8702.0f -D MP_DEBUG_BOSS2_X=2288.0f -D MP_DEBUG_BOSS2_Y=700.0f -D MP_DEBUG_BOSS2_Z=-5913.0f -D MP_DEBUG_BOSS_P2_X=3595.0f -D MP_DEBUG_BOSS_P2_Y=5589.0f -D MP_DEBUG_BOSS_P2_Z=-5913.0f` | 120 | two cutscenes (player 2 sits out both), player 2 joins on Bowser's planet, `split 1` through the fight; `player 2 put apart, ~1800 units` then a `p2 life` drop about 1750 from player 1 (a shock wave) |
| Kingfin | SkullSharkGalaxy | `-D MP_DEBUG_BOSS_X=20.0f -D MP_DEBUG_BOSS_Y=5940.0f -D MP_DEBUG_BOSS_Z=20.0f -D MP_DEBUG_BOSS2_X=0.0f -D MP_DEBUG_BOSS2_Y=2900.0f -D MP_DEBUG_BOSS2_Z=100.0f` | 95 | cutscene t≈1023-1976, player 2 joins while both swim |

## Areas, hazards, power-ups

No recipe yet for `MP_DEBUG_HAZARD`: its options are in [testing.md](testing.md); the one result line seen in the main folder is in [history.md](history.md) (agent table, Hazards).

| Test | Stage | Options | Seconds | What a pass shows |
|---|---|---|---|---|
| Area tests | see `src/debug_areas.cpp` | `-D MP_DEBUG_AREAS=1..7` | 65-75 | the `[mp] areas` lines say what to expect |
| Flip panel | EggStarGalaxy | `-D MP_DEBUG_AREAS=4` | 70 | `flip panel ... p2 on it 1, nerve changed 1`; later `collapsing tile ... nerve changed 1` |
| Bee meter | HoneyBeeKingdomGalaxy | `-D MP_DEBUG_POWERUP` | 75 | `p2 mode 4`, `sub meter 2` from t=1920; frames: the green meter beside Luigi while he is in the air. The scripted flight does not take off (meter running down: untested) |

## Split screen and picture

| Test | Stage | Options | Seconds | What a pass shows |
|---|---|---|---|---|
| Pointer per half | EggStarGalaxy | `-D MP_DEBUG_POINTER` | 75 | t=1260-1470: `half 1`, about 25 `from the player` (player 2); t=1560-1770: `half 0`, about 25 (player 1) |
| 2D section camera | KoopaBattleVs1Galaxy | `-D MP_DEBUG_CAMERA -D MP_DEBUG_BOSS_X=-2400.0f -D MP_DEBUG_BOSS_Y=-3900.0f -D MP_DEBUG_BOSS_Z=-1600.0f` | 70 | `p2 camera ... plane 1 forward (0 -8 99)/100`, `pull 100%`; frames: both halves show the wall of arrows head-on, the same way up |
| Auto split mode | EggStarGalaxy | `-D MP_DEBUG_SPLIT=3 -D MP_DEBUG_AUTO` | 75 | `split: slow frames, 30 fps for a while` at t=1302, five `cpu per frame` lines with `every frame 0`, `split: back to 60 fps` at t=1902 |
| Split-line band | HeavenlyBeachGalaxy | `-D MP_DEBUG_SPLIT=2` (add `-D MP_DEBUG_BAND_OFF` for the A/B run) | 65 | full-size frames about 2000: no dark blue dots along the split line on the sea in player 1's half (with `_OFF`: there) |
| Deep sea picture | SkullSharkGalaxy | the Kingfin row's options | 100 | frames from 4100: both halves show the scene, same blue (a white right half: bloom got through while split) |
| Comet timer per half | EggStarGalaxy, `-D MP_DEBUG_SCENARIO=4` | none | 65 | frames: `Time: 0x:xx` at the bottom of each half |
| Purple coin counter per half | EggStarGalaxy, `-D MP_DEBUG_SCENARIO=5` | none | 65 | frames: the purple counter at the left of each half |

## Real Wii tools

| Test | Stage | Options | Seconds | What a pass shows |
|---|---|---|---|---|
| Frame timing text | EggStarGalaxy | `-D MP_PROFILE -D MP_DEBUG_PAUSE` (`-D MP_DEBUG_MEMORY` adds the heap log) | 70 | `[mp] profile 2P: ...` lines; frames: three lines under the galaxy name in the pause menu |

## Notes

### Harness

- `MP_DEBUG_SPLIT=1|2|3` picks 30 fps, 60 fps or Auto split for any test; `=0` turns it off.
- Every debug build skips the Wii strap screen and loads `MP_DEBUG_STAGE` 300 frames after the title screen's stage is set up (`-D MP_DEBUG_STAGE_DELAY=N`; 60 is too early: the request is dropped). A fixed early frame crashes: the game loads its system files while the strap screen would show.
- Two test runs at once: `sh scripts/sandbox.sh NAME`, copy `src/` and `include/` into it, build and run there. The main folder stays free for editing and `--check` builds.

### Bosses

- Bowser's fight starts from the staircase switch (spot 0), then the arena-centre cylinder (spot 1). A warp to the arena alone starts nothing. Its talk needs A held: debug builds press Wii Remote 1's A through cutscenes.
- The boss warp waits for t>=900 with player 1 on the ground; each later spot comes 120 frames after.
- Boss warp spots (`docs/research/bosses.md`, run 165 s each, 2026-12-05). Start their fight: Major Burrows (cutscene t=1003-1303, player 2 joins after), Topmaniac (cutscene, then the fight in both halves; idle players lose every life: game over by frame 5700), Fiery Dino Piranha (cutscene t=1012-1372, fight in both halves, player 2 hit and respawned), Bowser 3 (cutscene t=901-2076, player 2 joins after). Start nothing: King Kaliente, Tarantox, Bugaboom, Kamella, Bowser Jr.'s airship, Bowser 2. Kill the players: Bouldergeist, Baron Brrr. Those need the fight's real trigger (a second spot with `MP_DEBUG_BOSS2_*`, as Bowser 1 and Kingfin have).

### Binds

- `MP_DEBUG_TRAVEL` (EggStarGalaxy) captures player 1 on a launch star but the star never fires: it shakes the Wii Remote before the game reads the remotes, so the shake is overwritten. `MP_DEBUG_BINDS` shakes after the read (debug.cpp's `debugInput`) and replaces it: with `-D MP_DEBUG_BINDS_WHO=1` it is the player 1 launch star test.
- Bind tests: a pole or vine only takes a player moving at it. Use `-D MP_DEBUG_BINDS_WALK=350.0f` (thrown at the target), not the default hold-in-place.
- Object vtables for `MP_DEBUG_BINDS`: launch star `0x8058FF8C`, sling star `0x8058C5AC`, pipe `0x8057EFCC`, pole `0x805BB430`, swing (Trapeze) `0x805BCE3C`, vine (Plant) `0x805BAEB0`, Creeper `0x805BA688`, SwingRope `0x805BC454`. Find placements with `python -I scripts/stageobjects.py NAME --galaxy GALAXY --scenario N`.
- Bomb Boos: `-D MP_DEBUG_BINDS=0x80566BB4 -D MP_DEBUG_BINDS_BESIDE=150.0f` in PhantomGalaxy finds one in the nest zone, but it sleeps (its nerve never changes) and a player put there snaps back to where they stood. No pass yet.
- Good Egg's pull stars (BlueStarZone) are dead until their switch: use Space Junk's.

### Enemies

- Bullet Bills and Torpedo Teds are launched by `HomingKillerLauncher` objects; the bullets stay dead until fired. `MP_DEBUG_AIMING=0x80568B60` waits for a live one until t=1199. Near Buoy Base's launchers (OceanFloaterLandGalaxy, warp to -1897, -3917, -1973) none fired in a run.

### Places and looks

- Bowser's Star Reactor: the first 2D room's floor is around (-2400, -4080, -1650). The PlaneModeCube's own position (-1101, -5250, -1698) is over a gap.
- The only MirrorArea in the game is in Beach Bowl (HeavenlyBeachGalaxy), around (-1303, 13842, 32543).
- Underwater in Beach Bowl's lagoon looks grey with and without split: the blue comes with depth (and with bloom, which is off while split).
