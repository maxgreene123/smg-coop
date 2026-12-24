/* Debug options for test runs (scripts/dolphin-test.sh), built with
 *   python scripts/build.py -D MP_DEBUG [options]
 * One test option per build (plus the stage, the split mode and boss
 * spots): every test at once does not fit the mod's 64 KB.
 * Options (-D ...):
 *   MP_DEBUG_STAGE=Name [MP_DEBUG_SCENARIO=N] [MP_DEBUG_STAGE_DELAY=N]
 *       load that galaxy straight from the title screen (no save file
 *       needed), N frames (default 60) after the title screen's stage is
 *       set up, or as soon after that as the title screen runs (it does
 *       from about 37 frames; 300 was the default until 2026-12-06: dumped
 *       frame numbers are 240 lower since). Every debug build skips the
 *       Wii strap screen at boot
 *   MP_DEBUG_INPUT
 *       scripted Wii Remote 2 input once player 2 appears: hold the Nunchuk
 *       stick up, then press A (player 2 should walk, then jump; player 1
 *       should stay put)
 *   MP_DEBUG_PAUSE
 *       scripted pause menu: open the settings page and change settings
 *       (starts in the 60 fps split mode itself unless MP_DEBUG_SPLIT is given)
 *   MP_DEBUG_METER1
 *       player 2's life meter after a come-back with one life left
 *       (hud.cpp): t=1100 player 2's health 1; t=1110 to 1169 "Player 2:
 *       Off" (parked, the meter goes), then on again: the meter comes back,
 *       and must be the ordinary one ("one-hit meter 0"); t=1400 player 2
 *       has caught a Life Mushroom (the flag its catch sets): the meter
 *       grows to six. Before the fix the one-hit meter came back and the
 *       mushroom was a crash. "test done: meter" at t=1700
 *   MP_DEBUG_SETTINGS=N
 *       the settings kept with the save file (settings.cpp). 1: Wii Remote 2
 *       pauses, opens the settings page and turns the split screen off,
 *       Wii Remote 1 sets "When close: One screen"; then, as a power cycle
 *       would, the file's flag byte goes through the game's own writer and
 *       reader (into the copy made at a stage's start), the settings are
 *       put back to the defaults and read from the file as a load reads
 *       them. 2: the same, then the file is written to the console's
 *       memory (file 1, the game's "Saving" window). 3: a later start: file
 *       1 is loaded as the file select loads it, and its settings logged
 *       (run 2 first; then remove the test profile's save: test-recipes.md)
 *   MP_DEBUG_MENUS=N
 *       debug_menus.cpp: lives, pause menu buttons, skipped fly-in, first-
 *       person view, purple coins, daredevil comet (see its header)
 *   MP_DEBUG_FEATURES
 *       player 2 walks off and teleports back (button 1), loses a life
 *       point (meter), dies (respawns at player 1); then player 1 dies
 *       (respawns at player 2)
 *   MP_DEBUG_POWERUP
 *       player 2 is put on the stage's first power-up item (then, if still
 *       caged, given a Bee Mushroom as the item would): player 2 (not
 *       player 1) should change form, not parked by its own cutscene;
 *       t=2000-2150 Wii Remote 2's A is held: a Bee player 2 flies and
 *       player 2's Bee meter shows ("sub meter 2") and runs down ("fly")
 *   MP_DEBUG_POWERUP_ITEM=VTABLE [MP_DEBUG_POWERUP_X/Y/Z]
 *       player 2 is held MP_DEBUG_POWERUP_BESIDE (70) units beside the live
 *       item with that vtable nearest the spot (default: player 1) and
 *       spins (t=1200-1299: crystal cages break), then put on it every 10
 *       frames t=1300-1599 until it is gone (MP_DEBUG_POWERUP_WHO=1: player
 *       1 does it; MP_DEBUG_POWERUP_P1_NEAR=d: player 1 waits d above it):
 *       player 2 (not player 1) should change form ("item t=..." lines:
 *       both players' mode and life). Vtables: Boo 0x805999AC, Fire
 *       0x80599B20, Ice 0x80599B9C, Spring 0x80599C18, Red Star 0x80599AA4,
 *       Rainbow star 0x8057B614, Life Mushroom 0x8057B740
 *   [MP_DEBUG_POWERUP_FIRST] (with MP_DEBUG_POWERUP)
 *       player 2's first Bee (the save's flag left off): the first-time
 *       camera and explanation window run; logs "first bee" every 10
 *       frames t=1800-1970 (split kept, cutscene starter, player 1 with Wii
 *       Remote 1's stick held t=1810-1950, how far player 2's camera is
 *       from them: it comes close); Wii Remote 2's A at t=1930
 *       closes the window
 *   MP_DEBUG_TRAVEL
 *       player 1 is put on a launch star and shakes Wii Remote 1: player 2
 *       should vanish, travel along and reappear beside player 1
 *   MP_DEBUG_BINDS=VTABLE [MP_DEBUG_BINDS_X/Y/Z] [MP_DEBUG_BINDS_UP=h]
 *   [MP_DEBUG_BINDS_WHO=1]
 *       debug_binds.cpp: player 2 (or player 1) is put on the nearest
 *       object with that vtable (launch star, pipe, pole, swing...) and
 *       shakes: that player alone should bind and ride (binds.cpp)
 *   MP_DEBUG_POINTER
 *       debug_pointer.cpp: Wii Remote 1's pointer is held on player 2 in
 *       their half, then on player 1: the world position under it should
 *       be at that player (screenpos.cpp)
 *   MP_DEBUG_POINTERS=1..4 (goes with any test, not with MP_DEBUG_POINTER)
 *       debug_pointer.cpp: both Wii Remotes' pointers on the screen from
 *       when the debug stage is asked for, through cutscenes, loads and
 *       split starts: 1 both in the left half, 2 both in the right, 3 one
 *       in each, 4 both sweeping across the split line; `pointers` lines
 *   MP_DEBUG_TALK [MP_DEBUG_TALK_WHO=1]
 *       debug_talk.cpp: player 2 (or player 1) is put beside the nearest
 *       character and presses A: that player should talk (talk.cpp)
 *   MP_DEBUG_CAMERA
 *       logs player 2's camera once a second (camera.cpp)
 *   MP_DEBUG_CAMERA_AREA [MP_DEBUG_CAMERA_AREA_X/Y/Z]
 *       debug_camera.cpp: player 2 in a camera area that fixes the camera's
 *       direction (Good Egg's pirate ship): player 2's camera looks that
 *       way and the D-pad does not turn it; outside it does. =2: player 2
 *       walks or swims through camera areas (towers, in and out), Wii
 *       Remote 2's stick held
 *   MP_DEBUG_WARP (with MP_WARP)
 *       scripted pause menu: the Warp row's next destination (Good Egg 1)
 *   MP_DEBUG_TURN
 *       Wii Remote 2's D-pad turns player 2's camera half a circle, to look
 *       where player 1's camera does not (clipping)
 *   MP_DEBUG_TURN with MP_DEBUG_TURN_BOTH
 *       both D-pads left: each player's camera must turn the same way
 *   MP_DEBUG_AIMING=VTABLE [MP_DEBUG_AIMING_NEAR=d] [MP_DEBUG_AIMING_FAR=d]
 *       debug_aiming.cpp: player 2 is put beside the nearest enemy with that
 *       vtable and player 1 far away, then the other way round: the enemy
 *       should face/chase/shoot the nearer player (aiming.cpp)
 *   MP_DEBUG_HAZARD [MP_DEBUG_HAZARD_WHO=1|2] [MP_DEBUG_HAZARD_ONLY=kind]
 *   [MP_DEBUG_HAZARD_SHOCK]
 *       debug_hazards.cpp: a player (default player 2) is held in the path
 *       of each long hazard in the stage, the other far away; logs
 *       "[mp] hazard RESULT <kind>: held pN touched F frames, hit H"
 *   MP_DEBUG_WATER_LOOK=N [MP_DEBUG_WATER_FRAME=T]
 *       from t=T (default 420): Wii Remote 2's D-pad right for N frames
 *       (player 2's camera turns 2.5 degrees a frame) and Wii Remote 1's
 *       D-pad right pressed twice (the game's camera turns a step each,
 *       where it may): to look at water beside the players. Negative N:
 *       D-pad left, -N frames
 *   MP_DEBUG_PIT
 *       t=1100: both players are put high in the air; player 1 is killed
 *       (as a pit would) at t=1105 and player 2 at t=1110 (with
 *       MP_DEBUG_PIT_SAME: both at t=1105): each should come
 *       back above where the other last stood (near the ground, not high
 *       up), lives 3/3, and no further deaths
 *   ... MP_DEBUG_PIT_OUT=1|2
 *       both are killed at t=1105, player 2 with no lives left, player 2
 *       first (1: the game's miss for player 1, once; the stage starts
 *       again) or player 1 first (2: player 1 respawns, player 2 is out)
 *   MP_DEBUG_AREAS=1..7
 *       areas.cpp and air meter tests (see debug_areas.cpp)
 *   MP_DEBUG_COLLIDE
 *       t=1100: player 2 is put inside player 1: they should move apart to
 *       about 80 units. t=1200: player 2 is put 140 units behind player 1
 *       (along player 2's camera; still on Good Egg's start pad) and, once
 *       the camera has settled, walks into them (stick up, t=1320-1360):
 *       player 2 should push player 1 along and never pass through (about
 *       80 apart, "ahead" stays negative, player 1's position changes)
 *   MP_DEBUG_SPLIT=N
 *       start with split screen mode N (0 off, 1 30 fps, 2 60 fps)
 *   MP_DEBUG_SCREEN
 *       logs where both players show on screen through each camera, and
 *       the way back from the screen to the world (screenpos.cpp)
 *   MP_DEBUG_STORY=1|2|3 (cutscenes.cpp; t = frames since player 2 appeared)
 *       1  a cutscene started by an object from t=1200 to t=1320: player 2
 *          sits out (hidden) and joins beside player 1 after it
 *       2  a conversation from t=1200 to t=1390 while Wii Remote 2's stick
 *          is pushed (t=1240-1360): player 2 listens (talk state, stays
 *          put), then jumps at t=1420
 *       3  the stage's first Power Star waits at its spot (t=1200; above
 *          player 1 with MP_DEBUG_STORY_STAR_HERE) and player 2 (player 1
 *          with MP_DEBUG_STORY_WHO=1) is put on it from t=1300: that
 *          player takes it, the other one celebrates beside them
 *          ("player N celebrates the star too"), the stage clears
 *   [MP_DEBUG_STORY_JUMP] (with MP_DEBUG_STORY=1)
 *       from the cutscene's end (t=1320) to t=1800 player 1 jumps on the
 *       spot each time they have stood for 10 frames (never the half
 *       second player 2's come-back waited for: player2.cpp). Player 2
 *       must come back after 3 seconds, at a landing, beside player 1, and
 *       player 1 must not be pushed: "story jump t=N: player 2 back F
 *       frames after the cutscene, p1 on the ground G, D apart along the
 *       ground"; "story jump t=1800: player 1 landed at most M from where
 *       they stood when player 2 came back". "test done: story 1" at t=1900
 *   MP_DEBUG_NUNCHUK2 (input.cpp: Nunchuk 2's notice)
 *       Nunchuk 2 counts as unplugged t=1100-1159 (too short for a
 *       notice) and t=1300-1699: player 2 sits out each time; the second
 *       time the game's "connect the Nunchuk" window shows from about 90
 *       frames on, for 150 frames, the game held still, then the game goes
 *       on until the Nunchuk is back and player 2 comes back. "nunchuk t=N:
 *       Nunchuk 2 in|out, notice count C, warning W (message) | p2 parked P"
 *       on each change. "test done: nunchuk" at t=1900
 *   MP_DEBUG_BOSS_X=x MP_DEBUG_BOSS_Y=y MP_DEBUG_BOSS_Z=z [MP_DEBUG_BOSS_FRAME=N]
 *   [MP_DEBUG_BOSS2_X/Y/Z, MP_DEBUG_BOSS3_X/Y/Z]
 *       put player 1 at that spot (a boss arena), player 2 beside, at t=N
 *       (default 900) once player 1 stands and nothing is parked and no
 *       cutscene runs; then at the second and third spots two seconds apart;
 *       Wii Remote 1's A is pressed through cutscenes (boss talk)
 *   [MP_DEBUG_BOSS_P2_X/Y/Z]
 *       then player 2 at that spot, apart from player 1, every 10 seconds
 *   MP_DEBUG_TOGETHER
 *       the setting "When close: One screen" is on; a script of near, far
 *       and camera input (debug_together.cpp)
 *   MP_DEBUG_RIDES
 *       each player on a Star Ball of their own: tilt, respawn, Wii Remote
 *       2 dropping out, the goal (debug_rides.cpp); =3 (player 2 first) or
 *       =4 (player 1 first): both balls into the goal hole, or the manta
 *       ray race run to its goal along the race's rail, then the star
 *   MP_DEBUG_NO_TUTORIAL
 *       the Star Ball and manta ray tutorials count as seen (debug runs have
 *       no save): the ball waits to be ridden, the ray starts at once
 *   MP_DEBUG_WII_HOME
 *       Wii Remote 1's HOME at t=1200 and t=1500: the HOME menu opens over
 *       the split screen and closes (frames: with MP_DEBUG_SPLIT=1, both
 *       halves must show the whole menu and come back clean)
 *   MP_DEBUG_HUD
 *       Wii Remote 1's stick held t=1300-1340: the counters (coins, star
 *       bits, stars: shown while player 1 stands) hide and show again
 *       (frames: each half has its own, clear of the meters and lives)
 *   MP_DEBUG_LUIGI_SAVE
 *       the save is Luigi's (MR::isPlayerLuigi answers yes): player 1 plays
 *       Luigi, player 2 Mario
 *   MP_DEBUG_PROGRESS=N (goes with any test)
 *       debug_progress.cpp: N Power Stars (0: enough to open MP_DEBUG_STAGE)
 *       taken in the game's data in memory before the stage is asked for,
 *       with the galaxies and story they open; no save file is written.
 *       MP_DEBUG_SCENARIO=-1 lets the game pick the Observatory's scenario
 *   MP_DEBUG_NEWGAME (MP_DEBUG_STAGE must be set, its value is not used)
 *       the stage is asked for as the file select does it after loading a
 *       file (MR::requestChangeStageInGameAfterLoadingGameData): with no
 *       save loaded that is a new game, the prologue with its picture
 *       book, Peach's letter and the arrival at the castle, which the plain
 *       jump to PeachCastleGardenGalaxy leaves out. Wii Remote 1's A is
 *       pressed every 40 frames (pages, the letter)
 *   MP_DEBUG_FUZZ=SEED [MP_DEBUG_FUZZ_TOUR=N [MP_DEBUG_FUZZ_STAGES=K]]
 *       debug_fuzz.cpp: both players play at random (sh scripts/fuzz.sh);
 *       with _TOUR each stage is left for another galaxy at a random moment
 *   MP_DEBUG_PAD2_GONE=N (goes with any test)
 *       Wii Remote 2 drops out at t=N for two seconds (input.cpp)
 *   MP_DEBUG_KEEP_SLEEP
 *       the Wii Remotes' auto sleep stays as the game sets it (debug builds
 *       switch it off: scripted input does not keep a remote awake)
 *   MP_DEBUG_SLOW (goes with any test)
 *       split mode Auto counts every frame as slow, as on a Wii that cannot
 *       draw the place twice in a TV frame: 30 fps from the third frame of
 *       every split (split.cpp)
 *   MP_DEBUG_CRASH=N [MP_DEBUG_CRASH_ALIGN]
 *       a crash on purpose at t=N: a write through a null pointer (Dolphin
 *       needs EXTRA_C='Dolphin.Core.MMU=True'), or with _ALIGN a float read
 *       at an odd address (Dolphin needs an interpreter core:
 *       EXTRA_C='Dolphin.Core.CPUCore=5'). Logs "crash screen: error ..."
 *   MP_DEBUG_HANG=N [MP_DEBUG_HANG_WAIT] (with -D MP_DIAG)
 *       a hang on purpose at t=N, for the hang detector (crash.cpp)
 *   MP_DEBUG_END=N
 *       logs "[mp] test done: t=N" at t=N (frames since player 2 appeared):
 *       where a run with no script (a look at a stage) can stop
 *   [MP_DEBUG_BOSS_ACTOR=VTABLE] (with MP_DEBUG_BOSS_X)
 *       the boss: the actor with that vtable nearest player 1 once the
 *       players are at the first spot. Logs "boss nrv N (x y z) dead D |
 *       p1 A away life L | p2 B away life M" at each change of its nerve
 *       (the first 150) and once a second
 *   [MP_DEBUG_BOSS_SWITCH] (with MP_DEBUG_BOSS_ACTOR) the boss's switch A is
 *     turned on as it is found: a fight that starts with the players'
 *     arrival (King Kaliente in Bowser Jr.'s Lava Reactor). The platforms
 *     in the lava (LavaFloater) no longer sink under a player who stands on
 *     them: a script does not hop from one to the next in time
 *   [MP_DEBUG_BOSS_COCOON] (Tarantox, MP_DEBUG_BOSS_ACTOR=0x8055D624)
 *       three seconds after the gate cutscene Tarantox's cocoon breaks, as
 *       a sling pod shot breaks it (the pods are pulled with the pointer)
 *   [MP_DEBUG_BOSS_POUND] (Major Burrows, MP_DEBUG_BOSS_ACTOR=0x805566A8)
 *       every five seconds player 2 is put above the boss and ground-pounds
 *       (Nunchuk Z); the logged nerve is his state's. He should react to
 *       player 2's ground pound (bosses.cpp): a nerve change on the frame
 *       "player 2's ground pound lands"
 * Every debug build logs both players' positions once a second, each
 * cutscene's start and end, and gives both players the spin (story-locked;
 * debug runs start with no save).
 * Every scripted test logs "[mp] test done: <name>" once its last step and
 * its last log window are over (the table below; debug_*.cpp for theirs):
 *   UNTIL='test done' sh scripts/dolphin-test.sh run SECONDS
 * stops the run there. With MP_DEBUG_END the run ends at that t instead,
 * whatever the test (to watch one for longer).
 */
