/* MP_DEBUG_POINTER (debug builds): Wii Remote 1's pointer through each
 * half's camera (screenpos.cpp). t = frames since player 2 appeared.
 *   t=1200-1499  the pointer is held on player 2, where player 2 shows in
 *                their own half (the right one)
 *   t=1500-1799  ... on player 1, where player 1 shows in their half
 * Every 30 frames: the half the pointer counts as in, where it is on
 * screen, the world position under it (from the drawn picture's depth) and
 * how far that is from the player aimed at.
 * Pass: "half 1" and a distance of a body's size (under about 150) from
 * player 2 in the first phase; "half 0" and the same from player 1 in the
 * second. A world position far from the player (it used to be worked out
 * through player 1's camera whatever the half) is a failure.
 */
#include "kamek.h"
#include "mp.hpp"

#ifdef MP_DEBUG
#ifdef MP_DEBUG_POINTER_WATCH
/* MP_DEBUG_POINTER_WATCH (goes with any test): every 60 frames, and when a
 * cursor's state changes, both pointers: where they are, in screen or not,
 * the cursor's layout (shown, kind, nerve). */
#include "Game/LiveActor/Spine.hpp"
#include "Game/Screen/StarPointerController.hpp"
#include "Game/Screen/StarPointerDirector.hpp"
#include "Game/Screen/StarPointerLayout.hpp"
#include <revolution/os.h>

static void watchPointers(MpState* state) {
    StarPointerDirector* director = StarPointerFunction::getStarPointerDirector();
    u32 t = state->debug.stageFrames;

    if (director == nullptr || director->mStarPointerLayouts == nullptr) {
        return;
    }
    for (s32 channel = 0; channel < 2; channel++) {
        const StarPointerController* c = &director->mControllers[channel];
        const StarPointerLayout* l = &director->mStarPointerLayouts[channel];
        u32 key = (u32)l->mSpine->mCurrNerve ^ (l->mPointerKind << 4) ^ (l->isAppear() << 3) ^ (c->mPastInfo.mInScreen << 2);

        if (t % 60 != 0 && key == state->debug.pointerWatch[channel]) {
            continue;
        }
        state->debug.pointerWatch[channel] = key;
        OSReport("[mp] pointer watch t=%u Wii Remote %d: at (%d %d) in screen %d | cursor appear %d kind %d anim %d nrv %08x hidden %d\n",
                 t, channel + 1, (int)c->mPastInfo.mPos.x, (int)c->mPastInfo.mPos.y, c->mPastInfo.mInScreen, l->isAppear(),
                 l->mPointerKind, l->mAnimType, (u32)l->mSpine->mCurrNerve, l->mFlag.mIsHidden);
    }
}
#endif

#ifndef MP_DEBUG_POINTER
/* Wii Remote 1's pointer at a stage's end (row 57; screenpos.cpp's
 * movePointer, player2.cpp's forgetPlayer2). The depth under a pointer read
 * after the left half (half 0) is turned into a world position through the
 * CameraContext's view: with no scene that is a read through null.
 *   MP_DEBUG_POINTER_LEFT (goes with any test): while the split runs, Wii
 *       Remote 1's pointer is held in the middle of the left half.
 *   MP_DEBUG_POINTER_END=N: the same in the stage asked for; at t=N the
 *       stage is left for itself (as the pause menu's Warp row leaves one);
 *       "test done: pointer end" at t=300 of the next stage.
 *   MP_DEBUG_POINTER_DROP=N (with either): from the first t >= N with the
 *       pointer's depth last read after the left half, the pointer's update
 *       sees Wii Remote 1 as gone (StarPointerDirector::update skips it),
 *       until MP_DEBUG_POINTER_BACK frames (default 10) after the stage end
 *       (0: on the first frame after it with no scene camera).
 *   MP_DEBUG_POINTER_OLD: the code before the fix (A/B only).
 * screenpos.cpp logs "pointer half 0 read" when such a read is taken with no
 * split or no camera. Fail: an "Invalid read" line or a crash screen.
 */
