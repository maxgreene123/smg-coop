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
#include "Game/Screen/StarPointerController.hpp"
#include "Game/Screen/StarPointerDirector.hpp"
#include "Game/Util/GamePadUtil.hpp"
#include "Game/Util/ScreenUtil.hpp"
#include "Game/Util/StarPointerUtil.hpp"
#include "Game/Scene/SceneObjHolder.hpp"
#include "Game/Util/SequenceUtil.hpp"
#include <revolution/os.h>
#define POINTER_HOLD
#define STRINGIFY(x) #x
#define TO_STRING(x) STRINGIFY(x)
#endif

#ifndef MP_DEBUG_POINTER_BACK
#define MP_DEBUG_POINTER_BACK 10
#endif

void mpDebugPointerFrame(MpState* state) {
#ifdef MP_DEBUG_POINTER_WATCH
    watchPointers(state);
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
void mpDebugPointerInput() {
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
#else
void mpDebugPointerInput() {
}
#endif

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