#include "mp.hpp"

#ifdef MP_DEBUG
#define OBJECT_REGISTER 0x806A1220  // SingletonHolder<NameObjRegister>::sInstance: the register, its first word the current list
#include "Game/Player/MarioActor.hpp"
#include "Game/Player/MarioHolder.hpp"
#include "Game/System/WPad.hpp"
#include "Game/System/WPadHolder.hpp"
#include "Game/System/WPadStick.hpp"
#include "Game/LiveActor/Spine.hpp"
#include "Game/Util/ActorSwitchUtil.hpp"
#include "Game/Util/DemoUtil.hpp"
#include "Game/Util/ObjUtil.hpp"
#include "Game/Util/SequenceUtil.hpp"
#include "Game/Util/PlayerUtil.hpp"
#include "Game/Util/SceneUtil.hpp"
#include "Game/System/GameDataFunction.hpp"
#include "Game/System/GameSystemObjHolder.hpp"
#include "Game/System/GameSystem.hpp"
#include "Game/System/GameSystemSceneController.hpp"
#ifdef MP_DEBUG_METER1
#include "Game/Screen/MarioMeter.hpp"
#endif
#ifdef MP_DEBUG_SETTINGS
#include "Game/System/GameSequenceDirector.hpp"
#include "Game/System/GameSequenceFunction.hpp"
#include "Game/System/SaveDataHandleSequence.hpp"
#include "Game/System/SaveDataHandler.hpp"
#include "Game/System/UserFile.hpp"
#endif
#include "Game/Demo/DemoDirector.hpp"
#include "Game/Util/EventUtil.hpp"
#include "Game/Scene/LogoScene.hpp"
#include "Game/Scene/SceneObjHolder.hpp"
#include "kamek.h"
#include <revolution/os.h>

#define STRINGIFY(x) #x
#define TO_STRING(x) STRINGIFY(x)

#ifndef MP_DEBUG_SCENARIO
#define MP_DEBUG_SCENARIO 1
#endif
// The debug stage is loaded this many frames after the title screen's
// stage has been set up (its Mario created: player2.cpp tells), or later:
// once the title screen runs (mpDebugSceneRuns).
#ifndef MP_DEBUG_STAGE_DELAY
#define MP_DEBUG_STAGE_DELAY 60
#endif

// When this file's scripted tests are over: the first t past the test's
// last step and its last log window. Tests that end at no fixed t log
// theirs themselves (MP_DEBUG_STORY=3, boss spots; debug_*.cpp).
#if defined(MP_DEBUG_END)
#define TEST_END MP_DEBUG_END
#define TEST_NAME "t=" TO_STRING(MP_DEBUG_END)
#elif defined(MP_DEBUG_FEATURES)
#define TEST_END 1700  // the log's last line: t=1680
#define TEST_NAME "features"
#elif defined(MP_DEBUG_COLLIDE)
#define TEST_END 1421
#define TEST_NAME "collide"
#elif defined(MP_DEBUG_PIT) && !defined(MP_DEBUG_PIT_OUT)
#define TEST_END 1301
#define TEST_NAME "pit"
#elif defined(MP_DEBUG_INPUT)
#define TEST_END 1300  // the jump (t=1220) has landed
#define TEST_NAME "input"
#elif defined(MP_DEBUG_PAUSE)
#define TEST_END 1960  // unpaused at t=1880
#define TEST_NAME "pause"
#elif defined(MP_DEBUG_METER1)
#define TEST_END 1700  // the Life Mushroom at t=1400
#define TEST_NAME "meter"
#elif defined(MP_DEBUG_SETTINGS) && MP_DEBUG_SETTINGS == 3
#define TEST_END 400  // loaded at t=300
#define TEST_NAME "settings"
#elif defined(MP_DEBUG_SETTINGS) && MP_DEBUG_SETTINGS == 2
#define TEST_END 2500  // the save asked for at t=2100
#define TEST_NAME "settings"
#elif defined(MP_DEBUG_SETTINGS)
#define TEST_END 2100  // read back at t=2000
#define TEST_NAME "settings"
#elif defined(MP_DEBUG_POWERUP)
#define TEST_END 2400
#define TEST_NAME "powerup"
#elif defined(MP_DEBUG_STORY) && MP_DEBUG_STORY == 1 && defined(MP_DEBUG_STORY_JUMP)
#define TEST_END 1900  // the jumps end at t=1800
#define TEST_NAME "story 1"
#elif defined(MP_DEBUG_STORY) && MP_DEBUG_STORY == 1
#define TEST_END 1500
#define TEST_NAME "story 1"
#elif defined(MP_DEBUG_NUNCHUK2)
#define TEST_END 1900  // Nunchuk 2 back at t=1700
#define TEST_NAME "nunchuk"
#elif defined(MP_DEBUG_STORY) && MP_DEBUG_STORY == 2
#define TEST_END 1460
#define TEST_NAME "story 2"
#elif defined(MP_DEBUG_AUTO)
#define TEST_END 1960  // back to 60 fps at t=1902
#define TEST_NAME "auto"
#elif defined(MP_DEBUG_SCREEN)
#define TEST_END 1320  // three rounds of lines with both players in play (t=1060, 1180, 1300)
#define TEST_NAME "screen"
#elif defined(MP_DEBUG_TURN)
#define TEST_END 1330  // turned by t=1172, a second of that view, C at t=1240, then that view
#define TEST_NAME "turn"
#elif defined(MP_DEBUG_WII_HOME)
#define TEST_END 1700  // the HOME menu opened at t=1200, closed at t=1500
#define TEST_NAME "home"
#endif
// Another test's end counts, not the boss spots' (MP_DEBUG_HAZARD_SHOCK
// uses them to get into Bowser's fight).
#if defined(MP_DEBUG_BOSS_X) && !defined(TEST_END) && !defined(MP_DEBUG_STORY) && !defined(MP_DEBUG_HAZARD) && \
    !defined(MP_DEBUG_AREAS) && !defined(MP_DEBUG_AIMING) && !defined(MP_DEBUG_BINDS) && !defined(MP_DEBUG_POINTER) && \
    !defined(MP_DEBUG_TALK) && !defined(MP_DEBUG_BOSS_FIGHT) && !defined(MP_DEBUG_WALK)
#define BOSS_TEST_DONE
#endif

void mpDebugTestDone(const char* name) {
#ifndef MP_DEBUG_END
    OSReport("[mp] test done: %s\n", name);
#endif
}

void mpDebugTitleStarted() {
    MpDebug* debug = &mpState()->debug;

    if (debug->titleFrame == 0) {
        debug->titleFrame = debug->frame;
    }
}

#define GAME_SYSTEM_INSTANCE 0x806A1228         // SingletonHolder<GameSystem>::sInstance (US)
#define SCENE_CONTROLLER_NRV_NORMAL 0x806A24B4  // NrvGameSystemSceneController::GameSystemSceneControllerNormal::sInstance
#define STAGE_ASKED 0xFFFFFFFF                  // MpDebug::titleFrame once the debug stage has been asked for

// A scene runs and no change of scene is under way: a stage asked for now
// is loaded. (Asked for while the title screen is still being set up, the
// request is lost: the set-up's next step takes its place.)
bool mpDebugSceneRuns() {
    const GameSystemSceneController* controller = (*reinterpret_cast< GameSystem** >(GAME_SYSTEM_INSTANCE))->mSceneController;

    return controller->mSpine->mCurrNerve == reinterpret_cast< const Nerve* >(SCENE_CONTROLLER_NRV_NORMAL) &&
           controller->mNextNerve == nullptr;
}

#ifdef MP_DEBUG_NUNCHUK2
#include "Game/System/GameSystemErrorWatcher.hpp"
#include "Game/System/GameSystemFunction.hpp"

// MP_DEBUG_NUNCHUK2 (input.cpp's notice): Nunchuk 2, the notice's count,
// the game's warning (the error watcher's window, which holds the game
// still) and its message, player 2 parked: on each change.
static void debugNunchuk2(MpState* state) {
    const GameSystemErrorWatcher* watcher = (*reinterpret_cast< GameSystem** >(GAME_SYSTEM_INSTANCE))->mErrorWatcher;
    const WPad* pad = MR::getWPad(1);
    const char* const* message = *reinterpret_cast< const char* const* const* >(reinterpret_cast< const u8* >(watcher) + 0x0C);  // mMessage (its mId first)
    bool warning = GameSystemFunction::isOccurredSystemWarning();
    u32 key;

    if (pad == nullptr) {
        return;
    }
    key = pad->mIsSubPadConnected | warning << 1 | state->player2Parked << 2 | (state->nunchuk2Gone > 90) << 3;
    if (key != state->debug.nunchukWatch) {
        state->debug.nunchukWatch = key;
        OSReport("[mp] nunchuk t=%u: Nunchuk 2 %s, notice count %u, warning %d (%s) | p2 parked %d\n", state->debug.stageFrames,
                 pad->mIsSubPadConnected ? "in" : "out", state->nunchuk2Gone, warning, message != nullptr ? *message : "none",
                 state->player2Parked);
    }
}
#endif

// Replaces LogoScene::exeStrapFadein (the first step of the Wii strap
// reminder at boot: fade in, up to 20 seconds on screen without a button
// press, fade out): straight on to what follows it, so test runs start 21
// seconds sooner. Debug builds only.
#define LOGO_NRV_WAIT_READ_DONE reinterpret_cast< const Nerve* >(0x806A1C20)  // LogoSceneWaitReadDoneSystemArchive::sInstance

static void skipStrapScreen(LogoScene* scene) {
    scene->setNerve(LOGO_NRV_WAIT_READ_DONE);
}

kmBranch(0x803405CC, skipStrapScreen);

// Replaces MR::setAutoSleepTimeWiiRemote (at every scene's start the game
// sets the time after which an idle Wii Remote switches itself off: 5
// minutes, 15 in a few scenes): never, in debug builds. Scripted input is
// written after the remotes are read, so their idle timers never saw it:
// five minutes of game time into a run Wii Remote 2 dropped out (player 2
// parked), then Wii Remote 1 (the game's own "reconnect" window, the stage
// paused). (MP_DEBUG_KEEP_SLEEP: as the game has it.)
#ifndef MP_DEBUG_KEEP_SLEEP
extern "C" void WPADSetAutoSleepTime(u8 minutes);

static void neverSleep(bool) {
    WPADSetAutoSleepTime(0);  // 0: no auto sleep (WPAD.c)
}

kmBranch(0x803AB6AC, neverSleep);
#endif

#ifdef MP_DEBUG_LUIGI_SAVE
// Replaces MR::isPlayerLuigi (the save's character): a Luigi save, so
// player 1 plays Luigi and player 2 Mario.
static bool isPlayerLuigiSave() {
    return true;
}

kmBranch(0x803CC588, isPlayerLuigiSave);
#endif
#ifdef MP_DEBUG_POWERUP
#include "Game/MapObj/MorphItemObjNeo.hpp"
#include "Game/Player/MarioAccess.hpp"
#include "Game/System/WPadHVSwing.hpp"
#include "Game/Util/LiveActorUtil.hpp"

// MorphItemObjNeo's vtable entry for init: remember the stage's power-ups.
static void initPowerUp(MorphItemObjNeo* item, const JMapInfoIter& iter) {
    MpState* state = mpState();

    item->MorphItemObjNeo::init(iter);
    if (state->debug.starCount < MP_DEBUG_STARS) {
        state->debug.stars[state->debug.starCount++] = item;
    }
}

kmWritePointer(0x80585BBC, initPowerUp);
kmWritePointer(0x80599A34, initPowerUp);  // MorphItemNeoBee

