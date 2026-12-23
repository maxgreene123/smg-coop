/* MP_DEBUG_PODS (debug builds): a player uses a sling pod (slingpods.cpp).
 * CocoonExGalaxy (Sling Pod Galaxy). t = frames since player 2 appeared.
 *   t=1150       the sling pod (SpaceCocoon) nearest the spot
 *                MP_DEBUG_PODS_X/Y/Z (default: nearest player 1) is the pod
 *   t=1200-1299  the player (player 2; player 1 with MP_DEBUG_PODS_WHO=1,
 *                for comparison) is held 80 above it until it holds them
 *   t=1320       that player's pointer is on the pod, where it shows in
 *                their half through their camera; A pressed at t=1340 and
 *                held
 *   t=1360-1420  the pointer moves away from the pod (150 screen units to
 *                the left and 60 down): the pod is dragged back
 *   t=1460       A let go: the pod shoots the player off
 *   t=1700       "test done: pods"
 * Logs every 20 frames from t=1180: both players (position, bound), the
 * pod (nerve, where it is, how far from its rest place, the Wii Remote it
 * listens to, its rider: 0 none, 1 player 1, 2 player 2, 3 another, a
 * Toad), the pointer. A pass: the pod goes BindWait, BindAim (dragged:
 * "from rest" grows), BindAttack; the player flies off and is free again;
 * the other player never moves and is never bound.
 * A pod with a Toad on it (StarDustGalaxy: MP_DEBUG_PODS_X=-61111.0f
 * _Y=-28932.0f _Z=-23474.0f, with _WHO=1): the player is put above it as
 * above (the Toad keeps it: no bind), lands below it, and the pointer and
 * A launch the Toad: nerves KinopioWait (0x806a1a58), WaitKinopioAimDemo
 * (0x806a1a5c, its cutscene parks player 2), KinopioAim (0x806a1a60),
 * KinopioAttack (0x806a1a64), FreeInvalid (0x806a1a50). The script goes on
 * while player 2 is parked.
 *   MP_DEBUG_PODS_STAND_X/Y/Z: both players stand on the ground there from
 *                t=1200 (put there twice, the player 100 nearer the pod
 *                than the other one) instead of hanging above the pod
 */
#include "kamek.h"
#include "mp.hpp"

#ifdef MP_DEBUG
#ifndef MP_DEBUG_PODS
void mpDebugPodsFrame(MpState*) {
}

void mpDebugPodsInput() {
}
#else
#include "Game/LiveActor/AllLiveActorGroup.hpp"
#include "Game/LiveActor/LiveActorGroup.hpp"
#include "Game/LiveActor/Spine.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Ride/SpaceCocoon.hpp"
#include "Game/Screen/StarPointerController.hpp"
#include "Game/Screen/StarPointerDirector.hpp"
#include "Game/Util/CameraUtil.hpp"
#include "Game/Util/LiveActorUtil.hpp"
#include "Game/Util/MathUtil.hpp"
#include "Game/Util/ScreenUtil.hpp"
#include "Game/Util/StarPointerUtil.hpp"
#include <revolution/os.h>

#ifndef MP_DEBUG_PODS_WHO
#define MP_DEBUG_PODS_WHO 2
#endif
#define SPACE_COCOON_VTABLE 0x805BBAD4
#define KPAD_A 0x0800

