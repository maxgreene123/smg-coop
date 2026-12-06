# Test recipes that are known to work

Build with `python scripts/build.py -D MP_DEBUG -D MP_DEBUG_STAGE=<Galaxy> <options>`, then `FRAMES=1 sh scripts/dolphin-test.sh run SECONDS`. Seconds are for an otherwise idle machine; give more when other test runs are going.

| Test | Stage | Options | Seconds | What a pass shows |
|---|---|---|---|---|
| Regression | EggStarGalaxy | `-D MP_DEBUG_FEATURES` | 110 | The six steps in `docs/testing.md` |
| Players are solid | EggStarGalaxy | `-D MP_DEBUG_COLLIDE` | 115 | `collide: 80 apart` within 10 frames of `put inside`; walking in: never under about 69 apart, player 1's position changes |
| Cutscene | EggStarGalaxy | `-D MP_DEBUG_STORY=1` | 110 | `player 2 sits out the cutscene`, parked t=1200-1320, `player 2 joins` about 30 frames after |
| Conversation | EggStarGalaxy | `-D MP_DEBUG_STORY=2` | 100 | player 2 stays put while the stick is pushed (t=1240-1360), jumps at t=1420 |
| Star get | EggStarGalaxy | `-D MP_DEBUG_STORY=3` | 150 | `player 2 touched a star: player 1 takes it`, `player 2 sits out the star get`, `star get started` |
| Dino Piranha | EggStarGalaxy | `-D MP_DEBUG_BOSS_X=-8400.0f -D MP_DEBUG_BOSS_Y=-2559.0f -D MP_DEBUG_BOSS_Z=-37800.0f` | 150 | cutscene t≈1082-1442, player 2 joins after, `split 1` through the fight |
| Bowser | KoopaBattleVs1Galaxy | `-D MP_DEBUG_BOSS_X=1535.0f -D MP_DEBUG_BOSS_Y=-950.0f -D MP_DEBUG_BOSS_Z=-8702.0f -D MP_DEBUG_BOSS2_X=2288.0f -D MP_DEBUG_BOSS2_Y=700.0f -D MP_DEBUG_BOSS2_Z=-5913.0f -D MP_DEBUG_BOSS_P2_X=3595.0f -D MP_DEBUG_BOSS_P2_Y=5589.0f -D MP_DEBUG_BOSS_P2_Z=-5913.0f` | 200 | two cutscenes (player 2 sits out both), player 2 joins on Bowser's planet, `split 1` through the fight; `player 2 put apart, ~1800 units` then a `p2 life` drop about 1750 from player 1 (a shock wave) |
| Kingfin | SkullSharkGalaxy | `-D MP_DEBUG_BOSS_X=20.0f -D MP_DEBUG_BOSS_Y=5940.0f -D MP_DEBUG_BOSS_Z=20.0f -D MP_DEBUG_BOSS2_X=0.0f -D MP_DEBUG_BOSS2_Y=2900.0f -D MP_DEBUG_BOSS2_Z=100.0f` | 160 | cutscene t≈1023-1976, player 2 joins while both swim |
| Both fall in a pit | EggStarGalaxy | `-D MP_DEBUG_PIT` | 120 | t=1106: player 1 about 250 above the ground where player 2 stood (y≈-12838), t=1111: player 2 likewise; lives 3/3; no further `down` lines |
| Enemy aiming | EggStarGalaxy (Octoomba) / KoopaJrShipLv1Galaxy (Magikoopa) | `-D MP_DEBUG_AIMING=0x80570B6C` / `=0x8056A510` (add `-D MP_DEBUG_AIMING_OFF` for the A/B run) | 180 | phase 1 (t=1200+): `aimed p1 0 p2 40`, `face2` near 99; phase 2 (t=1800+): the other way round |
| Luigi binds: launch star | EggStarGalaxy | `-D MP_DEBUG_BINDS=0x8058FF8C -D MP_DEBUG_BINDS_X=-4631.0f -D MP_DEBUG_BINDS_Y=-17641.0f -D MP_DEBUG_BINDS_Z=-16400.0f` (add `-D MP_DEBUG_BINDS_WHO=1` for player 1) | 95 | `p2 ... bound 1` from t=1220, flight to (-9119 -15463 -2140), `bound 0` by t=1640; `p1` never moves, `bound 0 cam 0`; never `parked 1` |
| Luigi binds: pipe | EggStarGalaxy | `-D MP_DEBUG_BINDS=0x8057EFCC -D MP_DEBUG_BINDS_X=-5551.0f -D MP_DEBUG_BINDS_Y=-12109.0f -D MP_DEBUG_BINDS_Z=-17737.0f -D MP_DEBUG_BINDS_UP=250.0f` | 100 | `p2 ... bound 1` by t=1320, at (89384 -126008 -122807) by t=1440 (the paired pipe), `bound 0` by t=1500; `p1` as above |
| Luigi binds: swing | HoneyBeeKingdomGalaxy | `-D MP_DEBUG_BINDS=0x805BCE3C -D MP_DEBUG_BINDS_X=2860.0f -D MP_DEBUG_BINDS_Y=-3170.0f -D MP_DEBUG_BINDS_Z=2440.0f` | 100 | `p2 ... bound 1` by t=1320, z swinging around 2440; `p1` as above |
| Luigi binds: pole | KoopaJrShipLv1Galaxy | `-D MP_DEBUG_BINDS=0x805BB430 -D MP_DEBUG_BINDS_X=-20250.0f -D MP_DEBUG_BINDS_Y=4600.0f -D MP_DEBUG_BINDS_Z=-40250.0f -D MP_DEBUG_BINDS_UP=100.0f -D MP_DEBUG_BINDS_WALK=350.0f` | 90 | `bind request t=1250 ... : 1`, `p2 ... bound 1` at (-20250 4833 -40250) until t=1500, then `bound 0` on the far side; requests at t=1500-1501 answered `0` (no instant re-catch) |
| Luigi takes the star | EggStarGalaxy | `-D MP_DEBUG_STORY=3 -D MP_DEBUG_STORY_STAR_HERE` | 150 | `player 2 takes the star: player 1 sits out the star get`, `star get started`, `p2 parked 0`; frames: full screen, Luigi with the star, "You got a Star!"; then the dome |
| Luigi talks | HoneyBeeKingdomGalaxy | `-D MP_DEBUG_TALK` (add `-D MP_DEBUG_TALK_WHO=1` for player 1) | 130 | `player 2 talks`, `busy 1 p2talk 1 \| p2 pose 1 \| p1 pose 1 listening 1 \| demo 1 split 1`, back to all 0 between talks; frames: split stays, text window on top, no "A Talk" prompt over Mario |
| Pointer per half | EggStarGalaxy | `-D MP_DEBUG_POINTER` | 125 | t=1260-1470: `half 1`, about 25 `from the player` (player 2); t=1560-1770: `half 0`, about 25 (player 1) |
| Deep sea picture | SkullSharkGalaxy | the Kingfin row's options | 170 | frames from 4100: both halves show the scene, same blue (a white right half: bloom got through while split) |
| Flip panel | EggStarGalaxy | `-D MP_DEBUG_AREAS=4` | 120 | `flip panel ... p2 on it 1, nerve changed 1`; later `collapsing tile ... nerve changed 1` |
| Bee meter | HoneyBeeKingdomGalaxy | `-D MP_DEBUG_POWERUP` | 125 | `p2 mode 4`, `sub meter 2` from t=1920; frames: the green meter beside Luigi while he is in the air. The scripted flight does not take off (meter running down: untested) |
| Area tests | see `src/debug_areas.cpp` | `-D MP_DEBUG_AREAS=1..7` | 110-125 | the `[mp] areas` lines say what to expect |

