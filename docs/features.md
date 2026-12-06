# What works

Every feature that is written, the module that owns it, and what was tested. Tested in Dolphin unless marked. A real Wii has run none of the tests listed here: see "Real Wii checks" in [WIP.md](WIP.md).

- Open work and untested items in priority order: [WIP.md](WIP.md).
- The same ground by game system, with a status mark per row: [checklist.md](checklist.md).
- The command behind each "tested with `MP_DEBUG_...`": [test-recipes.md](test-recipes.md).
- What each module does: [architecture.md](architecture.md).

Add a row when a feature is merged into `src/`. Say what was tested and what was not.

| Feature | Where |
|---|---|
| Luigi spawns beside Mario in every stage (not the title/file select) and flies in with him | player2.cpp, flyin.cpp |
| Wii Remote 2 drives Luigi; its co-star pointer powers are off while Luigi plays | input.cpp, costar.cpp |
| Side-by-side split screen, Luigi chase camera (D-pad turns it); full screen in cutscenes. Setting "Split screen: Off / 30 fps / 60 fps / Auto" (default 60): 60 fps draws the 3D scene twice a frame (both halves every frame; Dolphin: +0.8 ms CPU per frame on Good Egg, the GPU cost needs the real Wii); 30 fps alternates halves; Auto is 60 fps until three frames close together take more than one TV frame, then 30 fps for ten seconds (tested with forced slow frames, `MP_DEBUG_AUTO`; never yet on a Wii) | split.cpp |
| Pointer aiming and screen positions of 3D things follow each camera's half | screenpos.cpp |
| Luigi's camera in 2D sections views the plane head-on: Mario's 2D view (side and "up") when Mario's camera looks along the plane's normal too, else from the side it was on, not turning over when gravity flips; no wall pull-in there (the invisible plane walls) (tested: Bowser's Star Reactor's first room, both halves alike) | split.cpp |
| Objects near Luigi stay alive and drawn when Mario is far away: clipping counts both cameras (A/B tested: Luigi 27,800 units from Mario in Good Egg; without it his planet and launch star vanished) | clipping.cpp |
| Luigi's camera keeps Mario's camera's distance and height (eased); water reflections (mirror lakes) per half | split.cpp |
| Luigi's power-up models are loaded (the stage only loaded the save character's: Luigi taking a Bee/Boo/Spring/Ice/Rainbow item would freeze) | powerups.cpp |
| Bosses and enemies chase the nearer player (MR::moveAndTurnToPlayer); Major Burrows counts Luigi's ground pound; a Bomb Boo Luigi catches hangs from Luigi's hand and swings with Wii Remote 2 (untested: no awake Bomb Boo outside Bouldergeist's fight); the airship cannon-shell bounce goes to the player who landed | targeting.cpp, bosses.cpp |
| Split screen drawing: 3D in the half, 2D screen passes (HUD, silhouettes, underwater filter) over the whole screen clipped to the half; water refraction mapped to the half; texture passes in EFB corners (collision shadows) untouched | split.cpp |
| Per-player HUD: life meter each; Luigi's own lives counter (Luigi icon) | hud.cpp, lives.cpp |
| Pause menu "Multiplayer" page (button 2): Split screen, Player 2, Respawn | settings.cpp |
| A death costs that player a life and they respawn beside the partner; pits catch Luigi too | respawn.cpp |
| Luigi with no lives sits out the stage; 1-ups count for both | lives.cpp |
| Button 1 teleports to the partner: debug and test builds only (`MP_DEBUG`, `MP_WARP`); removed from the release at the user's request | player2.cpp |
| Each player uses launch stars, sling stars, pipes, poles, swings, vines and rides alone; one player per object. The object a player holds runs with that player as "the player"; its cameras stay off player 1's camera when player 2 holds it; free rides put their grab point beside the nearer player (tested with `MP_DEBUG_BINDS`: launch star, pipe, pole, swing for player 2, launch star, pole and swing for player 1; untested: sling star, vine, Star Ball, manta ray, bubbles). Cannons and pull stars are player 1's: Luigi goes along, parked, and returns beside Mario when Mario stands (pull star tested in Space Junk) | binds.cpp, interaction.cpp, aiming.cpp, player2.cpp |
| Either player takes a Power Star; the other one celebrates beside them, in the same star-get animation (the game's remote-demo state), and sits a Grand Star's star-get out (tested both ways: `MP_DEBUG_STORY=3` with `MP_DEBUG_STORY_STAR_HERE`, and `MP_DEBUG_STORY_WHO=1`, through "You got a Star!" to the dome) | binds.cpp, cutscenes.cpp |
| Either player talks to characters: the nearer one, with their Wii Remote; the other listens. The screen stays split in player 2's conversations (tested: `MP_DEBUG_TALK` on Honeyhive's first bee, both players) | talk.cpp, cutscenes.cpp |
| Wii Remote 1's pointer aims through the camera of the half it is in: targets, depth, world position (tested: `MP_DEBUG_POINTER`, 25 units off the player aimed at in either half; not with a real pointer) | screenpos.cpp |
| Once per half: "Welcome to the Galaxy!", the comet timer (three quarters size, at the bottom of each half), the purple coin counter and the bomb timer (half size) (tested: speed-run and purple coin scenarios of Good Egg; bomb timer untested) | banner.cpp |
| No image effect while split, also when one is turned on by hand (the sea's bloom under water whited out player 2's half in Kingfin's sea); underwater tint by player 2's own camera depth, "camera under water" answered per half | split.cpp, splitfx.cpp |
| No blue band at the split line in player 1's half at 60 fps: the half's last 32 columns are copied, mirrored, across the line before the screen is captured for ripples (A/B tested on Beach Bowl's sea, `MP_DEBUG_BAND_OFF`) | splitfx.cpp |
| Players don't hit each other (no sparks) but are solid to each other: overlapping bodies push apart through Mario's own push (tested with `MP_DEBUG_COLLIDE`: Luigi put inside Mario → 80 apart within 10 frames; Luigi walking into Mario stops 70 away and pushes him along, never closer than 69) | player2.cpp |
| Cutscenes and Mario's miss: Luigi sits out (parked) and returns beside Mario. Star-gets: the Power Star row above; Luigi is parked for a Grand Star, or when he cannot join (dead, respawning, parked). Player 1's conversations: Luigi listens; split screen stays on under boss/event cameras, full screen only in cutscenes (FEATURES regression passes; Bowser arena shows both halves; boss fights tested since: the boss row in [checklist.md](checklist.md)) | cutscenes.cpp, player2.cpp, split.cpp |
| Enemies and other objects aim at the nearer player through the game's movement helpers | targeting.cpp |
| Enemies and bosses that read the player's position directly (Magikoopas, Octoombas, Bullet Bills, Boos, piranha plants, Bowser's fire...) see the nearer player while their own logic runs; Megaleg excluded. Untested: Bullet Bills (switch-gated), power-up-form checks, most bosses | aiming.cpp |
| A death respawns the player above where the partner last stood for half a second (not above a partner in mid-air): two players falling into a pit lose one life each (tested with `MP_DEBUG_PIT`) | respawn.cpp |
| Switch areas trigger for either player; collapsing tiles and waiting platforms react to Luigi; invisible walls push Luigi; black holes keep working after a respawn; death floors kill the player who touched them; each half uses its own player's light. `MP_DEBUG_AREAS` tests pass: death floor, switch area, black hole (both players, stays active), collapsing tile, invisible wall, fire bar. Flip panels: the test passes too (`MP_DEBUG_AREAS=4`: `flip panel ... p2 on it 1, nerve changed 1`; an earlier version of the test dropped Luigi beside the panel) | areas.cpp, debug_areas.cpp |
| Long hazards hit either player (the nearer, or each in turn when both touch): fire bars, fire jets, lava geysers and prominences, beams, shock waves, electric rails, rain clouds, fountains, Tarantox's sensors. Untested: SearchBeamer, LavaProminenceTriple, BeamGoRoundBeam, moving crystal cages, Tarantox, the turn-taking | hazards.cpp |
| Luigi's air meter and Bee flight meter: beside Luigi in his half, draining with his air (`MP_DEBUG_AREAS=7` in Beach Bowl; a hang when Luigi entered water was found and fixed: showing the meter re-entered its own update). The Bee meter shows beside Luigi in the air (`MP_DEBUG_POWERUP`); its running down is untested. The underwater tint of Luigi's half is in splitfx.cpp (row "No image effect while split" above) | hud.cpp |
| Coins, star bits, stars, purple coins: one shared count (the game's) | (game) |
| Drop-in/out on Wii Remote 2 connect (untested), Player 2 off/on (tested) | player2.cpp |
| Heap reserved for the mod whatever path the disc loader takes, state set up at boot (real Wii safety) | boot.cpp |
| Frame times on screen for a real Wii: `-D MP_PROFILE` shows CPU, drawing and GPU wait per frame, with and without player 2, in the pause menu (tested in Dolphin: the three lines show; numbers are Dolphin's) | profile.cpp |
| Debug: free heap and file requests per stage (`-D MP_DEBUG_MEMORY`; Good Egg 1: MEM1 scene 2075 of 8488 KB free, MEM2 scene 687 of 3826 KB, 120 of 320 file requests), a cIOS-sized MEM2 (`-D MP_DEBUG_CIOS_MEM2`, untested) | debug_memory.cpp |
