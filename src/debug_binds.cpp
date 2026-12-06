/* MP_DEBUG_BINDS=VTABLE (debug builds): a player binds to an object
 * (binds.cpp): a pole, a vine, a swing, a launch star, a pipe...
 * t = frames since player 2 appeared.
 *   t=1150       the live actor with that vtable nearest the spot
 *                MP_DEBUG_BINDS_X/Y/Z (default: nearest player 1) is the
 *                target
 *   t=1200-1260  the player (player 2; player 1 with MP_DEBUG_BINDS_WHO=1,
 *                for comparison) is held at it, MP_DEBUG_BINDS_UP units
 *                above (default 0), until bound
 *                With MP_DEBUG_BINDS_WALK=d instead: put d units beside it
 *                (and UP above) at t=1200; from t=1215 to t=1440 the stick
 *                is held towards it (through that player's camera) and A
 *                is pressed every 45 frames, until bound (poles and vines
 *                only take a player in the air moving at them)
 *                With MP_DEBUG_BINDS_BESIDE=d: held d units beside it,
 *                t=1200-1299, and shaking as below (Bomb Boos: the spin
 *                catches one that is near; bosses.cpp)
 *                With MP_DEBUG_BINDS_POINT as well (and WHO=1): no shaking;
 *                from t=1210 Wii Remote 1's pointer is on the target and
 *                from t=1240 its A is held (pull stars: player 1 is
 *                pulled, player 2 goes along parked; player2.cpp)
 *   t=1205-1700  that player's Wii Remote is shaken every 40 frames (launch
 *                and sling stars fire on a shake); not with WALK
 *   t=1500       ... and its A is pressed (poles, swings, vines: jump off)
 * Every 20 frames (t=1160-2400): both players' position and bound flag,
 * whether an event camera runs on the game's camera, player 2 hidden and
 * parked, the target's nerve.
 * Pass (player 2): "p2 ... bound 1" soon after t=1205 while "p1" keeps its
 * position with "bound 0" and "cam 0"; player 2 moves with the object
 * (launch star: far away), then "bound 0"; never parked; no "sits out".
 */
#include "kamek.h"
#include "mp.hpp"

#ifdef MP_DEBUG
#ifndef MP_DEBUG_BINDS
void mpDebugBindsFrame(MpState* state) {
}

void mpDebugBindsInput() {
}
#else
#include "Game/LiveActor/AllLiveActorGroup.hpp"
#include "Game/LiveActor/LiveActor.hpp"
#include "Game/LiveActor/Spine.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/System/WPad.hpp"
#include "Game/System/WPadHolder.hpp"
#include "Game/System/WPadHVSwing.hpp"
#include "Game/System/WPadStick.hpp"
#include "Game/Util/CameraUtil.hpp"
#include "Game/Util/LiveActorUtil.hpp"
#ifdef MP_DEBUG_BINDS_POINT
#include "Game/Screen/StarPointerController.hpp"
#include "Game/Screen/StarPointerDirector.hpp"
#include "Game/Util/StarPointerUtil.hpp"
#endif
#include <revolution/os.h>

#ifndef MP_DEBUG_BINDS_WHO
#define MP_DEBUG_BINDS_WHO 2
#endif
#ifndef MP_DEBUG_BINDS_UP
#define MP_DEBUG_BINDS_UP 0.0f
#endif

// The live actor with the test's vtable nearest a spot.
static LiveActor* findTarget(const TVec3f& spot) {
    AllLiveActorGroup* group = MR::getAllLiveActorGroup();
    LiveActor* best = nullptr;
    f32 bestDistance = 0.0f;

    for (s32 i = 0; i < group->getObjNum(); i++) {
        LiveActor* actor = group->getActor(i);
        f32 distance = actor->mPosition.squared(spot);
        if (*reinterpret_cast< u32* >(actor) == MP_DEBUG_BINDS && !MR::isDead(actor) &&
            (best == nullptr || distance < bestDistance)) {
            best = actor;
            bestDistance = distance;
        }
    }
    return best;
}

