/* MP_DEBUG_AIMING=VTABLE (debug builds): which player an enemy goes for
 * (aiming.cpp). t = frames since player 2 appeared.
 *   t=1150  the live actor with that vtable nearest player 1 is the target
 *           (none alive yet, as with Bullet Bills and Torpedo Teds between
 *           shots: looked for again every frame until t=1199)
 *   t=1200  phase 1: player 2 is put beside it (MP_DEBUG_AIMING_NEAR units,
 *           default 450, on its side away from player 1); player 1 stays where he stands
 *           (or, with MP_DEBUG_AIMING_FAR=d, is put d units away on the
 *           other side): it should turn to, chase or shoot player 2
 *   t=1800  phase 2: the other way round: player 2 goes where player 1
 *           stands (or d units away), player 1 beside it: it should go for
 *           player 1 again
 * Phase 1 puts player 2 back at t=1500, phase 2 player 1 at t=2100.
 * Every 20 frames (t=1160-2400): its nerve, distances to both players, how
 * much its front faces each (100 = straight at), how many of its logic runs
 * aimed at player 1 / player 2 since the last line, player reads answered
 * with player 2 (all actors), both players' life.
 * MP_DEBUG_AIMING_OFF leaves aiming.cpp's choke point out (A/B tests).
 * MP_DEBUG_AIMING_AHEAD: the near player is put in front of the target (its
 * front vector) instead of on its side away from the other player (enemies
 * that see the player in a fan in front of them: Goombas, Koopas).
 * MP_DEBUG_AIMING_SCENE_X/_Y/_Z: the target is the actor with the vtable
 * nearest that spot instead of player 1 (enemies far from the start).
 * MP_DEBUG_AIMING_FRONT=d (Bullet Bills, Torpedo Teds: HomingKiller): no
 * phases at fixed times; the target is looked for until t=2399 (a shot is
 * dead between shots), and each time a shot comes out of its launcher
 * (nerve Appear) the near player is put NEAR units in front of it (player 2
 * before t=MP_DEBUG_AIMING_SWAP, default 1800, player 1 after; launchers
 * are turned on at t=1140, as their switch would) and the other d units
 * behind it: it should
 * chase (ChaseStart 0x8069f5ec, Chase 0x8069f5f0) and close in on the near
 * one. Logs every 10 frames while a shot is out.
 */
#include "kamek.h"
#include "mp.hpp"

#ifdef MP_DEBUG
void mpDebugAiming(MpState* state);  // called by debug.cpp's mpDebugFrame

#ifndef MP_DEBUG_AIMING
void mpDebugAiming(MpState* state) {
}
#else
#include "Game/LiveActor/AllLiveActorGroup.hpp"
#include "Game/LiveActor/LiveActor.hpp"
#include "Game/LiveActor/Spine.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Player/MarioHolder.hpp"
#include "Game/Util/ActorMovementUtil.hpp"
#include "Game/Util/LiveActorUtil.hpp"
#include <revolution/os.h>

#ifndef MP_DEBUG_AIMING_NEAR
#define MP_DEBUG_AIMING_NEAR 450.0f
#endif
#define KILLER_NRV_APPEAR reinterpret_cast< const void* >(0x8069F5E0)  // NrvHomingKiller::HomingKillerNrvAppear::sInstance
#define KILLER_LAUNCHER_VTABLE 0x80568AE8                               // __vt__20HomingKillerLauncher
#ifndef MP_DEBUG_AIMING_SWAP
#define MP_DEBUG_AIMING_SWAP 1800  // MP_DEBUG_AIMING_FRONT: player 2 is the near one before this t, player 1 after
#endif

// The live actor with the test's vtable nearest player 1.
static LiveActor* findTarget(const MarioActor* player1) {
    AllLiveActorGroup* group = MR::getAllLiveActorGroup();
    LiveActor* best = nullptr;
    f32 bestDistance = 0.0f;

#ifdef MP_DEBUG_AIMING_SCENE_X
    TVec3f from(MP_DEBUG_AIMING_SCENE_X, MP_DEBUG_AIMING_SCENE_Y, MP_DEBUG_AIMING_SCENE_Z);
#else
    const TVec3f& from = player1->mPosition;
#endif

    for (s32 i = 0; i < group->getObjNum(); i++) {
        LiveActor* actor = group->getActor(i);
        f32 distance = actor->mPosition.squared(from);
        if (*reinterpret_cast< u32* >(actor) == MP_DEBUG_AIMING && !MR::isDead(actor) &&
            (best == nullptr || distance < bestDistance)) {
            best = actor;
            bestDistance = distance;
        }
    }
    return best;
}

