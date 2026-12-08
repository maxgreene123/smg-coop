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
#include "Game/Enemy/KarikariDirector.hpp"
#include "Game/Scene/SceneObjHolder.hpp"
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

// A warp pad: player 2's warp starts its camera from the pad's touch and
// ends it from player 2's own update (player2.cpp: no event cameras there);
// started and never ended, player 1's camera stayed on the pad's view.
static bool isWarpPod(const LiveActor* actor) {
    return *reinterpret_cast< const u32* >(actor) == 0x8059173C;  // WarpPod (US vtable)
}

// Rides that carry the player through a whole stage, one rider, and that a
// rider's fall must end with the game's own miss (the stage restarts and
// the ride with it): the Star Ball and the manta ray (US vtables).
static bool isWholeStageRide(const LiveActor* actor) {
    u32 vtable = *reinterpret_cast< const u32* >(actor);
    return vtable == 0x805BC798 ||  // Tamakoro (Star Ball)
#ifdef MP_DEBUG_RIDE_ALONG_BUBBLE  // test: player 2 rides along in player 1's bubble too
           vtable == 0x805BA458 ||  // BigBubble
#endif
           vtable == 0x805BBFEC;    // SurfRay (manta ray)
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
    // A whole-stage ride is player 1's, and player 2 rides along, parked
    // (as in player 1's cannon), until player 1 is off it and stands
    // (player2.cpp). Ridden by player 2 instead, the ride would be lost
    // with player 2's respawn at the partner, and player 1, on foot, could
    // not follow; with player 2 parked, a fall from it is the game's own
    // miss (respawn.cpp), which restarts the stage and the ride.
    if (isBindRequest(msg) && isWholeStageRide(host)) {
        if (from == player2) {
            return false;
        }
        result = host->receiveMessage(msg, sender, receiver);
        if (result && from == state->player1) {
            mpParkPlayer2(player2);
            OSReport("[mp] player 2 rides along on player 1's ride\n");
        }
        return result;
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
    state->p2NoCamera = (player2->_934 || isBindRequest(msg) || isWarpPod(host) || isWarpPod(from)) && !mpPlayer2TakesStar();
    result = host->receiveMessage(msg, sender, receiver);
    mpLeavePlayer2(&saved);
    return result;
}

// Replaces HitSensor::receiveMessage: every message between actors, so the
// common case is kept as short as the game's own function (no stack frame,
// both ends are jumps). Passed straight on, as receiveMessage above would:
// no player 2 in play, or neither end is player 2 while player 2 is bound
// to nothing (then neither end is the object they are bound to either),
// and no player asks to hold on to something (whole-stage rides).
static bool receiveMessageQuick(HitSensor* receiver, u32 msg, HitSensor* sender) {
    const MpState* state = mpState();
    const MarioActor* player2 = state->player2;
    LiveActor* host = receiver->mHost;

    if (player2 != nullptr && !state->player2Parked &&
        (sender->mHost == player2 || host == player2 || player2->_934 || msg == ACTMES_AUTORUSH_BEGIN)) {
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

    // (The first 40, and later the accepted ones: a player standing in
    // reach asks every frame.)
    if (isBindRequest(msg) && receiver->mHost == debug->bindTarget &&
        (debug->bindLogs < 40 || result && debug->bindLogs < 400)) {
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
    mpState()->p2NoCamera = (player2->_934 || isWarpPod(host)) && !mpPlayer2TakesStar();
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

/* --- Karikari (the small biters that cling to the player) ----------------- */

/* One scene object (KarikariDirector) keeps the Karikari that cling, on
 * "the player's" joints, and lets them go when the player spins, gets an
 * electric shock or grabs something. The game's player is player 1: a
 * Karikari that bit player 2 hung on player 1's joints, player 2's spin
 * did not shake it off (player 1's did), and both players were slowed and
 * player 1's camera shook. Here the Karikari cling to one player at a time,
 * the one the first bit (MpState::clingPlayer2):
 *   - another player's touch bites no more while some cling;
 *   - the director runs as that player (joints, spin, shock, grab);
 *   - "how many cling" and "shake them all off" (Mario's own code: slowed
 *     walk and jump, a ground pound, damage, an invincible form; player 1's
 *     camera) answer or act only for that player;
 *   - they let go of a player who respawns or sits out.
 * Which player asks is told by p2Context (player 2's update and scopes).
 */
static KarikariDirector* clingDirector() {
    if (!MR::isExistSceneObj(SceneObj_KarikariDirector)) {
        return nullptr;
    }
    return MR::getSceneObj< KarikariDirector >(SceneObj_KarikariDirector);
}

static bool isClingPlayer() {
    const MpState* state = mpState();

    return state->p2Context == state->clingPlayer2;
}

// Replaces MR::getKarikariClingNum.
static s32 getKarikariClingNum() {
    KarikariDirector* director = clingDirector();

    return director != nullptr && isClingPlayer() ? director->mClingNum : 0;
}

// Replaces MR::removeAllClingingKarikari.
static void removeAllClingingKarikari() {
    KarikariDirector* director = clingDirector();

    if (director != nullptr && isClingPlayer()) {
        director->removeAllClingingKarikari();
    }
}

// Replaces Karikari::attackSensor's call of KarikariDirector::registCling
// (a Karikari bites the player it touches; player 2's touch runs in
// player 2's scope, attackSensor above).
static bool registCling(KarikariDirector* director, Karikari* karikari) {
    MpState* state = mpState();

    if (director->mClingNum != 0 && !isClingPlayer()) {
        return false;
    }
    if (director->mClingNum == 0) {
        state->clingPlayer2 = state->p2Context;
    }
    return director->registCling(karikari);
}

// A player respawns (respawn.cpp): the Karikari on them let go (they are
// shaken off as by a ground pound, near where the player went down).
void mpLetGoClinging(s32 index) {
    KarikariDirector* director = clingDirector();
    MpPlayerScope saved;

    if (director == nullptr || director->mClingNum == 0 || mpState()->clingPlayer2 != (index == 1)) {
        return;
    }
    if (index == 1) {
        mpEnterPlayer2(&saved);  // shaken off away from player 2
    }
    director->removeAllClingingKarikari();
    if (index == 1) {
        mpLeavePlayer2(&saved);
    }
}

// Replaces KarikariDirector's vtable entry for movement.
static void moveClingDirector(KarikariDirector* director) {
    MpState* state = mpState();
    MpPlayerScope saved;

    if (director->mClingNum == 0 || state->player2 == nullptr || !state->clingPlayer2) {
        director->KarikariDirector::movement();
        return;
    }
    mpEnterPlayer2(&saved);
    if (state->player2Parked) {
        director->removeAllClingingKarikari();  // player 2 sits out (hidden)
    }
    director->KarikariDirector::movement();
    mpLeavePlayer2(&saved);
}

#ifndef MP_DEBUG_ENEMIES_CLING_OFF  // A/B tests: the game's own clinging
kmBranch(0x8010E078, getKarikariClingNum);
kmBranch(0x8010E100, removeAllClingingKarikari);
kmCall(0x8010D140, registCling);
kmWritePointer(0x8056B2F8, moveClingDirector);
#endif
