/* MP_DEBUG_GATEWAY (debug builds, -D MP_DEBUG_STAGE=HeavensDoorGalaxy): the
 * story of the Gateway Galaxy's first visit, without playing its bunny
 * chase: the opening with the Luma, the tower rising, Rosalina handing the
 * Luma over (the spin), the explanation window. On a real Wii the game
 * crashed in the hand-over (2026-12-10).
 *
 * All of it is one "time keep" cutscene of the game, entered at a named
 * part each time ("チコガイドデモ": the Luma guide). The test enters the
 * parts as the game's actors do:
 *   step 0  the opening runs by itself (A held now and then for its talks)
 *   step 1  player 1 free for FREE_FRAMES: the part "高楼出現[デモ]" (the
 *           tower appears), as RunawayTico::exeWhiteIn starts it once the
 *           three bunnies are caught
 *   step 2  free again: player 1 is put beside Rosalina; she starts the
 *           part "スピンゲット[デモ1]" herself (RosettaDemoHeavensDoor1::exeWait)
 *   step 3  free again: "test done: gateway"
 * Lines "gateway: ..." say each step; the cutscene lines of every debug
 * build ("cutscene starts", "cutscene ends") and "spin permission 1" lie
 * between them. A step whose cutscene does not start within WAIT_FRAMES
 * ends the test with "gateway: no cutscene at step N".
 *
 * MP_DEBUG_GATEWAY=2: instead of the tower, the bunny (DemoRabbit) is put
 * in the state it has at the end of its lead, waiting for "the player" to
 * come near and start the chase, and player 2 is put 300 beside it (player
 * 1 stays where they are). A pass: a cutscene starts
 * ("gateway: player 2 beside the bunny ...", then "cutscene starts"), and
 * the test ends when player 1 is free again. (Without talk.cpp's hook, as
 * in the game: "no cutscene at step 1".)
 *
 * MP_DEBUG_GATEWAY=3: the same, and then player 2 plays the bunnies' game
 * (interaction.cpp's giveToRabbit): each time player 1 is free, a bunny is
 * brought out of hiding and player 2 is put at it until it is caught.
 * Player 1 stands at the start. Lines "gateway: bunny ..."; the end when
 * all are caught and the last cutscene is over:
 *   [mp] gateway: 3 of 3 bunnies caught, all by player 2: ...
 */
#include "kamek.h"
#include "mp.hpp"

#ifdef MP_DEBUG
#ifndef MP_DEBUG_GATEWAY
void mpDebugGatewayFrame(MpState*) {
}

void mpDebugGatewayInput() {
}
#else
#include "Game/LiveActor/AllLiveActorGroup.hpp"
#include "Game/LiveActor/Spine.hpp"
#include "Game/NPC/RunawayRabbit.hpp"
#include "Game/Player/Mario.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Player/MarioHolder.hpp"
#include "Game/Scene/SceneObjHolder.hpp"
#include "Game/Util/DemoUtil.hpp"
#include "Game/Util/LiveActorUtil.hpp"
#include "Game/Util/ObjUtil.hpp"
#include "Game/Util/SceneUtil.hpp"
#include <revolution/os.h>

#define FREE_FRAMES 180
#define WAIT_FRAMES 900
#define VTABLE_RUNAWAY_TICO 0x8059F034  // __vt__11RunawayTico
#define VTABLE_ROSETTA 0x8059DF78       // __vt__7Rosetta
#define VTABLE_DEMO_RABBIT 0x8059B1E8   // __vt__10DemoRabbit
#define NERVE_RABBIT_GOAL 0x806A1318    // NrvDemoRabbit::DemoRabbitNrvGoal::sInstance
#define VTABLE_RABBIT_COLLECT 0x8059ED94  // __vt__20RunawayRabbitCollect
#define NERVE_RABBIT_RUNAWAY 0x806A158C   // NrvRunawayRabbit::RunawayRabbitNrvRunaway::sInstance