// A spot `distance` from the target, a little above it, on the side away
// from `other` (the other player), so that turning to one player turns away
// from the other.
static void putBeside(MarioActor* player, const LiveActor* target, const MarioActor* other, f32 distance) {
    TVec3f up(-target->mGravity.x, -target->mGravity.y, -target->mGravity.z);
    TVec3f side = target->mPosition - other->mPosition;
    TVec3f pos = target->mPosition;

#ifdef MP_DEBUG_AIMING_AHEAD
    // In front of it instead (enemies that look for the player in a fan in
    // front of them: Goombas): its front, the other player's side for the
    // far spot.
    if (distance > 0.0f) {
        MR::calcFrontVec(&side, target);
    }
#endif
    side -= up * side.dot(up);  // across "up"
    if (side.squared() < 0.01f) {
        side.set(up.y, -up.x, 0.0f);
        if (side.squared() < 0.01f) {
            side.set(0.0f, up.z, -up.y);
        }
    }
    side.setLength(distance);
    pos += side;
    pos += up * 150.0f;
    mpWarpPlayer(player, pos);
}

// How much the target's front faces a player (100 = straight at).
static s32 facing(const LiveActor* target, const MarioActor* player) {
    TVec3f front;
    TVec3f toPlayer = player->mPosition - target->mPosition;

    MR::calcFrontVec(&front, target);
    if (toPlayer.squared() < 1.0f) {
        return 0;
    }
    toPlayer.setLength(1.0f);
    return (s32)(front.dot(toPlayer) * 100.0f);
}

