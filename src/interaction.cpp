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
 * Those whose catch starts a cutscene built around player 1 (rabbits, the
 * skating penguin) take player 2's as player 1's (giveToRabbit below).
 */
#include "kamek.h"
#include "mp.hpp"
#include "Game/LiveActor/HitSensor.hpp"
#include "Game/LiveActor/LiveActor.hpp"
#include "Game/LiveActor/Spine.hpp"
#include "Game/Player/Mario.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Player/MarioHolder.hpp"
#include "Game/Util/ActorSensorUtil.hpp"
#include "Game/Util/DemoUtil.hpp"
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
    saved->p2Camera = state->p2Camera;
    holder->mActor = state->player2;
    state->p2Context = true;
    gIsLuigi = !state->player1Luigi;
}

void mpLeavePlayer2(const MpPlayerScope* saved) {
    MpState* state = mpState();

    MR::getMarioHolder()->mActor = saved->holderActor;
    state->p2Context = saved->p2Context;
    gIsLuigi = saved->luigi;
    state->p2Camera = saved->p2Camera;
}

void mpActAsPlayer2(void (*action)(s32), s32 arg) {
    MpPlayerScope saved;

    mpEnterPlayer2(&saved);
    action(arg);
    mpLeavePlayer2(&saved);
}

/* --- catching rabbits ------------------------------------------------------ */

/* Touching or spinning at one of these starts the cutscene of its catch
 * (and with it the story: Rosalina's bunnies, a rabbit's star), in which
 * the game moves "the player" to it frame by frame. Until 2026-12-23 player
 * 2 could not catch them at all: the first thing the game asks for (three
 * bunnies in the Gateway) was player 1's alone. Now player 2's catch is
 * player 1's, brought to player 2's place: the cutscene runs as the game
 * made it, player 2 sits it out and comes back beside player 1, as with
 * every cutscene of the story (cutscenes.cpp).
 */
static bool isPlayer1Catch(const LiveActor* actor) {
    u32 vtable = *reinterpret_cast< const u32* >(actor);
    return vtable == 0x8059EBE0 ||  // RunawayRabbit (Star Bunny)
           vtable == 0x805A116C ||  // TrickRabbit
           vtable == 0x805A13D0 ||  // TrickRabbitFreeRun
           vtable == 0x805A1914 ||  // TrickRabbitSnow
           vtable == 0x8059D53C;    // PenguinSkater
}

// Player 1 can be brought to a catch now: playing, alive, bound to nothing,
// and no cutscene runs. (Else player 2's touch does nothing: it goes on,
// and catches once player 1 has landed or come back.)
static bool canBringPlayer1() {
    const MpState* state = mpState();
    const MarioActor* player1 = state->player1;

    return player1 != nullptr && !player1->_482 && !player1->_934 && player1->isEnableNerveChange() &&
           !state->respawnPending[0] && !state->player1Parked && state->player2->isEnableNerveChange() &&
           !MR::isDemoActive();
}

// Player 2's touch (msg 0) or message to a rabbit, given to it as player
// 1's (a spin comes from inside player 2's own update: out of their
// context for it). Caught (its nerve changed: to its catch, or to waiting
// for the cutscene), player 1 goes to player 2's place, on their feet.
static bool giveToRabbit(LiveActor* rabbit, u32 msg, HitSensor* own, HitSensor* other) {
    MpState* state = mpState();
    MarioActor* player1 = state->player1;
    const Nerve* before = rabbit->mSpine->getCurrentNerve();
    bool result = false;
    bool context = state->p2Context;
    bool camera = state->p2Camera;
    bool luigi = gIsLuigi;

    if (!canBringPlayer1()) {
        return false;
    }
    state->p2Context = false;
    state->p2Camera = false;
    gIsLuigi = state->player1Luigi;
    if (msg != 0) {
        result = rabbit->receiveMessage(msg, other, own);
    } else {
        rabbit->attackSensor(own, other);
    }
    if (rabbit->mSpine->getCurrentNerve() != before) {
        mpLog("[mp] player 2 caught it: player 1 is brought there, %d away\n",
              (int)player1->mPosition.distance(state->player2->mPosition));
        player1->getMario()->closeStatus(nullptr);
        player1->getMario()->stopJump();
        player1->mVelocity.zero();
        mpWarpPlayer(player1, state->player2->mPosition);
    }
    state->p2Context = context;
    state->p2Camera = camera;
    gIsLuigi = luigi;
    return result;
}