void mpDebugBindsFrame(MpState* state) {
    MpDebug* debug = &state->debug;
    u32 t = debug->stageFrames;
    MarioActor* p1 = state->player1;
    MarioActor* p2 = state->player2;
    MarioActor* who = MP_DEBUG_BINDS_WHO == 1 ? p1 : p2;
    LiveActor* target;

    if (t < 1150) {
        debug->bindTarget = nullptr;  // a new stage: the last one's target is gone
        debug->bindLogs = 0;
        return;
    }
    if (t == 1150) {
#ifdef MP_DEBUG_BINDS_X
        TVec3f spot(MP_DEBUG_BINDS_X, MP_DEBUG_BINDS_Y, MP_DEBUG_BINDS_Z);
#else
        TVec3f spot = p1->mPosition;
#endif
        debug->bindTarget = findTarget(spot);
        target = debug->bindTarget;
        OSReport("[mp] bind: target %p (vtable %08x)", target, MP_DEBUG_BINDS);
        if (target != nullptr) {
            OSReport(" at (%d %d %d)", (int)target->mPosition.x, (int)target->mPosition.y, (int)target->mPosition.z);
        }
        OSReport("\n");
    }
    target = debug->bindTarget;
    if (target == nullptr || state->player2Parked) {
        return;
    }
#if defined(MP_DEBUG_BINDS_WALK) || defined(MP_DEBUG_BINDS_BESIDE)
#ifdef MP_DEBUG_BINDS_BESIDE
    if (t >= 1200 && t < 1300 && !who->_934) {
#else
    if (t == 1200) {
#endif
        TVec3f up(-target->mGravity.x, -target->mGravity.y, -target->mGravity.z);
        TVec3f side(up.y, -up.x, 0.0f);  // any direction across "up"
        TVec3f pos = target->mPosition;
        if (side.squared() < 0.01f) {
            side.set(0.0f, up.z, -up.y);
        }
#ifdef MP_DEBUG_BINDS_WALK
        side.setLength(MP_DEBUG_BINDS_WALK);
#else
        side.setLength(MP_DEBUG_BINDS_BESIDE);
#endif
        pos += side;
        pos += up * MP_DEBUG_BINDS_UP;
        mpWarpPlayer(who, pos);
#else
    if (t >= 1200 && t < 1260 && !who->_934) {
        TVec3f pos = target->mPosition;
        pos -= target->mGravity * MP_DEBUG_BINDS_UP;
        mpWarpPlayer(who, pos);
#endif
        if (t == 1200) {
            OSReport("[mp] bind t=%u: player %d put on the target\n", t, MP_DEBUG_BINDS_WHO);
        }
    }
    if (t >= 1160 && t <= 2400 && t % 20 == 0) {
        OSReport("[mp] bind t=%u p1 (%d %d %d) bound %d cam %d | p2 (%d %d %d) bound %d hidden %d parked %d | nrv %p, rush list %u %u, scopes %u, target (%d %d %d)\n", t,
                 (int)p1->mPosition.x, (int)p1->mPosition.y, (int)p1->mPosition.z, p1->_934, MR::isEventCameraActive(),
                 (int)p2->mPosition.x, (int)p2->mPosition.y, (int)p2->mPosition.z, p2->_934, p2->_482,
                 state->player2Parked, target->mSpine != nullptr ? target->mSpine->mCurrNerve : nullptr, p1->_930, p2->_930, debug->bindScopes,
                 (int)target->mPosition.x, (int)target->mPosition.y, (int)target->mPosition.z);
        debug->bindScopes = 0;
    }
}

// After the Wii Remotes are read (debug.cpp's debugInput).
void mpDebugBindsInput() {
    MpState* state = mpState();
    u32 t = state->debug.stageFrames;
    s32 channel = MP_DEBUG_BINDS_WHO == 1 ? 0 : 1;
    WPad* pad = MR::getWPad(channel);
    u32* buttons = mpPadButtons(channel);  // [1] held, [2] just pressed

    if (state->player2 == nullptr || state->debug.bindTarget == nullptr || pad == nullptr || buttons == nullptr) {
        return;
    }
#ifdef MP_DEBUG_BINDS_WALK
    {
        MarioActor* who = channel == 0 ? state->player1 : state->player2;
        const LiveActor* target = state->debug.bindTarget;
        const f32(*view)[4] = channel == 0 ? MR::getCameraViewMtx().mMtx : state->split.p2View;
        TVec3f to = target->mPosition - who->mPosition;
        // Through the camera: its right and forward (a view's rows 0 and -2).
        TVec3f stick(to.x * view[0][0] + to.y * view[0][1] + to.z * view[0][2],
                     -(to.x * view[2][0] + to.y * view[2][1] + to.z * view[2][2]), 0.0f);

        if (t >= 1215 && t < 1440 && !who->_934 && stick.squared() > 1.0f) {
            stick.setLength(1.0f);
            pad->mStick->mStick.x = stick.x;
            pad->mStick->mStick.y = stick.y;
            pad->mStick->mSpeed = 1.0f;
            if (t % 45 < 12) {
                buttons[1] |= KPAD_A;
                if (t % 45 == 0) {
                    buttons[2] |= KPAD_A;
                }
            }
        }
    }
#elif defined(MP_DEBUG_BINDS_POINT)
    // Wii Remote 1's pointer on the target (through the game's camera)
    // with A held: pull stars.
    if (t >= 1210 && t < 1500) {
        StarPointerController* controller = &StarPointerFunction::getStarPointerDirector()->mControllers[0];
        TVec2f screen;

        MR::calcScreenPosition(&screen, state->debug.bindTarget->mPosition);
        controller->mInfo.mPos.x = screen.x;
        controller->mInfo.mPos.y = screen.y;
        controller->mInfo.mInScreen = true;
        if (t >= 1240) {
            buttons[1] |= KPAD_A;
            if (t == 1240) {
                buttons[2] |= KPAD_A;
            }
        }
    }
#else
    if (t >= 1205 && t < 1700 && t % 40 < 3) {
        pad->mCorePadSwing->mIsSwing = true;
        pad->mCorePadSwing->mIsTriggerSwing = t % 40 == 0;
    }
#endif
    if (t >= 1500 && t < 1506) {
        buttons[1] |= KPAD_A;
        if (t == 1500) {
            buttons[2] |= KPAD_A;
        }
    }
}
#endif
#endif