void mpDebugAiming(MpState* state) {
    MpDebug* debug = &state->debug;
    u32 t = debug->stageFrames;
    MarioActor* p1 = MR::getMarioHolder()->getMarioActor();
    MarioActor* p2 = state->player2;
    LiveActor* target;

#ifdef MP_DEBUG_AIMING_FRONT
    if (t == 1140) {
        // Launchers wait for their switch (or never fire in a debug run):
        // turned on, as their switch would.
        AllLiveActorGroup* group = MR::getAllLiveActorGroup();
        s32 started = 0;
        for (s32 i = 0; i < group->getObjNum(); i++) {
            LiveActor* actor = group->getActor(i);
            if (*reinterpret_cast< u32* >(actor) == KILLER_LAUNCHER_VTABLE && MR::isDead(actor)) {
                actor->appear();
                started++;
            }
        }
        OSReport("[mp] aim t=%u: %ld launchers started\n", t, started);
    }
#endif
    if (t < 1150) {
        debug->aimTarget = nullptr;  // a new stage: the last one's target is gone
        return;
    }
#ifdef MP_DEBUG_AIMING_FRONT
    if (t >= 1150 && t < 2400 && debug->aimTarget == nullptr) {  // shots come and go: until one is out
        debug->aimTarget = findTarget(p1);
        if (debug->aimTarget == nullptr && t != 1150) {
            return;
        }
#else
    if (t >= 1150 && t < 1200 && debug->aimTarget == nullptr) {
        debug->aimTarget = findTarget(p1);
        if (debug->aimTarget == nullptr && t != 1150 && t != 1199) {
            return;
        }
#endif
        {
            AllLiveActorGroup* group = MR::getAllLiveActorGroup();
            s32 all = 0;
            for (s32 i = 0; i < group->getObjNum(); i++) {
                if (*reinterpret_cast< u32* >(group->getActor(i)) == MP_DEBUG_AIMING) {
                    all++;
                }
            }
            OSReport("[mp] aim t=%u: target %p (vtable %08x; %ld such actors, dead ones included)\n", t, debug->aimTarget,
                     MP_DEBUG_AIMING, all);
        }
    }
    // Over after the last log line (t=2400); at once with no enemy to test.
#ifdef MP_DEBUG_AIMING_FRONT
    if (t == 2401) {
#else
    if (t == (debug->aimTarget != nullptr ? 2401 : 1200)) {
#endif
        mpDebugTestDone("aiming");
    }
    target = debug->aimTarget;
    if (target == nullptr || state->player2Parked) {
        return;
    }
#ifdef MP_DEBUG_AIMING_FRONT
    {
        // Each shot, as it comes out of its launcher (nerve Appear): the
        // near player in front of it (player 2 before t=SWAP, then player
        // 1), the other far behind it.
        const void* nerve = target->mSpine != nullptr ? target->mSpine->mCurrNerve : nullptr;
        if (!MR::isDead(target) && nerve == KILLER_NRV_APPEAR && debug->aimLastNerve != KILLER_NRV_APPEAR) {
            MarioActor* nearPlayer = t < MP_DEBUG_AIMING_SWAP ? p2 : p1;
            MarioActor* farPlayer = t < MP_DEBUG_AIMING_SWAP ? p1 : p2;
            TVec3f front;
            TVec3f pos;

            MR::calcFrontVec(&front, target);
            pos = target->mPosition + front * MP_DEBUG_AIMING_NEAR;
            mpWarpPlayer(nearPlayer, pos);
            nearPlayer->getMario()->invalidateRelativePosition();
            pos = target->mPosition - front * MP_DEBUG_AIMING_FRONT;
            mpWarpPlayer(farPlayer, pos);
            farPlayer->getMario()->invalidateRelativePosition();
            OSReport("[mp] aim t=%u: a shot comes out at (%d %d %d): player %d %d in front, player %d %d behind\n", t,
                     (int)target->mPosition.x, (int)target->mPosition.y, (int)target->mPosition.z, t < MP_DEBUG_AIMING_SWAP ? 2 : 1,
                     (int)MP_DEBUG_AIMING_NEAR, t < MP_DEBUG_AIMING_SWAP ? 1 : 2, (int)MP_DEBUG_AIMING_FRONT);
        }
        debug->aimLastNerve = MR::isDead(target) ? nullptr : nerve;
    }
    if (t >= 1160 && t <= 2400 && t % 10 == 0 && !MR::isDead(target)) {
#else
    if (t == 1200 || t == 1500) {
#ifdef MP_DEBUG_AIMING_FAR
        putBeside(p1, target, p2, -MP_DEBUG_AIMING_FAR);
#endif
        putBeside(p2, target, p1, MP_DEBUG_AIMING_NEAR);
        OSReport("[mp] aim t=%u: phase 1, player 2 near, player 1 far\n", t);
    }
    if (t == 1800 || t == 2100) {
#ifdef MP_DEBUG_AIMING_FAR
        putBeside(p2, target, p1, -MP_DEBUG_AIMING_FAR);
#else
        if (t == 1800) {
            mpWarpPlayer(p2, p1->mPosition);  // where player 1 stood (safe ground)
        }
#endif
        putBeside(p1, target, p2, MP_DEBUG_AIMING_NEAR);
        OSReport("[mp] aim t=%u: phase 2, player 1 near, player 2 far\n", t);
    }
    if (t >= 1160 && t <= 2400 && t % 20 == 0) {
#endif
        OSReport("[mp] aim t=%u nrv %p dead %d (%d %d %d) d1 %d d2 %d face1 %d face2 %d aimed p1 %u p2 %u reads %u | "
                 "life p1 %u p2 %u\n",
                 t, target->mSpine != nullptr ? target->mSpine->mCurrNerve : nullptr, MR::isDead(target),
                 (int)target->mPosition.x, (int)target->mPosition.y, (int)target->mPosition.z,
                 (int)target->mPosition.distance(p1->mPosition), (int)target->mPosition.distance(p2->mPosition),
                 facing(target, p1), facing(target, p2), debug->aimChoices[0], debug->aimChoices[1], debug->aimReads,
                 p1->mHealth, p2->mHealth);
        debug->aimChoices[0] = 0;
        debug->aimChoices[1] = 0;
        debug->aimReads = 0;
    }
}
#endif
#endif
