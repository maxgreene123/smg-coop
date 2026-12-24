#pragma once

/* Super Mario Galaxy (USA) multiplayer mod: shared definitions.
 *
 * Memory layout (MEM1):
 *   MP_CODE_ADDR ..  MP_STATE_ADDR   the mod's code and constants (Kamek -static);
 *                                    debug builds start their state 16 KB higher
 *   MP_STATE_ADDR .. MP_ARENA_LO     struct MpState, the mod's only mutable data
 *   MP_ARENA_LO ..                   the game's heap (boot.cpp moves it up)
 * The game's heap used to start at 0x806BFFA0 (__ArenaLo).
 *
 * The code blob linked into main.dol holds only code and constants (no
 * .data/.bss; scripts/build.py checks). All changing data lives in MpState,
 * at a fixed address, set up once at boot (boot.cpp): memory above the game
 * is not cleared by the loader on a real Wii.
 */
#include "petari.hpp"
#include <revolution/types.h>
#include <JSystem/JGeometry/TVec.hpp>
#include <JSystem/JGeometry/THex.hpp>

#define MP_CODE_ADDR 0x806C0000
#define MP_RELEASE_STATE_ADDR 0x806D4000  // 80 KB of code: the limit for release builds (the build prints the size)
#define MP_DEBUG_STATE_ADDR 0x806D8000    // debug builds (Dolphin test runs only): 96 KB, room for a scripted test
#ifdef MP_DEBUG
#define MP_STATE_ADDR MP_DEBUG_STATE_ADDR
#else
#define MP_STATE_ADDR MP_RELEASE_STATE_ADDR
#endif
#define MP_ARENA_LO (MP_STATE_ADDR + 0x1000)  // 4 KB of state (boot.cpp checks it fits)

// The mod's log lines ("[mp] ...", OSReport) that are not a test's own: in
// test builds only (MP_DEBUG, MP_WARP, or MP_LOG for a release build that
// logs). A release build has none: nothing reads OSReport on a Wii, and the
// lines and their calls took 1 KB of the 64.
#if defined(MP_DEBUG) || defined(MP_WARP) || defined(MP_LOG)
#define mpLog(...) OSReport(__VA_ARGS__)
#else
#define mpLog(...)
#endif

// Wii Remote buttons (KPAD bits).
#define KPAD_LEFT 0x0001
#define KPAD_RIGHT 0x0002
#define KPAD_DOWN 0x0004
#define KPAD_UP 0x0008
#define KPAD_PLUS 0x0010
#define KPAD_2 0x0100
#define KPAD_1 0x0200
#define KPAD_B 0x0400
#define KPAD_A 0x0800
#define KPAD_C 0x4000  // Nunchuk

#define LAYOUT_HALF_WIDTH 304.0f  // HUD layouts are 608 units wide

class LiveActor;
class CameraContext;
class CameraDirector;
class MultiEventCamera;
class MarioLauncher;
class MarioActor;
class MarioMeter;
class MarioSubMeter;
class PlayerLeft;
class LayoutActor;
class TalkMessageCtrl;
class ImageEffectDirector;
class ImageEffectState;

// Settings (pause menu page, settings.cpp); each is the index of a value.
#define SPLIT_OFF 0
#define SPLIT_ALTERNATE 1    // one half per frame: 30 fps each
#define SPLIT_EVERY_FRAME 2  // both halves every frame: 60 fps each (twice the drawing)
#define SPLIT_AUTO 3         // 60 fps while frames keep up with the TV, else 30 fps for a while
// What a start of the game sets (boot.cpp), and what a save file that never
// stored its settings stands for (settings.cpp).
#ifdef MP_DEBUG_SPLIT
#define MP_DEFAULT_SPLIT MP_DEBUG_SPLIT  // debug builds: start in that split mode
#else
// 60 fps while the Wii keeps up, 30 fps for a while when it does not (a
// frame-locked game that misses retraces runs in slow motion).
#define MP_DEFAULT_SPLIT SPLIT_AUTO
#endif
#ifdef MP_DEBUG_TOGETHER
#define MP_DEFAULT_TOGETHER 1  // debug builds: "When close: One screen"
#else
#define MP_DEFAULT_TOGETHER 0
#endif

struct MpSettings {
    u8 splitScreen;       // side-by-side split screen while both players play (SPLIT_*)
    u8 player2;           // player 2 plays (off: parked, as during the intro)
    u8 respawnAtPartner;  // a player who would die reappears at the other (respawn.cpp)
    u8 together;          // one screen while the players are close together (split.cpp); 0: always split
};

// The settings page (settings.cpp).
struct MpMenu {
    bool open;      // the pause menu shows the settings instead of its titles
    u8 selected;
    u8 warpChoice;  // test builds (MP_WARP): the Warp row's destination
    wchar_t text[96];
};

// The glow in player 2's half (glow.cpp, MpSplit::p2Glow).
#define GLOW_NONE 0
#define GLOW_NORMAL 1   // the game's BloomEffect
#define GLOW_SIMPLE 2   // its BloomEffectSimple
#define GLOW_BY_HAND 3  // the game's own choice (a boss, a cutscene; before the split): taken over from there

