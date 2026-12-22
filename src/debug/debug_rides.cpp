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
 *
 * MP_DEBUG_RIDES=3 (player 2 first) or 4 (player 1 first): the rides
 * played to their goals (tilt cannot be scripted: the rides are put along
 * the course; the game's own goal code does the rest). Both remotes are
 * held level throughout; no kills, no drop-out.
 *   A Star Ball stage (Rolling Green, Rolling Gizmo, Melty Molten 2): both
 *   get on as above. t=1400 the first player's ball is put 700 above the
 *   goal hole (BallOpener): it falls in, the hole centres it, opens, the
 *   ball breaks and lets the star out. As soon as the hole holds the first
 *   ball, the second ball is put above the hole too: it must wait, then
 *   go through the same, and break with no second star. Once both balls
 *   are gone and no cutscene runs, the player of the second ball is put on
 *   the star every 10 frames: "star get started" (both players' binds and
 *   parked flags), "test done: rides" 240 frames into it (or at t=5000).
 *   Lines: "rides t=N: goal hole nrv X holds ball B" on each change.
 *   With -D MP_DEBUG_RIDES_HOLE_KILL (a Star Ball stage): as the hole
 *   takes the first ball, its rider is killed (on the frame the second
 *   ball is put above the hole). The rider respawns at the partner with
 *   their ball; the hole lets go of the ball with no rider at once
 *   (rides.cpp) and takes the second ball as it arrives ("the hole takes
 *   ball B, F frames after the kill"; held on, it kept the other ball out
 *   for up to 225 frames). Once the second ball is gone and no cutscene
 *   runs, the first ball's rider (put above it every 2 seconds until they
 *   ride it) has it put above the hole again: it goes through as the
 *   second, then the star as above.
 *   A manta ray stage (Loopdeeloop, Loopdeeswoop): as above to the race's
 *   start (A held 100 frames by both). From 120 frames into the race,
 *   every 10 frames the first player's ray is put 2000 further along the
 *   race's rail (its height over the rail kept), past the goal's plane at
 *   last; the other's ray is kept 3000 behind it. The race's nerves are
 *   logged ("race t=N: nerve X rank R of N"); after the goal, the first
 *   player's A every 50 frames (the results); a Power Star once out and
 *   both players free: the other player is put on it, then as above.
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
#include "Game/Map/RaceRail.hpp"
#include "Game/MapObj/BallOpener.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Util/ActorMovementUtil.hpp"
#include "Game/Util/DemoUtil.hpp"
#include "Game/Util/RailUtil.hpp"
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

#if MP_DEBUG_RIDES >= 3
static void goalRaysFrame(MpState* state);
#endif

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
#if MP_DEBUG_RIDES >= 3
    goalRaysFrame(state);
#else
    if (debug->ridesStep == 1 && t == debug->ridesRaceT + 180) {
        OSReport("[mp] rays t=%u tilt Wii Remote 2: ray 1 turn %d, ray 2 turn %d\n", t, (int)ray1->mRotation.z, (int)ray2->mRotation.z);
    }
