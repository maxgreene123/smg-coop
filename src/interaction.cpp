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
 * Objects whose catch starts a cutscene built around player 1 (the Star
 * Bunnies, the penguin race) ignore player 2.
 */
#include "kamek.h"
#include "mp.hpp"
#include "Game/LiveActor/HitSensor.hpp"
#include "Game/LiveActor/LiveActor.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Player/MarioHolder.hpp"

// While player 2 is "the player"; nests (saves what it replaces).
void mpEnterPlayer2(MpPlayerScope* saved) {
    MpState* state = mpState();
    MarioHolder* holder = MR::getMarioHolder();

    saved->holderActor = holder->mActor;
    saved->p2Context = state->p2Context;
    saved->luigi = gIsLuigi;
    holder->mActor = state->player2;
    state->p2Context = true;
    gIsLuigi = !state->player1Luigi;
}

void mpLeavePlayer2(const MpPlayerScope* saved) {
    MpState* state = mpState();

    MR::getMarioHolder()->mActor = saved->holderActor;
    state->p2Context = saved->p2Context;
    gIsLuigi = saved->luigi;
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

// Replaces HitSensor::receiveMessage (receiver's host handles the message).
static bool receiveMessage(HitSensor* receiver, u32 msg, HitSensor* sender) {
    MarioActor* player2 = mpActivePlayer2();
    LiveActor* host = receiver->mHost;
    MpPlayerScope saved;
    bool result;

    if (player2 == nullptr || (sender->mHost != player2 && host != player2)) {
        return host->receiveMessage(msg, sender, receiver);
    }
    if (sender->mHost == player2 && isPlayer1OnlyCatch(host)) {
        return false;
    }
    mpEnterPlayer2(&saved);
    result = host->receiveMessage(msg, sender, receiver);
    mpLeavePlayer2(&saved);
    return result;
}

kmBranch(0x80163760, receiveMessage);

// Replaces HitSensorInfo::doObjCol's (virtual) call of attackSensor: an
// object colliding with player 2 handles it with player 2 as the player.
static void attackSensor(LiveActor* host, HitSensor* own, HitSensor* other) {
    MarioActor* player2 = mpActivePlayer2();
    MpPlayerScope saved;

    if (player2 == nullptr || other->mHost != player2 || host == player2) {
        host->attackSensor(own, other);
        return;
    }
    if (isPlayer1OnlyCatch(host)) {
        return;
    }
    mpEnterPlayer2(&saved);
    host->attackSensor(own, other);
    mpLeavePlayer2(&saved);
}

kmCall(0x80163CDC, attackSensor);