#if defined(MP_DEBUG_POINTER_LEFT) || defined(MP_DEBUG_POINTER_END) || defined(MP_DEBUG_POINTER_DROP)
#define POINTER_HOLD
#endif
#if defined(POINTER_HOLD) || defined(MP_DEBUG_POINTERS)
#include "Game/Screen/StarPointerController.hpp"
#include "Game/Screen/StarPointerDirector.hpp"
#include "Game/Screen/StarPointerLayout.hpp"
#include "Game/Util/GamePadUtil.hpp"
#include "Game/Util/ScreenUtil.hpp"
#include "Game/Util/StarPointerUtil.hpp"
#include "Game/Scene/SceneObjHolder.hpp"
#include "Game/Util/SequenceUtil.hpp"
#include <revolution/os.h>
#define STRINGIFY(x) #x
#define TO_STRING(x) STRINGIFY(x)
#endif

#ifdef MP_DEBUG_POINTERS
/* MP_DEBUG_POINTERS=N (goes with any test; WIP row 57): both Wii Remotes'
 * pointers on the screen all the time, as on a Wii where both remotes point
 * at the TV, from when the debug stage is asked for: through every
 * cutscene, load and stage, and through each split start (player 2 back
 * after a cutscene) and end. Test Dolphin's remotes do not point; the two
 * real-Wii crashes came as player 2 rejoined after a cutscene.
 *   1  both in the left half (player 1's)
 *   2  both in the right half (player 2's)
 *   3  one in each: Wii Remote 1 in the left half, Wii Remote 2 in the right
 *   4  both sweep across the split line: Wii Remote 1 over 0.1-0.9 of the
 *      width and back in 96 frames (crosses the line every 48), Wii Remote
 *      2 over 0.45-0.55 in 10 frames (crosses it every 5: one crosses
 *      within a few frames of any split start)
 * (Halves are those of the split screen; with the screen whole, the same
 * place on it.) Lines, at each change of the split, on each of the first
 * 12 frames of a split and every 120 frames:
 *   [mp] pointers t=N: split S (F frames) every E | 1 at (x y) in I half H
 *        read R ready D world (x y z) | 2 at ... | beam2 B cursor2 K
 *        guidance G
 * F: frames since the split last changed; H: the half the pointer is in
 * now (mpPointerHalf), R: the half whose draw-sync token last read its
 * depth (-1: the whole picture, screenpos.cpp), D: that depth was read
 * last frame, world: the world position the depth gave; B: player 2's pull
 * star beam exists (binds.cpp's controlCursor changes cursor 2), K: cursor
 * 2's kind, G: the half the pointer guidance was last drawn in (cannon.cpp's
 * drawGuidance). Fail: a crash screen, an Invalid read, screenpos.cpp's
 * "pointer half 0 read" line, or the story not reaching its end.
 */
#define POINTERS_ASKED 0xFFFFFFFF  // MpDebug::titleFrame once the debug stage has been asked for (debug.cpp's STAGE_ASKED)

// A triangle wave: -1 at frame 0 of each period, 1 half way through.
static f32 triangle(u32 frame, u32 period) {
    u32 phase = frame % period;
    u32 half = period / 2;
    f32 up = (f32)(phase < half ? phase : period - phase);

    return up / (f32)half * 2.0f - 1.0f;
}

// Where Wii Remote `channel`'s pointer is held on this frame.
static void pointersSpot(s32 channel, u32 frame, f32* x, f32* y) {
    f32 width = MR::getScreenWidth();
    f32 height = MR::getScreenHeight();

    *y = height * (channel == 0 ? 0.4f : 0.6f);
#if MP_DEBUG_POINTERS == 1
    *x = width * (channel == 0 ? 0.2f : 0.3f);
#elif MP_DEBUG_POINTERS == 2
    *x = width * (channel == 0 ? 0.7f : 0.8f);
#elif MP_DEBUG_POINTERS == 3
    *x = width * (channel == 0 ? 0.25f : 0.75f);
#else
    if (channel == 0) {
        *x = width * (0.5f + 0.4f * triangle(frame, 96));
    } else {
        *x = width * (0.5f + 0.05f * triangle(frame, 10));
    }
#endif
}

