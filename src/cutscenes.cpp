/* Player 2 in cutscenes, conversations and the star-get.
 *
 * A cutscene (DemoDirector, started by MR::tryStartDemo*, requestStartDemo*,
 * the time-keep demos: boss intros and phase changes, switch cutscenes,
 * star appearances...) stops the scene in one of three ways:
 *   - most stop every actor, both players included: player 2 would stand
 *     frozen wherever they were, visible in the shots;
 *   - "Mario puppetable" ones (the cutscene moves player 1: Dino Piranha,
 *     Bouldergeist, Bowser...) keep the players moving: player 2 would run
 *     around on Wii Remote 2 in a frozen world;
 *   - conversations (the "会話" cutscene) only stop enemies.
 * Many of them end with player 1 somewhere new (into a boss arena, onto
 * Bowser's next planet, through Tarantox's gate), and drive "the player"
 * (player 1) with animations and positions meant for one player.
 * The star-get (GameScene's PowerStarGet / GrandStarGet nerves) is not a
 * cutscene: the stage keeps running while player 1 is bound to the star.
 * Player 2 dying then, with player 1 bound (not free to be respawned at),
 * started the game's miss, which replaces the star-get: the star was lost.
 *
 * So player 2 is parked (hidden, untouchable, not updated: player2.cpp)
 *   - from the first frame of every cutscene (DemoDirector::startDemo),
 *     before it freezes anyone, except conversations and the cutscenes a
 *     player starts (a power-up transformation is started by the
 *     transforming MarioActor and ended by that player's own update:
 *     parking player 2 there would freeze its cutscene forever);
 *   - from the moment player 1 takes a star (MR::requestPowerStarGetDemo,
 *     MR::requestGrandStarGetDemo), before the star-get's hit-stop, and for
 *     the whole star-get;
 *   - while player 1 goes through the game's own miss (no respawn).
 * player2.cpp checks the same before each of player 2's updates (a
 * cutscene that started without passing the hooks below), and brings
 * player 2 back beside player 1 once player 1 plays again.
 *
 * Conversations are short and player 2 is often standing right there:
 * player 2 stays in the picture and listens, standing still and facing the
 * speaker (Mario's own talk state, which ignores the controls), and is free
 * again when the conversation ends. Only the game's player starts
 * conversations (TalkDirector reads player 1's position and Wii Remote 1).
 */
#include "kamek.h"
#include "mp.hpp"
#include "Game/Demo/DemoDirector.hpp"
#include "Game/Demo/DemoSimpleCastHolder.hpp"
#include "Game/Player/Mario.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Player/MarioHolder.hpp"
#include "Game/Player/MarioState.hpp"
#include "Game/Scene/GameSceneFunction.hpp"
#include "Game/Scene/SceneObjHolder.hpp"
#include "Game/Util/DemoUtil.hpp"
#include <revolution/os.h>

// The cutscene NPC conversations run as (TalkDirector::prepTalk,
// MR::startTalkingSequence). Shift-JIS, like the game's.
#define TALK_DEMO_NAME "会話"

// Player 1 is in the game's own miss (no respawn at the partner): the stage
// is about to restart.
static bool isPlayer1Miss(const MarioActor* player1) {
    return player1->isNerve(&NrvMarioActor::MarioActorNrvGameOver::sInstance) ||
           player1->isNerve(&NrvMarioActor::MarioActorNrvGameOverAbyss::sInstance) ||
           player1->isNerve(&NrvMarioActor::MarioActorNrvGameOverAbyss2::sInstance) ||
           player1->isNerve(&NrvMarioActor::MarioActorNrvGameOverFire::sInstance) ||
           player1->isNerve(&NrvMarioActor::MarioActorNrvGameOverBlackHole::sInstance) ||
           player1->isNerve(&NrvMarioActor::MarioActorNrvGameOverNonStop::sInstance) ||
           player1->isNerve(&NrvMarioActor::MarioActorNrvGameOverSink::sInstance);
}

// A running cutscene player 2 sits out: not a conversation, not started by
// a player (DemoDirector::_2C is the cutscene's starter).
static bool isSitOutCutscene() {
    DemoDirector* director;
    const NameObj* starter;

    if (!MR::isExistSceneObj(SceneObj_DemoDirector)) {
        return false;
    }
    director = MR::getSceneObj< DemoDirector >(SceneObj_DemoDirector);
    starter = director->_2C;
    if (!director->mIsActive || starter == mpState()->player2 || starter == MR::getMarioHolder()->getMarioActor()) {
        return false;
    }
    return !MR::isDemoActive(TALK_DEMO_NAME);
}

const char* mpPlayer2Cutscene(const MarioActor* player1) {
    if (GameSceneFunction::isExecStageClearDemo()) {
        return "star get";
    }
    if (isSitOutCutscene()) {
        return "cutscene";
    }
    if (isPlayer1Miss(player1)) {
        return "miss";
    }
    return nullptr;
}

// Park player 2 (player2.cpp then keeps them at player 1 until player 1 has
// settled again). A player 2 already parked (stage intro, fly-in, travel,
// "Player 2: Off", out of lives) stays as they are.
void mpSitOut(const char* what) {
    MpState* state = mpState();

    if (state->player2 == nullptr || state->player2Parked) {
        return;
    }
    mpParkPlayer2(state->player2);
    state->player1LandedFrames = 0;
    OSReport("[mp] player 2 sits out the %s\n", what);
}

// Replaces DemoDirector::startDemo's call to
// DemoSimpleCastHolder::movementOnAllCasts. Every cutscene starts there,
// with the director already holding its starter and name.
static void startDemoCasts(DemoSimpleCastHolder* casts) {
    casts->movementOnAllCasts();
    if (isSitOutCutscene()) {
        mpSitOut("cutscene");
    }
}

kmCall(0x800BA678, startDemoCasts);

// MR::requestPowerStarGetDemo / MR::requestGrandStarGetDemo (a single
// branch each to GameSceneFunction's): PowerStar::exeStageClearDemo's first
// step, as player 1 takes the star.
static void requestPowerStarGetDemo() {
    mpSitOut("star get");
    GameSceneFunction::requestPowerStarGetDemo();
}

static void requestGrandStarGetDemo() {
    mpSitOut("star get");
    GameSceneFunction::requestGrandStarGetDemo();
}

kmBranch(0x803F84A0, requestPowerStarGetDemo);
kmBranch(0x803F84A4, requestGrandStarGetDemo);

// Before each of player 2's updates (player2.cpp): during a conversation
// player 2 stands and faces the speaker, like player 1 (Mario::startTalk),
// once free to (on the ground, in no other state such as swimming or hurt,
// bound to nothing, alive), and lets go when it ends.
void mpFollowConversation(MarioActor* player2, MarioActor* player1) {
    Mario* mario = player2->getMario();
    bool talking = MR::isDemoActive(TALK_DEMO_NAME);
    bool listening = mario->isStatusActive(MarioStatus_Talk);
    const LiveActor* speaker;

    if (talking && !listening) {
        if (player2->getMovementStates()._1 && mario->_97C == nullptr && player2->isEnableNerveChange() &&
            !player2->_934 && player2->mHealth > 0) {
            speaker = MR::getTalkingActor();
            mario->startTalk(speaker != nullptr ? speaker : player1);
        }
    } else if (!talking && listening) {
        mario->endTalk();
    }
}