// Split screen (split.cpp). Halves: 0 = left (player 1, the game's camera),
// 1 = right (player 2, camera.cpp's).
struct MpSplit {
    u8 half;             // SPLIT_ALTERNATE: half drawn by the next frame
    s8 drawHalf;         // half being drawn now, -1 = the whole screen
    bool active;         // split screen in effect
    bool everyFrame;     // SPLIT_EVERY_FRAME in effect
    bool p2ViewSet;      // CameraContext holds player 2's view
    bool screenViewport; // the game's viewport is the whole screen (adapted to the half)
    bool ortho;          // the GX projection is orthographic (2D)
    u16 fbWidth;         // frame buffer width (0 until the game runs)
    f32 viewport[6];     // the game's whole-screen viewport (GXSetViewport's arguments)
    f32 p1View[3][4];    // player 1's view, saved while player 2's is set
    f32 p2View[3][4];
    bool p2CameraValid;  // split, and p2View is this frame's (camera.cpp)
#ifdef MP_DEBUG
    // For the tests' logs (camera.cpp, describeCamera2): player 2's camera.
    f32 p2Up[3];         // the picture's top
    f32 p2Forward[3];    // the way it looks, levelled by player 2's gravity
    f32 p2Target[3];     // the point it looks at
    f32 p2Eye[3];        // its place
    f32 p2Back;          // how far behind and above player 2's head it is
    f32 p2Height;
#endif
    // clipping.cpp: player 2's viewing volume, from the last ClippingJudge
    // update; its far plane goes through the camera and is moved out to
    // each test's distance.
    bool p2VolumeValid;
    f32 p2FarZ;          // the far distance of the game's main volume
    JGeometry::THexahedron3< f32 > p2Volume;
    // split.cpp's reloadBakedTexMtx: J3D's view matrix when calcAnim baked
    // this frame's ViewProjmap texture matrices (60 fps mode: player 1's
    // view; 30 fps mode: the half's).
    f32 bakedView[3][4];
    f32 bakedMirror[3][4];  // ... and the mirror camera's texture matrix then (mirror reflections)
    // splitfx.cpp
    f32 p2WaterAlpha;    // player 2's underwater filter, fading like the game's (0 off, 255 full)
    bool p2CameraInWater;  // player 2's camera is under water (MR::isCameraInWater while drawing their half)
    u8 p2WaterTint;      // ... and how deep, as the filter's tint (0..WATER_TINT)
    u8 pointerHalf;      // screenpos.cpp: the half Wii Remote 1's pointer is in (its camera, its depth read-back)
    bool scissorOpened;  // FallOutFieldDraw opened the scissor to the whole screen (player 2's half)
    u32 savedScissor[4]; // ... the one in effect before
    // SPLIT_AUTO (split.cpp)
    u32 lastRetrace;     // the TV's frame count (VIGetRetraceCount) at the last frame
    u8 slowScore;        // up for a frame that took more than one TV frame, slowly down for one that did not
    u16 fallbackFrames;  // frames left at 30 fps
    // glow.cpp: the glow in player 2's half
    u8 p2Glow;           // which effect (GLOW_*)
    f32 p2GlowFade;      // how far it is faded in (0..1)
    f32 p2GlowValues[4]; // normal: intensity, threshold, the two blurs' intensities; simple: intensity, threshold, colour mask
    bool drawing3D;      // split.cpp: GameScene::draw3D runs (a half's picture; splitfx.cpp's capture patch)
    // split.cpp, setting "When close: One screen"
    bool together;       // the two share player 1's picture now
    u8 togetherFrames;   // frames in a row towards the other state (close and in the picture; out of the picture)
    u16 ownViewFrames;   // frames left for which player 2, who turned their camera, keeps their own half
};

// Per-player HUD (hud.cpp).
struct MpHud {
    MarioMeter* meter1;  // the game's MarioMeter in the current scene
    MarioMeter* meter2;  // player 2's
    bool shown;          // meter2 active
    s32 lastLife;        // player 2's life last shown
    u16 stillFrames;     // frames player 2 has stood still
    PlayerLeft* lives1;  // the game's lives counter (lives.cpp)
    PlayerLeft* lives2;  // player 2's
    MarioSubMeter* subMeter2;  // player 2's air / Bee flight meter (hud.cpp)
    u8 subMode2;         // what it shows (hud.cpp's SUB_*)
};

#ifdef MP_PROFILE
// profile.cpp (-D MP_PROFILE): frame times on screen, for a real Wii.
struct MpProfileStats {
    u32 frames;
    u32 slowFrames;  // frames that took more than one TV frame
    u32 logicUs;     // update + calcAnim, summed (microseconds)
    u32 logicMaxUs;
    u32 drawUs;      // beginRender..endRender, summed
    u32 drawMaxUs;
    u32 gpuWaitUs;   // endFrame (waiting for the GPU), summed
};

struct MpProfile {
    MpProfileStats window[2];  // being measured: [0] one player, [1] both
    MpProfileStats shown[2];   // the last full window of each
    u32 frame;                 // frames since boot
    u32 pauseFrame;            // the last one with the pause menu up
    u32 frameStart;            // ticks at beginRender
    u32 drawEnd;               // ... after endRender
    u32 logicEnd;              // ... after calcAnim
    u32 gpuWait;               // ticks endFrame took
    u32 retraceCount;          // the TV's frame count at beginRender
    bool counted;              // this frame counts (play, no pause menu)
    u8 bucket;                 // ... in window[bucket]
    wchar_t text[176];         // the pause menu's two lines
};
#endif

#ifdef MP_DEBUG
// debug.cpp's own state (debug builds only).
#define MP_DEBUG_STARS 16
// debug_areas.cpp: the objects a test looks at, recorded from their init.
#define MP_DEBUG_AREAS_MAX 16
struct MpAreasDebug {
    void* objects[MP_DEBUG_AREAS_MAX];
    u32 count;
    void* objects2[MP_DEBUG_AREAS_MAX];
    u32 count2;
    void* target;
    const void* targetNerve;
};