static MarioActor* stagePlayer1() {
    if (!MR::isExistSceneObj(SceneObj_MarioHolder) || !MR::isEqualSceneName("Game") || MR::isStageFileSelect()) {
        return nullptr;
    }
    return MR::getMarioHolder()->getMarioActor();
}

static LiveActor* findActor(u32 vtable) {
    AllLiveActorGroup* group = MR::getAllLiveActorGroup();

    for (s32 i = 0; i < group->getObjNum(); i++) {
        LiveActor* actor = group->getActor(i);
        if (*reinterpret_cast< u32* >(actor) == vtable) {
            return actor;
        }
    }
    return nullptr;
}

#if MP_DEBUG_GATEWAY == 3
// The bunnies' game, played by player 2. True: it is over.
static bool chaseBunnies(MpState* state, MarioActor* player1) {
    MpDebug* debug = &state->debug;
    const u8* collect = reinterpret_cast< const u8* >(findActor(VTABLE_RABBIT_COLLECT));
    RunawayRabbit** rabbits;
    s32 total;
    s32 caught;

    if (collect == nullptr) {
        return false;
    }
    rabbits = *reinterpret_cast< RunawayRabbit** const* >(collect + 0x90);
    caught = *reinterpret_cast< const s32* >(collect + 0xA4);
    total = *reinterpret_cast< const s32* >(collect + 0xA8);
    if (static_cast< u32 >(caught) != debug->mapobjCount[1]) {
        debug->mapobjCount[1] = caught;
        OSReport("[mp] gateway: bunny caught: %d of %d\n", (int)caught, (int)total);
    }
    debug->mapobjCount[2] = MR::isDemoActive() ? debug->mapobjCount[2] + 1 : 0;
    if (debug->mapobjCount[2] == 60 && debug->mapobjTarget != nullptr) {
        OSReport("[mp] gateway: in its cutscene: player 1 %d away from it, player 2 parked %d\n",
                 (int)player1->mPosition.distance(debug->mapobjTarget->mPosition), state->player2Parked);
    }
    if (caught == total && debug->gateFree >= FREE_FRAMES) {
        OSReport("[mp] gateway: %d of %d bunnies caught, all by player 2: player 1 free, player 2 parked %d\n", (int)caught, (int)total,
                 state->player2Parked);
        return true;
    }
    if (debug->gateFree < 60 || state->player2Parked) {
        return false;
    }
    for (s32 i = 0; i < *reinterpret_cast< const s32* >(collect + 0x94); i++) {
        RunawayRabbit* rabbit = rabbits[i];

        if (!rabbit->mIsActive || rabbit->isCaught() || MR::isDead(rabbit)) {
            continue;
        }
        if (reinterpret_cast< u32 >(rabbit->mSpine->getCurrentNerve()) != NERVE_RABBIT_RUNAWAY) {
            if (debug->mapobjTarget != rabbit) {
                debug->mapobjTarget = rabbit;
                rabbit->startRunnaway();
                OSReport("[mp] gateway: bunny %d comes out at (%d %d %d), player 1 %d away\n", (int)i, (int)rabbit->mPosition.x,
                         (int)rabbit->mPosition.y, (int)rabbit->mPosition.z, (int)player1->mPosition.distance(rabbit->mPosition));
            }
        } else if (debug->frame % 10 == 0) {
            debug->mapobjTarget = rabbit;
            mpWarpPlayer(state->player2, rabbit->mPosition);
            state->landingFrames = 0;
        }
        break;
    }
    return false;
}
#endif

