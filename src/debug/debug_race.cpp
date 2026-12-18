/* MP_DEBUG_RACE=W (debug builds): a race along a rail (the penguins' swim,
 * a Boo race) run to its finish by player W (1 or 2). Used with
 * MP_DEBUG_TALK, which starts the race with its host's yes/no (player 2's
 * yes). t = frames since player 2 appeared.
 *   Once the race runs (RaceManager's Race nerve) for 60 frames, every 10
 *   frames the runner is put MP_DEBUG_RACE_STEP units (default 2500; the
 *   judge follows up to 10000) further along the race's rail than they are,
 *   and past its end across the goal's plane at last. The other player
 *   stays where the race put them.
 * Logs: "race t=N: nerve X rank R of N, time T" on every change of the
 * race's nerve (Wait 0x806a0238, ... Count 54, Race 58, Demo 5c, Goal 60,
 * Rank 64, PstWipeOut 68, PstWipeWait 6c, PstWipeIn 70); every 60 frames of
 * the race "race t=N: player W at D of L along the rail, rank R".
 * Pass: Race, then Demo and Goal with rank 1 (the runner came first:
 * respawn.cpp makes the judge follow the player further along), Rank and
 * the three wipes back to Wait; then the host's talk about the result, its
 * pages turned by the runner's A (every 50 frames); the screen comes back
 * with both players in play; no stage restart.
 */
#include "kamek.h"
#include "mp.hpp"

#ifdef MP_DEBUG
#ifndef MP_DEBUG_RACE
void mpDebugRaceFrame(MpState*) {
}

void mpDebugRaceInput() {
}
#else
#include "Game/LiveActor/LiveActor.hpp"
#include "Game/LiveActor/Spine.hpp"
#include "Game/Map/RaceManager.hpp"
#include "Game/Map/RaceRail.hpp"
#include "Game/Player/Mario.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Scene/SceneObjHolder.hpp"
#include "Game/Util/RailUtil.hpp"
#include <revolution/os.h>

#ifndef MP_DEBUG_RACE_STEP
#define MP_DEBUG_RACE_STEP 2500.0f
#endif
#define NERVE_RACE_RUNS reinterpret_cast< const Nerve* >(0x806A0258)  // RaceManagerNrvRace
#define NERVE_RACE_GOAL reinterpret_cast< const Nerve* >(0x806A0260)  // RaceManagerNrvGoal
#define NERVE_RACE_WAIT reinterpret_cast< const Nerve* >(0x806A0238)  // RaceManagerNrvWait
#define KPAD_A 0x0800
#ifndef MP_DEBUG_RACE_A
#define MP_DEBUG_RACE_A MP_DEBUG_RACE  // whose A turns the result talk's pages (default: the runner's)
#endif

void mpDebugRaceFrame(MpState* state) {
    MpDebug* debug = &state->debug;
    u32 t = debug->stageFrames;
    MarioActor* runner = MP_DEBUG_RACE == 1 ? state->player1 : state->player2;
    RaceManager* race;
    const Nerve* nerve;
    LiveActor* rail;
    f32 length, coord;
    TVec3f pos, dir;

    if (state->player1 == nullptr || state->player2 == nullptr || !MR::isExistSceneObj(SceneObj_RaceManager)) {
        debug->raceNerve = nullptr;
        debug->raceFrames = 0;
        debug->raceWon = 0;
        return;
    }
    race = MR::getSceneObj< RaceManager >(SceneObj_RaceManager);
    nerve = race->mSpine->getCurrentNerve();
    if (nerve == NERVE_RACE_GOAL) {
        debug->raceWon = 1;
    }
    if (nerve != debug->raceNerve) {
        debug->raceNerve = nerve;
        OSReport("[mp] race t=%u: nerve %p rank %lu of %lu, time %lu | p1 parked %d p2 parked %d split %d\n", t, nerve, race->mRank,
                 race->mRacerNum, race->mTime, state->player1Parked, state->player2Parked, state->split.active);
    }
    if (nerve != NERVE_RACE_RUNS || race->mPlayerRacer == nullptr) {
        debug->raceFrames = 0;
        return;
    }
    debug->raceFrames++;
    rail = race->mPlayerRacer;
    length = MR::getRailTotalLength(rail);
    coord = MR::calcNearestRailCoord(rail, runner->mPosition);
    if (debug->raceFrames % 60 == 0) {
        OSReport("[mp] race t=%u: player %d at %d of %d along the rail, rank %lu\n", t, MP_DEBUG_RACE, (int)coord, (int)length,
                 race->mRank);
    }
    if (debug->raceFrames < 60 || debug->raceFrames % 10 != 0 || runner->_934) {
        return;
    }
    if (coord > length - 6000.0f) {
        // Near the goal: where the judge has the player, and how far past
        // the goal's plane the runner is.
        TVec3f local;

        race->_FC.mult(runner->mPosition, local);
        OSReport("[mp] race t=%u: near the goal: runner at %d, judge at %d of %d, %d past the plane\n", t, (int)coord,
                 (int)race->mPlayerRacer->mRailCoord, (int)length, (int)local.z);
    }
    // The goal counts when the judge's place on the rail is within 100 of
    // its end and the player crosses the goal's plane there
    // (PlayerRacer::updateRacer): first 5 before the end (the judge, who
    // goes by the body's middle, then has the runner some 60 before it),
    // then across it. (The penguins' course is a ring: put past the end
    // from further back, the judge took the runner for being at the start
    // again.)
    if (coord >= length - 120.0f) {
        MR::calcRailPosAtCoord(&pos, rail, length);
        MR::calcRailDirectionAtCoord(&dir, rail, length);
        pos += dir * 300.0f;
    } else if (coord + MP_DEBUG_RACE_STEP >= length - 5.0f) {
        MR::calcRailPosAtCoord(&pos, rail, length - 5.0f);
    } else {
        MR::calcRailPosAtCoord(&pos, rail, coord + MP_DEBUG_RACE_STEP);
    }
    mpWarpPlayer(runner, pos);
    runner->getMario()->invalidateRelativePosition();
}

// After the Wii Remotes are read: once the race is over and its screens
// are through (the manager waits again), the runner's A every 50 frames
// (held 6): the pages of the host's talk about the result.
void mpDebugRaceInput() {
    MpDebug* debug = &mpState()->debug;
    u32* held = mpPadButtons(MP_DEBUG_RACE_A - 1);

    if (debug->raceWon && debug->raceNerve == NERVE_RACE_WAIT && held != nullptr && debug->stageFrames % 50 < 6) {
        held[1] |= KPAD_A;
        if (debug->stageFrames % 50 == 0) {
            held[2] |= KPAD_A;
        }
    }
}
#endif
#endif