struct MpDebug {
    u32 frame;                         // frames since boot
    u32 stageFrames;                   // frames since player 2 appeared
    LiveActor* stars[MP_DEBUG_STARS];  // the stage's launch stars
    u32 starCount;
    LiveActor* star;                   // the one player 1 is put on
    u32 targetPlayer2;                 // targeting.cpp: helper calls that chose player 2
    u32 frameStartTick;                // frame.cpp: CPU time per frame (emulated)
    u32 logicTicks;                    // update + calcAnim, summed
    u32 drawTicks;                     // the scene's 3D drawing, summed
    u32 timedFrames;
    bool demoActive;                   // a cutscene ran at the last check (start/end logs)
    u8 bossStep;                       // MP_DEBUG_BOSS_*: spots the players were put at
    u32 bossFrame;                     // ... the last one at this stageFrames
    bool storyStarGet;                 // MP_DEBUG_STORY=3: the star-get has started (kept until the next stage runs: the test's end)
    u8 storyGround;                    // MP_DEBUG_STORY_JUMP: frames player 1 has been on the ground in a row...
    u32 storyBackT;                    // ... when player 2 came back after the cutscene (0: not yet)...
    f32 storyStood[3];                 // ... where player 1 stood then...
    f32 storyMoved;                    // ... and the farthest they have landed from there since
    f32 turnStart[2][3];               // MP_DEBUG_TURN_BOTH: each camera's level direction before the D-pads were pressed
    u32 nunchukWatch;                  // MP_DEBUG_NUNCHUK2: Nunchuk 2, warning, parked last logged
    u32 lastWatch;                     // player 2's life, hidden, parked and split last frame (change log)
    u8 startCameras;                   // ... who still has the stage's start camera, last frame (bit 0: player 1, bit 1: player 2)
    u8 eventCameras;                   // ... who is under an event camera (bits 0 and 1), whose camera films them (bits 2 and 3), last frame
    u32 cameraApart;                   // camera.cpp, checkTarget: frames both players' cameras have used other camera data side by side
    MpAreasDebug areas;                // debug_areas.cpp (MP_DEBUG_AREAS)
    LiveActor* aimTarget;              // MP_DEBUG_AIMING: the enemy under test
    u32 aimChoices[2];                 // aiming.cpp: its frames aimed at player 1 / player 2
    u32 aimReads;                      // aiming.cpp: player reads answered with player 2
    u32 hazardTest[32];                // debug_hazards.cpp's state (MP_DEBUG_HAZARD)
    LiveActor* bindTarget;             // MP_DEBUG_BINDS: the object under test (debug_binds.cpp)
    u32 bindLogs;                      // ... bind requests logged so far (interaction.cpp)
    u32 bindScopes;                    // ... times its logic ran as player 2's (binds.cpp)
    f32 pointerAim[2];                 // MP_DEBUG_POINTER: where Wii Remote 1 is made to point (debug_pointer.cpp)
    bool pointerAimSet;
    u32 titleFrame;                    // the frame the title screen's stage was set up at (the debug stage loads after it)
    LiveActor* bossActor;              // MP_DEBUG_BOSS_ACTOR: the boss under watch (debug.cpp)
    const void* bossNerve;             // ... its nerve at the last log
    u16 bossLogs;                      // ... nerve changes logged so far
    u16 bossWait;                      // MP_DEBUG_BOSS_COCOON: frames Tarantox's cocoon has waited
    u32 bossPoundFrame;                // MP_DEBUG_BOSS_POUND: when player 2 was last put above the boss
    u32 bindFrame;                     // MP_DEBUG_BINDS: the frame the target was chosen at (debug_binds.cpp)
    bool bindCaught;                   // MP_DEBUG_BINDS_NERVE: the target reached that nerve
    LiveActor* talkTarget2;            // MP_DEBUG_TALK_WHO=3: player 2's character (debug_talk.cpp)...
    u8 talkPhase;                      // ... 1 the first talker presses A, 2 the second, 3 done
    u8 talkFirst;                      // ... the first talker (1 or 2)
    bool talkSeenBusy;                 // ... a talk ran in this phase
    u32 talkPhaseFrame;                // ... when the phase began
    void* gapsTimer;                   // MP_DEBUG_GAPS: the comet's TimeLimitLayout (banner.cpp)
    u32 gapsLastLives;                 // MP_DEBUG_GAPS: lives and pending flags last logged
    LiveActor* starbitsShot;           // MP_DEBUG_STARBITS: the bit the last scripted B press threw (debug_starbits.cpp)...
    u32 starbitsShotFrame;             // ... and when
    LiveActor* starbitsBit;            // ... the bit dropped for a pointer to collect
    s32 starbitsChannel;               // ... the Wii Remote whose pointer is put on the aim
    f32 starbitsAim1[2];               // ... Wii Remote 1's pointer at the same time (phase A)...
    bool starbitsAim1Set;              // ... when set
    const void* aimLastNerve;          // MP_DEBUG_AIMING_FRONT: the shot's nerve last frame (debug_aiming.cpp)
    u32 storyDomeFrames;               // MP_DEBUG_STORY=3: frames in the dome after the star-get
    u32 pointerWatch[2];               // MP_DEBUG_POINTER_WATCH: each cursor's state at the last log (debug_pointer.cpp)
    f32 bindHideSpot[3];               // MP_DEBUG_BINDS_POINT_HIDE: where the pull star is held; _STROKE: where player 1 is (debug_binds.cpp)
    f32 spot[3];                       // MP_DEBUG_AREAS=8: where the test player is put (debug_areas.cpp)...
    f32 spotUp[3];                     // ... "up" there
    u32 spotFrame;                     // ... t they were first put there (0: not yet)
    u32 fightHitFrame;                 // MP_DEBUG_BOSS_FIGHT: when the attacker last attacked (debug_bosses.cpp)...
    u32 fightHits;                     // ... attacks so far
    u32 fightWatch;                    // ... lives, health, parked, split, cutscene last logged
    LiveActor* fightStar;              // ... the star that appeared after the defeat
    u32 fightStarFrame;                // ... when
    u32 fightAfterFrames;              // ... frames of the scene after the star-get (the test's end)
    u32 fightStep;                     // ... MP_DEBUG_BOSS_LOSE: steps done
    u32 fightStepFrame;                // ... the frame the last one was at
    u8 fightStarGet;                   // ... 1: the star-get has started (kept until the next scene has run)
    u8 fightStoryDemos;                // ... the Observatory's story cutscenes started after it (MP_DEBUG_BOSS_STORY_JOIN)
    u8 fightHow;                       // ... the last attack's kind (1 spin, 2 ground pound, 3 message)
    s8 fightChannel;                   // ... and its attacker's Wii Remote
    u32 fightStep2;                    // ... MP_DEBUG_BOSS_KOOPA: tries at his spinning body
    LiveActor* powerupTarget;          // MP_DEBUG_POWERUP_AT: what the new form is used on (debug.cpp)
    LiveActor* enemyTarget;            // MP_DEBUG_ENEMIES: the enemy the current act is with (debug_enemies.cpp)...
    f32 enemySpot[3];                  // ... where enemies are looked for (player 1 at t=1199)
    f32 enemyPointer[2];               // ... the star bit act: the pointer's place on screen...
    bool enemyPointerSet;              // ... when set
    LiveActor* enemyHeld;              // ... the last thing a player was seen holding (a Koopa's shell)
    u32 menusStage;                    // debug_menus.cpp: the stage name last logged (hash)...
    u8 menusStep;                      // ... the test's step
    u32 menusFrame;                    // ... when it began
    void* menusPause;                  // ... the pause menu (settings.cpp)
    bool menusYesNo;                   // ... a yes/no choice showed last frame
    bool menusDecided;                 // ... and was decided (logged once)
    const LayoutActor* menusLayout;    // ... the last layout whose pane was asked about (input.cpp)
    u32 dirty[3];                      // MP_DEBUG_DIRTY: the bounds filled at boot (boot.cpp)
    u32 followFree;                    // MP_DEBUG_FOLLOW (debug_follow.cpp): frames player 1 has been free in a row
    u32 followRun;                     // ... the script's frame + 1 (0: not started)
    f32 followForward[3];              // ... player 2's camera's direction when the script began
    u32 gateFree;                      // MP_DEBUG_GATEWAY (debug_gateway.cpp): frames player 1 has been free in a row
    u32 gateFrames;                    // ... frames in this step
    u8 gateStep;                       // ... the step
    bool gateDemo;                     // ... its cutscene has started
    u16 fuzzParked;                    // MP_DEBUG_FUZZ (debug_fuzz.cpp): frames player 2 has been parked with player 1 free
    u16 fuzzPending[2];                // ... per player: frames a respawn has been pending
    u16 fuzzHeld;                      // ... frames player 1 has been held (sitting out, listening) with no cutscene
    bool fuzzAsked;                    // ... MP_DEBUG_FUZZ_TOUR: the next galaxy has been asked for
    u8 fuzzStages;                     // ... stages left so far
    u16 fuzzFrozen;                    // ... frames player 1's update has not run, with no cutscene
    s32 fuzzStep;                      // ... player 1's nerve step last frame
    // debug_rides.cpp (MP_DEBUG_RIDES=5): how each player's camera held its
    // rider over the race (0: player 1).
    struct RideCamera {
        bool on;       // the fields below are last frame's
        f32 away;
        f32 nearest, farthest, side, height, step, behind;
        u32 frames, out;
    } rideCamera[2];
    u32 ridesWatch;                    // debug_rides.cpp: the balls' state last frame (change log)
    u8 togetherWatch;                  // debug_together.cpp: split and together last frame (change log)
    u8 ridesStep;                      // debug_rides.cpp: 1 the manta ray's race has run, 2 player 2 was killed in it...
    u32 ridesRaceT;                    // ... and when it began
    u32 glowWatch;                     // glow.cpp: what the glow line last logged
    LiveActor* mapobjTarget;           // MP_DEBUG_MAPOBJ (debug_mapobjects.cpp): the object under test...
    u32 mapobjFrame;                   // ... when its step began
    u32 mapobjCount[4];                // ... frames counted for the verdict
    f32 mapobjValue[8];                // ... what was measured
    f32 shakeSeen[2];                  // split.cpp (MP_DEBUG_SHAKE): the shake offset each half's projection was last given
    LiveActor* enemyVictim;            // MP_DEBUG_ENEMIES_AT: the actor the target is sent at (debug_enemies.cpp)
    LiveActor* fightStarSeen;          // MP_DEBUG_BOSS_FIGHT: a live Power Star (hidden or not) last logged...
    const void* fightStarNerve;        // ... and its nerve then
    LiveActor* fightBoo;               // ... MP_DEBUG_BOSS_POLTA: the Bomb Boo player 2 goes for or swings...
    u32 fightBooFrame;                 // ... since when
    LiveActor* fightTarget;            // ... MP_DEBUG_BOSS_FOLLOW: the last attack's target (its nerve logged after it)
    u32 fightCanDemo;                  // ... and whether cutscenes may start (MR::canStartDemo, its reasons) last logged
    u8 pointSeen[2];                   // MP_DEBUG_BINDS_POINT: frames the target has been in each player's picture (32: A is down)
    u8 beakLogs;                       // MP_DEBUG_TALK: `beak` lines logged so far (splitfx.cpp)
    const void* raceNerve;             // MP_DEBUG_RACE: the race's nerve last logged (debug_race.cpp)...
    u32 raceFrames;                    // ... frames the race has run
    u8 raceWon;                        // ... the race reached its goal (won or lost)
    u8 raceLost;                       // ... MP_DEBUG_RACE_LOSE: races lost so far (kept across the stage's restart)
    u32 raceRank;                      // ... the race's rank last logged
    u16 racePlayed;                    // ... frames player 1 has been free in the new try after the lost race (MP_DEBUG_RACE_GHOST: since the star was taken)
    LiveActor* raceGhost;              // ... MP_DEBUG_RACE_GHOST: Cosmic Mario (GhostPlayer)
    s8 guidanceHalf;                   // cannon.cpp: the half the pointer guidance was last drawn in (-1: whole screen, 2: each player's parts in their half)
    s8 counterHalf;                    // banner.cpp (MP_DEBUG_STARBITS_FEED): the half a Hungry Luma's counter was last drawn in (-1: whole screen)
    LiveActor* fightPod;               // MP_DEBUG_BOSS_HOW=5: the sling pod the attacker uses (debug_bosses.cpp)...
    u32 fightPodFrame;                 // ... when its phase began
    u32 fightPodFall;                  // ... tries put off because the attacker is not standing
    u8 fightPodPhase;                  // ... 0 none, 1 boarding, 2 grab, 3 drag, 4 flight
    u8 fightPodA;                      // ... A held on the attacker's Wii Remote (2: pressed this frame)
    const char* fightPodSpot;          // ... the target sensor's name
    f32 fightPodLast[3];               // ... where that sensor was the frame before
    const void* fightPodNerve;         // ... the pod's nerve last logged
    u32 fightWatch2;                   // MP_DEBUG_BOSS_LURE: what the lure line last logged (debug_bosses.cpp)...
    const void* fightLureNerve[2];     // ... Megaleg's dome's and core's nerves last seen
    LiveActor* ridesHole;              // debug_rides.cpp (MP_DEBUG_RIDES=3/4): the Star Ball's goal hole (BallOpener)...
    u32 ridesHoleSeen;                 // ... its nerve and the ball it holds, last logged
    u8 ridesDropped;                   // ... balls put above the hole so far
    u32 ridesKillT;                    // ... MP_DEBUG_RIDES_HOLE_KILL: when the first ball's rider was killed in the hole (0: not, or the other ball is in)
    u32 ridesGoalT;                    // ... when the race reached its goal (0: not yet)
    u32 ridesStarT;                    // ... when the star-get started (0: not yet)
    const void* ridesRaceNerve;        // ... the race's nerve last logged
    f32 ridesCoord;                    // ... where on the race's rail the first player's ray was put last (0: not yet)
    f32 camWalkLast[6];                // MP_DEBUG_CAMERA_AREA=2: player 2's camera direction and eye the frame before (debug_camera.cpp)...
    f32 camWalkTurn;                   // ... the largest turn of the direction in one frame (cosine)
    f32 camWalkStep;                   // ... the largest move of the eye in one frame
    s32 camWalkKind;                   // ... the camera type of the area player 2 was in (-1: none)
    u32 camWalkChanged;                // ... when that last changed
    LiveActor* fightPartnerPod;        // MP_DEBUG_BOSS_PARTNER_POD: the sling pod player 1 is held in (debug_bosses.cpp)...
    u32 fightPartnerTries;             // ... frames in a row they were put at it
    u32 pointerDropEnd;                // MP_DEBUG_POINTER_DROP: debug.frame when Wii Remote 1's pointer comes back (0: not set; debug_pointer.cpp)...
    u8 pointerDrop;                    // ... 0 before the drop, 1 dropped, 2 back
    u8 pointerEndStep;                 // MP_DEBUG_POINTER_END: 0 first stage, 1 warp asked, 2 next stage
    u16 pointerOldLogs;                // screenpos.cpp: half-0 reads logged with no scene or no split
    u8 pointerCamera;                  // debug_pointer.cpp: the scene's camera there last frame (1), not (2)
    u8 pointerHome;                    // MP_DEBUG_POINTER_HOME: 0 before, 1 HOME menu asked, 2 closed again
    bool pointersSplit;                // MP_DEBUG_POINTERS: the split last frame (debug_pointer.cpp)...
    u16 pointersSince;                 // ... frames since it last changed
    u32 talkMapOpen;                   // MP_DEBUG_TALK_MAP: when the galaxy map opened (0: not open; debug_talk.cpp)...
    u32 talkMapClosed;                 // ... when it closed (0: not yet)
    u8 selectStep;                     // MP_DEBUG_SELECT: the step (debug_select.cpp): 0 wait, 1 galaxy, 2 confirm, 3 scenario, 4 stage...
    u8 selectBacked;  // MP_DEBUG_SELECT_BACK: bits 0 to 2: Wii Remote 2's B left the galaxy's window, the scenario select, the galaxy select; bit 3: a B pressed, its screen not gone yet
    u32 selectFrame;                   // ... when it began (selectTicks)
    u32 selectTicks;                   // ... system frames since the debug stage was asked for (the scenario select's scene has no stage frames)
    LiveActor* selectGalaxy;           // ... the dome's galaxy Wii Remote 2 points at
    const LayoutActor* selectLayout;   // ... the scenario select's layout once seen
    bool sceneRuns;                    // a scene runs (its name is logged when it starts to)
    u32 sceneFrame;                    // ... frame at the last change of sceneRuns
    u32 libraryPage;                   // MP_DEBUG_LIBRARY: the storybook's page last logged
};
#endif

