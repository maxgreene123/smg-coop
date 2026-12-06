/* Who "the player" is while game code handles an interaction.
 *
 * The game has one player: every MR::*Player* / MarioAccess function acts on
 * MarioHolder's actor, player 1. When player 2 touches, stomps, throws or
 * gets hit by something, the object's handler would still read and act on
 * player 1 (a Goomba judging player 2's ground pound by player 1's, a shell
 * flying to player 1's hand, a ground-pounded enemy launching player 1...).
 * So whenever a message or a collision involves player 2, MarioHolder holds
 * player 2 for its duration (with player 2's input and Luigi flag, as during
 * player 2's own update). Two choke points cover the game's interactions:
 *   - HitSensor::receiveMessage: every message between actors;
 *   - HitSensorInfo::doObjCol's call to attackSensor: every collision.
 * The object player 2 is bound to (a pole, a ride, a launch star: binds.cpp)
 * counts as player 2 in both.
 * Objects whose catch starts a cutscene built around player 1 (the Star
 * Bunnies, the penguin race) ignore player 2.
 */
#include "kamek.h"
#include "mp.hpp"
#include "Game/LiveActor/HitSensor.hpp"
#include "Game/LiveActor/LiveActor.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Player/MarioHolder.hpp"
#include "Game/Util/ActorSensorUtil.hpp"
#include <revolution/os.h>

MarioActor* mpActivePlayer2() {
    MpState* state = mpState();

    return state->player2Parked ? nullptr : state->player2;
}

// While player 2 is "the player"; nests (saves what it replaces).
void mpEnterPlayer2(MpPlayerScope* saved) {
    MpState* state = mpState();
    MarioHolder* holder = MR::getMarioHolder();

    saved->holderActor = holder->mActor;
    saved->p2Context = state->p2Context;
    saved->luigi = gIsLuigi;
    saved->noCamera = state->p2NoCamera;
    holder->mActor = state->player2;
    state->p2Context = true;
    gIsLuigi = !state->player1Luigi;
}

void mpLeavePlayer2(const MpPlayerScope* saved) {
    MpState* state = mpState();

    MR::getMarioHolder()->mActor = saved->holderActor;
    state->p2Context = saved->p2Context;
    gIsLuigi = saved->luigi;
    state->p2NoCamera = saved->noCamera;
}

void mpActAsPlayer2(void (*action)(s32), s32 arg) {
    MpPlayerScope saved;

    mpEnterPlayer2(&saved);
    action(arg);
    mpLeavePlayer2(&saved);
}

// Catches that start a cutscene for player 1 (US vtables).
static bool isPlayer1OnlyCatch(const LiveActor* actor) {
    u32 vtable = *reinterpret_cast< const u32* >(actor);
    return vtable == 0x8059EBE0 ||  // RunawayRabbit (Star Bunny)
           vtable == 0x805A116C ||  // TrickRabbit
           vtable == 0x805A13D0 ||  // TrickRabbitFreeRun
           vtable == 0x805A1914 ||  // TrickRabbitSnow
           vtable == 0x8059D53C;    // PenguinSkater
}

// A player asks to bind to an object (binds.cpp).
static inline bool isBindRequest(u32 msg) {
    return msg == ACTMES_RUSH_BEGIN || msg == ACTMES_AUTORUSH_BEGIN || msg == ACTMES_IS_RUSH_TAKEOVER;
}