void mpDebugGatewayFrame(MpState* state) {
    MpDebug* debug = &state->debug;
    MarioActor* player1 = stagePlayer1();
    LiveActor* actor;
    bool demo;

    if (player1 == nullptr || player1->getMario() == nullptr || debug->gateStep > 3) {
        return;
    }
    demo = MR::isDemoActive();
    if (demo) {
        debug->gateDemo = true;
    }
    debug->gateFrames++;
    debug->gateFree = (player1->getMovementStates()._1 && !player1->_482 && !demo && !MR::isStageStateScenarioOpeningCamera())
                          ? debug->gateFree + 1
                          : 0;
    if (!debug->gateDemo) {
        // The step's cutscene has not started yet.
        if (debug->gateFrames > WAIT_FRAMES) {
            OSReport("[mp] gateway: no cutscene at step %d\n", debug->gateStep);
            debug->gateStep = 4;
            mpDebugTestDone("gateway");
        }
        return;
    }
#if MP_DEBUG_GATEWAY == 3
    if (debug->gateStep == 2) {
        if (chaseBunnies(state, player1)) {
            debug->gateStep = 4;
            mpDebugTestDone("gateway 3");
        }
        return;
    }
#endif
    if (debug->gateFree < FREE_FRAMES) {
        return;
    }
    debug->gateFree = 0;
    debug->gateFrames = 0;
    debug->gateDemo = false;
    switch (debug->gateStep++) {
    case 0:
#if MP_DEBUG_GATEWAY == 2 || MP_DEBUG_GATEWAY == 3
        actor = findActor(VTABLE_DEMO_RABBIT);
        if (actor == nullptr || state->player2 == nullptr) {
            OSReport("[mp] gateway: no bunny (%p) or no player 2\n", actor);
            break;
        }
        OSReport("[mp] gateway: player 2 beside the bunny at (%d %d %d), dead %d, player 1 %d away\n", (int)actor->mPosition.x,
                 (int)actor->mPosition.y, (int)actor->mPosition.z, MR::isDead(actor),
                 (int)player1->mPosition.distance(actor->mPosition));
        // The bunny as it is once it has led the players to its goal: it
        // waits there for "the player" to come near (DemoRabbit::exeGoal).
        actor->setNerve(reinterpret_cast< const Nerve* >(NERVE_RABBIT_GOAL));
        {
            TVec3f pos = actor->mPosition;
            pos += state->player2->getMario()->mSideVec * 300.0f;
            mpWarpPlayer(state->player2, pos);
        }
        debug->gateStep = 2;  // then: the end, once player 1 is free again
        break;
#endif
        actor = findActor(VTABLE_RUNAWAY_TICO);
        OSReport("[mp] gateway: the opening is over (player 2 parked %d): the tower's part, started by %p\n", state->player2Parked,
                 actor);
        MR::startTimeKeepDemoMarioPuppetable(actor != nullptr ? actor : player1, "チコガイドデモ", "高楼出現[デモ]");
        break;
    case 1:
        actor = findActor(VTABLE_ROSETTA);
        if (actor == nullptr) {
            OSReport("[mp] gateway: no Rosalina\n");
            break;
        }
        OSReport("[mp] gateway: the tower is up (player 2 parked %d): player 1 to Rosalina at (%d %d %d), dead %d\n",
                 state->player2Parked, (int)actor->mPosition.x, (int)actor->mPosition.y, (int)actor->mPosition.z, MR::isDead(actor));
        {
            TVec3f pos = actor->mPosition;
            pos -= player1->getAirGravityVec() * 50.0f;
            pos += player1->getMario()->mSideVec * 250.0f;
            mpWarpPlayer(player1, pos);
        }
        break;
    case 2:
        OSReport("[mp] gateway: the last cutscene is over: may spin p1 %d p2 %d, player 2 parked %d\n", player1->_EEB,
                 state->player2 != nullptr ? state->player2->_EEB : -1, state->player2Parked);
        mpDebugTestDone("gateway");
        break;
    }
}

void mpDebugGatewayInput() {
    const MpDebug* debug = &mpState()->debug;

    // Talks, letters and explanation windows: A held for 5 frames in every 40.
    if (stagePlayer1() != nullptr && MR::isDemoActive() && debug->frame % 40 < 5) {
        u32* words = mpPadButtons(0);

        if (words != nullptr) {
            words[1] |= KPAD_A;
            if (debug->frame % 40 == 0) {
                words[2] |= KPAD_A;
            }
        }
    }
}
#endif
#endif
