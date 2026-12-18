/* MP_DEBUG_ROWS_FORM=VTABLE (debug builds): a player in a form stands on an
 * object whose own logic asks the form of the player on it (powerups.cpp):
 * a Bee flower (BeeFlowerHover 0x8057B4CC) holds a Bee and gives way under
 * anyone else; a leaking pipe's ice (WaterLeakPipe 0x80591A7C) stays while
 * an Ice player stands on it. t = frames since player 2 appeared.
 *   t=1100  the taker (player 2; player 1 with MP_DEBUG_ROWS_FORM_WHO=1)
 *           gets the form MP_DEBUG_ROWS_FORM_ITEM (MarioAccess::
 *           changeItemStatus: 2 Bee, 4 Ice; 0: none) with its first-time
 *           explanation counted as seen; the other player keeps theirs
 *           (t=1120 with MP_DEBUG_ROWS_FORM_OTHER=N: the other gets form N)
 *   t=1150  the live actor with that vtable nearest MP_DEBUG_ROWS_FORM_X/Y/Z
 *           is the target
 *   t=1200  the taker is put MP_DEBUG_ROWS_FORM_UP (300) units above it
 *           (along its up) and falls onto it
 *   t=1500  the taker is put on it again (a second landing)
 *   (MP_DEBUG_ROWS_FORM_OFF_X/_Y/_Z: put that far from its centre instead)
 * "form" lines every 10 frames t=1150-1800: the target's nerve (a pipe:
 * its ice too, dead or not), the taker's height above the target and
 * ground flag, both players' forms. Over at t=1800: "test done: form".
 * Pass, Bee flower: a Bee player 2 lands and stays on it (height steady,
 * nerve SoftTouchWait, no HardTouch) while player 1 is no Bee; a player 2
 * who is no Bee (ITEM=0) goes through it (HardTouch). Pipe: an Ice player
 * 2 freezes the water and the ice stays while he stands on it.
 */
#include "kamek.h"
#include "mp.hpp"

#ifdef MP_DEBUG
#if !defined(MP_DEBUG_ROWS_FORM) && !defined(MP_DEBUG_ROWS_WATCH) && !defined(MP_DEBUG_ROWS_LIVES)
void mpDebugRowsFrame(MpState*) {
}
#else
#include "Game/LiveActor/AllLiveActorGroup.hpp"
#include "Game/LiveActor/LiveActor.hpp"
#include "Game/LiveActor/Spine.hpp"
#include "Game/Player/MarioAccess.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Util/ActorMovementUtil.hpp"
#include "Game/Util/EventUtil.hpp"
#include "Game/Util/LiveActorUtil.hpp"
#include "Game/Util/MathUtil.hpp"
#include <revolution/os.h>

#ifndef MP_DEBUG_ROWS_FORM_ITEM
#define MP_DEBUG_ROWS_FORM_ITEM 2
#endif
#ifndef MP_DEBUG_ROWS_FORM_UP
#define MP_DEBUG_ROWS_FORM_UP 300.0f
#endif
#ifndef MP_DEBUG_ROWS_FORM_WHO
#define MP_DEBUG_ROWS_FORM_WHO 2
#endif
#define LEAK_PIPE 0x80591A7C  // WaterLeakPipe (its ice: mIceStep at 0x8C)

static const Nerve* nerveOf(const LiveActor* actor) {
    return actor != nullptr && actor->mSpine != nullptr ? actor->mSpine->getCurrentNerve() : nullptr;
}

#ifdef MP_DEBUG_ROWS_WATCH
/* MP_DEBUG_ROWS_WATCH=VTABLE (goes with any test): every 60 frames
 * t=1100-2400, each live or dead actor with that vtable within
 * MP_DEBUG_ROWS_WATCH_NEAR (3000) of player 2: place, distance from each
 * player, dead, clipped, model hidden, nerve ("watch" lines).
 */
