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
| Area tests | see `src/debug_areas.cpp` | `-D MP_DEBUG_AREAS=1..7` | 110-125 | the `[mp] areas` lines say what to expect |

Notes:
- Bowser's fight starts from the staircase switch (spot 0), then the arena-centre cylinder (spot 1). A warp to the arena alone starts nothing. Its talk needs A held: debug builds press Wii Remote 1's A through cutscenes.
- The boss warp waits for t>=900 with player 1 on the ground; each later spot comes 120 frames after.
- `MP_DEBUG_TRAVEL` (EggStarGalaxy) captures player 1 on a launch star but the star never fires: a limit of the test, the same before the cutscene work.
- `MP_DEBUG_SPLIT=1|2` picks 30 or 60 fps split for any test; `=0` turns it off.
- The only MirrorArea in the game is in Beach Bowl (HeavenlyBeachGalaxy), around (-1303, 13842, 32543).