// Player 2 is put on the stage's first power-up: player 2 should get it.
static void debugPowerUp(MpState* state) {
    u32 t = state->debug.stageFrames;
    MarioActor* p1 = MR::getMarioHolder()->getMarioActor();
    MarioActor* p2 = state->player2;

    if (t == 1200) {
        for (u32 i = 0; i < state->debug.starCount; i++) {
            LiveActor* item = state->debug.stars[i];
            bool usable = !MR::isDead(item) && !MR::isHiddenModel(item) &&
                          *reinterpret_cast< u32* >(item) == 0x80599A28;  // a visible Bee Mushroom
            OSReport("[mp] power-up %u %p (%d %d %d) dead %d hidden %d usable %d\n", i, item, (int)item->mPosition.x,
                     (int)item->mPosition.y, (int)item->mPosition.z, MR::isDead(item), MR::isHiddenModel(item), usable);
            if (state->debug.star == nullptr && usable) {
                state->debug.star = item;
            }
        }
    }
    // Player 2 beside the caged Bee Mushroom (not inside the cage), spins
    // (Wii Remote 2 shake) to break the cage, then steps onto the mushroom.
    if (state->debug.star != nullptr && t >= 1200 && t < 1260) {
        LiveActor* item = state->debug.star;
        TVec3f up(-item->mGravity.x, -item->mGravity.y, -item->mGravity.z);
        TVec3f side(up.y, -up.x, 0.0f);  // any direction across "up"
        if (side.squared() < 0.01f) {
            side.set(0.0f, up.z, -up.y);
        }
        side.setLength(130.0f);
        TVec3f pos = item->mPosition;
        pos += side;
        pos += up * 20.0f;
        mpWarpPlayer(p2, pos);
    }
    if (state->debug.star != nullptr && t >= 1270 && t < 1500 && t % 30 < 3) {
        WPad* pad2 = MR::getWPad(1);
        pad2->mCorePadSwing->mIsSwing = true;
        pad2->mCorePadSwing->mIsTriggerSwing = true;
    }
    if (state->debug.star != nullptr && t >= 1500 && t < 1700 && t % 20 == 0) {
        mpWarpPlayer(p2, state->debug.star->mPosition);
    }
    // The item still caged (no spin got through): give player 2 the Bee
    // Mushroom as touching it would (lives.cpp: the item's status change
    // as player 2), so player 2's own transformation cutscene runs.
    // A ground jump is too short for the Bee's flight (it starts 30 frames
    // into the air, once falling): player 2 starts it 600 up, A held from
    // there (debugInput).
    if (t == 2000) {
        TVec3f up = -p2->getAirGravityVec();
        mpWarpPlayer(p2, p2->mPosition + up * 600.0f);
        p2->getMario()->invalidateRelativePosition();
        OSReport("[mp] debug: player 2 put 600 up, holds A\n");
    }
    if (t == 1800 && p2->mPlayerMode == 0) {
#ifdef MP_DEBUG_POWERUP_FIRST
        // The first Bee: its camera turns the player to face the item that
        // touched them (MarioActor::_4A4, set by the item's touch).
        if (state->debug.star != nullptr) {
            p2->_4A4 = state->debug.star->getSensor("body");
        }
#else
        // (Not the "first Bee Mushroom" explanation: it turns the player to
        // face the item that touched them, and there is none here.)
        MR::onGameEventFlagBeeMarioAtFirst();
#endif
        mpActAsPlayer2(MarioAccess::changeItemStatus, 2);  // 2: Bee
        OSReport("[mp] debug: player 2 gets a Bee Mushroom\n");
    }
#ifdef MP_DEBUG_POWERUP_FIRST
    // The transformation and its explanation: split kept, who starts the
    // cutscene, where player 1 is (Wii Remote 1's stick held t=1810-1950).
    if (t >= 1800 && t < 1980 && t % 10 == 0) {
        DemoDirector* director = MR::getSceneObj< DemoDirector >(SceneObj_DemoDirector);
        OSReport("[mp] t=%u first bee: demo %d starter %p (p2 %p observer %p) split %d | p1 (%d %d %d) | p2 (%d %d %d) mode %u parked %d | camera 2 %d away\n",
                 t, director->mIsActive, director->_2C, p2, state->explainPlayer2, state->split.active, (int)p1->mPosition.x,
                 (int)p1->mPosition.y, (int)p1->mPosition.z, (int)p2->mPosition.x, (int)p2->mPosition.y,
                 (int)p2->mPosition.z, p2->mPlayerMode, state->player2Parked, (int)state->split.p2Back);
    }
#endif
    // t=2000-2150: Wii Remote 2's A is held (debugInput): a Bee player 2
    // flies; player 2's Bee meter should show (sub meter 2) and its flight
    // time (fly) run down, then refill on the ground.
    if (t >= 1180 && t < 2400 && (t % 60 == 0 || (t >= 1990 && t < 2260 && t % 15 == 0))) {
        OSReport("[mp] t=%u p1 mode %u | p2 mode %u parked %d (%d %d %d) ground %d | sub meter %u fly %d\n", t,
                 p1->mPlayerMode, p2->mPlayerMode, state->player2Parked, (int)p2->mPosition.x, (int)p2->mPosition.y,
                 (int)p2->mPosition.z, p2->getMovementStates()._1, state->hud.subMode2, (int)p2->getMario()->_402);
    }
}
#endif
#ifdef MP_DEBUG_POWERUP_ITEM
#ifndef MP_DEBUG_POWERUP_BESIDE
#define MP_DEBUG_POWERUP_BESIDE 70.0f
#endif
#include "Game/LiveActor/AllLiveActorGroup.hpp"
#include "Game/System/WPadHVSwing.hpp"
#include "Game/Util/LiveActorUtil.hpp"
#include "Game/Util/CameraUtil.hpp"
#include "Game/Player/Mario.hpp"

// MP_DEBUG_POWERUP_ITEM=VTABLE: player 2 takes the stage's item with that
// vtable (nearest MP_DEBUG_POWERUP_X/Y/Z, else player 1).
static void debugPowerUpItem(MpState* state) {
    u32 t = state->debug.stageFrames;
    MarioActor* p1 = state->player1;
    MarioActor* p2 = state->player2;
    LiveActor* item = state->debug.star;

    if (t == 1150) {
        AllLiveActorGroup* group = MR::getAllLiveActorGroup();
#ifdef MP_DEBUG_POWERUP_X
        TVec3f spot(MP_DEBUG_POWERUP_X, MP_DEBUG_POWERUP_Y, MP_DEBUG_POWERUP_Z);
#else
        TVec3f spot = p1->mPosition;
#endif
        f32 best = 0.0f;
        for (s32 i = 0; i < group->getObjNum(); i++) {
            LiveActor* actor = group->getActor(i);
            f32 distance = actor->mPosition.squared(spot);
            if (*reinterpret_cast< u32* >(actor) == MP_DEBUG_POWERUP_ITEM && !MR::isDead(actor) &&
                (item == nullptr || distance < best)) {
                item = actor;
                best = distance;
            }
        }
        state->debug.star = item;
        OSReport("[mp] item: %p (vtable %08x)", item, MP_DEBUG_POWERUP_ITEM);
        if (item != nullptr) {
            OSReport(" at (%d %d %d), %d from player 1", (int)item->mPosition.x, (int)item->mPosition.y,
                     (int)item->mPosition.z, (int)item->mPosition.distance(p1->mPosition));
        }
        OSReport("\n");
    }
#ifdef MP_DEBUG_POWERUP_P1_NEAR
    // Player 1 near the item too (MP_DEBUG_POWERUP_P1_NEAR units above it).
    if (item != nullptr && t == 1190) {
        mpWarpPlayer(p1, item->mPosition - p1->getAirGravityVec() * MP_DEBUG_POWERUP_P1_NEAR);
        p1->getMario()->invalidateRelativePosition();
    }
#endif
    // Player 2 beside the item t=1200-1299, spinning (debugInput: breaks
    // a crystal cage), then onto it every 10 frames t=1300-1599 (it may
    // float or bob) until it is gone.
    if (item != nullptr && !MR::isDead(item) && !state->player2Parked &&
        (t >= 1200 && t < 1600 && t % 10 == 0)) {
#if defined(MP_DEBUG_POWERUP_WHO) && MP_DEBUG_POWERUP_WHO == 1
        MarioActor* taker = p1;  // player 1, for comparison
#else
        MarioActor* taker = p2;
#endif
        TVec3f pos = item->mPosition;
        if (t < 1300) {
            // Beside it (crystal cages break on a spin): across the item's
            // gravity.
            TVec3f side(-item->mGravity.y, item->mGravity.x, 0.0f);
            if (side.squared() < 0.01f) {
                side.set(0.0f, -item->mGravity.z, item->mGravity.y);
            }
            side.setLength(MP_DEBUG_POWERUP_BESIDE);
            pos += side;
        }
        mpWarpPlayer(taker, pos);
        taker->getMario()->invalidateRelativePosition();
    }
    if (t >= 1160 && t <= 1800 && t % 20 == 0) {
        OSReport("[mp] item t=%u: p1 mode %u life %u | p2 mode %u life %u parked %d (%d %d %d) | item dead %d hidden %d nrv %p clipped %d | split %d p2 volume %d\n", t,
                 p1->mPlayerMode, p1->mHealth, p2->mPlayerMode, p2->mHealth, state->player2Parked, (int)p2->mPosition.x,
                 (int)p2->mPosition.y, (int)p2->mPosition.z, item != nullptr ? MR::isDead(item) : -1,
                 item != nullptr ? MR::isHiddenModel(item) : -1,
                 item != nullptr && item->mSpine != nullptr ? item->mSpine->mCurrNerve : nullptr,
                 item != nullptr ? MR::isClipped(item) : -1, state->split.active, state->split.p2VolumeValid);
        if (item != nullptr && t % 100 == 0) {
            const JGeometry::TPartition3< f32 >* plane = state->split.p2Volume.mPlanes;
            OSReport("[mp] item planes: %d %d %d %d %d %d | far %d | camera 2 at (%d %d %d)\n",
                     (int)(plane[0].mNormal.dot(item->mPosition) - plane[0].mDot), (int)(plane[1].mNormal.dot(item->mPosition) - plane[1].mDot),
                     (int)(plane[2].mNormal.dot(item->mPosition) - plane[2].mDot), (int)(plane[3].mNormal.dot(item->mPosition) - plane[3].mDot),
                     (int)(plane[4].mNormal.dot(item->mPosition) - plane[4].mDot), (int)(plane[5].mNormal.dot(item->mPosition) - plane[5].mDot),
                     (int)state->split.p2FarZ, (int)state->split.p2Eye[0], (int)state->split.p2Eye[1], (int)state->split.p2Eye[2]);
            {
                const f32 (*v)[4] = state->split.p2View;
                OSReport("[mp] item view 2: camera (%d %d %d), valid %d, 2D %d\n",
                         (int)-(v[0][0] * v[0][3] + v[1][0] * v[1][3] + v[2][0] * v[2][3]),
                         (int)-(v[0][1] * v[0][3] + v[1][1] * v[1][3] + v[2][1] * v[2][3]),
                         (int)-(v[0][2] * v[0][3] + v[1][2] * v[1][3] + v[2][2] * v[2][3]), state->split.p2CameraValid,
                         p2->getMovementStates()._37);
            }
        }
    }
#ifdef MP_DEBUG_POWERUP_FLY
#define FOO_STATUS 0x18  // MarioState.hpp: MarioStatus_Foo (the Red Star's flight)
    // Red Star: once player 2 flies (mode 7), put 600 up at t=1640; Wii
    // Remote 2 is shaken from t=1650 (debugInput: a spin in the air starts
    // the flight, Mario::trySpinJump), its stick held forward t=1660-1760.
    if (t == 1640 && p2->mPlayerMode == 7) {
        mpWarpPlayer(p2, p2->mPosition - p2->getAirGravityVec() * 600.0f);
        p2->getMario()->invalidateRelativePosition();
        OSReport("[mp] debug: player 2 put 600 up, shakes\n");
    }
    if (t >= 1630 && t <= 1800 && t % 10 == 0) {
        OSReport("[mp] fly t=%u: p2 mode %u flying %d (%d %d %d) | p1 mode %u flying %d (%d %d %d) | event camera %d\n", t,
                 p2->mPlayerMode, p2->getMario()->isStatusActive(FOO_STATUS), (int)p2->mPosition.x,
                 (int)p2->mPosition.y, (int)p2->mPosition.z, p1->mPlayerMode,
                 p1->getMario()->isStatusActive(FOO_STATUS), (int)p1->mPosition.x, (int)p1->mPosition.y,
                 (int)p1->mPosition.z, MR::isEventCameraActive());
    }
#endif
#ifdef MP_DEBUG_POWERUP_AT
#ifndef MP_DEBUG_POWERUP_AT_D
#define MP_DEBUG_POWERUP_AT_D 400.0f
#endif
#if defined(MP_DEBUG_POWERUP_WHO) && MP_DEBUG_POWERUP_WHO == 1
#define MP_DEBUG_POWERUP_WHO_PAD 0
#else
#define MP_DEBUG_POWERUP_WHO_PAD 1
#endif
    // The new form at work: t=1610 the live actor with vtable
    // MP_DEBUG_POWERUP_AT nearest MP_DEBUG_POWERUP_AT_X/Y/Z is the target;
    // t=1620, 1660, 1700 the taker is put MP_DEBUG_POWERUP_AT_D units beside
    // it, facing it, and shakes 10 frames later (debugInput: Fire throws a
    // fireball). "at" lines: the target's nerve.
    {
#if defined(MP_DEBUG_POWERUP_WHO) && MP_DEBUG_POWERUP_WHO == 1
        MarioActor* user = p1;
#else
        MarioActor* user = p2;
#endif
        LiveActor* target = state->debug.powerupTarget;
        if (t == 1610) {
            AllLiveActorGroup* all = MR::getAllLiveActorGroup();
            TVec3f atSpot(MP_DEBUG_POWERUP_AT_X, MP_DEBUG_POWERUP_AT_Y, MP_DEBUG_POWERUP_AT_Z);
            f32 nearest = 0.0f;
            for (s32 i = 0; i < all->getObjNum(); i++) {
                LiveActor* actor = all->getActor(i);
                if (*reinterpret_cast< u32* >(actor) == MP_DEBUG_POWERUP_AT && !MR::isDead(actor) &&
                    (target == nullptr || actor->mPosition.squared(atSpot) < nearest)) {
                    target = actor;
                    nearest = actor->mPosition.squared(atSpot);
                }
            }
            state->debug.powerupTarget = target;
            OSReport("[mp] at: target %p (vtable %08x)\n", target, MP_DEBUG_POWERUP_AT);
        }
        if (target != nullptr && (t == 1620 || t == 1660 || t == 1700)) {
            TVec3f side(-target->mGravity.y, target->mGravity.x, 0.0f);
            if (side.squared() < 0.01f) {
                side.set(0.0f, -target->mGravity.z, target->mGravity.y);
            }
            side.setLength(MP_DEBUG_POWERUP_AT_D);
            mpWarpPlayer(user, target->mPosition + side - target->mGravity * 50.0f);
            user->getMario()->invalidateRelativePosition();
            user->getMario()->setFrontVecKeepUp(-side);
        }
        if (target != nullptr && t >= 1610 && t <= 1800 && t % 10 == 0) {
            OSReport("[mp] at t=%u: target (%d %d %d) nrv %p dead %d | user mode %u (%d %d %d) %d from it\n", t,
                     (int)target->mPosition.x, (int)target->mPosition.y, (int)target->mPosition.z,
                     target->mSpine != nullptr ? target->mSpine->mCurrNerve : nullptr, MR::isDead(target),
                     user->mPlayerMode, (int)user->mPosition.x, (int)user->mPosition.y, (int)user->mPosition.z,
                     (int)user->mPosition.distance(target->mPosition));
        }
    }
#endif
    if (t == (item != nullptr ? 1801 : 1151)) {
        mpDebugTestDone("powerup item");
    }
}
#endif
#ifdef MP_DEBUG_POWERUP_FLY
// Debug runs have no save: the Observatory's Red Star (MorphItemObjNeo
// with Obj_arg7 1) waits for the Red Star galaxy's event. Replaces
// MR::isOnGameEventFlagRedDriver: on.
static bool isOnRedDriver() {
    return true;
}