Notes:
- Bowser's fight starts from the staircase switch (spot 0), then the arena-centre cylinder (spot 1). A warp to the arena alone starts nothing. Its talk needs A held: debug builds press Wii Remote 1's A through cutscenes.
- The boss warp waits for t>=900 with player 1 on the ground; each later spot comes 120 frames after.
- `MP_DEBUG_TRAVEL` (EggStarGalaxy) captures player 1 on a launch star but the star never fires: it shakes the Wii Remote before the game reads the remotes, so the shake is overwritten. `MP_DEBUG_BINDS` shakes after the read (debug.cpp's `debugInput`) and replaces it: with `-D MP_DEBUG_BINDS_WHO=1` it is the player 1 launch star test.
- Bind tests: a pole or vine only takes a player moving at it. Use `-D MP_DEBUG_BINDS_WALK=350.0f` (thrown at the target), not the default hold-in-place.
- Object vtables for `MP_DEBUG_BINDS`: launch star `0x8058FF8C`, sling star `0x8058C5AC`, pipe `0x8057EFCC`, pole `0x805BB430`, swing (Trapeze) `0x805BCE3C`, vine (Plant) `0x805BAEB0`, Creeper `0x805BA688`, SwingRope `0x805BC454`. Find placements with `python -I scripts/stageobjects.py NAME --galaxy GALAXY --scenario N`.
- `MP_DEBUG_SPLIT=1|2` picks 30 or 60 fps split for any test; `=0` turns it off.
- The only MirrorArea in the game is in Beach Bowl (HeavenlyBeachGalaxy), around (-1303, 13842, 32543).
- Boss warp spots (`docs/research/bosses.md`, run 165 s each, 2026-12-05). Start their fight: Major Burrows (cutscene t=1003-1303, player 2 joins after), Topmaniac (cutscene, then the fight in both halves; idle players lose every life: game over by frame 5700), Fiery Dino Piranha (cutscene t=1012-1372, fight in both halves, player 2 hit and respawned), Bowser 3 (cutscene t=901-2076, player 2 joins after). Start nothing: King Kaliente, Tarantox, Bugaboom, Kamella, Bowser Jr.'s airship, Bowser 2. Kill the players: Bouldergeist, Baron Brrr. Those need the fight's real trigger (a second spot with `MP_DEBUG_BOSS2_*`, as Bowser 1 and Kingfin have).
- Bullet Bills and Torpedo Teds are launched by `HomingKillerLauncher` objects; the bullets stay dead until fired. `MP_DEBUG_AIMING=0x80568B60` waits for a live one until t=1199. Near Buoy Base's launchers (OceanFloaterLandGalaxy, warp to -1897, -3917, -1973) none fired in a run.
- Underwater in Beach Bowl's lagoon looks grey with and without split: the blue comes with depth (and with bloom, which is off while split).
- Two test runs at once: `sh scripts/sandbox.sh NAME`, copy `src/` and `include/` into it, build and run there. The main folder stays free for editing and `--check` builds.