// After the Wii Remotes are read: both pointers on the screen.
static void holdPointers(MpState* state) {
    StarPointerDirector* director = StarPointerFunction::getStarPointerDirector();

    if (state->debug.titleFrame != POINTERS_ASKED || director == nullptr) {
        return;
    }
    for (s32 channel = 0; channel < 2; channel++) {
        DpdInfo* info = &director->mControllers[channel].mInfo;
        pointersSpot(channel, state->debug.frame, &info->mPos.x, &info->mPos.y);
        info->mInScreen = true;
    }
}

static void logPointers(MpState* state) {
    MpDebug* debug = &state->debug;
    const MpSplit* split = &state->split;
    StarPointerDirector* director = StarPointerFunction::getStarPointerDirector();
    const StarPointerController* c1;
    const StarPointerController* c2;
    u32 t = debug->stageFrames;
    bool log;

    if (split->active != debug->pointersSplit) {
        debug->pointersSplit = split->active;
        debug->pointersSince = 0;
        log = true;
    } else {
        if (debug->pointersSince < 0xFFFF) {
            debug->pointersSince++;
        }
        log = (split->active && debug->pointersSince < 12) || t % 120 == 0;
    }
    if (!log || director == nullptr) {
        return;
    }
    c1 = &director->mControllers[0];
    c2 = &director->mControllers[1];
    OSReport("[mp] pointers t=%u: split %d (%u frames) every %d | 1 at (%d %d) in %d half %d read %d ready %d world (%d %d %d) | "
             "2 at (%d %d) in %d half %d read %d ready %d world (%d %d %d) | beam2 %d cursor2 %d guidance %d\n",
             t, split->active, debug->pointersSince, split->everyFrame, (int)c1->mInfo.mPos.x, (int)c1->mInfo.mPos.y,
             c1->mInfo.mInScreen, mpPointerHalf(0), state->pointerReadHalf[0], c1->mPastInfo.mDrawReady,
             (int)c1->mWorldPos.x, (int)c1->mWorldPos.y, (int)c1->mWorldPos.z, (int)c2->mInfo.mPos.x, (int)c2->mInfo.mPos.y,
             c2->mInfo.mInScreen, mpPointerHalf(1), state->pointerReadHalf[1], c2->mPastInfo.mDrawReady,
             (int)c2->mWorldPos.x, (int)c2->mWorldPos.y, (int)c2->mWorldPos.z, state->pullBeam2 != nullptr,
             director->mStarPointerLayouts != nullptr ? (int)director->mStarPointerLayouts[1].mPointerKind : -1,
             debug->guidanceHalf);
}
#endif

#ifndef MP_DEBUG_POINTER_BACK
#define MP_DEBUG_POINTER_BACK 10
#endif

void mpDebugPointerFrame(MpState* state) {
#ifdef MP_DEBUG_POINTER_WATCH
    watchPointers(state);
#endif
#ifdef MP_DEBUG_POINTERS
    logPointers(state);
#endif
#ifdef POINTER_HOLD
    MpDebug* debug = &state->debug;
    u32 t = debug->stageFrames;

#ifdef MP_DEBUG_POINTER_DROP
    if (debug->pointerDrop == 0 && t >= MP_DEBUG_POINTER_DROP && state->pointerReadHalf[0] == 0) {
        debug->pointerDrop = 1;
        OSReport("[mp] pointer drop t=%u: Wii Remote 1's pointer gone (split %d, read half %d, draw ready %d)\n", t,
                 state->split.active, state->pointerReadHalf[0],
                 StarPointerFunction::getStarPointerDirector()->mControllers[0].mInfo.mDrawReady);
    }
#endif
#ifdef MP_DEBUG_POINTER_END
    if (debug->pointerEndStep == 0 && t >= MP_DEBUG_POINTER_END && mpDebugSceneRuns()) {
        debug->pointerEndStep = 1;
        OSReport("[mp] pointer end t=%u: leaving the stage (split %d, Wii Remote 1 in half %d, read half %d)\n", t,
                 state->split.active, mpPointerHalf(0), state->pointerReadHalf[0]);
        MR::requestChangeStageInGameMoving(TO_STRING(MP_DEBUG_STAGE), 1);
    } else if (debug->pointerEndStep == 1 && t == 300) {
        debug->pointerEndStep = 2;
        mpDebugTestDone("pointer end");
    }
#endif
#endif
}