void mpDebugPodsFrame(MpState* state) {
    MpDebug* debug = &state->debug;
    u32 t = debug->stageFrames;
    MarioActor* p1 = state->player1;
    MarioActor* p2 = state->player2;
    MarioActor* who = MP_DEBUG_PODS_WHO == 1 ? p1 : p2;
    SpaceCocoon* pod = static_cast< SpaceCocoon* >(debug->bindTarget);
    TVec2f screen;

    debug->pointerAimSet = false;
    if (p1 == nullptr || p2 == nullptr) {
        return;
    }
    if (t < 1150) {
        debug->bindTarget = nullptr;
        return;
    }
    if (t == 1150) {
        AllLiveActorGroup* group = MR::getAllLiveActorGroup();
#ifdef MP_DEBUG_PODS_X
        TVec3f spot(MP_DEBUG_PODS_X, MP_DEBUG_PODS_Y, MP_DEBUG_PODS_Z);
#else
        TVec3f spot = p1->mPosition;
#endif
        f32 best = 0.0f;

        pod = nullptr;
        for (s32 i = 0; i < group->getObjNum(); i++) {
            LiveActor* actor = group->getActor(i);
            f32 distance = actor->mPosition.squared(spot);
            if (*reinterpret_cast< u32* >(actor) == SPACE_COCOON_VTABLE && !MR::isDead(actor) && (pod == nullptr || distance < best)) {
                pod = static_cast< SpaceCocoon* >(actor);
                best = distance;
            }
        }
        debug->bindTarget = pod;
        if (pod == nullptr) {
            OSReport("[mp] pods t=1150: no sling pod\n");
        } else {
            OSReport("[mp] pods t=1150: sling pod at (%d %d %d)\n", (int)pod->mPosition.x, (int)pod->mPosition.y, (int)pod->mPosition.z);
        }
    }
    if (t == (pod != nullptr ? 1700 : 1200)) {
        mpDebugTestDone("pods");
    }
    if (pod == nullptr) {
        return;
    }
#ifdef MP_DEBUG_PODS_STAND_X
    if (t == 1200 || t == 1210) {
        TVec3f stand(MP_DEBUG_PODS_STAND_X, MP_DEBUG_PODS_STAND_Y, MP_DEBUG_PODS_STAND_Z);
        TVec3f way = pod->mPosition;

        way -= stand;
        MR::normalize(&way);
        mpWarpPlayer(who == p1 ? p2 : p1, stand);
        stand += way * 100.0f;
        mpWarpPlayer(who, stand);
        state->landingFrames = 0;
    }
#else
    if (state->player2Parked && MP_DEBUG_PODS_WHO == 2) {
        return;
    }
    if (t >= 1200 && t < 1300 && !who->_934) {
        TVec3f pos = pod->mNeutralPos;
        pos -= pod->mGravity * 80.0f;
        mpWarpPlayer(who, pos);
        state->landingFrames = 0;
    }
#endif
    // Where the pod shows in the player's half, and the drag from there.
    if (t >= 1320 && t < 1520) {
        f32 drag = t < 1360 ? 0.0f : (t >= 1420 ? 1.0f : (t - 1360) / 60.0f);

        bool view2 = MP_DEBUG_PODS_WHO == 2 && state->split.active && state->split.p2CameraValid;

        if (view2) {
            mpUsePlayer2View();
        }
        MR::calcScreenPosition(&screen, t < 1360 ? pod->mPosition : pod->mNeutralPos);
        if (view2) {
            mpUsePlayer1View();
        }
        debug->pointerAim[0] = screen.x - 150.0f * drag;
        debug->pointerAim[1] = screen.y + 60.0f * drag;
        debug->pointerAimSet = true;
    }
    if (t >= 1180 && t % 20 == 0) {
        OSReport("[mp] pods t=%u: p1 (%d %d %d) bound %d | p2 (%d %d %d) bound %d parked %d | pod nrv %p at (%d %d %d), %d from rest, remote %ld | pointer (%d %d) set %d | camera 1 at (%d %d %d) | rider %d\n",
                 t, (int)p1->mPosition.x, (int)p1->mPosition.y, (int)p1->mPosition.z, p1->_934, (int)p2->mPosition.x,
                 (int)p2->mPosition.y, (int)p2->mPosition.z, p2->_934, state->player2Parked, pod->mSpine->getCurrentNerve(),
                 (int)pod->mPosition.x, (int)pod->mPosition.y, (int)pod->mPosition.z,
                 (int)pod->mPosition.distance(pod->mNeutralPos), pod->mPadChannel, (int)debug->pointerAim[0],
                 (int)debug->pointerAim[1], debug->pointerAimSet, (int)MR::getCamPos().x, (int)MR::getCamPos().y,
                 (int)MR::getCamPos().z,
                 pod->mRider == nullptr ? 0 : (pod->mRider == p1 ? 1 : (pod->mRider == p2 ? 2 : 3)));
    }
}

// After the Wii Remotes are read: the player's pointer at the aim (the
// other one off screen), A from t=1340 to t=1459.
void mpDebugPodsInput() {
    MpState* state = mpState();
    MpDebug* debug = &state->debug;
    u32 t = debug->stageFrames;
    s32 channel = MP_DEBUG_PODS_WHO - 1;
    StarPointerDirector* director = StarPointerFunction::getStarPointerDirector();
    u32* buttons = mpPadButtons(channel);  // [1] held, [2] just pressed

    if (state->player2 == nullptr || buttons == nullptr) {
        return;
    }
    if (!debug->pointerAimSet) {
        return;
    }
    for (s32 i = 0; i < 2; i++) {
        StarPointerController* c = &director->mControllers[i];
        if (i == channel) {
            c->mInfo.mPos.x = debug->pointerAim[0];
            c->mInfo.mPos.y = debug->pointerAim[1];
            c->mInfo.mInScreen = true;
        } else {
            c->mInfo.mPos.x = 4.0f;
            c->mInfo.mPos.y = 4.0f;
            c->mInfo.mInScreen = false;
        }
    }
    if (t >= 1340 && t < 1460) {
        buttons[1] |= KPAD_A;
        if (t == 1340) {
            buttons[2] |= KPAD_A;
        }
    }
}
#endif
#endif