// A player asks to bind to an object (binds.cpp).
static inline bool isBindRequest(u32 msg) {
    return msg == ACTMES_RUSH_BEGIN || msg == ACTMES_AUTORUSH_BEGIN || msg == ACTMES_IS_RUSH_TAKEOVER;
}

// A warp pad: player 2's warp starts its camera from the pad's touch and
// ends it from player 2's own update (both player 2's camera: camera.cpp).
static inline bool isWarpPod(const LiveActor* actor) {
    return *reinterpret_cast< const u32* >(actor) == 0x8059173C;  // WarpPod (US vtable)
}

// A message that is player 2's business (receiver's host handles it):
// player 2 is in play, and one end is player 2 or the object player 2 is
// bound to (binds.cpp). receiveMessageQuick lets through no other.
static bool receiveMessage(HitSensor* receiver, u32 msg, HitSensor* sender) {
    MpState* state = mpState();
    MarioActor* player2 = state->player2;
    LiveActor* host = receiver->mHost;
    LiveActor* from = sender->mHost;
    MpPlayerScope saved;
    bool result;

    // An object holds one player: no binding to what the other is bound to
    // (most objects would take the second player and lose the first).
    if (isBindRequest(msg) && (from == player2 && mpIsBindHost(state->player1, host) ||
                               from == state->player1 && mpIsBindHost(player2, host))) {
        return false;
    }
    if (from == player2 && isPlayer1Catch(host)) {
        return giveToRabbit(host, msg, receiver, sender);
    }
    mpEnterPlayer2(&saved);
    // camera.cpp: what the object starts for player 2 (a bind's camera, a
    // flight off a springy enemy) is player 2's camera's; in a cutscene,
    // which has the whole screen, only a bind's.
    state->p2Camera = (player2->_934 || isBindRequest(msg) || isWarpPod(host) || isWarpPod(from) || !MR::isDemoActive()) &&
                      !mpPlayer2TakesStar();
    result = host->receiveMessage(msg, sender, receiver);
    mpLeavePlayer2(&saved);
    return result;
}

// Replaces HitSensor::receiveMessage: every message between actors, so the
// common case is kept as short as the game's own function (no stack frame,
// both ends are jumps). Passed straight on: no player 2 in play, or neither
// end is player 2 or the object player 2 is bound to (mpIsBindHost written
// out: a call would need a stack frame).
static bool receiveMessageQuick(HitSensor* receiver, u32 msg, HitSensor* sender) {
    const MpState* state = mpState();
    const MarioActor* player2 = state->player2;
    LiveActor* host = receiver->mHost;

    if (player2 != nullptr && !state->player2Parked &&
        (sender->mHost == player2 || host == player2 ||
         player2->_934 && player2->_924 != nullptr &&
             (player2->_924->mHost == host || player2->_924->mHost == sender->mHost))) {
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
// (attackSensorQuick lets through only those, player 2 in play, the host
// not player 2.)
static void attackSensor(LiveActor* host, HitSensor* own, HitSensor* other) {
    MarioActor* player2 = mpState()->player2;
    MpPlayerScope saved;

    if (isPlayer1Catch(host)) {
        giveToRabbit(host, 0, own, other);
        return;
    }
    mpEnterPlayer2(&saved);
    mpState()->p2Camera = (player2->_934 || isWarpPod(host) || !MR::isDemoActive()) && !mpPlayer2TakesStar();
    host->attackSensor(own, other);
    mpLeavePlayer2(&saved);
}

// Replaces HitSensorInfo::doObjCol's (virtual) call of attackSensor: every
// collision. Passed straight on unless it touches player 2 or is the
// object player 2 is bound to (mpIsBindHost written out).
static void attackSensorQuick(LiveActor* host, HitSensor* own, HitSensor* other) {
    const MpState* state = mpState();
    const MarioActor* player2 = state->player2;

    if (player2 != nullptr && !state->player2Parked && host != player2 &&
        (other->mHost == player2 || player2->_934 && player2->_924 != nullptr && player2->_924->mHost == host)) {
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

kmBranch(0x8010E078, getKarikariClingNum);
kmBranch(0x8010E100, removeAllClingingKarikari);
kmCall(0x8010D140, registCling);
kmWritePointer(0x8056B2F8, moveClingDirector);