#define MP_PLAYER2_BOOS 4

struct MpState {
    MpSettings settings;
    MpMenu menu;
    MpSplit split;
    MpHud hud;
    MarioActor* player2;   // player 2 in the current stage, or null
    bool creatingPlayer2;  // player 2's MarioActor::init2 is running
    bool player2Parked;    // player 2 waits, hidden, for the stage intro to end
    bool player2FlyIn;     // flyin.cpp: player 2 flies into the galaxy with player 1 (still parked)
    bool player1Luigi;     // player 1 plays Luigi (player 2 is the other one)
    bool respawnPending[2];  // respawn.cpp: per player, respawn at the next update
    u8 standFrames[2];       // respawn.cpp: per player, frames stood in a row (up to SAFE_FRAMES)
    bool safeSpotSet[2];     // ... and the last place they stood that long...
    f32 safeSpot[2][3];
    f32 safeUp[2][3];        // ... and "up" there
    s32 player2Lives;      // lives.cpp: player 2's own lives
    bool player2LivesSet;  // player2Lives has been started
    bool player2Out;       // player 2 lost with no lives left: out for this stage
    bool livesOverride;    // MR::getPlayerLeft answers player2Lives
    s32 lastGameLives;     // the game's lives last frame (1-ups for both)
    u16 player1LandedFrames;
    u8 player1FreeFrames;  // player2.cpp: frames player 1 has been free since the last cutscene, up to WAIT_FRAMES (player 2 waits to come back)
    u8 nunchuk2Gone;       // input.cpp: Nunchuk 2's notice (0 none due, 1 plugged in, then frames since it went)
    bool p2Context;       // player 2 is updating: MR::getWPad swaps Wii Remotes 1 and 2
    MarioActor* touchingPlayer;  // the player whose hit sensors are running (items)
    bool bootLogged;
#ifdef MP_DEBUG
    MpDebug debug;
#endif
    MarioActor* aimPlayer;  // aiming.cpp: the player the running enemy's own logic sees, or null
    MarioActor* player1;    // player 1 in the current stage (MarioHolder's actor outside player 2's scopes), or null
    bool p2Camera;          // camera.cpp: the running code acts for player 2, and the camera it asks for is player 2's
    // camera.cpp: player 2's camera, a second set of the game's, in the
    // current stage, or null.
    CameraDirector* camera2;
    bool camera2Runs;       // ... it moved with player 2 in play last time (false: it starts over)
    s32 camera2Category;    // ... which camera areas it looks for (the game's global for player 1's)
    TVec3f camera2Last;     // ... where player 2 was then
    MultiEventCamera* flight2;  // ... the springy enemy's camera that films player 2's flight, or null
    const MarioLauncher* cannon2;  // ... the cannon that shot player 2 last, or null
    const LiveActor* warpPod2;  // ... the warp pad whose camera runs for them, or null
    bool player1Parked;     // cutscenes.cpp: player 2 took the stage's star: player 1 sits out its star-get (hidden, not updated)
    bool talkBusy;          // talk.cpp: a conversation runs (TalkDirector is past its waiting nerves, not a short talk)...
    bool talkPlayer2;       // ... and it is player 2's
    bool player1Listening;  // cutscenes.cpp: player 1 stands listening to player 2's conversation
    LiveActor* player2Boos[MP_PLAYER2_BOOS];  // bosses.cpp: the Bomb Boos player 2 caught with a spin...
    u8 player2BooCount;     // ... and how many of the slots are in use
    MarioActor* celebrating;  // cutscenes.cpp: the player who joins in the other's star-get, or null
    u8 landingFrames;       // flyin.cpp: frames left in which a player 2 who missed the landing spot is put back
    bool retryKill;         // respawn.cpp: the game sends player 1 back to retry (lost race, time up): its own miss, no respawn
#ifdef MP_PROFILE
    MpProfile profile;
#endif
#ifdef MP_DIAG
    // crash.cpp (-D MP_DIAG, a test build for the Wii): the hang detector.
    u32 watchAlarm[12];     // its timer (an OSAlarm), once a second
    void* watchThread;      // the thread that runs the game's frames (an OSThread)
    u32 watchFrame;         // frames run
    u32 watchSeen;          // ... at the timer's last look
    u32 watchStuck;         // seconds without a new frame
#endif
    LiveActor* pullBeam2;   // binds.cpp: player 2's pull star beam (a GCapture) in the current stage, or null
    u8 pullAsk;             // ... who points at the pull star being asked about (binds.cpp's ASK_*)
    // talk.cpp: the second talk slot, for the player the talk director did
    // not choose (set up in the stage's TalkDirector::init, read only from
    // its hooks).
    LayoutActor* talkButton;         // the second "A" prompt (an IconAButton)
    TalkMessageCtrl* talkNext[2];    // per player, the nearest character offering a talk this frame...
    f32 talkNextDistance[2];         // ... its distance, squared
    TalkMessageCtrl* talkOther;      // the other player's character (not the director's candidate), or null...
    u8 talkOtherPlayer;              // ... that player: 0 player 1, 1 player 2
    // screenpos.cpp: the depth under each pointer is read after the half it
    // is in is drawn.
    s8 pointerReadHalf[2];      // per Wii Remote: the half whose draw-sync token last read its depth (-1: the whole picture)
    f32 pointerAway[5];         // a DpdInfo off screen: a pointer left out of a half's read
    f32 pointerProj[2][7];      // per half: the projection and viewport it was drawn with (GXGetProjectionv, GXGetViewportv)
    f32 pointerViewport[2][6];
    LiveActor* explainPlayer2;       // cutscenes.cpp: the InformationObserver, when its last explanation was asked for by player 2's update
    bool feedPlayer2;       // starbits.cpp: the Hungry Luma running now is pointed at by Wii Remote 2 alone
    u8 pointer2Frames;      // screenpos.cpp: frames Wii Remote 2's pointer has been on screen in one half (its depth is read with a delay)...
    s8 pointer2Half;        // ... that half
    bool clingPlayer2;      // interaction.cpp: the Karikari that cling (if any) cling to player 2
    // split.cpp: the field of view of player 2's camera; and player 1's,
    // kept while player 2's view (and field of view) is in the CameraContext.
    f32 splitFovy[2];
    bool missPending;       // respawn.cpp: a daredevil comet, player 2 went down: the game's miss, from player 1's next update
    // rides.cpp: a Star Ball stage's balls (Tamakoro) and a manta ray
    // stage's rays (SurfRay), or null.
    LiveActor* ball[2];     // [0] the stage's own, player 1's; [1] player 2's
    LiveActor* ray[2];
    bool rideCreating;      // player 2's is being made (its init runs)
    bool ball2Placed;       // player 2's ball has been put beside the stage's
    bool ride2Away;         // player 2's ball or ray is out of the stage (player 2 does not play; no race)
    u8 ride2Idle;           // frames player 2's ray has been out in the stage with no rider
    // split.cpp: a camera shake started by a player's own update, or by
    // what acts for player 2, shakes that player's half only.
    f32 ownShake[2];        // per player: the running shake's strength (0: none)...
    u8 ownShakeFrame[2];    // ... and its age in frames
    f32 worldShake;         // the game's own shake offset (up and down), in both halves
    bool player1Moving;     // player 1's own update runs
    f32 raceCoord[2];      // respawn.cpp: how far along a race's rail each player has come (the judge follows the one further along)
    const void* feedLuma;  // starbits.cpp: the Hungry Luma pointed at last by a Wii Remote (feedLumaBy2: whose): its meter is that player's
    u8 feedHalf;           // ... the half of the feeder of the Luma whose meter runs (its counter is drawn there: banner.cpp)
    bool feedLumaBy2;      // ... feedLuma was pointed at by Wii Remote 2 (false: Wii Remote 1)
    bool guidanceAsk2;     // starbits.cpp: the pointer guidance asked for now is player 2's (a Hungry Luma player 2 feeds, player 2's cannon or bubble)...
    u8 guidanceNew;        // ... the players who have asked for the guidance's text since it last looked (bit 0 player 1, bit 1 player 2)...
    u8 guidanceBy;         // ... and those of its last look: the text is drawn in their halves (cannon.cpp)
    // mapobjects.cpp
    f32 standPos[3];       // where the weight on the seesaw that runs now is (both players on it)
    const LiveActor* snow2;  // the snow (a SnowFloor) player 2 walked in last frame, or null...
    f32 snowPoint2[2];     // ... where, on its map...
    f32 snowResist2;       // ... how much it slows them down...
    u16 snowResistFrames2; // ... and for how long (SnowFloor's own, player 1's: mWalkingResist, mResistFrames)
};