#ifndef MP_DEBUG_ROWS_WATCH_NEAR
#define MP_DEBUG_ROWS_WATCH_NEAR 3000.0f
#endif
static void rowsWatch(MpState* state) {
    u32 t = state->debug.stageFrames;
    AllLiveActorGroup* group;
    MarioActor* p1 = state->player1;
    MarioActor* p2 = state->player2;

    // (Before a stage exists there is no actor group to ask for.)
    if (p1 == nullptr || p2 == nullptr || t < 1100 || t > 2400 || t % 60 != 0) {
        return;
    }
    group = MR::getAllLiveActorGroup();
    for (s32 i = 0; i < group->getObjNum(); i++) {
        LiveActor* actor = group->getActor(i);
        f32 d2 = actor->mPosition.distance(p2->mPosition);
        if (*reinterpret_cast< u32* >(actor) != MP_DEBUG_ROWS_WATCH || d2 > MP_DEBUG_ROWS_WATCH_NEAR) {
            continue;
        }
        OSReport("[mp] watch t=%u %p (%d %d %d) p1 %d p2 %d | dead %d clipped %d hidden %d nrv %p\n", t, actor,
                 (int)actor->mPosition.x, (int)actor->mPosition.y, (int)actor->mPosition.z,
                 (int)actor->mPosition.distance(p1->mPosition), (int)d2, MR::isDead(actor), MR::isClipped(actor),
                 MR::isHiddenModel(actor), nerveOf(actor));
    }
}
#endif

#ifdef MP_DEBUG_ROWS_FORM
static void rowsForm(MpState* state) {
    MpDebug* debug = &state->debug;
    u32 t = debug->stageFrames;
    MarioActor* p1 = state->player1;
    MarioActor* p2 = state->player2;
    MarioActor* who = MP_DEBUG_ROWS_FORM_WHO == 1 ? p1 : p2;
    LiveActor* target = debug->enemyVictim;  // (the enemies test's field: one test per build)

    if (p1 == nullptr || p2 == nullptr) {
        return;
    }
    if (t == 1100) {
        MR::onGameEventFlagBeeMarioAtFirst();
        MR::onGameEventFlagIceMarioAtFirst();
        if (MP_DEBUG_ROWS_FORM_ITEM != 0) {
            if (who == p2) {
                mpActAsPlayer2(MarioAccess::changeItemStatus, MP_DEBUG_ROWS_FORM_ITEM);
            } else {
                MarioAccess::changeItemStatus(MP_DEBUG_ROWS_FORM_ITEM);
            }
        }
        OSReport("[mp] form t=%u: player %d gets form %d\n", t, MP_DEBUG_ROWS_FORM_WHO, MP_DEBUG_ROWS_FORM_ITEM);
    }
#ifdef MP_DEBUG_ROWS_FORM_OTHER
    // The other player in a form of their own (2 Bee, 4 Ice), far away.
    if (t == 1120) {
        if (who == p2) {
            MarioAccess::changeItemStatus(MP_DEBUG_ROWS_FORM_OTHER);
        } else {
            mpActAsPlayer2(MarioAccess::changeItemStatus, MP_DEBUG_ROWS_FORM_OTHER);
        }
        OSReport("[mp] form t=%u: the other player gets form %d\n", t, MP_DEBUG_ROWS_FORM_OTHER);
    }
#endif
    if (t == 1150) {
        AllLiveActorGroup* group = MR::getAllLiveActorGroup();
        TVec3f spot(MP_DEBUG_ROWS_FORM_X, MP_DEBUG_ROWS_FORM_Y, MP_DEBUG_ROWS_FORM_Z);
        f32 best = 0.0f;
        target = nullptr;
        for (s32 i = 0; i < group->getObjNum(); i++) {
            LiveActor* actor = group->getActor(i);
            f32 distance = actor->mPosition.squared(spot);
            if (*reinterpret_cast< u32* >(actor) == MP_DEBUG_ROWS_FORM && !MR::isDead(actor) &&
                (target == nullptr || distance < best)) {
                target = actor;
                best = distance;
            }
        }
        debug->enemyVictim = target;
        OSReport("[mp] form t=%u: target %p (vtable %08x)", t, target, MP_DEBUG_ROWS_FORM);
        if (target != nullptr) {
            OSReport(" at (%d %d %d), %d from player 1", (int)target->mPosition.x, (int)target->mPosition.y,
                     (int)target->mPosition.z, (int)target->mPosition.distance(p1->mPosition));
        }
        OSReport("\n");
    }
    if (t < 1150 || target == nullptr) {
        return;
    }
    TVec3f up;
    MR::calcUpVec(&up, target);
    if (t == 1200 || t == 1500) {
#ifdef MP_DEBUG_ROWS_FORM_OFF_X
        // (Beside it instead: MP_DEBUG_ROWS_FORM_OFF_X/_Y/_Z from its centre.)
        mpWarpPlayer(who, target->mPosition + TVec3f(MP_DEBUG_ROWS_FORM_OFF_X, MP_DEBUG_ROWS_FORM_OFF_Y, MP_DEBUG_ROWS_FORM_OFF_Z));
#else
        mpWarpPlayer(who, target->mPosition + up * MP_DEBUG_ROWS_FORM_UP);
#endif
        who->getMario()->invalidateRelativePosition();
        state->landingFrames = 0;  // flyin.cpp would put player 2 back beside player 1
        OSReport("[mp] form t=%u: player %d put %d above the target\n", t, MP_DEBUG_ROWS_FORM_WHO, (int)MP_DEBUG_ROWS_FORM_UP);
    }
    if (t <= 1800 && t % 10 == 0) {
        TVec3f to = who->mPosition - target->mPosition;
        const LiveActor* ice = *reinterpret_cast< u32* >(target) == LEAK_PIPE
                                   ? *reinterpret_cast< LiveActor* const* >(reinterpret_cast< const u8* >(target) + 0x8C)
                                   : nullptr;
        OSReport("[mp] form t=%u: target nrv %p step %ld | ice %p dead %d nrv %p | player %d h %d d %d ground %d mode %u life %u bee wall %u | p1 mode %u p2 mode %u\n",
                 t, nerveOf(target), target->mSpine != nullptr ? target->mSpine->mStep : -1, ice,
                 ice != nullptr ? MR::isDead(ice) : -1, nerveOf(ice), MP_DEBUG_ROWS_FORM_WHO, (int)to.dot(up),
                 (int)to.length(), who->getMovementStates()._1, who->mPlayerMode, who->mHealth, who->mBeeWallWalk, p1->mPlayerMode,
                 p2->mPlayerMode);
    }
    if (t == 1800) {
        mpDebugTestDone("form");
    }
}
#endif

