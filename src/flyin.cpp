/* Player 2 flies into the galaxy with player 1.
 *
 * A galaxy's start (the flight in, then the "Welcome" banner) is a
 * ScenarioStarter: it binds player 1, flies them along a path while playing
 * the flight animations on them, then lets go above the landing spot, and
 * player 1 lands with the stage-in landing. Player 2 comes along: when the
 * starter takes player 1, player 2 is bound to it too, flies a little to
 * player 1's side (the starter places player 2 as it places player 1, moved
 * sideways), gets the same animations, and is let go at the same time, so
 * both land together. Until then player 2 waits parked (player2.cpp), and
 * stays counted as parked during the flight (no HUD, no split screen, no
 * interactions); once let go, player 2 plays.
 */
#include "kamek.h"
#include "mp.hpp"
#include "Game/Demo/ScenarioStarter.hpp"
#include "Game/LiveActor/HitSensor.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Player/MarioHolder.hpp"
#include "Game/Util/ActorSensorUtil.hpp"
#include "Game/Util/LiveActorUtil.hpp"
#include "Game/Util/PlayerUtil.hpp"
#include <revolution/os.h>

// Player 2 flies this far to player 1's side: shoulder to shoulder. (It was
// 120: on the small landing spot of Topmaniac's saucer that put player 2 on
// the electric rail round it, a hit at every start; on its daredevil comet,
// a miss at every start.)
#define FLY_SIDE 80.0f

// Where the starter puts player 2: where it puts player 1, moved sideways.
static void placePlayer2(ScenarioStarter* starter, MarioActor* player2) {
    LiveActor* bound = starter->_8C;
    TVec3f position = starter->mPosition;
    TVec3f side;

    starter->_A8.getXDir(side);
    starter->mPosition += side * FLY_SIDE;
    starter->_8C = player2;
    starter->updateBindActorMtx();
    starter->_8C = bound;
    starter->mPosition = position;
}

// Bind player 2 to the starter as player 1 was (MarioActor::tryJumpRush).
static void joinFlight(ScenarioStarter* starter, MarioActor* player2) {
    MpState* state = mpState();
    MpPlayerScope saved;

    if (!state->settings.player2 || !mpPadConnected(1)) {
        return;  // player 2 waits, and appears once player 1 has landed
    }
    mpWarpPlayer(player2, MR::getMarioHolder()->getMarioActor()->mPosition);
    player2->_482 = false;  // shown (parked players are hidden)
    player2->_7E4[0] = starter->getSensor("body");
    mpEnterPlayer2(&saved);
    player2->beginRush();
    mpLeavePlayer2(&saved);
    state->player2FlyIn = true;
    mpLog("[mp] player 2 flies in with player 1\n");
}

// ScenarioStarter's vtable entry for receiveOtherMsg.
static bool receiveStarterMsg(ScenarioStarter* starter, u32 msg, HitSensor* sender, HitSensor* receiver) {
    MpState* state = mpState();
    MarioActor* player2 = state->player2;
    bool result;

    if (player2 != nullptr && MR::getSensorHost(sender) == player2) {
        // Player 2's bound update asks where to be.
        if (state->player2FlyIn && starter->_8C != nullptr && MR::isMsgUpdateBaseMtx(msg)) {
            placePlayer2(starter, player2);
            return true;
        }
        return false;  // player 2 never takes the starter for themselves
    }
    result = starter->ScenarioStarter::receiveOtherMsg(msg, sender, receiver);
    if (result && player2 != nullptr && !state->player2FlyIn && MR::isMsgAutoRushBegin(msg) &&
        starter->_8C == MR::getMarioHolder()->getMarioActor()) {
        joinFlight(starter, player2);
    }
    return result;
}

kmWritePointer(0x805638A0, receiveStarterMsg);

// The flight animations (ScenarioStarter::exeRailMove's MR::startBck and
// updateShootMotion's MR::startBckWithInterpole calls): on both players.
static void startFlightBck(const LiveActor* actor, const char* bck, const char* brk) {
    MR::startBck(actor, bck, brk);
    if (mpState()->player2FlyIn) {
        MR::startBck(mpState()->player2, bck, brk);
    }
}

static void startFlightBckWithInterpole(const LiveActor* actor, const char* bck, s32 frames) {
    MR::startBckWithInterpole(actor, bck, frames);
    if (mpState()->player2FlyIn) {
        MR::startBckWithInterpole(mpState()->player2, bck, frames);
    }
}

kmCall(0x800C2228, startFlightBck);
kmCall(0x800C2A20, startFlightBckWithInterpole);
kmCall(0x800C2A70, startFlightBckWithInterpole);
kmCall(0x800C2ABC, startFlightBckWithInterpole);

// Player 2 lands FLY_SIDE beside player 1's landing spot, and some landing
// spots are small (Melty Molten's first platform: player 2 came down past
// its edge, into the lava). For LANDING_FRAMES after the flight (and a
// shorter time after each come-back beside player 1, player2.cpp): a player 2
// who is in the air well below a player 1 who stands is put above player 1.
#define LANDING_FRAMES 180
#define LANDING_BELOW 250.0f   // this far below player 1's feet: missed the landing spot
#define LANDING_ABOVE 100.0f   // put this far above player 1 (the players push apart)

// Before each of player 2's updates (player2.cpp).
void mpGuardLanding(MarioActor* player2, MarioActor* player1) {
    MpState* state = mpState();
    TVec3f pos;

    if (state->landingFrames == 0) {
        return;
    }
    state->landingFrames--;
    // (Only now: every other frame of player 2's ends above.)
    const TVec3f& gravity = player1->getAirGravityVec();
    if (!player1->getMovementStates()._1 || player2->getMovementStates()._1 ||
        (player2->mPosition - player1->mPosition).dot(gravity) < LANDING_BELOW) {
        return;
    }
    pos = player1->mPosition;
    pos -= gravity * LANDING_ABOVE;
    mpWarpPlayer(player2, pos);
    state->landingFrames = 0;
    mpLog("[mp] player 2 missed the landing spot: put above player 1\n");
}

static void endFlight() {
    MpState* state = mpState();

    state->player2FlyIn = false;
    state->player2Parked = false;
    state->landingFrames = LANDING_FRAMES;
    mpLog("[mp] player 2 joins\n");
}

// The end of the flight (ScenarioStarter::exeRailMove's
// MR::endBindAndSpinDriverJump) or its skip (exeRailMoveCanceled's
// MR::endBindAndPlayerWait): let go of both players. MR::endBind* act on
// "the player": player 2 by being it briefly.
static void endFlightJump(LiveActor* starter, const TVec3f& velocity) {
    MpPlayerScope saved;

    MR::endBindAndSpinDriverJump(starter, velocity);
    if (mpState()->player2FlyIn) {
        mpEnterPlayer2(&saved);
        MR::endBindAndSpinDriverJump(starter, velocity);
        mpLeavePlayer2(&saved);
        endFlight();
    }
}

static void endFlightWait(LiveActor* starter) {
    MpPlayerScope saved;

    MR::endBindAndPlayerWait(starter);
    if (mpState()->player2FlyIn) {
        mpEnterPlayer2(&saved);
        MR::endBindAndPlayerWait(starter);
        mpLeavePlayer2(&saved);
        endFlight();
    }
}

kmCall(0x800C24D4, endFlightJump);
kmCall(0x800C2534, endFlightWait);
