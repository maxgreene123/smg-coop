/* MP_DEBUG_RIDES (debug builds, a Star Ball stage: -D
 * MP_DEBUG_STAGE=TamakoroExLv1Galaxy -D MP_DEBUG_NO_TUTORIAL): each player
 * on a Star Ball of their own (rides.cpp). With -D MP_DEBUG_PAD2_GONE=2100.
 * t = frames since player 2 appeared.
 *   t=1150  player 2 is put 250 above their ball, t=1200 player 1 above
 *           the stage's: each lands on it and rides
 *   t=1300-1399  Wii Remote 2 is tilted to the side, Wii Remote 1 held
 *           level; t=1500-1599 the other way round. A "tilt" line at the
 *           end of each: only the tilted remote's ball is pushed and rolls
 *   t=1700  player 2 is killed, t=1900 player 1: each respawns at the
 *           partner, their ball comes along, and they ride again
 *   t=2100  Wii Remote 2 drops out for two seconds (MP_DEBUG_PAD2_GONE):
 *           player 2 parks, their ball is out of the stage; both are back
 *           afterwards and player 2 rides again
 *   t=2500  player 2's ball gets its goal's message (ACTMES_END_BALL_BIND):
 *           it breaks and the stage's Power Star appears; t=2900 the same
 *           for player 1's ball: it breaks, no second star
 *   MP_DEBUG_RIDES=2: instead of player 1's ball's goal message, from
 *           t=3000 player 2 is put on the star: the star-get starts while
 *           player 1 still rides ("star get started", player 1
 *           celebrating); "test done: rides" 240 frames into it
 *   t=3300  "test done: rides"
 * Lines: "rides t=N | ball 1 nrv X (x y z) rider R | ball 2 nrv Y (x y z)
 * rider R away A dead D | p2 parked P | star S" every second and whenever a
 * nerve, a rider or a flag changes ("rider": that ball's player is bound to
 * it).
 *
 * In a manta ray stage (-D MP_DEBUG_STAGE=SurfingLv1Galaxy -D
 * MP_DEBUG_NO_TUTORIAL -D MP_DEBUG_PAD2_GONE=1850): player 2's own ray in
 * the race.
 *   t=1200  player 1 is put above the stage's ray and rides; player 2
 *           rides along, parked
 *   t=1300  the ray gets the coach's "no tutorial" message: it is at the
 *           race's start, and the race starts (its cutscene, the
 *           count-down); once that is over ("rays: the race runs")
 *           player 2 comes back
 *           above a ray of their own beside player 1's, lands on it and
 *           rides
 *   for 100 frames from the race's start both hold A (both rays speed
 *           up); for the next 80 Wii Remote 2 is rolled to the side: a
 *           "tilt" line at their end, only player 2's ray turns
 *   t=1850  Wii Remote 2 drops out for two seconds (MP_DEBUG_PAD2_GONE):
 *           player 2 parks, their ray leaves the stage; both are back
 *           afterwards
 *   t=2100  player 2 is killed: the game's miss for both, the stage starts
 *           again with the race; "test done: rides" at its t=1100
 * Lines: "rays t=N | race R | ray 1 nrv X (x y z) speed S rider R | ray 2
 * nrv Y (x y z) speed S rider R away A | p2 parked P" every second and on
 * changes.
 */
#include "kamek.h"
#include "mp.hpp"

#ifdef MP_DEBUG
#ifndef MP_DEBUG_RIDES
void mpDebugRidesFrame(MpState*) {
}

void mpDebugRidesInput() {
}
#else
#include "Game/LiveActor/AllLiveActorGroup.hpp"
#include "Game/LiveActor/HitSensor.hpp"
#include "Game/LiveActor/LiveActor.hpp"
#include "Game/LiveActor/Spine.hpp"
#include "Game/Map/RaceManager.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Scene/GameSceneFunction.hpp"
#include "Game/Scene/SceneObjHolder.hpp"
#include "Game/System/WPad.hpp"
#include "Game/System/WPadAcceleration.hpp"
#include "Game/System/WPadHolder.hpp"
#include "Game/Util/ActorSensorUtil.hpp"
#include "Game/Util/LiveActorUtil.hpp"
#include "Game/Util/ObjUtil.hpp"
#include <revolution/os.h>

#define BALL_ACCEL_RATE(ball) (*reinterpret_cast< f32* >(reinterpret_cast< u8* >(ball) + 0x130))  // Tamakoro::mAccelRate

static const Nerve* nerveOf(const LiveActor* actor) {
    return actor->mSpine->getCurrentNerve();
}

static void putAbove(MarioActor* player, const LiveActor* ball, s32 index) {
    TVec3f pos = ball->mPosition - ball->mGravity * 400.0f;  // 250 above its top

    mpWarpPlayer(player, pos);
    OSReport("[mp] rides: player %d put above ball %d\n", index, index);
}