kmBranch(0x803CD994, isOnRedDriver);
#endif
#if defined(MP_DEBUG_TRAVEL) || defined(MP_DEBUG_APART)
#include "Game/MapObj/SuperSpinDriver.hpp"
#include "Game/System/WPadHVSwing.hpp"
#include "Game/Util/LiveActorUtil.hpp"

// SuperSpinDriver's vtable entry for init: remember the stage's launch stars.
static void initLaunchStar(SuperSpinDriver* star, const JMapInfoIter& iter) {
    MpState* state = mpState();

    star->SuperSpinDriver::init(iter);
    if (state->debug.starCount < MP_DEBUG_STARS) {
        state->debug.stars[state->debug.starCount++] = star;
    }
}

kmWritePointer(0x8058FF98, initLaunchStar);
#endif

#ifdef MP_DEBUG_APART
// Player 2 goes to the launch star farthest from player 1 (far from player
// 1's camera: the game clipped everything there by player 1's camera).
static void debugApart(MpState* state) {
    MarioActor* p1 = MR::getMarioHolder()->getMarioActor();
    LiveActor* farthest = nullptr;
    f32 best = 0.0f;

    if (state->debug.stageFrames != 1100) {
        return;
    }
    for (u32 i = 0; i < state->debug.starCount; i++) {
        f32 d = state->debug.stars[i]->mPosition.squared(p1->mPosition);
        if (d > best && !MR::isDead(state->debug.stars[i])) {
            best = d;
            farthest = state->debug.stars[i];
        }
    }
    if (farthest != nullptr) {
        TVec3f pos = farthest->mPosition;
        pos -= farthest->mGravity * 300.0f;  // above it
        mpWarpPlayer(state->player2, pos);
        OSReport("[mp] debug: player 2 put at launch star %p, %d units from player 1\n", farthest,
                 (int)farthest->mPosition.distance(p1->mPosition));
    }
}
#endif
#ifdef MP_DEBUG_TRAVEL
static void debugTravel(MpState* state) {
    u32 t = state->debug.stageFrames;
    MarioActor* p1 = MR::getMarioHolder()->getMarioActor();
    MarioActor* p2 = state->player2;
    WPad* pad1 = MR::getWPad(0);

    if (t == 1200) {
        for (u32 i = 0; i < state->debug.starCount; i++) {
            LiveActor* star = state->debug.stars[i];
            OSReport("[mp] launch star %u %p (%d %d %d) dead %d\n", i, star, (int)star->mPosition.x,
                     (int)star->mPosition.y, (int)star->mPosition.z, MR::isDead(star));
            if (state->debug.star == nullptr && !MR::isDead(star)) {
                state->debug.star = star;
            }
        }
        if (state->debug.star != nullptr) {
            mpWarpPlayer(p1, state->debug.star->mPosition);
            OSReport("[mp] debug: player 1 put on launch star %p\n", state->debug.star);
        }
    }
    if (state->debug.star != nullptr && t >= 1210 && t < 1240) {
        mpWarpPlayer(p1, state->debug.star->mPosition);  // stay on it until captured
    }
    // Shake now and then: the star captures player 1, the next shake fires.
    if (state->debug.star != nullptr && t >= 1210 && t < 1600 && t % 40 < 5) {
        pad1->mCorePadSwing->mIsSwing = true;
        pad1->mCorePadSwing->mIsTriggerSwing = true;
    }
    if (state->debug.star != nullptr && t >= 1200 && t < 2400 && t % 30 == 0) {
        OSReport("[mp] t=%u p1 (%d %d %d) bound %d ground %d | p2 (%d %d %d) parked %d\n", t,
                 (int)p1->mPosition.x, (int)p1->mPosition.y, (int)p1->mPosition.z, p1->_934,
                 p1->getMovementStates()._1, (int)p2->mPosition.x, (int)p2->mPosition.y,
                 (int)p2->mPosition.z, state->player2Parked);
    }
}
#endif

#ifdef MP_DEBUG_SCREEN
#include "Game/Util/CameraUtil.hpp"
#include "Game/Util/ScreenUtil.hpp"

// A player's screen position through the current camera, and how far the
// way back to the world (at the same depth) lands from them.
static void logScreenPosition(MpState* state, const char* camera, s32 index, MarioActor* player) {
    TVec2f screen;
    TVec3f back;
    bool visible = MR::calcScreenPosition(&screen, player->mPosition);

    MR::calcWorldPositionFromScreen(&back, screen, MR::calcCameraDistanceZ(player->mPosition));
    OSReport("[mp] f=%u %s camera: p%d at (%d %d) visible %d, back off by %d (screen width %d, split %d)\n",
             state->debug.frame, camera, index, (int)screen.x, (int)screen.y, visible,
             (int)back.distance(player->mPosition), MR::getScreenWidth(), state->split.active);
}

static void debugScreen(MpState* state) {
    MarioActor* p1 = MR::getMarioHolder()->getMarioActor();

    if (state->debug.stageFrames % 120 != 60 || state->player2Parked) {
        return;
    }
    mpUsePlayer1View();
    logScreenPosition(state, "p1", 1, p1);
    logScreenPosition(state, "p1", 2, state->player2);
    mpUsePlayer2View();
    if (state->split.p2ViewSet) {
        logScreenPosition(state, "p2", 1, p1);
        logScreenPosition(state, "p2", 2, state->player2);
    }
    mpUsePlayer1View();
}
#endif

// Every cutscene's start and end (DemoDirector::_34 is the kind: 1 stops
// the scene, 2 moves player 1, 3 a conversation; _2C the starter).
static void logCutscenes(MpState* state) {
    DemoDirector* director;
    MarioActor* p1 = MR::getMarioHolder()->getMarioActor();

    if (!MR::isExistSceneObj(SceneObj_DemoDirector)) {
        return;
    }
    director = MR::getSceneObj< DemoDirector >(SceneObj_DemoDirector);
    if (director->mIsActive == state->debug.demoActive) {
        return;
    }
    state->debug.demoActive = director->mIsActive;
    if (director->mIsActive) {
        OSReport("[mp] t=%u cutscene starts: type %ld starter %p (p1 %p p2 %p) p2 parked %d\n", state->debug.stageFrames,
                 director->_34, director->_2C, p1, state->player2, state->player2Parked);
    } else {
        OSReport("[mp] t=%u cutscene ends: p1 (%d %d %d) hidden %d bound %d\n", state->debug.stageFrames,
                 (int)p1->mPosition.x, (int)p1->mPosition.y, (int)p1->mPosition.z, p1->_482, p1->_934);
    }
}

#ifdef MP_DEBUG_BOSS_X
#ifndef MP_DEBUG_BOSS_FRAME
#define MP_DEBUG_BOSS_FRAME 900
#endif
#define BOSS_STEP_FRAMES 120  // between two spots
#define BOSS_END_FRAMES 1200  // of the fight, both players in play, until the test counts as done

// The spots player 1 is put at, in order (a switch area that wakes the
// boss up, then the arena...).
static const f32 cBossSpots[][3] = {
    { MP_DEBUG_BOSS_X, MP_DEBUG_BOSS_Y, MP_DEBUG_BOSS_Z },
#ifdef MP_DEBUG_BOSS2_X
    { MP_DEBUG_BOSS2_X, MP_DEBUG_BOSS2_Y, MP_DEBUG_BOSS2_Z },
#endif
#ifdef MP_DEBUG_BOSS3_X
    { MP_DEBUG_BOSS3_X, MP_DEBUG_BOSS3_Y, MP_DEBUG_BOSS3_Z },
#endif
};

// Put the players at a boss (once a stage): the first spot once player 1
// stands on the ground (just after the fly-in, the landing jump's speed
// would carry both off the arena), each next one two seconds later, while
// nothing is parked and no cutscene runs.
static void debugBoss(MpState* state) {
    MpDebug* debug = &state->debug;
    MarioActor* p1 = MR::getMarioHolder()->getMarioActor();
    u32 step = debug->bossStep;

#ifdef MP_DEBUG_BOSS_P2_X
    // Once the last spot is reached: player 2 apart from player 1 (in the
    // way of the boss's attacks), again every 10 seconds.
    if (step >= sizeof(cBossSpots) / sizeof(cBossSpots[0]) && !state->player2Parked && !MR::isDemoActive() &&
        debug->stageFrames % 600 == 0) {
        TVec3f spot(MP_DEBUG_BOSS_P2_X, MP_DEBUG_BOSS_P2_Y, MP_DEBUG_BOSS_P2_Z);
        mpWarpPlayer(state->player2, spot);
        OSReport("[mp] t=%u debug: player 2 put apart, %d units from player 1\n", debug->stageFrames,
                 (int)spot.distance(p1->mPosition));
    }
#endif
#ifdef BOSS_TEST_DONE
    // Done: 20 seconds in a row after the last spot (or the last cutscene
    // since) with no cutscene and player 2 in play.
    if (step >= sizeof(cBossSpots) / sizeof(cBossSpots[0])) {
        if (state->player2Parked || MR::isDemoActive()) {
            debug->bossFrame = debug->stageFrames;
        } else if (debug->stageFrames == debug->bossFrame + BOSS_END_FRAMES) {
            mpDebugTestDone("boss");
        }
    }
#endif
    if (step >= sizeof(cBossSpots) / sizeof(cBossSpots[0]) || state->player2Parked || MR::isDemoActive()) {
        return;
    }
    if (step == 0 ? debug->stageFrames < MP_DEBUG_BOSS_FRAME || !p1->getMovementStates()._1
                  : debug->stageFrames < debug->bossFrame + BOSS_STEP_FRAMES) {
        return;
    }
    TVec3f pos(cBossSpots[step][0], cBossSpots[step][1], cBossSpots[step][2]);
    debug->bossStep++;
    debug->bossFrame = debug->stageFrames;
    mpWarpPlayer(p1, pos);
    mpWarpBeside(state->player2, p1);
    // A player standing on moving ground (Space Junk's start planet turns)
    // is carried along with it: Mario::moveRelativePosition would pull both
    // straight back to where they stood. Forget the ground.
    p1->getMario()->invalidateRelativePosition();
    state->player2->getMario()->invalidateRelativePosition();
    OSReport("[mp] t=%u debug: players put at the boss, spot %u (%d %d %d)\n", debug->stageFrames, step, (int)pos.x,
             (int)pos.y, (int)pos.z);
}

#ifdef MP_DEBUG_BOSS_ACTOR
#include "Game/LiveActor/AllLiveActorGroup.hpp"
#include "Game/Util/LiveActorUtil.hpp"
#ifdef MP_DEBUG_BOSS_COCOON
#include "Game/Boss/TombSpider.hpp"
#include "Game/Boss/TombSpiderActionCocoon.hpp"

#define TOMB_SPIDER_NRV_ACTION_COCOON reinterpret_cast< const Nerve* >(0x8069EE28)  // NrvTombSpider::TombSpiderNrvActionCocoon::sInstance
#define COCOON_NRV_BREAK reinterpret_cast< const Nerve* >(0x8069EEC4)  // NrvTombSpiderActionCocoon::TombSpiderActionCocoonNrvBreak::sInstance
#define COCOON_WAIT_FRAMES 180
#endif
#ifdef MP_DEBUG_BOSS_POUND
#include "Game/Boss/Dodoryu.hpp"
#include "Game/Boss/DodoryuStateBase.hpp"

#define KPAD_NUNCHUK_Z 0x2000
#define POUND_EVERY 300   // frames between two ground pounds
#define POUND_HEIGHT 500.0f
#define POUND_PRESS 12    // frames after the put: Z is pressed (in the air)
#endif
#define BOSS_NERVE_LOGS 150
#ifdef MP_DEBUG_BOSS_SWITCH
#include "Game/MapObj/FloaterFloatingForceTypeNormal.hpp"
#include "Game/MapObj/LavaFloater.hpp"

#define LAVA_FLOATER_VTABLE 0x80582FB0

static void keepAfloat() {
    AllLiveActorGroup* group = MR::getAllLiveActorGroup();
    for (s32 i = 0; i < group->getObjNum(); i++) {
        LiveActor* actor = group->getActor(i);
        if (*reinterpret_cast< u32* >(actor) == LAVA_FLOATER_VTABLE) {
            FloaterFloatingForceTypeNormal* force = static_cast< LavaFloater* >(actor)->mFloatingForce;
            force->_40 = 0.0f;  // how deep it is
            force->_44 = 0.0f;  // how fast it sinks
        }
    }
}
#endif