// A message that may be player 2's business (receiver's host handles it).
static bool receiveMessage(HitSensor* receiver, u32 msg, HitSensor* sender) {
    MpState* state = mpState();
    MarioActor* player2 = mpActivePlayer2();
    LiveActor* host = receiver->mHost;
    LiveActor* from = sender->mHost;
    MpPlayerScope saved;
    bool result;

    if (player2 == nullptr) {
        return host->receiveMessage(msg, sender, receiver);
    }
    // An object holds one player: no binding to what the other is bound to
    // (most objects would take the second player and lose the first).
    if (isBindRequest(msg) && (from == player2 && mpIsBindHost(state->player1, host) ||
                               from == state->player1 && mpIsBindHost(player2, host))) {
        return false;
    }
    // Player 2's, or the object's player 2 is bound to (binds.cpp)?
    if (from != player2 && host != player2 && !mpIsBindHost(player2, host) && !mpIsBindHost(player2, from)) {
        return host->receiveMessage(msg, sender, receiver);
    }
    if (from == player2 && isPlayer1OnlyCatch(host)) {
        return false;
    }
    mpEnterPlayer2(&saved);
    // binds.cpp: a bind's cameras are not for player 2; another object's
    // answer to player 2 (a boss hit) may start its own.
    state->p2NoCamera = (player2->_934 || isBindRequest(msg)) && !mpPlayer2TakesStar();
    result = host->receiveMessage(msg, sender, receiver);
    mpLeavePlayer2(&saved);
    return result;
}

// Replaces HitSensor::receiveMessage: every message between actors, so the
// common case is kept as short as the game's own function (no stack frame,
// both ends are jumps). Passed straight on, as receiveMessage above would:
// no player 2 in play, or neither end is player 2 while player 2 is bound
// to nothing (then neither end is the object they are bound to either).
static bool receiveMessageQuick(HitSensor* receiver, u32 msg, HitSensor* sender) {
    const MpState* state = mpState();
    const MarioActor* player2 = state->player2;
    LiveActor* host = receiver->mHost;

    if (player2 != nullptr && !state->player2Parked && (sender->mHost == player2 || host == player2 || player2->_934)) {
        return receiveMessage(receiver, msg, sender);
    }
    return host->receiveMessage(msg, sender, receiver);
}

#ifdef MP_DEBUG_BINDS
// debug_binds.cpp: the first bind requests to the object under test and
// their answers.
static bool receiveMessageLogged(HitSensor* receiver, u32 msg, HitSensor* sender) {
    MpDebug* debug = &mpState()->debug;
    bool result = receiveMessageQuick(receiver, msg, sender);

    if (isBindRequest(msg) && receiver->mHost == debug->bindTarget && debug->bindLogs < 40) {
        debug->bindLogs++;
        OSReport("[mp] bind request t=%u msg %x from %p (y %d) to sensor type %x: %d\n", debug->stageFrames, msg,
                 sender->mHost, (int)sender->mHost->mPosition.y, receiver->mType, result);
    }
    return result;
}

kmBranch(0x80163760, receiveMessageLogged);
#else
kmBranch(0x80163760, receiveMessageQuick);
#endif

// An object colliding with player 2 handles it with player 2 as the player,
// and so does the object player 2 is bound to (a ride hitting things).
static void attackSensor(LiveActor* host, HitSensor* own, HitSensor* other) {
    MarioActor* player2 = mpActivePlayer2();
    MpPlayerScope saved;

    if (player2 == nullptr || host == player2 || (other->mHost != player2 && !mpIsBindHost(player2, host))) {
        host->attackSensor(own, other);
        return;
    }
    if (isPlayer1OnlyCatch(host)) {
        return;
    }
    mpEnterPlayer2(&saved);
    mpState()->p2NoCamera = player2->_934 && !mpPlayer2TakesStar();
    host->attackSensor(own, other);
    mpLeavePlayer2(&saved);
}

// Replaces HitSensorInfo::doObjCol's (virtual) call of attackSensor: every
// collision. Passed straight on (as attackSensor above would) unless it
// touches player 2 or player 2 is bound to something.
static void attackSensorQuick(LiveActor* host, HitSensor* own, HitSensor* other) {
    const MpState* state = mpState();
    const MarioActor* player2 = state->player2;

    if (player2 != nullptr && !state->player2Parked && host != player2 && (other->mHost == player2 || player2->_934)) {
        attackSensor(host, own, other);
        return;
    }
    host->attackSensor(own, other);
}

kmCall(0x80163CDC, attackSensorQuick);