inline MpState* mpState() {
    return reinterpret_cast< MpState* >(MP_STATE_ADDR);
}

// Player 2 while in play (created and not parked), else null. (Not inline:
// built for size, CodeWarrior calls a copy of it in every object anyway.
// Hooks that run per actor or per message read the two fields themselves.)
MarioActor* mpActivePlayer2();  // interaction.cpp
MarioActor* mpNearerPlayer2(const TVec3f& from);  // targeting.cpp: player 2 when playing and nearer that place than player 1, else null

void mpWarpPlayer(MarioActor* actor, const TVec3f& pos);  // player2.cpp
void mpWarpBeside(MarioActor* actor, MarioActor* partner);  // player2.cpp: just beside the partner
void mpParkPlayer2(MarioActor* player2);  // player2.cpp: hidden, untouchable, not updated
// cutscenes.cpp: what player 2 sits out now (a cutscene, the star-get,
// player 1's miss), or null; parking player 2 for it; player 2 listening
// to a conversation.
const char* mpPlayer2Cutscene(const MarioActor* player1);
bool mpRejoinForStar();  // player2.cpp: a player 2 parked only until player 1 settles joins now (the star-get starts)
void mpSitOut(const char* what);
void mpFollowConversation(MarioActor* player2, MarioActor* player1);
void mpPlayer1Listens(MarioActor* player1, MarioActor* player2);  // ... and player 1 to player 2's (talk.cpp)
bool mpPlayer2Conversation();  // cutscenes.cpp: the conversation cutscene that runs is player 2's
bool mpSplitInCutscene();      // cutscenes.cpp: the running cutscene keeps the split (player 2's talk, transformation)
void mpGuardLanding(MarioActor* player2, MarioActor* player1);  // flyin.cpp: before player 2's update, just after the fly-in
void mpCelebrate(MarioActor* actor);  // cutscenes.cpp: before a player's update: beside the partner in their star-get
// interaction.cpp: player 2 is "the player" (MarioHolder, input, Luigi flag)
// between mpEnterPlayer2 and mpLeavePlayer2; nests.
struct MpPlayerScope {
    MarioActor* holderActor;
    bool p2Context;
    bool luigi;
    bool p2Camera;
};
void mpEnterPlayer2(MpPlayerScope* saved);
void mpLeavePlayer2(const MpPlayerScope* saved);
void mpActAsPlayer2(void (*action)(s32), s32 arg);
// binds.cpp: a player is bound to (holds, rides) the actor; player 2 as
// "the player" for the logic of the object they are bound to (false: not
// theirs, nothing entered; leave with mpLeavePlayer2); a player lets go.
bool mpIsBindHost(const MarioActor* player, const LiveActor* actor);
bool mpEnterBind(const LiveActor* actor, MpPlayerScope* saved);
void mpDropBind(MarioActor* actor);
bool mpPlayer2TakesStar();  // binds.cpp: player 2 is bound to a Power Star (their star-get runs)
bool mpIsBoundByType(const MarioActor* player, u32 type);  // binds.cpp: the player (may be null) is bound by a bind sensor of that type (ATYPE_*)
// rides.cpp: the Star Ball and the manta ray for two players.
#define MP_RIDE_HEIGHT 550.0f  // a player put above their ball: this far above the ground it rests on
void mpRidesFrame();           // every frame, before the game's update
void mpRidesSceneEnd();        // the stage goes away
const LiveActor* mpRideOnGround(const MarioActor* player);  // the ride they are on where the partner may be put (a ball on the ground, a ray in its race), or null
bool mpRideComesAlong(s32 index, TVec3f* pos, const TVec3f& up);  // their ride is put at the partner's spot *pos; true: *pos is now where the player goes, above it
bool mpRideCarriesBoth(const MarioActor* player1);  // player 1 is on the manta ray outside its race: player 2 rides along, parked
bool mpRideOfPartner(const LiveActor* ride, bool isPlayer2);  // the ride is the other player's
bool mpRideMissForBoth();      // the manta ray's race runs (or player 1 is on the ray): a fall is the game's miss for both
void mpPullStarLetGo();     // binds.cpp: player 2's beam drops its pull star (player 2 is parked)
// screenpos.cpp: the star pointer's camera is that of the half a Wii
// Remote's pointer is in (0: Wii Remote 1's, the rule; 1: Wii Remote 2's,
// for one test); true if that is player 2's half.
bool mpPointerCamera(s32 channel);
s32 mpPointerHalf(s32 channel);  // screenpos.cpp: the half a Wii Remote's pointer is in (1: player 2's)
// costar.cpp: Wii Remote 2's pointer is on the actor, seen through the half
// it is in: 0 no, 1 in player 1's half, 2 in player 2's. (touch: the
// pointer's touch reaction, as the game's pointing checks pass it.)
s32 mpPlayer2Pointing(const LiveActor* actor, const char* strength, bool touch = true);
bool mpPointer2DepthRead();  // costar.cpp: the depth under Wii Remote 2's pointer is its half's by now
bool mpIsPlayer2Boo(const LiveActor* actor);  // bosses.cpp: a Bomb Boo on player 2's tongue catch (swung by player 2)
void mpRespawnIfPending(MarioActor* actor, s32 index, MarioActor* partner);  // respawn.cpp
void mpLetGoClinging(s32 index);  // interaction.cpp: the Karikari clinging to player index+1 (if any) let go
void mpRememberSafeSpot(MarioActor* actor, s32 index);  // respawn.cpp, before each player's update
// hazards.cpp: whether a hazard's sensor (radius) follows player 2 this
// frame, from each player's squared distance to where it would put it.
bool mpHazardFollowsPlayer2(const LiveActor* host, f32 radius, f32 distance1, f32 distance2);
// input.cpp: a Wii Remote's buttons, never swapped (call outside player 2's
// update); its WPadButton words (null without a Wii Remote).
u32 mpPadHold(s32 channel);       // held
u32 mpPadTrigger(s32 channel);    // just pressed
bool mpPadConnected(s32 channel);
u32* mpPadButtons(s32 channel);   // [1] held, [2] just pressed (debug builds only)
void mpWatchFrame();           // crash.cpp (MP_DIAG), frame.cpp calls it every frame
void mpSplitBeforeUpdate();    // split.cpp, frame.cpp calls these
void mpSplitBeforeCalcAnim();
void mpSetScissorUnclipped(u32 left, u32 top, u32 width, u32 height);  // split.cpp: GXSetScissor, not kept in the half
// glow.cpp: every frame while split, image effects other than bloom off;
// whether the image effect director's state may run while split.
void mpGlowSplitFrame();
bool mpGlowAllowed(const ImageEffectDirector* director, const ImageEffectState* state);
void mpUsePlayer1View();       // split.cpp: the CameraContext shows player 1's / 2's view
void mpUsePlayer2View();
CameraContext* mpCameraContext();  // camera.cpp: the scene's, or null
void mpCreatePlayer2Camera(MarioActor* player2);  // camera.cpp: when a stage has made player 2
void mpEndPlayer2EventCameras();  // ... player 2 lets go: the event cameras started for them are over
void mpEndRideCamera(const LiveActor* ride);  // camera.cpp: player 1 lets go of it, and it keeps the camera
bool mpInCannon(const MarioActor* player);  // cannon.cpp: the player (may be null) is bound to a cannon
void mpHudFrame();            // hud.cpp, every frame before calcAnim
void mpLivesFrame();           // lives.cpp, from mpHudFrame
void mpLivesStageStart();      // lives.cpp, when a stage creates player 2
bool mpSpendLife(s32 index);   // lives.cpp: a death costs a life; false if none left

