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
void mpDebugPointerFrame(MpState* state) {
#ifdef MP_DEBUG_POINTER_WATCH
    watchPointers(state);
#endif
}

void mpDebugPointerInput() {
}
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
#endif
#endif