// The boss under watch: the live actor with that vtable nearest player 1,
// looked for once the players are at the first spot.
static void debugBossActor(MpState* state) {
    MpDebug* debug = &state->debug;
    MarioActor* p1 = MR::getMarioHolder()->getMarioActor();
    MarioActor* p2 = state->player2;
    LiveActor* boss = debug->bossActor;
    u32 t = debug->stageFrames;
    const void* nerve;

    if (debug->bossStep == 0) {
        return;
    }
#ifdef MP_DEBUG_BOSS_SWITCH
    keepAfloat();
#endif
    if (boss == nullptr) {
        AllLiveActorGroup* group = MR::getAllLiveActorGroup();
        f32 bestDistance = 0.0f;

        for (s32 i = 0; i < group->getObjNum(); i++) {
            LiveActor* actor = group->getActor(i);
            f32 distance = actor->mPosition.squared(p1->mPosition);
            if (*reinterpret_cast< u32* >(actor) == MP_DEBUG_BOSS_ACTOR && (boss == nullptr || distance < bestDistance)) {
                boss = actor;
                bestDistance = distance;
            }
        }
        if (boss == nullptr) {
            return;
        }
        debug->bossActor = boss;
        OSReport("[mp] t=%u boss %p (vtable %08x) at (%d %d %d)\n", t, boss, MP_DEBUG_BOSS_ACTOR, (int)boss->mPosition.x,
                 (int)boss->mPosition.y, (int)boss->mPosition.z);
#ifdef MP_DEBUG_BOSS_SWITCH
        MR::onSwitchA(boss);
        OSReport("[mp] t=%u the boss's switch A turned on\n", t);
#endif
    }
#ifdef MP_DEBUG_BOSS_POUND
    {
        // Major Burrows: the nerve that matters is his current state's
        // (underground, coming up, out, hit...).
        Dodoryu* burrows = static_cast< Dodoryu* >(boss);
        DodoryuStateBase* burrowsState = burrows->mState[burrows->_CC];
        nerve = burrowsState->mSpine != nullptr ? burrowsState->mSpine->mCurrNerve : nullptr;
    }
#else
    nerve = boss->mSpine != nullptr ? boss->mSpine->mCurrNerve : nullptr;
#endif
    // Every nerve change (the first BOSS_NERVE_LOGS of them) and once a
    // second: where the boss is, how far from each player, their health.
    if ((nerve != debug->bossNerve && debug->bossLogs < BOSS_NERVE_LOGS) || t % 60 == 0) {
        if (nerve != debug->bossNerve) {
            debug->bossLogs++;
        }
        debug->bossNerve = nerve;
        OSReport("[mp] t=%u boss nrv %p (%d %d %d) dead %d | p1 %d away life %u | p2 %d away life %u parked %d\n", t, nerve,
                 (int)boss->mPosition.x, (int)boss->mPosition.y, (int)boss->mPosition.z, MR::isDead(boss),
                 (int)boss->mPosition.distance(p1->mPosition), p1->mHealth, (int)boss->mPosition.distance(p2->mPosition),
                 p2->mHealth, state->player2Parked);
    }
#ifdef MP_DEBUG_BOSS_COCOON
    // Tarantox stays in its cocoon until a sling pod is shot at it (pulled
    // and let go with the pointer: not scripted). Once the players have
    // stood inside the planet for three seconds, the cocoon breaks as a
    // shot breaks it (TombSpiderActionCocoon::receiveOtherMsg).
    if (boss->isNerve(TOMB_SPIDER_NRV_ACTION_COCOON) && !MR::isDemoActive() && !state->player2Parked) {
        if (++debug->bossWait == COCOON_WAIT_FRAMES) {
            static_cast< TombSpider* >(boss)->mActionCocoon->setNerve(COCOON_NRV_BREAK);
            OSReport("[mp] t=%u debug: Tarantox's cocoon breaks\n", t);
        }
    }
#endif
#ifdef MP_DEBUG_BOSS_POUND
    // Player 2 is put above the boss and ground-pounds (Nunchuk Z in the
    // air: debugInput), again and again: Major Burrows should react to
    // player 2's ground pound as to player 1's (bosses.cpp).
    if (!MR::isDemoActive() && !state->player2Parked && !MR::isDead(boss) && t >= debug->bossFrame + 240 &&
        t >= debug->bossPoundFrame + POUND_EVERY) {
        TVec3f pos = boss->mPosition;
        pos -= boss->mGravity * POUND_HEIGHT;
        mpWarpPlayer(p2, pos);
        p2->getMario()->invalidateRelativePosition();
        debug->bossPoundFrame = t;
        OSReport("[mp] t=%u debug: player 2 put %d above the boss, ground-pounds\n", t, (int)POUND_HEIGHT);
    }
    if (debug->bossPoundFrame != 0 && t < debug->bossPoundFrame + 120 && !state->player2Parked) {
        MpPlayerScope saved;
        bool landed;

        mpEnterPlayer2(&saved);
        landed = MR::isPlayerHipDropLand();
        mpLeavePlayer2(&saved);
        if (landed) {
            OSReport("[mp] t=%u player 2's ground pound lands, %d from the boss (state %lu nrv %p)\n", t,
                     (int)boss->mPosition.distance(p2->mPosition), static_cast< Dodoryu* >(boss)->_CC, nerve);
        }
    }
#endif
}
#endif
#endif

#ifdef MP_DEBUG_STORY
#include "Game/LiveActor/AllLiveActorGroup.hpp"
#include "Game/LiveActor/HitSensor.hpp"
#include "Game/Player/Mario.hpp"
#include "Game/Player/MarioState.hpp"
#include "Game/Scene/GameSceneFunction.hpp"
#include "Game/Util/ActorSensorUtil.hpp"
#include "Game/Util/LiveActorUtil.hpp"
#include "Game/Util/ModelUtil.hpp"

#define POWER_STAR_VTABLE 0x80587430    // __vt__9PowerStar
#define POWER_STAR_NRV_WAIT 0x806A0BF0  // NrvPowerStar::PowerStarNrvWait::sInstance
#define TEST_DEMO_NAME "mpStoryTest"
#define STORY_CUTSCENE_END 1320  // MP_DEBUG_STORY=1: the cutscene ends
#define STORY_JUMP_END 1800      // MP_DEBUG_STORY_JUMP: player 1 jumps until then...
#define STORY_JUMP_STAND 10      // ... each time they have stood this long (player2.cpp's come-back waited for 30)

static void logStory(MpState* state, const char* what) {
    MarioActor* p1 = MR::getMarioHolder()->getMarioActor();
    MarioActor* p2 = state->player2;

    OSReport("[mp] story t=%u %s: demo %d starget %d | p1 (%d %d %d) | p2 parked %d hidden %d talk %d (%d %d %d)\n",
             state->debug.stageFrames, what, MR::isDemoActive(), GameSceneFunction::isExecStageClearDemo(),
             (int)p1->mPosition.x, (int)p1->mPosition.y, (int)p1->mPosition.z, state->player2Parked, p2->_482,
             p2->getMario()->isStatusActive(MarioStatus_Talk), (int)p2->mPosition.x, (int)p2->mPosition.y,
             (int)p2->mPosition.z);
}

// The first live actor that is not a player (test 1's cutscene starter), or
// the stage's first Power Star (test 3).
static LiveActor* findActor(MpState* state, bool powerStar) {
    AllLiveActorGroup* group = MR::getAllLiveActorGroup();
    MarioActor* p1 = MR::getMarioHolder()->getMarioActor();

    for (s32 i = 0; i < group->getObjNum(); i++) {
        LiveActor* actor = group->getActor(i);
        if (powerStar ? *reinterpret_cast< u32* >(actor) == POWER_STAR_VTABLE && actor->getSensor("body") != nullptr
                      : actor != p1 && actor != state->player2 && !MR::isDead(actor)) {
            return actor;
        }
    }
    return nullptr;
}

static void debugStory(MpState* state) {
    u32 t = state->debug.stageFrames;

#if MP_DEBUG_STORY == 1
    if (t == 1200) {
        state->debug.star = findActor(state, false);
        if (state->debug.star != nullptr) {
            OSReport("[mp] story: cutscene by %p starts %d\n", state->debug.star,
                     MR::tryStartDemoWithoutCinemaFrame(state->debug.star, TEST_DEMO_NAME));
        }
    }
    if (t == 1320 && state->debug.star != nullptr) {
        MR::endDemo(state->debug.star, TEST_DEMO_NAME);
        OSReport("[mp] story: cutscene ends\n");
    }
    if (t >= 1190 && t < 1500 && t % 10 == 0) {
        logStory(state, "cutscene test");
    }
#ifdef MP_DEBUG_STORY_JUMP
    // Player 1 jumps on the spot after the cutscene (Wii Remote 1's A:
    // debugInput, once they have stood STORY_JUMP_STAND frames).
    if (t > STORY_CUTSCENE_END && t <= STORY_JUMP_END) {
        MpDebug* debug = &state->debug;
        MarioActor* p1 = state->player1;
        MarioActor* p2 = state->player2;
        TVec3f stood(debug->storyStood[0], debug->storyStood[1], debug->storyStood[2]);

        if (p1->getMovementStates()._1) {
            // A landing after player 2 came back: how far from where
            // player 1 stood then (a push would move them).
            // (Along the ground: the landing frame is up to 20 above where
            // player 1 comes to rest.)
            if (debug->storyGround == 0 && debug->storyBackT != 0) {
                const TVec3f& up = p1->getAirGravityVec();
                TVec3f moved = p1->mPosition - stood;

                moved -= up * moved.dot(up);
                if (moved.length() > debug->storyMoved) {
                    debug->storyMoved = moved.length();
                }
            }
            if (debug->storyGround < 255) {
                debug->storyGround++;
            }
        } else {
            debug->storyGround = 0;
        }
        if (debug->storyBackT == 0 && !state->player2Parked) {
            const TVec3f& gravity = p1->getAirGravityVec();
            TVec3f apart = p2->mPosition - p1->mPosition;

            debug->storyBackT = t;
            debug->storyStood[0] = p1->mPosition.x;
            debug->storyStood[1] = p1->mPosition.y;
            debug->storyStood[2] = p1->mPosition.z;
            apart -= gravity * apart.dot(gravity);
            OSReport("[mp] story jump t=%u: player 2 back %u frames after the cutscene, p1 on the ground %d, %d apart along the ground (%d in all)\n",
                     t, t - STORY_CUTSCENE_END, p1->getMovementStates()._1, (int)apart.length(),
                     (int)p2->mPosition.distance(p1->mPosition));
        }
        if (t == STORY_JUMP_END) {
            OSReport("[mp] story jump t=%u: player 1 landed at most %d from where they stood when player 2 came back, along the ground (at t=%u)\n", t,
                     (int)debug->storyMoved, debug->storyBackT);
        }
    }
#endif
#elif MP_DEBUG_STORY == 2
    // (Wii Remote 2's input: debugInput.)
    if (t == 1200) {
        MR::startTalkingSequence(MR::getMarioHolder()->getMarioActor());
        OSReport("[mp] story: conversation starts\n");
    }
    if (t == 1390) {
        MR::endTalkingSequence(MR::getMarioHolder()->getMarioActor());
        OSReport("[mp] story: conversation ends\n");
    }
    if (t >= 1190 && t < 1460 && t % 10 == 0) {
        logStory(state, "conversation test");
    }
#elif MP_DEBUG_STORY == 3
    // The stage after the star-get (the dome) has been running for 2 seconds.
    if (t == 120 && state->debug.storyStarGet) {
        state->debug.storyStarGet = false;
        mpDebugTestDone("story 3");
    }
    if (t == 1200) {
        LiveActor* star = findActor(state, true);
        state->debug.star = star;
        if (star != nullptr) {
            star->makeActorAppeared();
            MR::showModel(star);
            MR::validateHitSensors(star);
            star->setNerve(reinterpret_cast< const Nerve* >(POWER_STAR_NRV_WAIT));
#ifdef MP_DEBUG_STORY_STAR_HERE
            // Above player 1 (Good Egg's own star is in Dino Piranha's
            // arena: going there starts the boss's cutscene).
            star->mPosition = state->player1->mPosition;
            star->mPosition -= state->player1->getAirGravityVec() * 400.0f;
            MR::updateHitSensorsAll(star);
#endif
            OSReport("[mp] story: power star %p at (%d %d %d)\n", star, (int)star->mPosition.x, (int)star->mPosition.y,
                     (int)star->mPosition.z);
        } else {
            OSReport("[mp] story: no power star in this stage\n");
        }
    }
    {
#if defined(MP_DEBUG_STORY_WHO) && MP_DEBUG_STORY_WHO == 1
        MarioActor* who = state->player1;
#else
        MarioActor* who = state->player2;
#endif
        if (state->debug.star != nullptr && t >= 1300 && t < 2600 && t % 10 == 0 && !state->player2Parked && !who->_934) {
            mpWarpPlayer(who, state->debug.star->getSensor("body")->mPosition);
        }
    }
    if (!state->debug.storyStarGet && GameSceneFunction::isExecStageClearDemo()) {
        state->debug.storyStarGet = true;
        OSReport("[mp] story t=%u: star get started\n", t);
    }
    if (t >= 1290 && t < 3000 && t % 10 == 0) {
        logStory(state, "star test");
    }
#endif
}
#endif

#ifdef MP_DEBUG_COLLIDE
// Player 2 inside player 1, then walking into player 1 from behind (along
// player 2's camera direction, where "stick up" walks).
static void debugCollide(MpState* state) {
    MarioActor* p1 = MR::getMarioHolder()->getMarioActor();
    MarioActor* p2 = state->player2;
    u32 t = state->debug.stageFrames;
    TVec3f forward(state->split.p2Forward[0], state->split.p2Forward[1], state->split.p2Forward[2]);

    if (state->player2Parked) {
        return;
    }
    if (t == 1100) {
        mpWarpPlayer(p2, p1->mPosition);
        OSReport("[mp] debug: player 2 put inside player 1\n");
    }
    if (t == 1200) {
        TVec3f pos = p1->mPosition;
        pos -= forward * 140.0f;
        mpWarpPlayer(p2, pos);
        OSReport("[mp] debug: player 2 put 140 behind player 1, walks into them\n");
    }
    if (t >= 1100 && t <= 1420 && (t % 10 == 0 || (t >= 1320 && t < 1370 && t % 2 == 0))) {
        TVec3f apart = p2->mPosition - p1->mPosition;
        OSReport("[mp] t=%u collide: %d apart, player 2 ahead by %d, p1 (%d %d %d)\n", t, (int)apart.length(),
                 (int)apart.dot(forward), (int)p1->mPosition.x, (int)p1->mPosition.y, (int)p1->mPosition.z);
    }
}
#endif