// debug.cpp (debug builds only).
#ifdef MP_DEBUG
void mpDebugFrame();     // every frame, before the game's update
void mpDebugSceneEnd();  // the stage goes away
void mpDebugTitleStarted();  // the title screen's stage is being set up (player2.cpp)
bool mpDebugSceneRuns();  // a scene runs and no change of scene is under way: a stage asked for now is loaded
void mpDebugTestDone(const char* name);  // logs "[mp] test done: <name>": the scripted test is over (the test run stops there)
void mpDebugAreasFrame(u32 stageFrames);  // debug_areas.cpp (MP_DEBUG_AREAS)
void mpDebugAreasSceneEnd();
void mpDebugAreasInput();  // ... after the Wii Remotes are read
void mpDebugAiming(MpState* state);  // debug_aiming.cpp (MP_DEBUG_AIMING)
void mpHazardDebugFrame();  // debug_hazards.cpp (MP_DEBUG_HAZARD), from mpDebugFrame
void mpDebugBindsFrame(MpState* state);  // debug_binds.cpp (MP_DEBUG_BINDS), from mpDebugFrame
void mpDebugBindsInput();                // ... and after the Wii Remotes are read
void mpDebugPointerFrame(MpState* state);  // debug_pointer.cpp (MP_DEBUG_POINTER), likewise
void mpDebugPointerInput();
void mpDebugPointerSceneEnd();  // ... the stage goes away (MP_DEBUG_POINTER_DROP)
void mpDebugTalkFrame(MpState* state);  // debug_talk.cpp (MP_DEBUG_TALK), likewise
void mpDebugTalkInput();
void mpDebugGapsFrame(MpState* state);  // debug_gaps.cpp (MP_DEBUG_GAPS), likewise
void mpDebugGapsInput();
void mpDebugStarbitsFrame(MpState* state);  // debug_starbits.cpp (MP_DEBUG_STARBITS), likewise
void mpDebugStarbitsInput();
void mpDebugPodsFrame(MpState* state);  // debug_pods.cpp (MP_DEBUG_PODS), likewise
void mpDebugPodsInput();
void mpDebugCameraFrame(MpState* state);  // debug_camera.cpp (MP_DEBUG_CAMERA_AREA), likewise
void mpDebugCameraInput();
void mpDebugBossesFrame(MpState* state);  // debug_bosses.cpp (MP_DEBUG_BOSS_FIGHT), every frame (player 2 or not)
void mpDebugBossesInput();
void mpDebugEnemiesFrame(MpState* state);  // debug_enemies.cpp (MP_DEBUG_ENEMIES), likewise
void mpDebugEnemiesInput();
void mpDebugMenusFrame(MpState* state);  // debug_menus.cpp (MP_DEBUG_MENUS): every frame, with or without player 2
void mpDebugFollowFrame(MpState* state);  // debug_follow.cpp (MP_DEBUG_FOLLOW): likewise
void mpDebugFollowInput();
void mpDebugGatewayFrame(MpState* state);  // debug_gateway.cpp (MP_DEBUG_GATEWAY): likewise
void mpDebugGatewayInput();
void mpDebugFuzzFrame(MpState* state);  // debug_fuzz.cpp (MP_DEBUG_FUZZ): both players play at random
void mpDebugFuzzInput();
void mpDebugRidesFrame(MpState* state);  // debug_rides.cpp (MP_DEBUG_RIDES): each player on a Star Ball of their own
void mpDebugRidesInput();
void mpDebugSettingsCopy(bool load);  // settings.cpp (MP_DEBUG_SETTINGS): the stage-start copy's flag byte cleared, or the settings read from it
void mpDebugTogetherFrame(MpState* state);  // debug_together.cpp (MP_DEBUG_TOGETHER): one screen while the players are close
void mpDebugTogetherInput();
void mpDebugRowsFrame(MpState* state);  // debug_rows.cpp (MP_DEBUG_ROWS_...): checklist rows for player 2
void mpDebugWalkFrame(MpState* state);  // debug_walk.cpp (MP_DEBUG_WALK): on a honey wall, up Megaleg's leg
void mpDebugWalkInput();
void mpDebugMapObjFrame(MpState* state);  // debug_mapobjects.cpp (MP_DEBUG_MAPOBJ): seesaws, palm leaves, snow, strange rocks, rabbits
void mpDebugMapObjInput();
void mpDebugEventsFrame(MpState* state);  // debug_events.cpp (MP_DEBUG_EVENTS): what starts and ends an event camera for one player
void mpDebugEventsInput();
void mpDebugRaceFrame(MpState* state);  // debug_race.cpp (MP_DEBUG_RACE): a rail race run to its finish
void mpDebugRaceInput();
void mpDebugSelectFrame(MpState* state);  // debug_select.cpp (MP_DEBUG_SELECT): a dome's galaxy select and a scenario select with Wii Remote 2
void mpDebugSelectInput();
void mpDebugLibraryInput();  // debug_library.cpp: the storybook (MP_DEBUG_LIBRARY) or the result screens (MP_DEBUG_RESULT) with Wii Remote 2
void mpDebugProgress();  // debug_progress.cpp (MP_DEBUG_PROGRESS): story progress set before the debug stage is asked for
bool mpDebugFuzzPadGone();  // ... Wii Remote 2 has dropped out just now (input.cpp)
void mpDebugMenusInput();                // ... and after the Wii Remotes are read
bool mpDebugPointAt(const LayoutActor* layout, const char* pane, s32 channel);  // ... a Wii Remote's pointer on a pane
bool mpDebugChooseYesNo(s32 channel, bool yes, u32 t);  // ... a talk's yes/no with that Wii Remote (true while it shows)
void mpDebugTalkEvents(MpState* state, u32 t);  // ... what a talk did (debug_talk.cpp)
void mpDebugMemoryNow();  // debug_memory.cpp (MP_DEBUG_MEMORY): log the scene heaps now
void mpDebugMemoryMark(u32* mark);  // ... the scene heaps' free sizes (2 words)...
void mpDebugMemoryCost(const char* what, const u32* mark);  // ... and log what was taken since
#else
inline void mpDebugFrame() {
}
inline void mpDebugSceneEnd() {
}
#endif