#ifdef POINTER_HOLD
static void holdLeft() {
    MpState* state = mpState();
    MpDebug* debug = &state->debug;
    StarPointerController* controller;
    u8 camera = MR::isExistSceneObj(SceneObj_CameraContext) ? 1 : 2;

    // When the scene's camera goes and comes back (the window in which a
    // half-0 read has no camera to go through).
    if (camera != debug->pointerCamera) {
        debug->pointerCamera = camera;
        OSReport("[mp] pointer: scene camera %s at frame %u (read half %d %d, draw ready %d)\n",
                 camera == 1 ? "there" : "gone", debug->frame, state->pointerReadHalf[0], state->pointerReadHalf[1],
                 StarPointerFunction::getStarPointerDirector()->mControllers[0].mInfo.mDrawReady);
    }
#ifdef MP_DEBUG_POINTER_HOME
    // MP_DEBUG_POINTER_HOME (with MP_DEBUG_POINTER_END): Wii Remote 1's
    // HOME the frame after the stage was left (the HOME menu over its
    // fade-out), again on the first frame with no scene camera after the
    // stage end (closes it while the next stage loads).
    if (debug->pointerHome == 0 && debug->pointerEndStep == 1) {
        debug->pointerHome = 1;
        mpPadButtons(0)[1] |= 0x8000;  // KPAD HOME, held and pressed
        mpPadButtons(0)[2] |= 0x8000;
        OSReport("[mp] pointer home: HOME at frame %u\n", debug->frame);
    } else if (debug->pointerHome == 1 && debug->pointerDropEnd != 0 && camera == 2) {
        debug->pointerHome = 2;
        mpPadButtons(0)[1] |= 0x8000;
        mpPadButtons(0)[2] |= 0x8000;
        OSReport("[mp] pointer home: HOME again at frame %u (HOME menu pointer mode %d)\n", debug->frame,
                 MR::isStarPointerModeHomeButton());
    }
#endif
    if (state->player2 == nullptr || !state->split.active) {
        return;
    }
    controller = &StarPointerFunction::getStarPointerDirector()->mControllers[0];
    controller->mInfo.mPos.x = MR::getScreenWidth() * 0.25f;
    controller->mInfo.mPos.y = MR::getScreenHeight() * 0.5f;
    controller->mInfo.mInScreen = true;
}
#endif

void mpDebugPointerInput() {
#ifdef POINTER_HOLD
    holdLeft();
#endif
#ifdef MP_DEBUG_POINTERS
    holdPointers(mpState());
#endif
}

void mpDebugPointerSceneEnd() {
#if defined(MP_DEBUG_POINTER_DROP) || defined(MP_DEBUG_POINTER_HOME)
    MpDebug* debug = &mpState()->debug;

    if ((debug->pointerDrop == 1 || debug->pointerHome == 1) && debug->pointerDropEnd == 0) {
        debug->pointerDropEnd = debug->frame + MP_DEBUG_POINTER_BACK;
    }
#endif
}

