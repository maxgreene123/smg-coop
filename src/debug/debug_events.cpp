/* MP_DEBUG_EVENTS=N (debug builds): event cameras that one player starts and
 * that end from elsewhere (camera.cpp), judged by the lines every debug
 * build logs: "event cameras: p1 A p2 B, films its player: p1 C p2 D" on
 * each change. t = frames since player 2 appeared.
 *
 *   1  both players on warp pads at once (HeavensDoorGalaxy scenario 2):
 *      player 1 is put on the first pad at t=1000, player 2 _LATE frames
 *      later (default 20) on the same one, with _OTHER on its partner.
 *        [mp] events: both warped: p1 A from the exit, p2 B, event cameras p1 0 p2 0
 *      Pass: A and B below 1000 (the pad throws them out), no event camera
 *      left.
 *   2  a hidden warp pad shows itself for player 2 (AstroGalaxy): they are
 *      put on its partner at t=1000, player 1 is elsewhere. Pass: "a warp
 *      pad has shown itself: nobody warps, its camera ends", and at the end
 *        [mp] events: the pad is out: event cameras p1 0 p2 0
 *   3  player 1 dies on a dandelion puff (CosmosGardenGalaxy scenario 2,
 *      the Fluff nearest _X/_Y/_Z): held at it from t=1000, a spin every
 *      40 frames (it rises, and takes who touches it in the air), killed
 *      120 frames after it took them.
 *        [mp] events: player 1 is back from the puff: their camera films them C, event cameras p1 0 p2 0
 *      Pass: C 1.
 *   4  player 2 joins for the first time under other gravity (with -D
 *      MP_DEBUG_PAD2_FROM=900): at t=600 player 1 is put at the nearest
 *      object where gravity points the other way than where they start.
 *        [mp] events: player 1 to (x y z), G of 1000 along the start's gravity
 *      Pass: G below -700, "player 2's camera starts over: data 1, N of
 *      1000 along player 1's gravity" with N above 700, and
 *        [mp] events: player 2 joined D from player 1, their camera C from them, its up at least U of 1000 along theirs
 *      with U above 0 (never upside down).
 */
#include "kamek.h"
#include "mp.hpp"

#ifdef MP_DEBUG
#ifndef MP_DEBUG_EVENTS
void mpDebugEventsFrame(MpState*) {
}

void mpDebugEventsInput() {
}
#else
#include "Game/Camera/CameraDirector.hpp"
#include "Game/LiveActor/AllLiveActorGroup.hpp"
#include "Game/LiveActor/HitSensor.hpp"
#include "Game/MapObj/WarpPod.hpp"
#include "Game/Player/Mario.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/System/WPad.hpp"
#include "Game/System/WPadHVSwing.hpp"
#include "Game/System/WPadHolder.hpp"
#include "Game/Util/DemoUtil.hpp"
#include "Game/Util/GravityUtil.hpp"
#include "Game/Util/LiveActorUtil.hpp"
#include "Game/Util/MathUtil.hpp"
#include "Game/Util/ObjUtil.hpp"
#include <revolution/os.h>

#ifndef MP_DEBUG_EVENTS_LATE
#define MP_DEBUG_EVENTS_LATE 20
#endif
#ifndef MP_DEBUG_EVENTS_X
#define MP_DEBUG_EVENTS_X 0.0f
#define MP_DEBUG_EVENTS_Y 0.0f
#define MP_DEBUG_EVENTS_Z 0.0f
#endif
#define START 1000
#define VTABLE_WARP_POD 0x8059173C
#define VTABLE_FLUFF 0x805BA978

static void put(MarioActor* who, const TVec3f& spot) {
    mpWarpPlayer(who, spot);
    who->mVelocity.zero();
    mpState()->landingFrames = 0;
}

static TVec3f above(const LiveActor* actor, f32 height) {
    TVec3f gravity;

    MR::calcGravityVectorOrZero(actor, actor->mPosition, &gravity, nullptr, 0);
    return actor->mPosition - gravity * height;
}

