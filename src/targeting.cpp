/* Enemies go for the nearer player.
 *
 * Enemies (and other objects) find "the player" through the game's actor
 * movement helpers (MR::calcDistanceToPlayer, MR::isNearPlayerAnyTime,
 * MR::calcVecToPlayerH, MR::isFaceToPlayerDegree, MR::moveAndTurnToPlayer
 * (how Bowser, Topmaniac, Baron Brrr, Mecha-Koopas and Bob-ombs walk at
 * the player), ...). Each of those is
 * replaced by the same code aimed at whichever player is nearer the asking
 * actor, as Nebula Co-Op's MR::getTargetPlayerPos does. Code that reads
 * player 1's position directly (MR::getPlayerPos) still means player 1,
 * but for a few map objects at the end of this file (and what aiming.cpp
 * and mapobjects.cpp cover).
 */
#include "kamek.h"
#include "mp.hpp"
#include "Game/LiveActor/LiveActor.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Scene/SceneObjHolder.hpp"
#include "Game/Util/ActorMovementUtil.hpp"
#include "Game/Util/MathUtil.hpp"
#include "Game/Util/PlayerUtil.hpp"

#define FAR_AWAY 3.4028235e38f  // the originals' "no player" distance

// Player 2 when playing and nearer that place than player 1, else null.
MarioActor* mpNearerPlayer2(const TVec3f& from) {
    MarioActor* player2 = mpActivePlayer2();

    if (player2 == nullptr || mpState()->respawnPending[1] || !player2->isEnableNerveChange()) {
        return nullptr;
    }
    if (from.squared(player2->mPosition) < from.squared(*MR::getPlayerPos())) {
#ifdef MP_DEBUG
        mpState()->debug.targetPlayer2++;
#endif
        return player2;
    }
    return nullptr;
}

static const TVec3f* nearerPlayerPos(const TVec3f* from) {
    const MarioActor* player2 = mpNearerPlayer2(*from);

    return player2 != nullptr ? &player2->mPosition : MR::getPlayerPos();
}

// The player an actor should go for: player 2 when playing and nearer.
static const TVec3f& targetPos(const LiveActor* actor) {
    return *nearerPlayerPos(&actor->mPosition);
}

static f32 calcDistanceToPlayer(const LiveActor* actor) {
    if (!MR::isExistSceneObj(SceneObj_MarioHolder)) {
        return FAR_AWAY;
    }
    return actor->mPosition.distance(targetPos(actor));
}

static f32 calcDistanceToPlayerH(const LiveActor* actor) {
    TVec3f toPlayer;

    if (!MR::isExistSceneObj(SceneObj_MarioHolder)) {
        return FAR_AWAY;
    }
    toPlayer = targetPos(actor) - actor->mPosition;
    MR::vecKillElement(toPlayer, actor->mGravity, &toPlayer);
    return toPlayer.length();
}

// MR::isNearPlayer calls this one too.
static bool isNearPlayerAnyTime(const LiveActor* actor, f32 distance) {
    return MR::isNear(actor, targetPos(actor), distance);
}

static void calcVecToPlayerH(TVec3f* out, const LiveActor* actor, const TVec3f* up) {
    MR::calcVecToTargetPosH(out, actor, targetPos(actor), up);
}

static void calcVecFromPlayerH(TVec3f* out, const LiveActor* actor) {
    MR::calcVecToTargetPosH(out, actor, targetPos(actor), nullptr);
    out->scale(-1.0f);
}

static bool isFaceToPlayerDegreeFront(const LiveActor* actor, const TVec3f& front, f32 angle) {
    return MR::isFaceToTargetDegree(actor, targetPos(actor), front, angle);
}

static bool isFaceToPlayerDegree(const LiveActor* actor, f32 angle) {
    TVec3f front;
    MR::calcFrontVec(&front, actor);
    return MR::isFaceToTargetDegree(actor, targetPos(actor), front, angle);
}

static bool isFaceToPlayerDegreeHV(const LiveActor* actor, const TVec3f& front, f32 angleH, f32 angleV) {
    return MR::isNearAngleDegreeHV(targetPos(actor) - actor->mPosition, front, actor->mGravity, angleH, angleV);
}

static bool isFaceToPlayerHorizontalDegree(const LiveActor* actor, const TVec3f& front, f32 angle) {
    return MR::isFaceToTargetHorizontalDegree(actor, targetPos(actor), front, angle);
}

static void turnDirectionToPlayerDegree(const LiveActor* actor, TVec3f* direction, f32 degree) {
    MR::turnDirectionToTargetDegree(actor, direction, targetPos(actor), degree);
}

// MR::moveAndTurnToPlayer, both overloads (the ActorMoveParam one branches
// to the first).
static void moveAndTurnToPlayerFront(LiveActor* actor, TVec3f* front, f32 moveSpeed, f32 gravitySpeed, f32 friction,
                                     f32 turnDegree) {
    TVec3f toPlayer = targetPos(actor) - actor->mPosition;
    MR::moveAndTurnToDirection(actor, front, toPlayer, moveSpeed, gravitySpeed, friction, turnDegree);
}

static void moveAndTurnToPlayer(LiveActor* actor, f32 moveSpeed, f32 gravitySpeed, f32 friction, f32 turnDegree) {
    MR::moveAndTurnToTarget(actor, targetPos(actor), moveSpeed, gravitySpeed, friction, turnDegree);
}

kmBranch(0x803BD39C, calcDistanceToPlayer);
kmBranch(0x803BD3EC, calcDistanceToPlayerH);
kmBranch(0x803BD598, isNearPlayerAnyTime);
kmBranch(0x803BD944, calcVecToPlayerH);
kmBranch(0x803BD994, calcVecFromPlayerH);
kmBranch(0x803BDB10, isFaceToPlayerDegreeFront);
kmBranch(0x803BDBF8, isFaceToPlayerDegree);
kmBranch(0x803BDC68, isFaceToPlayerDegreeHV);
kmBranch(0x803BDD98, isFaceToPlayerHorizontalDegree);
kmBranch(0x803C0DAC, turnDirectionToPlayerDegree);
kmBranch(0x803C13E4, moveAndTurnToPlayerFront);
kmBranch(0x803C19A8, moveAndTurnToPlayer);

/* --- map objects that read player 1's position themselves ----------------- */

/* Each asks MR::getPlayerPos once, and keeps itself in the register named
 * (its mPosition is at 0x0C). */
#define NEARER_THUNK(name, reg, offset) \
    static asm void name(register const void*) { \
        nofralloc; \
        addi r3, reg, offset; \
        b nearerPlayerPos; \
    }

NEARER_THUNK(nearerToR29, r29, 0x0C)
NEARER_THUNK(nearerToR30, r30, 0x0C)
NEARER_THUNK(nearerToR31, r31, 0x0C)
NEARER_THUNK(nearerToChips, r31, 0x38)  // ChipGroup::mUIPos

kmCall(0x801B4F48, nearerToR29);    // BenefitItemObj::doEscape: a 1-Up Mushroom runs from the nearer player
kmCall(0x801DA7F4, nearerToR30);    // FirePressureBullet::exeFly: a homing fireball
kmCall(0x80211850, nearerToR31);    // PressureBase::control: a cannon that turns to aim
kmCall(0x801BF2BC, nearerToChips);  // ChipGroup::movement: the chip counter shows with either player among the chips