#ifdef MP_DEBUG_POINTER_DROP
// Replaces StarPointerDirector::update's call to MR::isConnectedWPad (the
// pointer's update for that Wii Remote): Wii Remote 1 gone (debug).
static bool directorPadConnected(s32 channel) {
    MpState* state = mpState();
    MpDebug* debug = &state->debug;

    if (channel == 0 && debug->pointerDrop == 1) {
#if MP_DEBUG_POINTER_BACK == 0
        // (0: back on the first frame with no camera, if the stage has ended.)
        if (debug->pointerDropEnd == 0 || MR::isExistSceneObj(SceneObj_CameraContext)) {
            return false;
        }
#else
        if (debug->pointerDropEnd == 0 || debug->frame < debug->pointerDropEnd) {
            return false;
        }
#endif
        debug->pointerDrop = 2;
        OSReport("[mp] pointer drop: Wii Remote 1's pointer back at frame %u (read half %d, draw ready %d, camera %d)\n",
                 debug->frame, state->pointerReadHalf[0],
                 StarPointerFunction::getStarPointerDirector()->mControllers[0].mInfo.mDrawReady,
                 MR::isExistSceneObj(SceneObj_CameraContext));
    }
    return MR::isConnectedWPad(channel);
}

kmCall(0x803856A0, directorPadConnected);  // StarPointerDirector::update's call to MR::isConnectedWPad
#endif
#else
#include "Game/Player/MarioActor.hpp"
#include "Game/Screen/StarPointerController.hpp"
#include "Game/Screen/StarPointerDirector.hpp"
#include "Game/Util/CameraUtil.hpp"
#include "Game/Util/ScreenUtil.hpp"
#include "Game/Util/StarPointerUtil.hpp"
#include <revolution/os.h>

// Before the update: where the player aimed at shows on screen, through
// their own half's camera.
void mpDebugPointerFrame(MpState* state) {
    MpDebug* debug = &state->debug;
    u32 t = debug->stageFrames;
    bool second = t < 1500;  // player 2 first
    MarioActor* aimed = second ? state->player2 : state->player1;
    TVec2f screen;

    debug->pointerAimSet = false;
    if (t == 1800) {
        mpDebugTestDone("pointer");
    }
    if (t < 1200 || t >= 1800 || state->player2Parked || !state->split.active) {
        return;
    }
    if (second) {
        mpUsePlayer2View();
    }
    MR::calcScreenPosition(&screen, aimed->_2A0);  // _2A0: the centre (MR::getPlayerCenterPos)
    if (second) {
        mpUsePlayer1View();
    }
    debug->pointerAim[0] = screen.x;
    debug->pointerAim[1] = screen.y;
    debug->pointerAimSet = true;
    if (t % 30 == 0) {
        const TVec2f* pointer = MR::getStarPointerScreenPosition(0);
        const TVec3f* world = MR::getStarPointerWorldPosUsingDepth(0);
        OSReport("[mp] pointer t=%u on player %d: half %d, at (%d %d) of %d, world (%d %d %d), %d from the player\n", t,
                 second ? 2 : 1, state->split.pointerHalf, (int)pointer->x, (int)pointer->y, MR::getScreenWidth(),
                 (int)world->x, (int)world->y, (int)world->z, (int)world->distance(aimed->_2A0));
    }
}

// After the Wii Remotes are read and the pointers updated from them
// (debug.cpp's debugInput): Wii Remote 1's pointer is there this frame (the
// depth under it is read when the frame is drawn, and turned into a world
// position by the pointer's next update).
void mpDebugPointerInput() {
    MpDebug* debug = &mpState()->debug;
    StarPointerController* controller;

    if (mpState()->player2 == nullptr || !debug->pointerAimSet) {
        return;
    }
    controller = &StarPointerFunction::getStarPointerDirector()->mControllers[0];
    controller->mInfo.mPos.x = debug->pointerAim[0];
    controller->mInfo.mPos.y = debug->pointerAim[1];
    controller->mInfo.mInScreen = true;
}

void mpDebugPointerSceneEnd() {
}
#endif
#endif