#ifdef MP_DEBUG_PIT
// Both players fall "into a pit" one after the other.
static void debugPit(MpState* state) {
    MarioActor* p1 = MR::getMarioHolder()->getMarioActor();
    MarioActor* p2 = state->player2;
    u32 t = state->debug.stageFrames;

#ifdef MP_DEBUG_PIT_OUT
    // Both go down on one frame, player 2 with no lives left (the first time
    // through: the game's lives still at their start, 4).
    //   1  player 2 first: player 1 has nobody to come back to: the game's
    //      miss, once (lives 3), and the stage starts again, player 2 back
    //      with lives ("test done" in that second start)
    //   2  player 1 first: player 1 respawns (lives 3) though player 2 is out
    //      from then on; no miss
    if (t == 1105 && !state->player2Parked && GameDataFunction::getPlayerLeft() == 4) {
        state->player2Lives = 0;
#if MP_DEBUG_PIT_OUT == 1
        p2->forceKill(0);
        p1->forceKill(0);
#else
        p1->forceKill(0);
        p2->forceKill(0);
#endif
        OSReport("[mp] debug: both killed, player %d first, player 2 with no lives\n", MP_DEBUG_PIT_OUT == 1 ? 2 : 1);
    }
    if (t >= 1100 && t <= 1300 && (t % 20 == 0 || t <= 1110)) {
        OSReport("[mp] t=%u pit out: pending %d %d lives %ld/%ld | p2 out %d parked %d | p1 free %d health %d\n", t,
                 state->respawnPending[0], state->respawnPending[1], GameDataFunction::getPlayerLeft(), state->player2Lives,
                 state->player2Out, state->player2Parked, p1->isEnableNerveChange(), (int)p1->mHealth);
    }
    if (t == 1300 && (MP_DEBUG_PIT_OUT != 1 || !state->player2Out)) {
        mpDebugTestDone("pit out");
    }
    return;
#else
    if (state->player2Parked) {
        return;
    }
    if (t == 1100) {
        TVec3f up = -p1->getAirGravityVec();
        TVec3f pos = p1->mPosition;
        pos += up * 3000.0f;
        OSReport("[mp] debug: both players put 3000 up from (%d %d %d)\n", (int)p1->mPosition.x, (int)p1->mPosition.y,
                 (int)p1->mPosition.z);
        mpWarpPlayer(p1, pos);
        pos += up * 200.0f;
        mpWarpPlayer(p2, pos);
    }
    if (t == 1105) {
        p1->forceKill(0);
        OSReport("[mp] debug: player 1 killed\n");
    }
#ifdef MP_DEBUG_PIT_SAME
    if (t == 1105) {  // both in the same frame
#else
    if (t == 1110) {
#endif
        p2->forceKill(0);
        OSReport("[mp] debug: player 2 killed\n");
    }
    if (t >= 1090 && t <= 1300 && (t % 10 == 0 || (t >= 1100 && t <= 1116))) {
        OSReport("[mp] t=%u pit: p1 (%d %d %d) p2 (%d %d %d) pending %d %d lives %ld/%ld\n", t, (int)p1->mPosition.x,
                 (int)p1->mPosition.y, (int)p1->mPosition.z, (int)p2->mPosition.x, (int)p2->mPosition.y,
                 (int)p2->mPosition.z, state->respawnPending[0], state->respawnPending[1],
                 GameDataFunction::getPlayerLeft(), state->player2Lives);
    }
#endif
}
#endif

// Press buttons on a Wii Remote for this frame (trigger: newly pressed).
static void pressPad(s32 channel, u32 buttons, bool trigger) {
    u32* words = mpPadButtons(channel);  // [1] held, [2] just pressed

    if (words != nullptr) {
        words[1] |= buttons;
        if (trigger) {
            words[2] |= buttons;
        }
    }
}

#ifdef MP_DEBUG_SETTINGS
static void logSettings(MpState* state, const char* what) {
    OSReport("[mp] settings t=%u: %s: split %d, player 2 %d, respawn %d, together %d\n", state->debug.stageFrames, what,
             state->settings.splitScreen, state->settings.player2, state->settings.respawnAtPartner, state->settings.together);
}

// MP_DEBUG_SETTINGS (this file's header; the menu's buttons: debugInput).
static void settingsTest(MpState* state) {
    u32 t = state->debug.stageFrames;

#if MP_DEBUG_SETTINGS == 3
    if (t == 290) {
        logSettings(state, "before the load");
    } else if (t == 300) {
        GameSequenceFunction::startGameDataLoadSequence(1, true);  // file 1; settings.cpp logs what it read
        logSettings(state, "after the load");
    }
#else
    if (t == 1280) {
        logSettings(state, "before the menu");
    } else if (t == 1960) {
        logSettings(state, "after the menu");
    } else if (t == 2000) {
        // The file's config data written by the game's writer and read by
        // its reader, into the stage-start copy (what a save and a later
        // start do with it); then the defaults, and the load's read.
        mpDebugSettingsCopy(false);  // (the copy holds them already: cleared, so the reader's are seen)
        GameSequenceFunction::storeSceneStartGameDataHolder();
        state->settings.splitScreen = SPLIT_AUTO;
        state->settings.player2 = 1;
        state->settings.respawnAtPartner = 1;
        state->settings.together = 0;
        logSettings(state, "put back to the defaults");
        mpDebugSettingsCopy(true);
        logSettings(state, "read from the file's copy");
    }
#if MP_DEBUG_SETTINGS == 2
    if (t == 2100) {
        // (SingletonHolder< GameSystem >::sInstance, 0x806A1228: the template's
        // own definition would be data in the mod.)
        SaveDataHandleSequence* sequence = (*reinterpret_cast< GameSystem** >(0x806A1228))->mSequenceDirector->mSaveDataHandleSequence;

        sequence->mCurrentUserFile->setCreated();
        sequence->mSaveDataHandler->storeUserFile(sequence->mCurrentUserFile);
        GameSequenceFunction::startSaveAllUserFileSequence();
        OSReport("[mp] settings t=%u: file 1 goes to the console's memory\n", t);
    } else if (t > 2100 && t % 60 == 0) {
        OSReport("[mp] settings t=%u: save running %d, ok %d\n", t, GameSequenceFunction::isActiveSaveDataHandleSequence(),
                 GameSequenceFunction::isSuccessSaveDataHandleSequence());
    }
#endif
#endif
}
#endif

// The stage goes away (player2.cpp): forget its objects.
void mpDebugSceneEnd() {
    MpDebug* debug = &mpState()->debug;

#ifdef MP_DEBUG_AREAS
    mpDebugAreasSceneEnd();
#endif
    debug->beakLogs = 0;  // splitfx.cpp
    debug->starCount = 0;
    debug->star = nullptr;
    debug->demoActive = false;
    debug->bossStep = 0;
    debug->followFree = 0;  // debug_follow.cpp
    debug->followRun = 0;
    debug->gateFree = 0;  // debug_gateway.cpp
    debug->gateFrames = 0;
    debug->gateStep = 0;
    debug->gateDemo = false;
    // (storyStarGet stays: the next stage ends MP_DEBUG_STORY=3's test.)
    debug->bossActor = nullptr;
    debug->bossNerve = nullptr;
    debug->bossLogs = 0;
    debug->bossWait = 0;
    debug->bossPoundFrame = 0;
    // (fightStarGet stays: the next scene ends MP_DEBUG_BOSS_FIGHT's test.)
    debug->fightHitFrame = 0;
    debug->fightHits = 0;
    debug->fightWatch = 0;
    debug->fightStar = nullptr;
    debug->fightStarFrame = 0;
    debug->fightStep = 0;
    debug->fightStepFrame = 0;
    debug->powerupTarget = nullptr;
    mpDebugPointerSceneEnd();  // debug_pointer.cpp (MP_DEBUG_POINTER_DROP)
}

void mpDebugFrame() {
    MpState* state = mpState();

    state->debug.frame++;
    // Each scene once it runs: scenes without player 2 have no "t=" lines
    // (the scenario select, a dome, the Library, the ending).
    // One not running after 10 s says so (a hang, or its scenario select).
    {
        const GameSystemSceneController* controller =
            (*reinterpret_cast< GameSystem** >(GAME_SYSTEM_INSTANCE))->mSceneController;
        bool runs = mpDebugSceneRuns();

        if (runs != state->debug.sceneRuns) {
            state->debug.sceneRuns = runs;
            state->debug.sceneFrame = state->debug.frame;
            if (runs) {
                OSReport("[mp] scene: %s, stage %s\n", controller->mCurrSceneControlInfo.mScene, controller->mCurrSceneControlInfo.mStage);
            }
        } else if (!runs && state->debug.frame - state->debug.sceneFrame == 600) {
            OSReport("[mp] scene: %s, stage %s scenario %ld not running after 600 frames (nerve %p, set-up step %d)\n",
                     controller->mCurrSceneControlInfo.mScene, controller->mCurrSceneControlInfo.mStage,
                     controller->mCurrSceneControlInfo.mScenarioNo, controller->mSpine->mCurrNerve,
                     controller->mSceneInitializeState);
#ifdef MP_DEBUG_MEMORY
            mpDebugMemoryNow();
#endif
        }
    }
#ifdef MP_DEBUG_STAGE
    // Once: MP_DEBUG_STAGE_DELAY frames after the title screen's stage was
    // set up, and not before its scene runs.
    if (state->debug.titleFrame != 0 && state->debug.titleFrame != STAGE_ASKED &&
        state->debug.frame - state->debug.titleFrame >= MP_DEBUG_STAGE_DELAY && mpDebugSceneRuns()) {
        OSReport("[mp] debug: loading %s scenario %d (%u frames after the title screen's set-up)\n", TO_STRING(MP_DEBUG_STAGE),
                 MP_DEBUG_SCENARIO, state->debug.frame - state->debug.titleFrame);
        state->debug.titleFrame = STAGE_ASKED;
#ifdef MP_DEBUG_PROGRESS
        mpDebugProgress();  // debug_progress.cpp: story progress in the game's data in memory (no save file)
#endif
#ifdef MP_DEBUG_NO_TUTORIAL
        // As on a save that has seen them: no Star Ball or manta ray
        // tutorial (the ball waits to be ridden, the ray straight away).
        MR::onGameEventFlagTamakoroTutorialAtFirst();
        MR::onGameEventFlagSurfingTutorialAtFirst();
#endif
#if defined(MP_DEBUG_MENUS) && MP_DEBUG_MENUS == 3
        // debug_menus.cpp: a stage already visited (its intro can be skipped).
        GameDataFunction::onGalaxyScenarioFlagAlreadyVisited(TO_STRING(MP_DEBUG_STAGE), MP_DEBUG_SCENARIO);
#endif
#ifdef MP_DEBUG_NEWGAME
        MR::requestChangeStageInGameAfterLoadingGameData();
#elif defined(MP_DEBUG_SELECT) && MP_DEBUG_SELECT == 2
        MR::requestStartScenarioSelect(TO_STRING(MP_DEBUG_STAGE));  // debug_select.cpp: the galaxy's scenario select
#else
        MR::requestChangeStageInGameMoving(TO_STRING(MP_DEBUG_STAGE), MP_DEBUG_SCENARIO);
#endif
    }
#endif
    mpDebugBossesFrame(state);  // debug_bosses.cpp (MP_DEBUG_BOSS_FIGHT)
    mpDebugMenusFrame(state);  // debug_menus.cpp (MP_DEBUG_MENUS)
    mpDebugFollowFrame(state);  // debug_follow.cpp (MP_DEBUG_FOLLOW)
    mpDebugGatewayFrame(state);  // debug_gateway.cpp (MP_DEBUG_GATEWAY)
    mpDebugFuzzFrame(state);  // debug_fuzz.cpp (MP_DEBUG_FUZZ)
    mpDebugRidesFrame(state);  // debug_rides.cpp (MP_DEBUG_RIDES)
    mpDebugTogetherFrame(state);  // debug_together.cpp (MP_DEBUG_TOGETHER)
    mpDebugRowsFrame(state);  // debug_rows.cpp (MP_DEBUG_ROWS_...)
    mpDebugRaceFrame(state);  // debug_race.cpp (MP_DEBUG_RACE)
    mpDebugWalkFrame(state);  // debug_walk.cpp (MP_DEBUG_WALK)
    mpDebugMapObjFrame(state);  // debug_mapobjects.cpp (MP_DEBUG_MAPOBJ)
    mpDebugEventsFrame(state);  // debug_events.cpp (MP_DEBUG_EVENTS)
    mpDebugSelectFrame(state);  // debug_select.cpp (MP_DEBUG_SELECT)

    if (state->player2 == nullptr) {
        state->debug.stageFrames = 0;
#if defined(MP_DEBUG_STORY) && MP_DEBUG_STORY == 3 && !defined(MP_DEBUG_RESULT)
        // The dome after the star-get has no player 2 (player2.cpp): its
        // result screen for 2 seconds ends the test.
        if (state->debug.storyStarGet && MR::isEqualStageName("AstroDome") && ++state->debug.storyDomeFrames == 120) {
            state->debug.storyStarGet = false;
            mpDebugTestDone("story 3");
        }
#endif
        return;
    }
    state->debug.stageFrames++;
#ifdef MP_DEBUG_CRASH
    // A crash on purpose at t=N (a write through a null pointer), to see
    // the game's crash screen (crash.cpp). Dolphin needs its MMU setting on
    // for the write to raise the exception a Wii raises.
    if (state->debug.stageFrames == MP_DEBUG_CRASH) {
        OSReport("[mp] t=%u debug: crashing on purpose\n", state->debug.stageFrames);
        // The crash screen's text to the log as well (JUTException::sConsole,
        // JUTConsole::mOutput: 1 the screen, 2 OSReport).
        (*reinterpret_cast< u32** >(0x806A2830))[0x58 / 4] = 3;
#ifdef MP_DEBUG_CRASH_ALIGN
        // A float read at an address that is no multiple of 4: an alignment
        // exception on a Wii. Dolphin raises it only on its interpreter
        // cores (EXTRA_C='Dolphin.Core.CPUCore=5'); its JIT reads on.
        state->debug.followForward[0] =
            *reinterpret_cast< volatile f32* >(reinterpret_cast< u8* >(state->debug.followForward) + 1);
        OSReport("[mp] t=%u debug: the unaligned read went through\n", state->debug.stageFrames);
#else
        *reinterpret_cast< volatile u32* >(0x10) = 1;
#endif
    }
#endif
#ifdef MP_DEBUG_HANG
    // A hang on purpose at t=N, to see the hang detector (crash.cpp, with
    // -D MP_DIAG): MP_DEBUG_HANG_WAIT makes the frame thread wait for
    // ever (as when the GPU never frees its queue); without it the thread
    // loops.
    if (state->debug.stageFrames == MP_DEBUG_HANG) {
        OSReport("[mp] t=%u debug: hanging on purpose\n", state->debug.stageFrames);
#ifdef MP_DEBUG_HANG_WAIT
        OSSuspendThread(OSGetCurrentThread());
#else
        for (;;) {
        }
#endif
    }
#endif
#ifdef MP_DEBUG_SETTINGS
    settingsTest(state);
#endif
#ifdef MP_DEBUG_METER1
    {
        u32 t = state->debug.stageFrames;

        if (t == 1100 && state->player2 != nullptr) {
            state->player2->mHealth = 1;
        }
        if (t >= 1110 && t <= 1170) {
            state->settings.player2 = t == 1170;
        }
        if (t == 1400 && state->player2 != nullptr) {
            state->player2->mSuperKinokoCollected = true;
        }
        if (t >= 1090 && t <= 1600 && t % 30 == 0 && state->player2 != nullptr && state->hud.meter2 != nullptr) {
            OSReport("[mp] meter t=%u: p2 health %d of %d, parked %d | meter shown %d, one-hit meter %d\n", t, state->player2->mHealth,
                     state->player2->mMaxHealth, state->player2Parked, state->hud.shown, state->hud.meter2->mUseSuddenDeath);
        }
    }
#endif
    if (state->debug.stageFrames == 1) {
        // The scene's list of objects has no bounds check (NameObjHolder:
        // its array, its size, how many are in it).
        const u32* list = **reinterpret_cast< const u32*** >(OBJECT_REGISTER);

        OSReport("[mp] objects: %u of %u\n", list[2], list[1]);
    }
#if defined(MP_DEBUG_PAUSE) && !defined(MP_DEBUG_SPLIT)
    // The pause test's lines start from 60 fps (right twice: Auto, Off; then
    // 30 fps): it starts there itself, whatever the build's default mode.
    if (state->debug.stageFrames == 1) {
        state->settings.splitScreen = SPLIT_EVERY_FRAME;
    }
#endif
    if (state->debug.stageFrames >= 10) {
        // Debug runs have no save: give both players the spin (story-locked).
        // Every frame: without the save's spin event the game takes it away
        // again when the scene's start sequence runs (about t=127), and
        // player 2's follows player 1's (powerups.cpp).
        if (state->player1 != nullptr) {
            state->player1->_EEB = true;
        }
        state->player2->_EEB = true;
    }
#ifdef MP_DEBUG_TRAVEL
    debugTravel(state);
#endif
#ifdef MP_DEBUG_POWERUP
    debugPowerUp(state);
#endif
#ifdef MP_DEBUG_POWERUP_ITEM
    debugPowerUpItem(state);
#endif
#ifdef MP_DEBUG_APART
    debugApart(state);
#endif
#ifdef MP_DEBUG_COLLIDE
    debugCollide(state);
#endif
#ifdef MP_DEBUG_AREAS
    mpDebugAreasFrame(state->debug.stageFrames);
#endif
#ifdef MP_DEBUG_PIT
    debugPit(state);
#endif
    mpDebugAiming(state);  // debug_aiming.cpp (MP_DEBUG_AIMING)
    mpHazardDebugFrame();  // debug_hazards.cpp (MP_DEBUG_HAZARD)
    mpDebugBindsFrame(state);  // debug_binds.cpp (MP_DEBUG_BINDS)
    mpDebugPointerFrame(state);  // debug_pointer.cpp (MP_DEBUG_POINTER)
    mpDebugTalkFrame(state);  // debug_talk.cpp (MP_DEBUG_TALK)
    mpDebugGapsFrame(state);  // debug_gaps.cpp (MP_DEBUG_GAPS)
    mpDebugStarbitsFrame(state);  // debug_starbits.cpp (MP_DEBUG_STARBITS)
    mpDebugPodsFrame(state);  // debug_pods.cpp (MP_DEBUG_PODS)
    mpDebugCameraFrame(state);  // debug_camera.cpp (MP_DEBUG_CAMERA_AREA)
    mpDebugEnemiesFrame(state);  // debug_enemies.cpp (MP_DEBUG_ENEMIES)
#ifdef MP_DEBUG_SCREEN
    debugScreen(state);
#endif
    logCutscenes(state);
    {
        // Player 2's life, hidden, parked and split state: logged when they change.
        MarioActor* p2 = state->player2;
        u32 watch = p2->mHealth | p2->_482 << 8 | state->player2Parked << 9 | state->split.active << 10 |
                    p2->isEnableNerveChange() << 11;
        if (watch != state->debug.lastWatch) {
            state->debug.lastWatch = watch;
            OSReport("[mp] t=%u p2 life %u hidden %d parked %d free %d | split %d (%d %d %d), %d from p1\n",
                     state->debug.stageFrames, p2->mHealth, p2->_482, state->player2Parked, p2->isEnableNerveChange(),
                     state->split.active, (int)p2->mPosition.x, (int)p2->mPosition.y, (int)p2->mPosition.z,
                     (int)p2->mPosition.distance(MR::getMarioHolder()->getMarioActor()->mPosition));
        }
    }
#ifdef MP_DEBUG_BOSS_X
    debugBoss(state);
#ifdef MP_DEBUG_BOSS_ACTOR
    debugBossActor(state);
#endif
#endif
#ifdef MP_DEBUG_STORY
    debugStory(state);
#endif
#ifdef MP_DEBUG_NUNCHUK2
    debugNunchuk2(state);
#endif
    if (state->debug.stageFrames % 20 == 0 && state->debug.stageFrames >= 600 && state->debug.stageFrames < 2400) {
        MarioActor* p1 = MR::getMarioHolder()->getMarioActor();
        MarioActor* p2 = state->player2;
        OSReport("[mp] t=%u p1 nrv %p step %d ground %d hidden %d demo %d opening %d | p2 nrv %p step %d ground %d hidden %d parked %d\n",
                 state->debug.stageFrames, p1->mSpine->mCurrNerve, p1->mSpine->mStep, p1->getMovementStates()._1, p1->_482,
                 MR::isDemoActive(), MR::isStageStateScenarioOpeningCamera(), p2->mSpine->mCurrNerve, p2->mSpine->mStep,
                 p2->getMovementStates()._1, p2->_482, state->player2Parked);
    }
    if (state->debug.stageFrames % 120 == 0) {
        OSReport("[mp] t=%u helpers chose player 2 %u times\n", state->debug.stageFrames, state->debug.targetPlayer2);
    }
    if (state->debug.stageFrames % 60 == 0) {
        MarioActor* p1 = MR::getMarioHolder()->getMarioActor();
        MarioActor* p2 = state->player2;
        OSReport("[mp] t=%u p1 %p (%d %d %d) p2 %p (%d %d %d)\n", state->debug.stageFrames, p1,
                 (int)p1->mPosition.x, (int)p1->mPosition.y, (int)p1->mPosition.z, p2,
                 (int)p2->mPosition.x, (int)p2->mPosition.y, (int)p2->mPosition.z);
#ifdef MP_DEBUG_CAMERA
        // Player 2's camera (camera.cpp): where it is and looks, its
        // distance and height, its up; whether player 2 is in a 2D section.
        OSReport("[mp] t=%u p2 camera eye (%d %d %d) target (%d %d %d) back %d height %d up (%d %d %d)/100 water %d plane %d forward (%d %d %d)/100\n",
                 state->debug.stageFrames, (int)state->split.p2Eye[0], (int)state->split.p2Eye[1],
                 (int)state->split.p2Eye[2], (int)state->split.p2Target[0], (int)state->split.p2Target[1],
                 (int)state->split.p2Target[2], (int)state->split.p2Back,
                 (int)state->split.p2Height, (int)(state->split.p2Up[0] * 100.0f), (int)(state->split.p2Up[1] * 100.0f),
                 (int)(state->split.p2Up[2] * 100.0f), state->split.p2CameraInWater, p2->getMovementStates()._37,
                 (int)(state->split.p2Forward[0] * 100.0f), (int)(state->split.p2Forward[1] * 100.0f),
                 (int)(state->split.p2Forward[2] * 100.0f));
#endif
    }
#ifdef TEST_END
    if (state->debug.stageFrames == TEST_END) {
#ifdef MP_DEBUG_MEMORY
        mpDebugMemoryNow();  // debug_memory.cpp
#endif
        OSReport("[mp] test done: " TEST_NAME "\n");
    }
#endif
}

#ifdef MP_DEBUG_TURN_BOTH
#include "Game/Camera/CameraContext.hpp"
#include "Game/Camera/CameraDirector.hpp"
#include "Game/Camera/CameraManGame.hpp"
#include "Game/Util/CameraUtil.hpp"
#include "Game/Util/MathUtil.hpp"
// MP_DEBUG_TURN_BOTH (with MP_DEBUG_TURN): both players walk a little (t=1000
// to 1029: the game keeps a stage's start camera until then), then both Wii
// Remotes' D-pad left at t=1100 (held 20 frames), and which way each
// player's camera turns for it. The turn is that of the camera's level
// direction about its player's "up" since t=1095, as sine and cosine x1000
// (a positive sine: the view turns left). A pass: "the same way 1" (the
// stage's start must have a camera that turns: Honeyhive's does).
static void turnBoth(MpState* state, u32 t) {
    const MarioActor* who[2] = { state->player1, state->player2 };
    CameraContext* context;
    const f32(*view)[4];
    TVec3f now[2];
    s32 sine[2];
    s32 cosine[2];

    if (who[0] == nullptr || who[1] == nullptr) {
        return;
    }
    // (The game keeps a stage's start camera until its player has moved.)
    if (t >= 1000 && t < 1030) {
        for (s32 i = 0; i < 2; i++) {
            MR::getWPad(i)->mStick->mStick.x = 0.0f;
            MR::getWPad(i)->mStick->mStick.y = 1.0f;
            MR::getWPad(i)->mStick->mSpeed = 1.0f;
        }
    }
    if (t >= 1100 && t < 1120) {
        pressPad(0, KPAD_LEFT, t == 1100);
        pressPad(1, KPAD_LEFT, t == 1100);
    }
    if (t != 1095 && t != 1130 && t != 1160 && t != 1200 && t != 1300) {
        return;
    }
    context = MR::getSceneObj< CameraContext >(SceneObj_CameraContext);
    view = state->split.p2ViewSet ? state->split.p1View : context->mView.mMtx;
    now[0].set(-view[2][0], -view[2][1], -view[2][2]);
    now[1].set(state->split.p2Forward[0], state->split.p2Forward[1], state->split.p2Forward[2]);
    for (s32 i = 0; i < 2; i++) {
        TVec3f up = -who[i]->getAirGravityVec();
        TVec3f start;
        f32* kept = state->debug.turnStart[i];

        MR::normalize(&up);
        now[i] -= up * now[i].dot(up);
        MR::normalize(&now[i]);
        if (t == 1095) {
            kept[0] = now[i].x;
            kept[1] = now[i].y;
            kept[2] = now[i].z;
        }
        start.set(kept[0], kept[1], kept[2]);
        // (start x now) . up
        sine[i] = (s32)(1000.0f * ((start.y * now[i].z - start.z * now[i].y) * up.x + (start.z * now[i].x - start.x * now[i].z) * up.y +
                                   (start.x * now[i].y - start.y * now[i].x) * up.z));
        cosine[i] = (s32)(1000.0f * start.dot(now[i]));
    }
    OSReport("[mp] turn both t=%u: camera 1 (%d %d %d)/1000 sine %ld cosine %ld | camera 2 (%d %d %d)/1000 sine %ld cosine %ld\n", t,
             (int)(now[0].x * 1000.0f), (int)(now[0].y * 1000.0f), (int)(now[0].z * 1000.0f), sine[0], cosine[0],
             (int)(now[1].x * 1000.0f), (int)(now[1].y * 1000.0f), (int)(now[1].z * 1000.0f), sine[1], cosine[1]);
    if (t == 1095) {
        // (The game's camera turns for the D-pad only where it is a
        // CameraFollow, vtable 0x80560530, or a CameraTower, 0x805620b0.)
        CameraDirector* director = MR::getCameraDirector();
        Camera* camera = director->mCameraManGame->mCamera;

        OSReport("[mp] turn both: the game's camera (vtable 0x%08x) may turn left %d, right %d\n", camera != nullptr ? *(u32*)camera : 0,
                 director->isEnableToRoundLeft(), director->isEnableToRoundRight());
    }
    if (t == 1300) {
        OSReport("[mp] turn both: the same way %d\n", (sine[0] > 0) == (sine[1] > 0) && sine[0] != 0 && sine[1] != 0);
    }
}
#endif

// After the Wii Remotes are read: scripted input.
static void debugInput() {
#ifdef MP_DEBUG_HOLD
    pressPad(0, MP_DEBUG_HOLD, false);  // Wii Remote 1 holds these buttons all the time (MP_DIAG's safer starts)
#endif
#ifdef MP_DEBUG_NEWGAME
    if (mpState()->debug.frame % 40 == 0) {
        pressPad(0, KPAD_A, true);
    }
#endif
    mpDebugBindsInput();  // debug_binds.cpp (MP_DEBUG_BINDS)
    mpDebugPointerInput();  // debug_pointer.cpp (MP_DEBUG_POINTER)
    mpDebugTalkInput();  // debug_talk.cpp (MP_DEBUG_TALK)
    mpDebugGapsInput();  // debug_gaps.cpp (MP_DEBUG_GAPS)
    mpDebugStarbitsInput();  // debug_starbits.cpp (MP_DEBUG_STARBITS)
    mpDebugPodsInput();  // debug_pods.cpp (MP_DEBUG_PODS)
    mpDebugCameraInput();  // debug_camera.cpp (MP_DEBUG_CAMERA_AREA)
    mpDebugFollowInput();  // debug_follow.cpp (MP_DEBUG_FOLLOW)
    mpDebugGatewayInput();  // debug_gateway.cpp (MP_DEBUG_GATEWAY)
    mpDebugFuzzInput();  // debug_fuzz.cpp (MP_DEBUG_FUZZ)
    mpDebugRidesInput();  // debug_rides.cpp (MP_DEBUG_RIDES)
    mpDebugTogetherInput();  // debug_together.cpp (MP_DEBUG_TOGETHER)
    mpDebugRaceInput();  // debug_race.cpp (MP_DEBUG_RACE)
    mpDebugSelectInput();  // debug_select.cpp (MP_DEBUG_SELECT)
    mpDebugLibraryInput();  // debug_library.cpp (MP_DEBUG_LIBRARY, MP_DEBUG_RESULT)
    mpDebugWalkInput();  // debug_walk.cpp (MP_DEBUG_WALK)
    mpDebugMapObjInput();  // debug_mapobjects.cpp (MP_DEBUG_MAPOBJ)
    mpDebugEventsInput();  // debug_events.cpp (MP_DEBUG_EVENTS)
#ifdef MP_DEBUG_AREAS
    mpDebugAreasInput();  // debug_areas.cpp (MP_DEBUG_AREAS=8)
#endif
    mpDebugBossesInput();  // debug_bosses.cpp (MP_DEBUG_BOSS_FIGHT)
    mpDebugEnemiesInput();  // debug_enemies.cpp (MP_DEBUG_ENEMIES)
    mpDebugMenusInput();  // debug_menus.cpp (MP_DEBUG_MENUS)
#ifdef MP_DEBUG_BOSS_X
    // Bosses talk in their cutscenes (Bowser's "Bwahahaha"): Wii Remote 1's
    // A moves the talk on (pressed, then held a few frames: the talk state
    // looks for a held A).
    if (mpState()->player2 != nullptr && MR::isDemoActive() && mpState()->debug.stageFrames % 20 < 4) {
        pressPad(0, KPAD_A, mpState()->debug.stageFrames % 20 == 0);
    }
#if defined(MP_DEBUG_BOSS_ACTOR) && defined(MP_DEBUG_BOSS_POUND)
    // Player 2's ground pound: Nunchuk Z, in the air above the boss.
    if (mpState()->player2 != nullptr && mpState()->debug.bossPoundFrame != 0) {
        u32 since = mpState()->debug.stageFrames - mpState()->debug.bossPoundFrame;
        if (since >= POUND_PRESS && since < POUND_PRESS + 6) {
            pressPad(1, KPAD_NUNCHUK_Z, since == POUND_PRESS);
        }
    }
#endif
#endif
#ifdef MP_DEBUG_POWERUP_ITEM
#ifdef MP_DEBUG_POWERUP_CLOSE
    // From t=1500, Wii Remote 1's A through cutscenes (the first-time
    // explanation window of a power-up: who closes it, where player 2 is
    // after it).
    if (mpState()->player2 != nullptr && MR::isDemoActive() && mpState()->debug.stageFrames >= 1500 &&
        mpState()->debug.stageFrames % 20 < 4) {
        pressPad(MP_DEBUG_POWERUP_CLOSE, KPAD_A, mpState()->debug.stageFrames % 20 == 0);
    }
#endif
    // The spin beside the item (debugPowerUpItem holds the player there
    // t=1200-1299): a crystal cage breaks.
    if (mpState()->player2 != nullptr && mpState()->debug.stageFrames >= 1210 && mpState()->debug.stageFrames < 1300 &&
        mpState()->debug.stageFrames % 20 < 3) {
#if defined(MP_DEBUG_POWERUP_WHO) && MP_DEBUG_POWERUP_WHO == 1
        WPad* spinPad = MR::getWPad(0);
#else
        WPad* spinPad = MR::getWPad(1);
#endif
        spinPad->mCorePadSwing->mIsSwing = true;
        spinPad->mCorePadSwing->mIsTriggerSwing = mpState()->debug.stageFrames % 20 == 0;
    }
#ifdef MP_DEBUG_POWERUP_AT
    // The new form at work: a shake 10 frames after each put beside the
    // target (Fire: a fireball).
    if (mpState()->player2 != nullptr) {
        u32 at = mpState()->debug.stageFrames;
        if ((at == 1630 || at == 1670 || at == 1710) || (at > 1630 && at < 1633) || (at > 1670 && at < 1673) ||
            (at > 1710 && at < 1713)) {
            WPad* atPad = MR::getWPad(MP_DEBUG_POWERUP_WHO_PAD);
            atPad->mCorePadSwing->mIsSwing = true;
            atPad->mCorePadSwing->mIsTriggerSwing = at % 10 == 0;
        }
    }
#endif
#ifdef MP_DEBUG_POWERUP_FLY
    // The Red Star's flight: shakes in the air, then the stick forward.
    if (mpState()->player2 != nullptr) {
        u32 ft = mpState()->debug.stageFrames;
        if (ft >= 1650 && ft < 1760 && ft % 15 < 3) {
            MR::getWPad(1)->mCorePadSwing->mIsSwing = true;
            MR::getWPad(1)->mCorePadSwing->mIsTriggerSwing = ft % 15 == 0;
        }
        if (ft >= 1660 && ft < 1760) {
            MR::getWPad(1)->mStick->mStick.y = 1.0f;
            MR::getWPad(1)->mStick->mSpeed = 1.0f;
        }
    }
#endif
#endif
#ifdef MP_DEBUG_POWERUP
    // A Bee player 2 flies: A on Wii Remote 2 to jump, kept held (Bee
    // flight: A held in the air, 30 frames after leaving the ground, once
    // the jump falls; Mario::beeMarioOnAir).
    if (mpState()->player2 != nullptr) {
        u32 pt = mpState()->debug.stageFrames;
#ifdef MP_DEBUG_POWERUP_FIRST
        // Wii Remote 1's stick held through player 2's transformation; Wii
        // Remote 2's A closes the explanation window.
        if (pt >= 1810 && pt < 1950) {
            MR::getWPad(0)->mStick->mStick.y = 1.0f;
            MR::getWPad(0)->mStick->mSpeed = 1.0f;
        }
        if (pt >= 1930 && pt < 1934) {
            pressPad(1, KPAD_A, pt == 1930);
        }
#endif
        if (pt >= 2000 && pt < 2150) {
            pressPad(1, KPAD_A, pt == 2000);
        }
    }
#endif
#ifdef MP_DEBUG_HUD
    // Wii Remote 1's stick t=1300-1340: player 1 walks, the counters
    // (shown while both stand) hide, then show again.
    if (mpState()->player2 != nullptr && mpState()->debug.stageFrames >= 1300 && mpState()->debug.stageFrames < 1340) {
        MR::getWPad(0)->mStick->mStick.y = 1.0f;
        MR::getWPad(0)->mStick->mSpeed = 1.0f;
    }
#endif
#ifdef MP_DEBUG_FEATURES
    MpState* features = mpState();
    u32 ft = features->debug.stageFrames;
    WPad* pad2 = MR::getWPad(1);

    if (features->player2 != nullptr && pad2 != nullptr) {
        MarioActor* p1 = MR::getMarioHolder()->getMarioActor();
        if (ft >= 1100 && ft < 1160) {
            pad2->mStick->mStick.y = 1.0f;
            pad2->mStick->mSpeed = 1.0f;
        }
        if (ft == 1220) {
            pressPad(1, KPAD_1, true);
            OSReport("[mp] debug: player 2 presses 1\n");
        }
        if (ft == 1300) {
            features->player2->decLife(0);
            OSReport("[mp] debug: player 2 hurt\n");
        }
        if (ft == 1340) {
            MR::incCoin(1);  // a coin: heals both players
            OSReport("[mp] debug: coin\n");
        }
        if (ft == 1400) {
            features->player2->forceKill(0);
            OSReport("[mp] debug: player 2 killed\n");
        }
        if (ft == 1550) {
            p1->forceKill(0);
            OSReport("[mp] debug: player 1 killed\n");
        }
        if (ft >= 1100 && ft < 1700 && ft % 20 == 0) {
            OSReport("[mp] t=%u p1 (%d %d %d) life %u | p2 (%d %d %d) life %u pending %d %d lives %ld/%ld\n", ft,
                     (int)p1->mPosition.x, (int)p1->mPosition.y, (int)p1->mPosition.z, p1->mHealth,
                     (int)features->player2->mPosition.x, (int)features->player2->mPosition.y,
                     (int)features->player2->mPosition.z, features->player2->mHealth,
                     features->respawnPending[0], features->respawnPending[1],
                     GameDataFunction::getPlayerLeft(), features->player2Lives);
        }
    }
#endif
#if defined(MP_DEBUG_SETTINGS) && MP_DEBUG_SETTINGS != 3
    // Wii Remote 2 pauses (+ held 12 frames), opens the settings page and
    // turns the split screen off (Auto, right: Off); Wii Remote 1 goes up to
    // the last row, "When close", and sets "One screen"; Wii Remote 2 shows
    // the titles again and unpauses.
    if (mpState()->debug.stageFrames >= 1300 && mpState()->debug.stageFrames < 1315) {
        pressPad(1, KPAD_PLUS, true);
    }
    switch (mpState()->debug.stageFrames) {
    case 1400: pressPad(1, KPAD_2, true); break;
    case 1460: pressPad(1, KPAD_RIGHT, true); break;
    case 1520: pressPad(0, KPAD_UP, true); break;
    case 1580: pressPad(0, KPAD_RIGHT, true); break;
    case 1700: pressPad(1, KPAD_2, true); break;
    case 1800: pressPad(1, KPAD_PLUS, true); break;
    }
#endif
#ifdef MP_DEBUG_PAUSE
    // Pause, open the settings page, choose "Player 2", turn split screen
    // off on the way, back to the titles, unpause.
    // The game pauses once + has been held for 12 frames.
    if (mpState()->debug.stageFrames >= 1300 && mpState()->debug.stageFrames < 1315) {
        pressPad(0, KPAD_PLUS, true);
    }
    switch (mpState()->debug.stageFrames) {
    case 1400: pressPad(0, KPAD_2, true); break;  // 2: settings
    case 1460: pressPad(0, KPAD_RIGHT, true); break;  // right: split screen Auto
    case 1490: pressPad(0, KPAD_RIGHT, true); break;  // right again: split screen off
    case 1520: pressPad(0, KPAD_DOWN, true); break;  // down: Player 2
    case 1580: pressPad(0, KPAD_RIGHT, true); break;  // right: player 2 off
    case 1640: pressPad(0, KPAD_LEFT, true); break;  // left: player 2 on
    case 1700: pressPad(0, KPAD_UP, true); break;  // up: split screen
    case 1760: pressPad(0, KPAD_RIGHT, true); break;  // right: split screen on (30 fps)
    case 1820: pressPad(0, KPAD_2, true); break;  // 2: titles
    case 1880: pressPad(0, KPAD_PLUS, true); break;  // +: unpause
    }
#endif
#if defined(MP_DEBUG_STORY) && MP_DEBUG_STORY == 1 && defined(MP_DEBUG_STORY_JUMP)
    {
        u32 st = mpState()->debug.stageFrames;

        if (st > STORY_CUTSCENE_END && st <= STORY_JUMP_END && mpState()->debug.storyGround >= STORY_JUMP_STAND) {
            pressPad(0, KPAD_A, true);  // a jump on the spot
        }
    }
#endif
#ifdef MP_DEBUG_NUNCHUK2
    // Nunchuk 2 unplugged t=1100-1159 and t=1300-1699 (as the game's
    // extension callback marks it; the test Dolphin's stays plugged in).
    {
        u32 nt = mpState()->debug.stageFrames;
        WPad* nunchukPad = MR::getWPad(1);  // not swapped: only player 2's update swaps

        if (nunchukPad != nullptr && mpState()->player2 != nullptr) {
            if (nt >= 1100 && nt < 1160 || nt >= 1300 && nt < 1700) {
                nunchukPad->mIsSubPadConnected = false;
            } else if (nt == 1160 || nt == 1700) {
                nunchukPad->mIsSubPadConnected = true;
            }
        }
    }
#endif
#if defined(MP_DEBUG_STORY) && MP_DEBUG_STORY == 2
    {
        u32 st = mpState()->debug.stageFrames;
        WPad* storyPad = MR::getWPad(1);
        if (storyPad != nullptr && st >= 1240 && st < 1360) {
            storyPad->mStick->mStick.y = 1.0f;
            storyPad->mStick->mSpeed = 1.0f;
        }
        if (st >= 1420 && st < 1430) {
            pressPad(1, KPAD_A, st == 1420);
        }
    }
#endif
#ifdef MP_DEBUG_TURN_BOTH
    turnBoth(mpState(), mpState()->debug.stageFrames);
#elif defined(MP_DEBUG_TURN)
    if (mpState()->debug.stageFrames >= 1050 && mpState()->debug.stageFrames < 1080) {
        MR::getWPad(1)->mStick->mStick.x = 1.0f;  // (the stage's start camera stays until its player has moved)
        MR::getWPad(1)->mStick->mStick.y = 0.0f;
        MR::getWPad(1)->mStick->mSpeed = 1.0f;
    }
    if (mpState()->debug.stageFrames >= 1100 && mpState()->debug.stageFrames < 1172) {
        pressPad(1, KPAD_LEFT, false);
    }
    // Then Nunchuk 2's C: the camera goes back behind player 2.
    if (mpState()->debug.stageFrames == 1240 && mpState()->player2 != nullptr) {
        const TVec3f& front = mpState()->player2->getMario()->mFrontVec;
        pressPad(1, KPAD_C, true);
        OSReport("[mp] turn t=1240: C pressed, player 2 faces (%d %d %d)/100\n", (int)(front.x * 100.0f),
                 (int)(front.y * 100.0f), (int)(front.z * 100.0f));
    }
#endif
#ifdef MP_DEBUG_COLLIDE
    if (mpState()->debug.stageFrames >= 1320 && mpState()->debug.stageFrames < 1360 && MR::getWPad(1) != nullptr) {
        MR::getWPad(1)->mStick->mStick.x = 0.0f;
        MR::getWPad(1)->mStick->mStick.y = 1.0f;
        MR::getWPad(1)->mStick->mSpeed = 1.0f;
    }
#endif
#ifdef MP_DEBUG_WATER_LOOK
#ifndef MP_DEBUG_WATER_FRAME
#define MP_DEBUG_WATER_FRAME 420
#endif
    // Both cameras turn towards the water beside the players.
    if (mpState()->player2 != nullptr) {
        s32 since = mpState()->debug.stageFrames - MP_DEBUG_WATER_FRAME;
        s32 frames = MP_DEBUG_WATER_LOOK;
        u32 button = frames < 0 ? KPAD_LEFT : KPAD_RIGHT;
        if (frames < 0) {
            frames = -frames;
        }
        if (since >= 0 && since < frames) {
            pressPad(1, button, false);
        }
        if (since == 0 || since == 60) {
            pressPad(0, button, true);
        }
    }
#endif
#ifdef MP_DEBUG_WARP
    // Pause (+ held), settings (2), down to Warp, next destination, 1: go.
    if (mpState()->debug.stageFrames >= 1300 && mpState()->debug.stageFrames < 1315) {
        pressPad(0, KPAD_PLUS, true);
    }
    switch (mpState()->debug.stageFrames) {
    case 1400: pressPad(0, KPAD_2, true); break;
    case 1440: pressPad(0, KPAD_DOWN, true); break;
    case 1480: pressPad(0, KPAD_DOWN, true); break;
    case 1520: pressPad(0, KPAD_DOWN, true); break;
    case 1560: pressPad(0, KPAD_RIGHT, true); break;
    case 1620:
        pressPad(0, KPAD_1, true);
        OSReport("[mp] debug: warp\n");
        break;
    }
#endif
#ifdef MP_DEBUG_WII_HOME
#define KPAD_HOME 0x8000
    // Wii Remote 1's HOME at t=1200 (the HOME menu over the split screen),
    // again at t=1500 (closes it): frames show both halves under the menu.
    if (mpState()->player2 != nullptr &&
        (mpState()->debug.stageFrames == 1200 || mpState()->debug.stageFrames == 1500)) {
        pressPad(0, KPAD_HOME, true);
        OSReport("[mp] debug: HOME t=%u\n", mpState()->debug.stageFrames);
    }
#endif
#ifdef MP_DEBUG_INPUT
    MpState* state = mpState();
    u32 t = state->debug.stageFrames;
    WPad* pad = MR::getWPad(1);  // not swapped: only player 2's update swaps

    if (state->player2 == nullptr || pad == nullptr) {
        return;
    }
    // Stage intro first (player 2 joins at about t=980 and stands through
    // the landing pose), then walk for a second, then jump.
    if (t >= 1100 && t < 1160) {
        pad->mStick->mStick.x = 0.0f;
        pad->mStick->mStick.y = 1.0f;
        pad->mStick->mSpeed = 1.0f;
    }
    if (t >= 1220 && t < 1230) {
        pressPad(1, KPAD_A, t == 1220);
    }
#endif
}

// Replaces GameSystem::update's call to GameSystemObjHolder::update, which
// reads the Wii Remotes: scripted input goes in afterwards.
static void updateSystemObjects(GameSystemObjHolder* holder) {
    holder->update();
    debugInput();
}

kmCall(0x80399C24, updateSystemObjects);
#endif
