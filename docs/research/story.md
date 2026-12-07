# Stars, cutscenes, NPCs and the hub (work/story)

> **Status, 2026-12-06.** Research notes of the first session. The drafts were in `work/story/` and are merged: `cutscenes.cpp` into `src/cutscenes.cpp`, `banner.cpp` into `src/banner.cpp`, `story_debug.cpp` into `src/debug/debug.cpp` (`MP_DEBUG_STORY`). `star_handoff.cpp` is superseded: either player takes a star (`src/binds.cpp`) and the other celebrates (`src/cutscenes.cpp`); `bringPlayer1ToStar` is gone. Changed since: either player talks to characters (`src/talk.cpp`). Kept as written on 2026-12-05; the rest of this file is not updated. "Fixed in draft" now means merged into `src/`. The `--check ... --src work/...` commands no longer apply (`work/` is not in git). Check an address against `src/` before relying on it. Current state: [features.md](../features.md), [checklist.md](../checklist.md).

Drafts, compiled and linked with
`python scripts/build.py --check build/check-story --src work/story/cutscenes.cpp --src work/story/banner.cpp --src work/story/star_handoff.cpp --src work/story/story_debug.cpp`
(release, no warnings), and with `-D MP_DEBUG -D MP_DEBUG_STAGE=EggStarGalaxy -D MP_DEBUG_INPUT -D MP_DEBUG_STORY=1|2|3`. None of it has run in Dolphin yet.

| File | What |
|---|---|
| `cutscenes.cpp` | Player 2 sits out (parked) every cutscene except conversations, the star-get and player 1's miss; listens (talk state) during conversations |
| `banner.cpp` | "Welcome to the Galaxy!" drawn once per half, half size, centred in each half |
| `star_handoff.cpp` | Proposed replacement for `player2.cpp`'s `bringPlayer1ToStar` (a function, not a hook: player2.cpp owns that hook) |
| `story_debug.cpp` | Scripted harness tests, `-D MP_DEBUG_STORY=1/2/3` (debug builds only) |

## Hooks (USA, RMGE01)

| Address | Kind | Replaces | Original word | File |
|---|---|---|---|---|
| `0x802AFD80` | kmBranch + trampoline | `MarioActor::movement` entry (`stwu r1,-400(r1)`, trampoline jumps to `+4`) | `9421FE70` | cutscenes.cpp |
| `0x800BA678` | kmCall | `DemoDirector::startDemo`'s `bl DemoSimpleCastHolder::movementOnAllCasts` (r3 = the holder, director already active with the name set) | `48002D3D` (to `0x800BD3B4`) | cutscenes.cpp |
| `0x803F84A0` | kmBranch | `MR::requestPowerStarGetDemo` (one `b GameSceneFunction::requestPowerStarGetDemo` = `0x8033F964`) | `4BF474C4` | cutscenes.cpp |
| `0x803F84A4` | kmBranch | `MR::requestGrandStarGetDemo` (one `b` to `0x8033F988`) | `4BF474E4` | cutscenes.cpp |
| `0x805C48C0` | kmWritePointer | `__vt__12SimpleLayout` (`0x805C48A8`) + 0x18 = draw slot, was `LayoutActor::draw` `0x803661A4` | `803661A4` | banner.cpp |

How each was verified: address from `Petari/config/RMGE01/symbols.txt`; function disassembled from `Petari/build/RMGE01/main.elf` with `powerpc-eabi-objdump -d --start-address --stop-address`; the original word read from `build/main.orig.dol` (DOL section table); in `build/check-story/main.dol` each address now branches/points into the mod (`0x806C....`). None of these addresses is hooked by `src/` (checked against every `km*` line). The trampoline disassembles to `stwu r1,-400(r1); lis r12,0x802A; ori r12,r12,0xFD84; mtctr; bctr`.