#if MP_DEBUG_EVENTS == 1 || MP_DEBUG_EVENTS == 2
// The first pad (hidden: the first that is out while its partner is not).
static WarpPod* findPod(bool hidden) {
    AllLiveActorGroup* group = MR::getAllLiveActorGroup();

    for (s32 i = 0; i < group->getObjNum(); i++) {
        WarpPod* pod = static_cast< WarpPod* >(group->getActor(i));

        if (*reinterpret_cast< u32* >(pod) == VTABLE_WARP_POD && pod->mPairPod != nullptr && !pod->mIsInactive &&
            pod->mPairPod->mIsInactive == hidden) {
            return pod;
        }
    }
    return nullptr;
}
#endif

void mpDebugEventsFrame(MpState* state) {
    MpDebug* debug = &state->debug;
    u32 t = debug->stageFrames;
    MarioActor* player1 = state->player1;
    MarioActor* player2 = state->player2;

    if (player1 == nullptr || player2 == nullptr) {
        return;
    }
#if MP_DEBUG_EVENTS == 1
    WarpPod* pod = static_cast< WarpPod* >(debug->mapobjTarget);
#ifdef MP_DEBUG_EVENTS_OTHER
    bool other = true;
#else
    bool other = false;
#endif

    if (t == START) {
        pod = findPod(false);
        debug->mapobjTarget = pod;
        OSReport("[mp] events: pad %p at (%d %d %d)\n", pod, (int)pod->mPosition.x, (int)pod->mPosition.y, (int)pod->mPosition.z);
        put(player1, above(pod, 60.0f));
    }
    if (t == START + MP_DEBUG_EVENTS_LATE) {
        put(player2, above(other ? pod->mPairPod : pod, 60.0f));
    }
    if (t >= START && t <= START + 500 && t % 20 == 0) {
        OSReport("[mp] events t=%u: p1 %d from the pad, %d from its partner, p2 %d, %d\n", t, (int)player1->mPosition.distance(pod->mPosition),
                 (int)player1->mPosition.distance(pod->mPairPod->mPosition), (int)player2->mPosition.distance(pod->mPosition),
                 (int)player2->mPosition.distance(pod->mPairPod->mPosition));
    }
    if (t == START + 500) {
        OSReport("[mp] events: both warped: p1 %d from the exit, p2 %d, event cameras p1 %d p2 %d\n",
                 (int)player1->mPosition.distance(pod->mPairPod->mPosition),
                 (int)player2->mPosition.distance(other ? pod->mPosition : pod->mPairPod->mPosition), debug->eventCameras & 1,
                 debug->eventCameras >> 1 & 1);
        mpDebugTestDone("events 1");
    }
#elif MP_DEBUG_EVENTS == 2
    if (t == START) {
        WarpPod* pod = findPod(true);
        OSReport("[mp] events: pad %p\n", pod);
        if (pod == nullptr) {
            mpDebugTestDone("events 2");
            debug->mapobjFrame = 1;
            return;
        }
        OSReport("[mp] events: player 2 onto the pad at (%d %d %d), player 1 %d away\n", (int)pod->mPosition.x, (int)pod->mPosition.y,
                 (int)pod->mPosition.z, (int)player1->mPosition.distance(pod->mPosition));
        put(player2, above(pod, 60.0f));
    }
    if (t == START + 600 && debug->mapobjFrame == 0) {
        OSReport("[mp] events: the pad is out: event cameras p1 %d p2 %d\n", debug->eventCameras & 1, debug->eventCameras >> 1 & 1);
        mpDebugTestDone("events 2");
    }
#elif MP_DEBUG_EVENTS == 3
    // (mapobjFrame: when the puff took player 1; mapobjCount[0]: killed.)
    if (t < START || t > START + 1000) {
        return;
    }
    if (t == START) {
        AllLiveActorGroup* group = MR::getAllLiveActorGroup();
        TVec3f spot(MP_DEBUG_EVENTS_X, MP_DEBUG_EVENTS_Y, MP_DEBUG_EVENTS_Z);
        LiveActor* best = nullptr;

        for (s32 i = 0; i < group->getObjNum(); i++) {
            LiveActor* actor = group->getActor(i);

            if (*reinterpret_cast< u32* >(actor) == VTABLE_FLUFF &&
                (best == nullptr || actor->mPosition.squared(spot) < best->mPosition.squared(spot))) {
                best = actor;
            }
        }
        debug->mapobjTarget = best;
        debug->mapobjFrame = 0;
        OSReport("[mp] events: puff %p\n", best);
    }
    if (debug->mapobjFrame == 0) {
        if (player1->_934) {
            debug->mapobjFrame = t;
            OSReport("[mp] events t=%u: the puff has player 1\n", t);
        } else {
            put(player1, debug->mapobjTarget->mPosition);
        }
        return;
    }
    if (t == debug->mapobjFrame + 120) {
        OSReport("[mp] events t=%u: player 1 is killed, bound %d\n", t, player1->_934);
        player1->forceKill(0);
    }
    if (t == debug->mapobjFrame + 400) {
        OSReport("[mp] events: player 1 is back from the puff: their camera films them %d, event cameras p1 %d p2 %d, bound %d, %d from player 2\n",
                 debug->eventCameras >> 2 & 1, debug->eventCameras & 1, debug->eventCameras >> 1 & 1, player1->_934,
                 (int)player1->mPosition.distance(player2->mPosition));
        mpDebugTestDone("events 3");
    }
#elif MP_DEBUG_EVENTS == 4
    if (t == 600) {
        AllLiveActorGroup* group = MR::getAllLiveActorGroup();
        const TVec3f& gravity = player1->getAirGravityVec();
        const LiveActor* best = nullptr;
        TVec3f there;

        for (s32 i = 0; i < group->getObjNum(); i++) {
            const LiveActor* actor = group->getActor(i);

            MR::calcGravityVectorOrZero(player1, actor->mPosition, &there, nullptr, 0);
            if (there.dot(gravity) < -0.7f &&
                (best == nullptr || actor->mPosition.squared(player1->mPosition) < best->mPosition.squared(player1->mPosition))) {
                best = actor;
            }
        }
        if (best == nullptr) {
            OSReport("[mp] events: no object under other gravity\n");
            return;
        }
        MR::calcGravityVectorOrZero(player1, best->mPosition, &there, nullptr, 0);
        OSReport("[mp] events: player 1 to (%d %d %d), %d of 1000 along the start's gravity, player 2 parked %d\n", (int)best->mPosition.x,
                 (int)best->mPosition.y, (int)best->mPosition.z, (int)(there.dot(gravity) * 1000.0f), state->player2Parked);
        put(player1, best->mPosition - there * 200.0f);
    }
    // (mapobjFrame: when player 2 joined; mapobjValue[0]: the least of their
    // camera's up along their own since, from the second frame on.)
    if (!state->player2Parked && t < 1200) {
        TVec3f gravity;
        f32 up;

        if (debug->mapobjFrame == 0) {
            debug->mapobjFrame = t;
            debug->mapobjValue[0] = 1.0f;
        }
        MR::calcGravityVectorOrZero(player2, player2->mPosition, &gravity, nullptr, 0);
        up = -(gravity.x * state->split.p2Up[0] + gravity.y * state->split.p2Up[1] + gravity.z * state->split.p2Up[2]);
        if (t <= debug->mapobjFrame + 5) {
            OSReport("[mp] events t=%u: player 2's camera's up is %d of 1000 along theirs, player 1's gravity %d along theirs\n", t, (int)(up * 1000.0f),
                     (int)(gravity.dot(player1->getAirGravityVec()) * 1000.0f));
        }
        if (t > debug->mapobjFrame + 1 && up < debug->mapobjValue[0]) {
            debug->mapobjValue[0] = up;
        }
    }
    if (t == 1200) {
        TVec3f eye(state->split.p2Eye[0], state->split.p2Eye[1], state->split.p2Eye[2]);
        OSReport("[mp] events: player 2 joined %d from player 1, their camera %d from them, its up at least %d of 1000 along theirs, parked %d\n",
                 (int)player2->mPosition.distance(player1->mPosition), (int)eye.distance(player2->mPosition),
                 (int)(debug->mapobjValue[0] * 1000.0f), state->player2Parked);
        mpDebugTestDone("events 4");
    }
#endif
}

void mpDebugEventsInput() {
#if MP_DEBUG_EVENTS == 3
    MpState* state = mpState();
    u32 t = state->debug.stageFrames;
    WPad* pad = MR::getWPad(0);

    if (state->player2 != nullptr && pad != nullptr && t > START && state->debug.mapobjFrame == 0 && t % 40 < 3) {
        pad->mCorePadSwing->mIsSwing = true;
        pad->mCorePadSwing->mIsTriggerSwing = t % 40 == 0;
    }
#endif
}
#endif
#endif