#define RAY_SPEED(ray) (*reinterpret_cast< f32* >(reinterpret_cast< u8* >(ray) + 0x8C))  // SurfRay::mSurfSpeed
#define NERVE_RACE_RUNS reinterpret_cast< const Nerve* >(0x806A0258)  // RaceManagerNrvRace

static bool raceRuns() {
    return MR::isExistSceneObj(SceneObj_RaceManager) && MR::getSceneObj< LiveActor >(SceneObj_RaceManager)->isNerve(NERVE_RACE_RUNS);
}

// A manta ray stage.
static void raysFrame(MpState* state, MarioActor* p1, MarioActor* p2) {
    MpDebug* debug = &state->debug;
    u32 t = debug->stageFrames;
    LiveActor* ray1 = state->ray[0];
    LiveActor* ray2 = state->ray[1];
    bool race = raceRuns();
    u32 key;

    if (debug->ridesStep == 2) {
        // The stage has started again after the miss.
        if (t == 1100) {
            mpDebugTestDone("rides");
        }
        return;
    }
    if (t == 1200) {
        mpWarpPlayer(p1, ray1->mPosition - ray1->mGravity * 250.0f);
        OSReport("[mp] rays: player 1 put above ray 1\n");
    }
    if (t == 1300) {
        HitSensor* sensor = ray1->getSensor("body");
        bool taken = ray1->receiveMessage(ACTMES_TUTORIAL_OMIT, sensor, sensor);

        OSReport("[mp] rays: no tutorial: %d, ray 1 at (%d %d %d)\n", taken, (int)ray1->mPosition.x, (int)ray1->mPosition.y,
                 (int)ray1->mPosition.z);
    }
    if (race && debug->ridesStep == 0) {
        debug->ridesStep = 1;
        debug->ridesRaceT = t;
        OSReport("[mp] rays t=%u: the race runs\n", t);
    }
    if (debug->ridesStep == 1 && t == debug->ridesRaceT + 180) {
        OSReport("[mp] rays t=%u tilt Wii Remote 2: ray 1 turn %d, ray 2 turn %d\n", t, (int)ray1->mRotation.z, (int)ray2->mRotation.z);
    }
    if (t == 2100) {
        debug->ridesStep = 2;
        OSReport("[mp] rays: player 2 killed\n");
        p2->forceKill(0);
    }
    key = reinterpret_cast< u32 >(nerveOf(ray1)) ^ reinterpret_cast< u32 >(nerveOf(ray2)) << 8 ^ mpIsBindHost(p1, ray1) << 20 ^
          mpIsBindHost(p2, ray2) << 21 ^ state->ride2Away << 22 ^ state->player2Parked << 24 ^ race << 25;
    if (key != debug->ridesWatch || t % 60 == 0) {
        debug->ridesWatch = key;
        OSReport("[mp] rays t=%u | race %d | ray 1 nrv %p (%d %d %d) speed %d rider %d | ray 2 nrv %p (%d %d %d) speed %d rider %d away %d | "
                 "p2 parked %d\n",
                 t, race, nerveOf(ray1), (int)ray1->mPosition.x, (int)ray1->mPosition.y, (int)ray1->mPosition.z,
                 (int)RAY_SPEED(ray1), mpIsBindHost(p1, ray1), nerveOf(ray2), (int)ray2->mPosition.x, (int)ray2->mPosition.y,
                 (int)ray2->mPosition.z, (int)RAY_SPEED(ray2), mpIsBindHost(p2, ray2), state->ride2Away, state->player2Parked);
    }
}