#endif
    if (t == 2100 && MP_DEBUG_RIDES < 3) {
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

#if MP_DEBUG_RIDES >= 3
#define GOAL_FIRST (MP_DEBUG_RIDES == 3 ? 2 : 1)                       // the player whose ride reaches the goal first
#define VT_BALL_OPENER 0x8057AEEC                                       // __vt__10BallOpener
#define VT_POWER_STAR 0x80587430                                        // __vt__9PowerStar
#define NERVE_RACE_GOAL reinterpret_cast< const Nerve* >(0x806A0260)  // RaceManagerNrvGoal
#define GOAL_STEP 2000.0f                                               // the first ray's step along the race's rail
#define GOAL_BEHIND 3000.0f                                             // the other ray kept this far behind it
#define BALL_MOMENT(ball) (*reinterpret_cast< TVec3f* >(reinterpret_cast< u8* >(ball) + 0x100))  // Tamakoro::mMoment

static LiveActor* findLive(u32 vtable) {
    AllLiveActorGroup* group = MR::getAllLiveActorGroup();

    for (s32 i = 0; i < group->getObjNum(); i++) {
        LiveActor* actor = group->getActor(i);

        if (*reinterpret_cast< u32* >(actor) == vtable && !MR::isDead(actor)) {
            return actor;
        }
    }
    return nullptr;
}

static const char* stateOf(const MpState* state, s32 index) {
    const MarioActor* player = index == 0 ? state->player1 : state->player2;

    return player->_934 ? "bound" : (index == 0 ? state->player1Parked : state->player2Parked) ? "parked" : "free";
}

// The star-get: the taker is put on a live Power Star every 10 frames (no
// cutscene running, the taker not parked) until its cutscene starts; the
// test ends 240 frames into it.
static void takeStar(MpState* state, s32 who) {
    MpDebug* debug = &state->debug;
    u32 t = debug->stageFrames;
    MarioActor* taker = who == 1 ? state->player1 : state->player2;
    LiveActor* star;

    if (debug->ridesStarT == 0 && GameSceneFunction::isExecStageClearDemo()) {
        debug->ridesStarT = t;
        OSReport("[mp] rides t=%u: star get started, taken by player %d | p1 %s | p2 %s\n", t, who, stateOf(state, 0), stateOf(state, 1));
    }
    if (debug->ridesStarT != 0) {
        if (t == debug->ridesStarT + 240) {
            OSReport("[mp] rides t=%u: in the star get | p1 %s | p2 %s\n", t, stateOf(state, 0), stateOf(state, 1));
            mpDebugTestDone("rides");
        }
        return;
    }
    if (t % 10 != 0 || MR::isDemoActive() || taker->_934 || (who == 2 && state->player2Parked)) {
        return;
    }
    star = findLive(VT_POWER_STAR);
    if (star != nullptr) {
        if (t % 60 == 0) {
            OSReport("[mp] rides t=%u: player %d put on the star at (%d %d %d) | p1 %s | p2 %s\n", t, who, (int)star->mPosition.x,
                     (int)star->mPosition.y, (int)star->mPosition.z, stateOf(state, 0), stateOf(state, 1));
        }
        mpWarpPlayer(taker, star->mPosition);
    }
}

static void dropBall(LiveActor* ball, const BallOpener* hole, s32 index, u32 t) {
    TVec3f at = hole->mPosition - hole->mHoleGravity * 700.0f;

    MR::resetPosition(ball, at);
    MR::zeroVelocity(ball);
    BALL_MOMENT(ball).zero();
    OSReport("[mp] rides t=%u: ball %d put above the goal hole\n", t, index);
}

// A Star Ball stage: both balls into the goal hole.
static void goalBallsFrame(MpState* state, LiveActor* ball1, LiveActor* ball2) {
    MpDebug* debug = &state->debug;
    u32 t = debug->stageFrames;
    LiveActor* first = GOAL_FIRST == 1 ? ball1 : ball2;
    LiveActor* second = GOAL_FIRST == 1 ? ball2 : ball1;
    BallOpener* hole;
    s32 holds = 0;
    u32 key;

    if (t == 1150) {
        debug->ridesHole = findLive(VT_BALL_OPENER);
        if (debug->ridesHole != nullptr) {
            OSReport("[mp] rides: goal hole %p at (%d %d %d)\n", debug->ridesHole, (int)debug->ridesHole->mPosition.x,
                     (int)debug->ridesHole->mPosition.y, (int)debug->ridesHole->mPosition.z);
        }
    }
    hole = static_cast< BallOpener* >(debug->ridesHole);
    if (hole == nullptr) {
        if (t == 1400) {
            OSReport("[mp] rides: no goal hole\n");
            mpDebugTestDone("rides");
        }
        return;
    }
    if (hole->mBoundSensor != nullptr) {
        holds = hole->mBoundSensor->mHost == ball1 ? 1 : hole->mBoundSensor->mHost == ball2 ? 2 : 3;
    }
    key = reinterpret_cast< u32 >(nerveOf(hole)) ^ holds;
    if (key != debug->ridesHoleSeen) {
        debug->ridesHoleSeen = key;
        OSReport("[mp] rides t=%u: goal hole nrv %p holds ball %d\n", t, nerveOf(hole), holds);
    }
    if (t == 1400) {
        dropBall(first, hole, GOAL_FIRST, t);
        debug->ridesDropped = 1;
    }
#ifdef MP_DEBUG_RIDES_HOLE_KILL
    // The first ball's rider goes down as the hole takes the ball (on the
    // frame the second ball is put above the hole).
    if (debug->ridesDropped == 1 && holds == GOAL_FIRST) {
        debug->ridesKillT = t;
        OSReport("[mp] rides t=%u: player %d killed while the hole holds ball %d\n", t, GOAL_FIRST, GOAL_FIRST);
        (GOAL_FIRST == 1 ? state->player1 : state->player2)->forceKill(0);
    }
    if (debug->ridesKillT != 0 && holds == 3 - GOAL_FIRST) {
        OSReport("[mp] rides t=%u: the hole takes ball %d, %u frames after the kill\n", t, holds, t - debug->ridesKillT);
        debug->ridesKillT = 0;
    }
#endif
    if (debug->ridesDropped == 1 && (holds != 0 || t == 1800)) {
        dropBall(second, hole, 3 - GOAL_FIRST, t);
        debug->ridesDropped = 2;
    }
#ifdef MP_DEBUG_RIDES_HOLE_KILL
    // The second ball is gone: the first one (with its rider, back from
    // the respawn; put above it every 2 seconds until they ride it) is put
    // above the hole again, and goes through as the second.
    if (debug->ridesDropped == 2 && MR::isDead(second) && !MR::isDead(first) && holds == 0 && !MR::isDemoActive() && t % 10 == 0) {
        MarioActor* rider = GOAL_FIRST == 1 ? state->player1 : state->player2;

        if (mpIsBindHost(rider, first)) {
            dropBall(first, hole, GOAL_FIRST, t);
            debug->ridesDropped = 3;
        } else if (t % 120 == 0 && !(GOAL_FIRST == 1 ? state->player1Parked : state->player2Parked)) {
            putAbove(rider, first, GOAL_FIRST);
        }
    }
#endif
    if (MR::isDead(ball1) && MR::isDead(ball2)) {
        takeStar(state, 3 - GOAL_FIRST);
    }
    if (t == 5000) {
        OSReport("[mp] rides t=%u: time up | p1 %s | p2 %s\n", t, stateOf(state, 0), stateOf(state, 1));
        mpDebugTestDone("rides");
    }
}

// Put a ray at that place on the race's rail, at the height over the rail
// it had where it was (coord: its place on the rail now).
static void putOnRail(LiveActor* ray, LiveActor* rail, f32 coord, f32 to, f32 past) {
    TVec3f up = -ray->mGravity;
    TVec3f was, at, dir;
    f32 height;

    MR::calcRailPosAtCoord(&was, rail, coord);
    height = up.dot(ray->mPosition - was);
    MR::calcRailPosAtCoord(&at, rail, to);
    if (past > 0.0f) {
        MR::calcRailDirectionAtCoord(&dir, rail, to);
        at += dir * past;
    }
    ray->mPosition.set(at + up * height);
}

// A manta ray stage: the race to its goal, the first player's ray put
// along the race's rail.
static void goalRaysFrame(MpState* state) {
    MpDebug* debug = &state->debug;
    u32 t = debug->stageFrames;
    LiveActor* run = state->ray[GOAL_FIRST - 1];
    LiveActor* other = state->ray[2 - GOAL_FIRST];
    RaceManager* race;
    const Nerve* nerve;
    LiveActor* rail;
    f32 length, coord, behind;

    if (!MR::isExistSceneObj(SceneObj_RaceManager)) {
        return;
    }
    race = MR::getSceneObj< RaceManager >(SceneObj_RaceManager);
    nerve = race->mSpine->getCurrentNerve();
    if (nerve != debug->ridesRaceNerve) {
        debug->ridesRaceNerve = nerve;
        OSReport("[mp] race t=%u: nerve %p rank %lu of %lu, time %lu | judge at %d, p1 at %d, p2 at %d | p1 %s | p2 %s\n", t, nerve,
                 race->mRank, race->mRacerNum, race->mTime, (int)race->mPlayerRacer->mRailCoord, (int)state->raceCoord[0],
                 (int)state->raceCoord[1], stateOf(state, 0), stateOf(state, 1));
    }
    if (nerve == NERVE_RACE_GOAL && debug->ridesGoalT == 0) {
        debug->ridesGoalT = t;
    }
    if (debug->ridesGoalT != 0) {
        if (t % 120 == 0 && debug->ridesStarT == 0) {
            const MarioActor* p1 = state->player1;
            const MarioActor* p2 = state->player2;

            OSReport("[mp] rays t=%u after the race: p1 %s (%d %d %d) | p2 %s hidden %d (%d %d %d) | star %p demo %d\n", t,
                     stateOf(state, 0), (int)p1->mPosition.x, (int)p1->mPosition.y, (int)p1->mPosition.z, stateOf(state, 1),
                     p2->_482, (int)p2->mPosition.x, (int)p2->mPosition.y, (int)p2->mPosition.z, findLive(VT_POWER_STAR),
                     MR::isDemoActive());
        }
        if (t >= debug->ridesGoalT + 300) {
            takeStar(state, 3 - GOAL_FIRST);
        }
        if (t == debug->ridesGoalT + 5000) {
            OSReport("[mp] rays t=%u: time up\n", t);
            mpDebugTestDone("rides");
        }
        return;
    }
    if (debug->ridesStep != 1 || nerve != NERVE_RACE_RUNS || t < debug->ridesRaceT + 120 || t % 10 != 0 || MR::isDemoActive()) {
        return;
    }
    rail = race->mPlayerRacer;
    length = MR::getRailTotalLength(rail);
    // Only a ray its player is on (one sat out a cutscene and comes back:
    // they land on it first). From where the judge has that player (the
    // course may be a ring, its start also the rail's end).
    if (!mpIsBindHost(GOAL_FIRST == 1 ? state->player1 : state->player2, run)) {
        debug->ridesCoord = 0.0f;
        return;
    }
    if (debug->ridesCoord == 0.0f) {
        debug->ridesCoord = state->raceCoord[GOAL_FIRST - 1];
    }
    coord = debug->ridesCoord;
    // As the judge wants it (debug_race.cpp): first 5 before the rail's
    // end, then across the goal's plane there.
    if (coord >= length - 120.0f) {
        putOnRail(run, rail, coord, length, 300.0f);
        debug->ridesCoord = length + 300.0f;
    } else {
        debug->ridesCoord = coord + GOAL_STEP >= length - 5.0f ? length - 5.0f : coord + GOAL_STEP;
        putOnRail(run, rail, coord, debug->ridesCoord, 0.0f);
    }
    behind = debug->ridesCoord - GOAL_BEHIND;
    coord = state->raceCoord[2 - GOAL_FIRST];
    if (mpIsBindHost(GOAL_FIRST == 1 ? state->player2 : state->player1, other) && behind > coord + 500.0f) {
        putOnRail(other, rail, coord, behind, 0.0f);
    }
    if (t % 60 == 0) {
        TVec3f railAt;

        MR::calcRailPosAtCoord(&railAt, rail, debug->ridesCoord < length ? debug->ridesCoord : length);
        OSReport("[mp] rays t=%u: ray %d put at %d of %d, %d over the rail, nrv %p in water %d | other at %d\n", t, GOAL_FIRST,
                 (int)debug->ridesCoord, (int)length, (int)(-run->mGravity).dot(run->mPosition - railAt), nerveOf(run),
                 *(reinterpret_cast< u8* >(run) + 0x108), (int)state->raceCoord[2 - GOAL_FIRST]);
    }
}
#endif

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
#if MP_DEBUG_RIDES >= 3
    goalBallsFrame(state, ball1, ball2);
#else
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
    if (t == 3300 && MP_DEBUG_RIDES < 3) {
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
            tilt(1, MP_DEBUG_RIDES < 3 && since >= 100 && since < 180);
        }
#if MP_DEBUG_RIDES >= 3
        // Once the race has run, in a cutscene: both players' A every 50
        // frames (held 6), the explanation windows on the course (they wait
        // for A) and the results' pages. (Not outside cutscenes: a player
        // who jumps every 50 frames never stands long enough for player 2
        // to come back.)
        if (state->debug.ridesStep != 0 && MR::isDemoActive() && t % 50 < 6) {
            for (s32 i = 0; i < 2; i++) {
                mpPadButtons(i)[1] |= KPAD_A;
                if (t % 50 == 0) {
                    mpPadButtons(i)[2] |= KPAD_A;
                }
            }
        }
#endif
        return;
    }
#if MP_DEBUG_RIDES >= 3
    if (t >= 1200) {
        tilt(0, false);
        tilt(1, false);
    }
    return;
#endif
    if (t >= 1200 && t < 1700) {
        tilt(0, t >= 1500 && t < 1600);
        tilt(1, t >= 1300 && t < 1400);
    }
}
#endif
#endif