Constants used (verified the same way):
- `0x8056376D` = the Welcome banner's NameObj name, the string literal `"Welcome表示"` that `ScenarioStarter::init` passes to `MR::createSimpleLayout` (`lis r31,0x8056; addi r31,r31,0x3768; addi r3,r31,5` before `bl createSimpleLayout` at `0x800C2040`). DOL bytes: `Welcome` + `95 5C 8E A6`. `NameObj` keeps the pointer (`mName(pName)`), so comparing pointers identifies the banner without any state.
- `"会話"` (the conversation cutscene's name): the compiled literal is `89 EF 98 62`, the same bytes as the game's at `0x805A2310` (used by `TalkDirector::prepTalk`'s `tryStartDemoMarioPuppetable`). `MR::isDemoActive(const char*)` compares strings, so the mod's own copy works.
- Debug only: `__vt__9PowerStar` = `0x80587430`, `NrvPowerStar::PowerStarNrvWait::sInstance` = `0x806A0BF0`.

## New state

None in release builds: everything is read from the game or from existing `MpState` fields (`player2Parked`, `player1LandedFrames`, `respawnPending`).
Debug builds with `MP_DEBUG_STORY` only: `struct StoryDebug` at the placeholder `MP_STATE_ADDR + 0xA00` (reset when `MpDebug::stageFrames <= 1`; move it into `MpDebug` when integrating):

| Field | Type | Meaning |
|---|---|---|
| `star` | `LiveActor*` | test 3's Power Star |
| `starGet` | `bool` | test 3: the star-get has started (logged once) |

## Findings

### 1. Power Star and Grand Star pickup
Player 1 grabbing a star: Mario's sensor pass lists the star (`MarioActor::addRushSensor`), the next update's `tryStandardRush` picks it (stars are "high priority" targets: `getHighPriorityTarget`, so they work mid-air, hanging, hurt), `beginRush` sends `ACTMES_AUTORUSH_BEGIN`, `PowerStar::receiveOtherMsg` (only in its Wait nerve) binds player 1 and goes to `StageClearDemo`, whose first step calls `MR::requestPowerStarGetDemo` (GameScene nerve `PowerStarGet` / `GrandStarGet`), starts the anim camera (event camera: split screen goes full screen), kills projectiles (`ACTMES_START_POWER_STAR_GET`), and `GameStageClearSequence` does a 10-frame hit-stop, the fanfare, the "GetStar" layout, the wipe and `requestChangeStageAfterStageClear`.

**The star-get is not a cutscene: the stage keeps running.** Before the drafts, player 2 stays where they were, visible (possibly in the shot), on Wii Remote 2, and enemies still move. If player 2 dies then: `respawn.cpp`'s `catchDeath` sees player 1 bound (`!isEnableNerveChange()`) as "down too" and lets the death through; player 2's game-over nerve starts the player event "マリオダウン" → `PlayerEventGameOver` → `MR::requestStartGameOverDemo` → `GameScene::requestStartGameOverDemo` switches the scene from `PowerStarGet` to `GameOver`. The clear sequence never finishes: **the star is most likely lost**. **Fixed in draft** (cutscenes.cpp): player 2 is parked the moment the star-get is requested (before the hit-stop), and kept parked (player 1 stays bound to the star, so player2.cpp never brings them back; the stage then ends).

Player 2 touching a star (player2.cpp `bringPlayer1ToStar`): player 1 is warped onto it when `isEnableNerveChange()` (Wait/NoRush nerve: not in the game's miss, not bound), not bound (`_934`) and no cutscene.
- Mid-air: works (feet at the star's centre; the sensors overlap, 75 + 120 units, even after a frame of falling).
- Far away: works (warp across the stage; the camera cuts, then the star-get camera takes over).
- In a bind (pole, swing, Star Ball, manta, pull star): no warp until player 1 lets go; player 2 has to keep touching the star. Travel objects park player 2, so no touch then. Left as is (forcing player 1 out of a ride is riskier than waiting).
- Dead: in the game's miss, nothing happens (correct). With a respawn pending, player 1 is warped, then the respawn moves them above player 2 (still near the star): works, wasted warp.
- **Pinning (bug)**: the warp repeats every frame player 2 touches the star. If player 1 cannot grab right away (pressed flat, stunned, `NoRush` in a Cosmic Mario race, star still rising), player 1 is held in mid-air at the star. **Fixed in draft** (`star_handoff.cpp`, needs the patch below): no warp when player 1's feet are already within 100 units, none while player 1's respawn is pending, one log line per handoff.

Optional idea, not drafted: let Luigi celebrate with Mario. The game already has it for the galaxies where Luigi joins the star-get (`PowerStar::initModel`/`exeStageClearDemo`: `LuigiNPC` model with its own "PowerStarGet" animation, placed by the star's matrix, framed by the star-get camera). Forcing `isPowerStarGetDemoWithLuigiCurrentGalaxy[AndScenario]` true (3 call sites + `makeArchiveList`) while player 2 plays would show it everywhere, at the cost of a LuigiNPC model per star (heap) and a wrong character when player 1 plays Luigi.

### 2. Other cutscenes
What a cutscene does (`DemoStartRequestUtil::startDemoSystem` → `SceneNameObjMovementController::requestStopSceneFor(type)`):

| Type | Started by | Effect on player 2 (before the drafts) |
|---|---|---|
| 1 | `MR::tryStartDemo*`, `requestStartDemo*`, time-keep cutscenes | Everything suspended, both players included (only casts, camera, sensors, layouts run): player 2 frozen in place, **visible in the shots** (also where player 1 is hidden or moved) |
| 2 | `...MarioPuppetable...` (player 1 moved by the cutscene, e.g. the dome jump-out, the star appear in Bowser fights), and NPC conversations ("会話", `TalkDirector::prepTalk` for every talk that is not a short balloon) | Players keep moving: **player 2 walks around on Wii Remote 2** in a frozen world; touches frozen enemies/items (messages still go through); death areas are suspended, so a fall only kills after the cutscene |
| 3 | `MR::startTalkingSequence` (conversations without a talk cutscene) | Only enemies stop: player 2 free; map hazards still run |
| 5 | end of a cutscene waiting for the camera | as type 1 |

`MR::isDemoActive()` is true for all of them (`DemoDirector::startDemo` is the one place `mIsActive` is set).
**Fixed in draft** (cutscenes.cpp): at `DemoDirector::startDemo` (every cutscene, before anything is frozen) player 2 is parked unless the cutscene is a conversation; player2.cpp's existing logic keeps them parked (it waits for `!MR::isDemoActive()` and player 1 on the ground for 30 frames) and then puts them beside player 1. A per-update check in `MarioActor::movement` (player 2 only) catches anything that slipped through, and also parks player 2 during player 1's own miss (no respawn), so player 2 cannot die on top of it (a second "マリオダウン" event) or play on during the "Too Bad".

### 3. NPC talk
- Talking is player 1's only, and that is unchanged: `TalkDirector::request`/`TalkMessageCtrl::isNearPlayer` measure from `MR::getPlayerCenterPos` (player 1), `TalkState` reads `MR::testCorePadTriggerA(0)`, and talks start from the NPC's own update (`NPCActor::exeWait` → `MR::tryTalkNearPlayerAndStartTalkAction`), never inside a message, so interaction.cpp's "player 2 is the player" scope never starts a talk. The "A" balloon shows near Mario only. **Works.**
- NPC message handlers reached through interaction.cpp with player 2 (`NPCActor::receiveMsgPlayerAttack`: trample/hip drop/spin set reaction flags; `sendMsgAwayJump` goes to player 2's sensor) are harmless. `Butler`/`ButlerMap` (Lubba) star bit reactions come from Wii Remote 1's pointer. `TicoRail` "touch to talk" is Luma-to-Luma only. **Works.**
- Hungry Lumas (`TicoFat`): fed by pointing Wii Remote 1 at them and holding B (`MR::testCorePadButtonB(0)`, shared star bit count), with a global event camera (full screen while feeding); the transformation is a cutscene (player 2 parked). `TicoShop` (Luma shop), Toads (`Kinopio`, `KinopioAstro`), Rosalina, Lubba: talk-based, player 1. Items they give go to whoever touches them (lives.cpp). **Works.**
- During a conversation player 2 used to run around (types 2/3 above). **Fixed in draft**: while the "会話" cutscene runs, player 2 enters Mario's own talk state (`Mario::startTalk`: stops, plays "見る", faces `MR::getTalkingActor()` or player 1; the talk state ignores the controls) once on the ground and free (no other state, not bound, alive), and leaves it (`Mario::endTalk`) when the conversation ends. Talks with no cutscene (signs, short balloons: the world keeps running) leave player 2 alone.
- Minor, not drafted: `TalkMessageCtrl_IsNearPlayer` branches use `MR::isNearPlayerAnyTime`, which targeting.cpp aims at the nearer player: a dialogue branch can see Luigi's distance. `hud.cpp`'s player 2 meter stays up during conversations (the game hides its own HUD during cutscenes).

### 4. Comet Observatory
- Dome and room entrances are `AstroChangeStageCube` areas: player 1's position only (`MR::getPlayerPos`, `MR::isPlayerInBind`). Luigi walking in does nothing; Mario walking in wipes to the dome stage, and the new stage creates a new player 2. **Works.** Cosmetic: the circle wipe is centred on Mario's screen position, so with split screen player 2's half goes black first.
- Inside a dome (`AstroDome` stage): player 2 joins beside Mario once he stands for 30 frames. Mario pulls himself to the dome's blue star with the pointer (`AstroDomeBlueStar`, a bind Luigi cannot take); then the galaxy select (`AstroDomeCameraController`, actor camera: full screen). Choosing a galaxy plays "マリオ飛び出し" (puppetable cutscene: player 2 parked by the draft) and goes to the scenario select. **Expected to work, untested**: Luigi can walk the dome floor meanwhile.
- Travel in the hub: launch stars and sling stars carry Luigi along (player2.cpp). Pull stars bind player 1 only (Luigi stays, button 1 to catch up), as in galaxies.
- Returning to the hub (star return cutscenes "パワースター帰還", "グランドスター帰還", dome jump-out "飛び出す"): cutscenes at stage start, player 2 already parked; appears once player 1 has landed. **Works** (and the draft keeps it parked through them).
- Galaxy map (`GalaxyMapController`, from Lubba's talk or "new galaxy" cutscenes): GameScene's `GalaxyMap` nerve stops all actors and only layouts run; split screen is already off then (talk camera / cutscene). **Works.**

### 5. "Welcome to the Galaxy!" and other full-screen layouts
Split screen draws 2D over the whole screen clipped to the half (30 fps mode) or once over both halves (60 fps mode), so a centred banner is cut in two, one part per half. The banner (`ScenarioStarter`'s `"Welcome"` SimpleLayout) shows right after the fly-in, as player 2 joins: the screen is split from its first frames (the start camera is not an event camera).
**Fixed in draft** (banner.cpp): while split, the banner is drawn twice, scaled by 0.5 around the screen centre and moved to each half's centre (±152 layout units), through the layout's `DrawInfo` view matrix (the root pane's parent) and a `Layout::CalculateMtx` before each draw; its animation is untouched. 30 fps mode: the scissor keeps the copy of the half being drawn. 60 fps mode: both copies show. Each player sees the whole banner, half size, in their own picture. Hiding it was the alternative (one condition in the same hook).
Other layouts with the same problem while split (not drafted; same treatment works for any layout, by its class's vtable draw slot or by `LayoutManager::draw` keyed on `mLayoutName`): comet timer (`TimeLimitLayout`, "TimeLimit"), purple coin counter ("PurpleCoinCounter"), `BombTimerLayout`, guidance layouts (`PlayerActionGuidance`, `SurfingGuidance`, `StarPointerGuidance`). The scenario title, "GetStar", miss and cutscene layouts only show with split screen off.

## Proposed patches outside work/story
1. `player2.cpp` + `mp.hpp`: declare `void mpStoryBringPlayer1ToStar(HitSensor* star);` and call it in `addRushSensor` instead of `bringPlayer1ToStar` (then delete that function).
2. Optional, `player2.cpp` `isPlayer2Ready` + `mp.hpp` (`bool mpStoryKeepsPlayer2Out();`): `settled = ... && !mpStoryKeepsPlayer2Out();`. Without it, during player 1's miss player2.cpp brings player 2 back after 30 frames and cutscenes.cpp parks them again in the same update: unseen, but "[mp] player 2 joins" / "sits out the miss" are logged every 30 frames until the stage restarts. (Cutscenes and the star-get do not cycle: player2.cpp already waits for those.)
3. For respawn.cpp's owner (related): `catchDeath` treats a partner who is bound (pole, ride, star-get, launch star...) as down, because `isEnableNerveChange()` is false for a bound player, so a death then becomes the game's miss for the team. Checking the partner's game-over nerves (and `respawnPending`) instead would keep respawns working while the partner rides something.
4. `cutscenes.cpp` calls `mpStoryDebugFrame()` (story_debug.cpp) from player 1's update in `MP_DEBUG_STORY` builds; when integrating, that call can move to `debug.cpp`'s `mpDebugFrame`.

## Risks
- `MarioActor::movement`'s entry (`0x802AFD80`) is a natural hook for other drafts (bosses, areas): merge them into one hook if another draft uses it.
- Parking on every non-conversation cutscene: after a switch camera, a door opening or a boss phase cutscene, player 2 reappears beside player 1 (30 frames after player 1 lands), wherever they were before. Simple and safe (cannot be hurt, cannot fall during a frozen world, never in the shot); the alternative (hidden in place, back where they were if player 1 did not move far) needs state and a change to player2.cpp's unpark. Coordinate with work/bosses.
- Conversations: `Mario::startTalk` on player 2 is untested; the "見る" animation is in Luigi's set (same names as Mario's). Player 2 in the air when a conversation starts keeps playing until they land.
- Hiding player 2 the instant player 1 touches a star: the star-get camera frames player 1, so it should go unnoticed, but if player 2 stood right beside player 1 they vanish on screen.
- banner.cpp recalculates the layout's pane matrices during the draw (nw4r allows it; untested). It only touches the Welcome banner while split and alive.
- All addresses are USA (RMGE01) only.

## Harness tests (priority order)
Build each with `python scripts/build.py -D MP_DEBUG -D MP_DEBUG_STAGE=EggStarGalaxy ... ` after adding the drafts to `src/` (or `--src` them into a build), run `sh scripts/dolphin-test.sh run 90`, read the `[mp]` lines and the frames. `t` = `MpDebug::stageFrames`.

1. **Star-get with player 2** (`-D MP_DEBUG_STORY=3`, Good Egg scenario 1). At t=1200 the stage's first Power Star (whichever the stage places; boss stars start hidden) is made to wait, visible, at its spot ("[mp] story: power star ... at (x y z)"); from t=1300 player 2 is put on it every 10 frames.
   Expect: player 1 pulled onto the star (position jumps to the star; with patch 1 "[mp] player 2 touched a star: player 1 takes it"), "[mp] player 2 sits out the star get", "[mp] story t=...: star get started", then `starget 1`, `parked 1 hidden 1` in the log lines, no game-over, and the stage-clear wipe and stage change (log of the next scene). Frames: star-get camera on Mario, no Luigi.
   If "no power star in this stage", try `MP_DEBUG_STAGE=HoneyBeeKingdomGalaxy` or `BattleShipGalaxy`.
2. **Cutscene** (`-D MP_DEBUG_STORY=1`, Good Egg 1). A programmable cutscene on player 1 from t=1200 to 1320.
   Expect: "[mp] player 2 sits out the cutscene" at t=1200, `demo 1 parked 1 hidden 1` until 1320, then "[mp] player 2 joins" about 30 frames later with player 2 beside player 1 (debug.cpp's position lines). Frames: full screen during the cutscene, no Luigi, split again after.
3. **Conversation** (`-D MP_DEBUG_STORY=2 -D MP_DEBUG_INPUT`, Good Egg 1). `MR::startTalkingSequence` from t=860 to 1050 while MP_DEBUG_INPUT pushes Wii Remote 2's stick (900-1020) and presses A at 1080.
   Expect: no "sits out", `talk 1` from about t=870, player 2's position unchanged between t=870 and 1040 despite the stick, `talk 0` after 1050, a jump at 1080 (y changes). Player 2 must be standing at t=860 (the intro is over by about t=700 in Good Egg); if not, the test shows `talk 0` and player 2 walking.
4. **Welcome banner** (plain debug build, Good Egg 1, `-D MP_DEBUG_SPLIT=1` then `=2`). Frames from the landing (player 2 joins) for about 3 s.
   Expect: a complete, half-size "Welcome" banner centred in each half; no banner cut at the middle; nothing left after it ends.
5. **Regression**: the existing sweep on a few galaxies (`sh scripts/sweep.sh 80 EggStarGalaxy HeavensDoorGalaxy AstroGalaxy KoopaJrShipLv1Galaxy`): Luigi still joins after every intro (Gateway's bunny talk is a conversation: Luigi stays parked from the intro), no "sits out" lines outside cutscenes.

User tests in the warp build (`-D MP_WARP`), in order: a real Power Star touched by Luigi with Mario mid-air / far / on a pole; a Grand Star after a boss (boss intro and star appear cutscenes: Luigi hidden, back beside Mario after); Lubba's map and a Toad conversation in the Observatory (Luigi stops and looks at the speaker); feeding a Hungry Luma; entering a dome, Luigi on the dome floor while Mario grabs the blue star and picks a galaxy; the Welcome banner in both split modes.
