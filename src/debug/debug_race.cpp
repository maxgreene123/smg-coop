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
 * the race "race t=N: player W at D of L along the rail, rank R | judge at
 * J, p2 parked P". With MP_DEBUG_PAD2_GONE=2120 (p-race2-gone): player 2,
 * far ahead, is parked for two seconds; the judge goes back to player 1's
 * place meanwhile (J small, P 1), then follows player 2 to the goal again.
 * Pass: Race, then Demo and Goal with rank 1 (the runner came first:
 * respawn.cpp makes the judge follow the player further along), Rank and
 * the three wipes back to Wait; then the host's talk about the result, its
 * pages turned by the runner's A (every 50 frames); the screen comes back
 * with both players in play; no stage restart.
 *
 * MP_DEBUG_RACE_LOSE: the race lost. The runner stays at the start until a
 * racer of the game's (a penguin) is in ("race t=N: rank R of N"), then is
 * run to the goal as above: second at best. The host's talk about the
 * result (pages by the runner's A), then the game's retry: the stage
 * starts again ("race lost N: the stage starts again"). In the new try,
 * once player 1 has played 300 frames: "race lost N: again t=T: p1 ...
 * p2 parked P ..." and "test done: race lost". A Boo race the same: its
 * Boo comes in first; after its talk about the result the game's retry
 * (MR::forceKillPlayerByGroundRace, as the penguins' coach).
 *
 * MP_DEBUG_RACE_BOO (Boneyard, TeresaMario2DGalaxy scenario 1): both
 * players become Boos first, t=1100-1189, each once in play and in their
 * normal form ("race t=N: player P becomes a Boo (mode 6)"), before the
 * talk at t=1200. MP_DEBUG_RACE_BOO_WHO=1|2: only that player;
 * MP_DEBUG_RACE_BOO_GAP=N: player 2 N frames after player 1. (Two Boos at
 * once overflowed the Boo skin's draw buffer group: powerups.cpp.)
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
#include "Game/Player/MarioAccess.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Scene/SceneObjHolder.hpp"
#include "Game/Util/DemoUtil.hpp"
#include "Game/Util/EventUtil.hpp"
#include "Game/Util/RailUtil.hpp"
#include <revolution/os.h>

#ifndef MP_DEBUG_RACE_STEP
#define MP_DEBUG_RACE_STEP 2500.0f
#endif
#define NERVE_RACE_RUNS reinterpret_cast< const Nerve* >(0x806A0258)  // RaceManagerNrvRace
#define NERVE_RACE_GOAL reinterpret_cast< const Nerve* >(0x806A0260)  // RaceManagerNrvGoal
#define NERVE_RACE_WAIT reinterpret_cast< const Nerve* >(0x806A0238)  // RaceManagerNrvWait
#define KPAD_A 0x0800
#ifndef MP_DEBUG_RACE_BOO_WHO
#define MP_DEBUG_RACE_BOO_WHO 3  // MP_DEBUG_RACE_BOO: who becomes a Boo (1 player 1, 2 player 2, 3 both)
#endif
#ifndef MP_DEBUG_RACE_BOO_GAP
#define MP_DEBUG_RACE_BOO_GAP 0  // ... player 2 this many frames after player 1
#endif
#ifndef MP_DEBUG_RACE_A
#define MP_DEBUG_RACE_A MP_DEBUG_RACE  // whose A turns the result talk's pages (default: the runner's)
#endif

#ifdef MP_DEBUG_RACE_GHOST
#include "Game/LiveActor/AllLiveActorGroup.hpp"
#include "Game/LiveActor/HitSensor.hpp"
#include "Game/Scene/GameSceneFunction.hpp"
#include "Game/System/GameDataFunction.hpp"
#include "Game/Util/ActorSensorUtil.hpp"
#include "Game/Util/LiveActorUtil.hpp"
#include "Game/Util/SequenceUtil.hpp"

// Defaults: Honeyhive's Cosmic Mario race (HoneyBeeKingdomGalaxy, scenario
// 4): beside Cosmic Mario, inside the switch cube that brings him out, and
// the race's Power Star.
#ifndef MP_DEBUG_RACE_START_X
#define MP_DEBUG_RACE_START_X -330.0f
#define MP_DEBUG_RACE_START_Y -4700.0f
#define MP_DEBUG_RACE_START_Z 5030.0f
#endif
#ifndef MP_DEBUG_RACE_GOAL_X
#define MP_DEBUG_RACE_GOAL_X 3400.0f
#define MP_DEBUG_RACE_GOAL_Y -6780.0f
#define MP_DEBUG_RACE_GOAL_Z 2070.0f
#endif
#define GHOST_VTABLE 0x805A3038                                          // __vt__11GhostPlayer
#define GHOST_NRV_RUN reinterpret_cast< const Nerve* >(0x806A18BC)       // HostTypeNrvRun (Wait A0, WinDemo A4, LostDemo A8, PreStartDemo0-2 AC-B4, StartDemo B8)
#define GHOST_NRV_WIN reinterpret_cast< const Nerve* >(0x806A18A4)       // HostTypeNrvWinDemo: Cosmic Mario took the star
#define GHOST_STAR_FRAMES 240                                            // the test ends this long after the runner took the star

static LiveActor* findGhost() {
    AllLiveActorGroup* group = MR::getAllLiveActorGroup();

    for (s32 i = 0; i < group->getObjNum(); i++) {
        if (*reinterpret_cast< u32* >(group->getActor(i)) == GHOST_VTABLE) {
            return group->getActor(i);
        }
    }
    return nullptr;
}

/* MP_DEBUG_RACE_GHOST: a race against Cosmic Mario (GhostPlayer), run to
 * its end by player MP_DEBUG_RACE. t=1150 Cosmic Mario is found; t=1200
 * the runner is put at MP_DEBUG_RACE_START_X/_Y/_Z (his switch cube: he
 * comes out, the race's cutscene and count-down). Once he runs (Run nerve)
 * for 120 frames, every 30 frames the runner is put at the race's Power
 * Star (MP_DEBUG_RACE_GOAL_X/_Y/_Z) until they hold it. Logs: "race t=N:
 * Cosmic Mario nerve X" on each change, "player W takes the star",
 * "star-get demo" once it runs; GHOST_STAR_FRAMES later (or as the stage
 * ends) "test done: cosmic".
 * Pass: Run, the runner takes the star, Cosmic Mario's LostDemo (0x806a18a8)
 * and never WinDemo (0x806a18a4), the star-get with the partner celebrating.
 *
 * MP_DEBUG_RACE_P1_DOWN (with MP_DEBUG_RACE=2): from the first time the
 * runner is put at the star until they hold it, player 1's health is kept
 * at 0 (as in a damage animation at no health: "race t=N: player 1 at no
 * health"): player 1 cannot celebrate and sits the star-get out ("player 2
 * takes the star: player 1 sits out the star get"). Cosmic Mario's lost
 * state waits for the player's star-get animation (respawn.cpp: either
 * player's counts). Pass: as above, without "player 1 celebrates the star
 * too"; LostDemo still comes (before the fix he stayed in Run, 0x806a18bc).
 *
 * MP_DEBUG_RACE_LOSE: the run lost. The runner starts it (t=1200) and is
 * never put at the star: Cosmic Mario takes it (WinDemo, 0x806a18a4: "race
 * lost N: Cosmic Mario wins"), and the game's miss follows 180 frames
 * later (MR::forceKillPlayerByGhostRace: a retry kill). A comet's miss ends
 * at its "retry?" buttons: 700 frames after his win, with player 1 still
 * down, the test answers them as their Yes does ("race lost N: player 1 is
 * down: the comet's retry, yes"; again 500 frames later if need be). The
 * stage starts again ("race lost N: the stage starts again"); in the new
 * start nothing is done: once both players have been in play (player 1
 * free, no cutscene, player 2 not parked) for 300 frames in a row, "race
 * lost N: again t=T: in play 1 ..." and "test done: cosmic lost".
 */
static void ghostFrame(MpState* state) {
    MpDebug* debug = &state->debug;
    u32 t = debug->stageFrames;
    MarioActor* runner = MP_DEBUG_RACE == 1 ? state->player1 : state->player2;
    LiveActor* ghost;
    const Nerve* nerve;

    if (state->player1 == nullptr || state->player2 == nullptr) {
#ifdef MP_DEBUG_RACE_LOSE
        if (debug->raceWon && debug->raceLost) {
            OSReport("[mp] race lost %d: the stage starts again\n", debug->raceLost);
        }
#else
        if (debug->raceWon && debug->racePlayed < GHOST_STAR_FRAMES) {
            debug->racePlayed = GHOST_STAR_FRAMES;
            mpDebugTestDone("cosmic");
        }
#endif
        debug->raceGhost = nullptr;
        debug->raceNerve = nullptr;
        debug->raceFrames = 0;
        debug->raceWon = 0;
        debug->racePlayed = 0;
        return;
    }
#ifdef MP_DEBUG_RACE_LOSE
    // The new start after the lost run: both players in play?
    if (debug->raceLost && !debug->raceWon) {
        bool free = state->player1->isEnableNerveChange() && !MR::isDemoActive();
        bool inPlay = free && !state->player2Parked;

        debug->racePlayed = inPlay ? debug->racePlayed + 1 : 0;
        if (t % 100 == 0 || debug->racePlayed == 300) {
            OSReport("[mp] race lost %d: again t=%u: in play %d | p1 free %d (%d %d %d) | p2 parked %d hidden %d (%d %d %d), %d from p1\n",
                     debug->raceLost, t, inPlay, free, (int)state->player1->mPosition.x, (int)state->player1->mPosition.y,
                     (int)state->player1->mPosition.z, state->player2Parked, state->player2->_482,
                     (int)state->player2->mPosition.x, (int)state->player2->mPosition.y, (int)state->player2->mPosition.z,
                     (int)state->player2->mPosition.distance(state->player1->mPosition));
        }
        if (debug->racePlayed == 300) {
            mpDebugTestDone("cosmic lost");
        }
        return;
    }
#endif
    if (t == 1150) {
        debug->raceGhost = findGhost();
        OSReport("[mp] race: Cosmic Mario %p\n", debug->raceGhost);
    }
    if (t == 1200) {
        mpWarpPlayer(runner, TVec3f(MP_DEBUG_RACE_START_X, MP_DEBUG_RACE_START_Y, MP_DEBUG_RACE_START_Z));
        runner->getMario()->invalidateRelativePosition();
        OSReport("[mp] race t=%u: player %d put at the race's start (parked %d)\n", t, MP_DEBUG_RACE, state->player2Parked);
    }
    ghost = debug->raceGhost;
    if (ghost == nullptr) {
        return;
    }
    nerve = ghost->mSpine->getCurrentNerve();
    if (nerve != debug->raceNerve) {
        debug->raceNerve = nerve;
        OSReport("[mp] race t=%u: Cosmic Mario nerve %p dead %d | p1 parked %d p2 parked %d split %d\n", t, nerve,
                 MR::isDead(ghost), state->player1Parked, state->player2Parked, state->split.active);
    }
#ifdef MP_DEBUG_RACE_LOSE
    // Cosmic Mario took the star: the game's miss, then the comet's "retry?"
    // buttons (pointer buttons), answered as their Yes does.
    if (nerve == GHOST_NRV_WIN && !debug->raceWon) {
        debug->raceWon = 1;
        debug->raceLost++;
        debug->racePlayed = 0;
        OSReport("[mp] race lost %d: Cosmic Mario wins (p1 parked %d, p2 parked %d)\n", debug->raceLost, state->player1Parked,
                 state->player2Parked);
    }
    if (debug->raceWon) {
        debug->racePlayed++;
        if ((debug->racePlayed == 700 || debug->racePlayed == 1200) && !state->player1->isEnableNerveChange()) {
            OSReport("[mp] race lost %d: player 1 is down, lives %ld: the comet's retry, yes\n", debug->raceLost,
                     GameDataFunction::getPlayerLeft());
            MR::requestChangeStageAfterMiss();
        }
    }
    return;  // the runner is never put at the star
#endif
    if (!debug->raceWon && runner->_934 && runner->_924 != nullptr && runner->_924->isType(ATYPE_POWER_STAR_BIND)) {
        debug->raceWon = 1;
        OSReport("[mp] race t=%u: player %d takes the star\n", t, MP_DEBUG_RACE);
    }
    if (debug->raceWon) {
        bool demo = GameSceneFunction::isExecStageClearDemo();

        if (debug->racePlayed < GHOST_STAR_FRAMES) {
            if (debug->racePlayed == 0 || demo != (debug->raceRank != 0)) {
                OSReport("[mp] race t=%u: star-get demo %d\n", t, demo);
            }
            debug->raceRank = demo;  // (no race manager here: its slot)
            if (++debug->racePlayed == GHOST_STAR_FRAMES) {
                mpDebugTestDone("cosmic");
            }
        }
        return;
    }
    if (nerve != GHOST_NRV_RUN) {
        debug->raceFrames = 0;
        return;
    }
    debug->raceFrames++;
#ifdef MP_DEBUG_RACE_P1_DOWN
    // From the runner's first put at the star until they hold it: player 1
    // at no health (cutscenes.cpp: a partner at 0 does not celebrate).
    if (debug->raceFrames >= 120 && state->player1->mHealth != 0) {
        state->player1->mHealth = 0;
        OSReport("[mp] race t=%u: player 1 at no health (respawn pending %d)\n", t, state->respawnPending[0]);
    }
#endif
    if (debug->raceFrames >= 120 && debug->raceFrames % 30 == 0 && !runner->_934) {
        mpWarpPlayer(runner, TVec3f(MP_DEBUG_RACE_GOAL_X, MP_DEBUG_RACE_GOAL_Y, MP_DEBUG_RACE_GOAL_Z));
        runner->getMario()->invalidateRelativePosition();
        OSReport("[mp] race t=%u: player %d put at the star\n", t, MP_DEBUG_RACE);
    }
}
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

#ifdef MP_DEBUG_RACE_GHOST
    ghostFrame(state);
    return;
#endif
#ifdef MP_DEBUG_RACE_BOO
    // Boneyard's race is run as Boo Mario (its host's talk asks for the
    // form; its course floats over the void): each player in their normal
    // form and in play becomes a Boo (the first-time explanation counted as
    // seen), t=1100-1189.
    if (state->player1 != nullptr && state->player2 != nullptr && t >= 1100 && t < 1190) {
        if (t == 1100) {
            MR::onGameEventFlagTeresaMarioAtFirst();
        }
        if ((MP_DEBUG_RACE_BOO_WHO & 1) && state->player1->mPlayerMode == 0 && state->player1->isEnableNerveChange()) {
            MarioAccess::changeItemStatus(3);  // 3: Boo (outside any scope: player 1)
            OSReport("[mp] race t=%u: player 1 becomes a Boo (mode %u)\n", t, state->player1->mPlayerMode);
        }
        if ((MP_DEBUG_RACE_BOO_WHO & 2) && t >= 1100 + MP_DEBUG_RACE_BOO_GAP && state->player2->mPlayerMode == 0 && !state->player2Parked &&
            state->player2->isEnableNerveChange()) {
            mpActAsPlayer2(MarioAccess::changeItemStatus, 3);
            OSReport("[mp] race t=%u: player 2 becomes a Boo (mode %u)\n", t, state->player2->mPlayerMode);
        }
    }
#endif
    if (state->player1 == nullptr || state->player2 == nullptr || !MR::isExistSceneObj(SceneObj_RaceManager)) {
        if (debug->raceWon && debug->raceLost) {
            OSReport("[mp] race lost %d: the stage starts again\n", debug->raceLost);
        }
        debug->raceNerve = nullptr;
        debug->raceFrames = 0;
        debug->raceWon = 0;
        debug->raceRank = 0;
        debug->racePlayed = 0;
        return;
    }
    race = MR::getSceneObj< RaceManager >(SceneObj_RaceManager);
    nerve = race->mSpine->getCurrentNerve();
    if (nerve == NERVE_RACE_GOAL && !debug->raceWon) {
        debug->raceWon = 1;
        if (race->mRank != 1) {
            debug->raceLost++;
        }
    }
#ifdef MP_DEBUG_RACE_LOSE
    // The new try after the lost race: both players in play?
    if (debug->raceLost && !debug->raceWon) {
        bool free = state->player1->isEnableNerveChange() && !MR::isDemoActive();

        debug->racePlayed = free ? debug->racePlayed + 1 : 0;
        if (t % 100 == 0 || debug->racePlayed == 300) {
            OSReport("[mp] race lost %d: again t=%u: p1 free %d (%d %d %d) | p2 parked %d hidden %d (%d %d %d), %d from p1\n",
                     debug->raceLost, t, free, (int)state->player1->mPosition.x, (int)state->player1->mPosition.y,
                     (int)state->player1->mPosition.z, state->player2Parked, state->player2->_482,
                     (int)state->player2->mPosition.x, (int)state->player2->mPosition.y, (int)state->player2->mPosition.z,
                     (int)state->player2->mPosition.distance(state->player1->mPosition));
        }
        if (debug->racePlayed == 300) {
            mpDebugTestDone("race lost");
        }
        return;
    }
#endif
    if (race->mRank != debug->raceRank) {
        debug->raceRank = race->mRank;
        OSReport("[mp] race t=%u: rank %lu of %lu, time %lu\n", t, race->mRank, race->mRacerNum, race->mTime);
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
        OSReport("[mp] race t=%u: player %d at %d of %d along the rail, rank %lu | judge at %d, p2 parked %d\n", t, MP_DEBUG_RACE,
                 (int)coord, (int)length, race->mRank, (int)race->mPlayerRacer->mRailCoord, state->player2Parked);
    }
    if (debug->raceFrames < 60 || debug->raceFrames % 10 != 0 || runner->_934) {
        return;
    }
#ifdef MP_DEBUG_RACE_LOSE
    if (race->mRank == 0) {
        return;  // a racer of the game's comes in first
    }
#endif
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