void mpDebugRidesFrame(MpState* state) {
    MpDebug* debug = &state->debug;
    u32 t = debug->stageFrames;
    MarioActor* p1 = state->player1;
    MarioActor* p2 = state->player2;
    LiveActor* ball1 = state->ball[0];
    LiveActor* ball2 = state->ball[1];
    u32 key;

    if (p1 == nullptr || p2 == nullptr || t < 1000) {
        return;
    }
    if (state->ray[1] != nullptr) {
        raysFrame(state, p1, p2);
        return;
    }
    if (ball1 == nullptr || ball2 == nullptr) {
        if (t == 1100) {
            OSReport("[mp] rides: no Star Balls in this stage (%p %p)\n", ball1, ball2);
            mpDebugTestDone("rides");
        }
        return;
    }
    if (t == 1150) {
        putAbove(p2, ball2, 2);
    }
    if (t == 1200) {
        putAbove(p1, ball1, 1);
    }
    if (t == 1399 || t == 1599) {
        OSReport("[mp] rides t=%u tilt Wii Remote %d: ball 1 push %d/1000 speed %d | ball 2 push %d/1000 speed %d\n", t,
                 t == 1399 ? 2 : 1, (int)(BALL_ACCEL_RATE(ball1) * 1000.0f), (int)ball1->mVelocity.length(),
                 (int)(BALL_ACCEL_RATE(ball2) * 1000.0f), (int)ball2->mVelocity.length());
    }
    if (t == 1700) {
        OSReport("[mp] rides: player 2 killed\n");
        p2->forceKill(0);
    }
    if (t == 1900) {
        OSReport("[mp] rides: player 1 killed\n");
        p1->forceKill(0);
    }
#if MP_DEBUG_RIDES == 2
    // The star-get with a rider: from t=3000 player 2 is put on the star
    // the first ball let out; player 1, still riding, celebrates.
    if (t >= 3000 && t % 10 == 0 && debug->ridesStep == 0) {
        AllLiveActorGroup* group = MR::getAllLiveActorGroup();

        for (s32 i = 0; i < group->getObjNum(); i++) {
            LiveActor* star = group->getActor(i);

            if (*reinterpret_cast< u32* >(star) == 0x80587430 && !MR::isDead(star)) {  // __vt__9PowerStar
                mpWarpPlayer(p2, star->mPosition);
                break;
            }
        }
    }
    if (debug->ridesStep == 0 && GameSceneFunction::isExecStageClearDemo()) {
        debug->ridesStep = 1;
        debug->ridesRaceT = t;
        OSReport("[mp] rides t=%u: star get started, player 1 bound %d celebrating %d parked %d\n", t, p1->_934,
                 state->celebrating == p1, state->player1Parked);
    }
    if (debug->ridesStep == 1 && t == debug->ridesRaceT + 240) {
        OSReport("[mp] rides t=%u: in the star get, player 1 bound %d celebrating %d\n", t, p1->_934, state->celebrating == p1);
        mpDebugTestDone("rides");
    }
    if (t == 2500) {
        LiveActor* ball = ball2;
        HitSensor* sender = p1->getSensor("body");
        bool taken = ball->receiveMessage(0xB3, sender, sender);  // ACTMES_END_BALL_BIND

        OSReport("[mp] rides t=%u: goal message to ball %d: %d\n", t, t == 2500 ? 2 : 1, taken);
    }
#else
    if (t == 2500 || t == 2900) {
        LiveActor* ball = t == 2500 ? ball2 : ball1;
        HitSensor* sender = p1->getSensor("body");
        bool taken = ball->receiveMessage(0xB3, sender, sender);  // ACTMES_END_BALL_BIND

        OSReport("[mp] rides t=%u: goal message to ball %d: %d\n", t, t == 2500 ? 2 : 1, taken);
    }
#endif
    key = reinterpret_cast< u32 >(nerveOf(ball1)) ^ reinterpret_cast< u32 >(nerveOf(ball2)) << 8 ^
          mpIsBindHost(p1, ball1) << 20 ^ mpIsBindHost(p2, ball2) << 21 ^ state->ride2Away << 22 ^ MR::isDead(ball2) << 23 ^
          state->player2Parked << 24 ^ MR::isStageStatePowerStarAppeared() << 25 ^ MR::isDead(ball1) << 26;
    if (key != debug->ridesWatch || t % 60 == 0) {
        debug->ridesWatch = key;
        OSReport("[mp] rides t=%u | ball 1 nrv %p (%d %d %d) rider %d dead %d | ball 2 nrv %p (%d %d %d) rider %d away %d dead %d | p2 "
                 "parked %d | star %d\n",
                 t, nerveOf(ball1), (int)ball1->mPosition.x, (int)ball1->mPosition.y, (int)ball1->mPosition.z,
                 mpIsBindHost(p1, ball1), MR::isDead(ball1), nerveOf(ball2), (int)ball2->mPosition.x, (int)ball2->mPosition.y,
                 (int)ball2->mPosition.z, mpIsBindHost(p2, ball2), state->ride2Away, MR::isDead(ball2), state->player2Parked,
                 MR::isStageStatePowerStarAppeared());
    }
    if (t == 3300) {
        mpDebugTestDone("rides");
    }
}

// A Wii Remote's tilt as the ball reads it (its newest acceleration sample):
// held level, or rolled to the side.
static void tilt(s32 channel, bool side) {
    WPadAcceleration* accel = MR::getWPad(channel)->mCorePadAccel;
    TVec3f sample(side ? 0.5f : 0.0f, -0.85f, 0.15f);  // (level: the ball's neutral pose, 10 degrees off upright)

    if (accel->_628 <= 0) {
        accel->_628 = 1;
    }
    accel->mHistory[accel->_624] = sample;
}

void mpDebugRidesInput() {
    const MpState* state = mpState();
    u32 t = state->debug.stageFrames;

    if (state->ray[1] != nullptr) {
        if (state->debug.ridesStep == 1) {
            u32 since = t - state->debug.ridesRaceT;

            if (since < 100) {
                mpPadButtons(0)[1] |= KPAD_A;  // held: the rays speed up
                mpPadButtons(1)[1] |= KPAD_A;
            }
            tilt(0, false);
            tilt(1, since >= 100 && since < 180);
        }
        return;
    }
    if (t >= 1200 && t < 1700) {
        tilt(0, t >= 1500 && t < 1600);
        tilt(1, t >= 1300 && t < 1400);
    }
}
#endif
#endif