#ifdef MP_DEBUG_ROWS_LIVES
#include "Game/System/GameDataFunction.hpp"
/* MP_DEBUG_ROWS_LIVES (goes with any test): a "lives" line on every frame
 * either player's respawn flag, life or lives change, with player 2's
 * nerve (reuses MpDebug::ridesWatch as the change key).
 */
static void rowsLives(MpState* state) {
    MpDebug* debug = &state->debug;
    MarioActor* p1 = state->player1;
    MarioActor* p2 = state->player2;
    u32 key;

    if (p1 == nullptr || p2 == nullptr) {
        return;
    }
    key = (u32)state->respawnPending[0] | (u32)state->respawnPending[1] << 1 | (u32)(p1->mHealth & 15) << 2 |
          (u32)(p2->mHealth & 15) << 6 | (u32)(state->player2Lives & 255) << 10 |
          (u32)(GameDataFunction::getPlayerLeft() & 255) << 18;
    if (key != debug->ridesWatch) {
        debug->ridesWatch = key;
        OSReport("[mp] lives t=%u (frame %u): pending %d %d | p1 life %u lives %ld | p2 life %u lives %ld nrv %p\n",
                 debug->stageFrames, debug->frame, state->respawnPending[0], state->respawnPending[1], p1->mHealth,
                 GameDataFunction::getPlayerLeft(), p2->mHealth, state->player2Lives, nerveOf(p2));
    }
}
#endif

void mpDebugRowsFrame(MpState* state) {
#ifdef MP_DEBUG_ROWS_LIVES
    rowsLives(state);
#endif
#ifdef MP_DEBUG_ROWS_WATCH
    rowsWatch(state);
#endif
#ifdef MP_DEBUG_ROWS_FORM
    rowsForm(state);
#endif
}
#endif
#endif
