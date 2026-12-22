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
 * cutscene: the stage keeps running while the player who took the star is
 * bound to it. Either player takes stars (binds.cpp); the other one joins
 * in for a Power Star (they are put beside the one with the star and do
 * the same star-get animation, as a cutscene would pose them: the game's
 * "remote demo" state) and sits a Grand Star's long star-get out; so does
 * a partner who cannot join (dead, respawning, parked).
 * Player 2 dying then, with player 1 bound (not free to be respawned at),
 * started the game's miss, which replaces the star-get: the star was lost.
 *
 * So player 2 is parked (hidden, untouchable, not updated: player2.cpp)
 *   - from the first frame of every cutscene (DemoDirector::startDemo),
 *     before it freezes anyone, except conversations and the cutscenes a
 *     player starts (a power-up transformation is started by the
 *     transforming MarioActor and ended by that player's own update:
 *     parking player 2 there would freeze its cutscene forever);
 *   - from the moment player 1 takes a Grand Star
 *     (MR::requestGrandStarGetDemo), before the star-get's hit-stop, and
 *     for the whole star-get; for a Power Star only if player 2 cannot
 *     join in (see above);
 *   - while player 1 goes through the game's own miss (no respawn).
 * player2.cpp checks the same before each of player 2's updates (a
 * cutscene that started without passing the hooks below), and brings
 * player 2 back beside player 1 once player 1 plays again.
 *
 * Conversations are short and player 2 is often standing right there:
 * player 2 stays in the picture and listens, standing still and facing the
 * speaker (Mario's own talk state, which ignores the controls), and is free
 * again when the conversation ends. Either player starts conversations
 * (talk.cpp); the other one listens.
 */
#include "kamek.h"
#include "mp.hpp"
#include "Game/Demo/DemoDirector.hpp"
#include "Game/Demo/DemoSimpleCastHolder.hpp"
#include "Game/LiveActor/AllLiveActorGroup.hpp"
#include "Game/Player/Mario.hpp"
#include "Game/Player/MarioAccess.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Player/MarioHolder.hpp"
#include "Game/Player/MarioState.hpp"
#include "Game/Scene/GameSceneFunction.hpp"
#include "Game/Scene/SceneObjHolder.hpp"
#include "Game/Screen/ReplaceTagProcessor.hpp"
#include "Game/Util/ActorSensorUtil.hpp"
#include "Game/Util/CameraUtil.hpp"
#include "Game/Util/DemoUtil.hpp"
#include "Game/Util/EffectUtil.hpp"
#include "Game/Util/LiveActorUtil.hpp"
#include "Game/Util/PlayerUtil.hpp"
#include "Game/Util/ScreenUtil.hpp"
#include <revolution/os.h>
#include <cstring>

// The cutscene NPC conversations run as (TalkDirector::prepTalk,
// MR::startTalkingSequence). Shift-JIS, like the game's.
#define TALK_DEMO_NAME "会話"
// The explanation window's cutscene (InformationObserver::entry: a first
// transformation, 1-up, Life Mushroom...).
#define EXPLANATION_DEMO_NAME "初出表示"

// Player 1 is in the game's own miss (no respawn at the partner): the stage
// is about to restart. Player 1's nerve (LiveActor::isNerve's) is one of
// MarioActor's seven game-over nerves: GameOver, GameOverAbyss,
// GameOverAbyss2, GameOverFire, GameOverBlackHole, GameOverNonStop,
// GameOverSink. They lie in a row in the game's data, one word each, with
// nothing else between them (respawn.cpp's setNerveQuick): one compare.
static inline bool isPlayer1Miss(const MarioActor* player1) {
    return reinterpret_cast< u32 >(player1->mSpine->getCurrentNerve()) -
               reinterpret_cast< u32 >(&NrvMarioActor::MarioActorNrvGameOver::sInstance) <
           7 * 4;
}

// The running cutscene's starter (DemoDirector::_2C), or null when none
// runs.
static const NameObj* cutsceneStarter() {
    DemoDirector* director;

    if (!MR::isExistSceneObj(SceneObj_DemoDirector)) {
        return nullptr;
    }
    director = MR::getSceneObj< DemoDirector >(SceneObj_DemoDirector);
    return director->mIsActive ? director->_2C : nullptr;
}

// A cutscene player 2's own update started: their transformation (Bee,
// Boo, Fire, ... and the Life Mushroom: started by the MarioActor) or the
// explanation window of their first one (started by the InformationObserver
// from player 2's update).
static bool isPlayer2Cutscene(const NameObj* starter) {
    MpState* state = mpState();

    return starter != nullptr && (starter == state->player2 || starter == state->explainPlayer2);
}

// A running cutscene player 2 sits out: not a conversation, not started by
// a player, not an explanation window. The explanation window only holds
// the stage still under a text box (no camera, nothing moves): a player 2
// held with it keeps their place and ride (parked, a player 2 ahead on a
// manta ray lost the ray and came back beside player 1).
static bool isSitOutCutscene() {
    const NameObj* starter = cutsceneStarter();

    if (starter == nullptr || isPlayer2Cutscene(starter) || starter == MR::getMarioHolder()->getMarioActor()) {
        return false;
    }
    return !MR::isDemoActive(TALK_DEMO_NAME) && !MR::isDemoActive(EXPLANATION_DEMO_NAME);
}

// Replaces InformationObserver::entry's MR::requestStartDemoWithoutCinemaFrame
// (the first-time explanation of a form, the Life Mushroom, a 1-up...):
// remember whether player 2's update asked for it.
static bool requestExplanation(LiveActor* observer, const char* name, const Nerve* start, const Nerve* end) {
    mpState()->explainPlayer2 = mpState()->p2Context ? observer : nullptr;
    return MR::requestStartDemoWithoutCinemaFrame(observer, name, start, end);
}

kmCall(0x80365B88, requestExplanation);

// Replaces InformationObserver::exeDisp's MR::appearInformationMessage (the
// explanation window's text, with tags): player 2's explanation names
// player 2's character. The text's player name tag ("You transformed into
// Bee <name>!") is filled in each time the window is drawn, from
// MR::isPlayerLuigi, the save's character; for player 2's window the tags
// are filled in here once, as player 2 (talk.cpp answers MR::isPlayerLuigi
// with player 2's character inside player 2's context), and the window
// gets the plain text (the text box keeps a copy).
#define EXPLANATION_TEXT_MAX 512  // the longest English explanation is about 130 characters; French and Spanish not measured, and Replace has no limit

static void appearExplanation(const wchar_t* message, bool button, const LiveActor* observer) {
    MpState* state = mpState();
    wchar_t text[EXPLANATION_TEXT_MAX];
    bool context = state->p2Context;

    if (observer == state->explainPlayer2) {
        state->p2Context = true;
        ReplaceTagProcessor::Replace(text, message);
        state->p2Context = context;
        message = text;
    }
#ifdef MP_DEBUG
    OSReport("[mp] explanation window: player %d's\n", observer == state->explainPlayer2 ? 2 : 1);
#endif
    MR::appearInformationMessage(message, button);
}

// The observer is in r30 at both calls.
static asm void appearExplanationFromDisp(register const wchar_t*, register bool) {
    nofralloc
    mr r5, r30
    b appearExplanation
}

kmCall(0x80365C04, appearExplanationFromDisp);  // InformationObserver::exeDisp: MR::appearInformationMessage (the Life Mushroom's, Luigi save)
kmCall(0x80365C24, appearExplanationFromDisp);  // ... (every other explanation)

// Replace MarioActor::calcAnimInMovement's MR::zoomInTargetGameCamera and
// MR::zoomOutTargetGameCamera (a first transformation's camera: the game's
// camera, player 1's) when player 2's update runs it: player 2's
// transformation leaves player 1's camera alone (its event camera is
// dropped the same way, binds.cpp; player 2's chase camera keeps its
// distance).
static void zoomInTransformation() {
#ifdef MP_DEBUG
    OSReport("[mp] transformation camera zoom in: player %d's%s\n", mpState()->p2Context ? 2 : 1,
             mpState()->p2Context ? ", dropped" : "");
#endif
    if (!mpState()->p2Context) {
        MR::zoomInTargetGameCamera();
    }
}

static void zoomOutTransformation() {
#ifdef MP_DEBUG
    OSReport("[mp] transformation camera zoom out: player %d's%s\n", mpState()->p2Context ? 2 : 1,
             mpState()->p2Context ? ", dropped" : "");
#endif
    if (!mpState()->p2Context) {
        MR::zoomOutTargetGameCamera();
    }
}

kmCall(0x802B2780, zoomInTransformation);   // MarioActor::calcAnimInMovement: MR::zoomInTargetGameCamera
kmCall(0x802B2934, zoomOutTransformation);  // ... MR::zoomOutTargetGameCamera

// split.cpp: the screen stays split through player 2's conversations and
// the cutscenes player 2 started (their transformation: they watch it in
// their half; the world is held as the game holds it for the player).
bool mpSplitInCutscene() {
    return mpPlayer2Conversation() || isPlayer2Cutscene(cutsceneStarter());
}

const char* mpPlayer2Cutscene(const MarioActor* player1) {
    // Player 2 holds the stage's star: their star-get runs (or is about
    // to), and nothing takes them off it.
    if (mpPlayer2TakesStar() || mpState()->celebrating == mpState()->player2) {
        return nullptr;
    }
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
// "Player 2: Off", out of lives) stays as they are; one who waits for
// player 1 to settle after an earlier cutscene waits from the start again
// (a cutscene that holds every actor still runs no update of player 2's to
// tell).
void mpSitOut(const char* what) {
    MpState* state = mpState();

    if (state->player2 == nullptr || mpPlayer2TakesStar()) {
        return;
    }
    state->player1LandedFrames = 0;
    state->player1FreeFrames = 0;
    if (state->player2Parked) {
        return;
    }
    mpParkPlayer2(state->player2);
    mpLog("[mp] player 2 sits out the %s\n", what);
}

// Replaces DemoDirector::startDemo's call to
// DemoSimpleCastHolder::movementOnAllCasts. Every cutscene starts there,
// with the director already holding its starter and name.
// The actor a cutscene was started by, if it is one (the starter can be any
// NameObj).
static LiveActor* starterActor() {
    const NameObj* starter = cutsceneStarter();
    AllLiveActorGroup* group = MR::getAllLiveActorGroup();

    for (s32 i = 0; i < group->getObjNum(); i++) {
        if (static_cast< const NameObj* >(group->getActor(i)) == starter) {
            return group->getActor(i);
        }
    }
    return nullptr;
}

#define STARTER_FAR 5000.0f  // a starter this far from player 1 may be out of the game's camera's view

static void startDemoCasts(DemoSimpleCastHolder* casts) {
    MpState* state = mpState();

    casts->movementOnAllCasts();
    if (isSitOutCutscene()) {
        // A cutscene started by something near player 2 and far from
        // player 1 (a Gearmo's bomb game after Luigi's yes): once player 2
        // sits out (no split) it is in nobody's view, is clipped before its
        // next step (the one that would turn its clipping off, as the
        // Gearmo's does), and the cutscene never ended. Its clipping is
        // turned off here instead.
        LiveActor* starter = state->player1 != nullptr ? starterActor() : nullptr;
        if (starter != nullptr && starter->mPosition.squared(state->player1->mPosition) > STARTER_FAR * STARTER_FAR) {
            MR::invalidateClipping(starter);
            mpLog("[mp] a cutscene far from player 1 starts: its starter is kept running\n");
        }
        mpSitOut("cutscene");
    }
}

kmCall(0x800BA678, startDemoCasts);

// MR::requestPowerStarGetDemo / MR::requestGrandStarGetDemo (a single
// branch each to GameSceneFunction's): PowerStar::exeStageClearDemo's first
// step, as player 1 takes the star.
// The star-get starts: the player who did not take the star sits it out.
// Player 2 is parked as for a cutscene. Player 1, when player 2 took the
// star, is hidden, made untouchable and no longer updated (player2.cpp's
// movePlayer) until the stage ends with the star-get: the star plays it
// around player 2 (binds.cpp), and nothing may hurt or move player 1 under
// it (a miss would replace the star-get).
//
// A Power Star's star-get, celebrated by both: the partner is taken out of
// play as a cutscene takes player 1 (MarioAccess::readyRemoteDemo: no
// controls, no hits, animations from outside) and starts the star-get
// animation the star gives the player it holds; mpCelebrate keeps them
// beside that player.
#define CELEBRATE_SIDE 170.0f  // how far beside the player with the star

static bool startCelebration(MarioActor* partner, s32 index) {
    MpState* state = mpState();
    MpPlayerScope saved;

    if (partner == nullptr || state->respawnPending[index] || !partner->isEnableNerveChange() || partner->mHealth == 0 ||
        (index == 1 ? state->player2Parked : state->player1Parked)) {
        return false;
    }
    mpDropBind(partner);
    // The partner as "the player" (leaving restores whoever was).
    mpEnterPlayer2(&saved);
    if (index == 0) {
        MR::getMarioHolder()->mActor = partner;
        state->p2Context = false;
        gIsLuigi = state->player1Luigi;
    }
    state->p2NoCamera = true;
    MarioAccess::readyRemoteDemo();
    MR::startBckPlayer("PowerStarGet", static_cast< s32 >(0));
    mpLeavePlayer2(&saved);
    state->celebrating = partner;
    mpLog("[mp] player %d celebrates the star too\n", index + 1);
    return true;
}

// Before each player's update (player2.cpp): the celebrating partner
// stands beside the player with the star, turned the same way (that
// player's place and facing are the star's: the bind's base matrix).
void mpCelebrate(MarioActor* actor) {
    MpState* state = mpState();
    const MarioActor* taker = actor == state->player2 ? state->player1 : state->player2;
    f32 m[3][4];

    if (state->celebrating != actor || taker == nullptr) {
        return;
    }
    memcpy(m, taker->_EA5 ? taker->_EA8.mMtx : taker->getBaseMtx(), sizeof(m));
    m[0][3] += m[0][0] * CELEBRATE_SIDE;
    m[1][3] += m[1][0] * CELEBRATE_SIDE;
    m[2][3] += m[2][0] * CELEBRATE_SIDE;
    actor->forceSetBaseMtx(m);
}

static void startStarGet(bool grandStar) {
    MpState* state = mpState();
    MarioActor* player1 = state->player1;

    if (!mpPlayer2TakesStar()) {
        if (!grandStar) {
            mpRejoinForStar();  // player2.cpp: a player 2 still waiting after a cutscene joins first
        }
        if (grandStar || !startCelebration(mpActivePlayer2(), 1)) {
            mpSitOut("star get");
        }
        return;
    }
    if (!grandStar && startCelebration(player1, 0)) {
        return;
    }
    if (player1 != nullptr && !state->player1Parked) {
        mpDropBind(player1);
        player1->_482 = true;
        MR::forceDeleteEffectAll(player1);
        MR::invalidateHitSensors(player1);
        state->player1Parked = true;
        mpLog("[mp] player 2 takes the star: player 1 sits out the star get\n");
    }
}

static void requestPowerStarGetDemo() {
    startStarGet(false);
    GameSceneFunction::requestPowerStarGetDemo();
}

static void requestGrandStarGetDemo() {
    startStarGet(true);
    GameSceneFunction::requestGrandStarGetDemo();
}

kmBranch(0x803F84A0, requestPowerStarGetDemo);
kmBranch(0x803F84A4, requestGrandStarGetDemo);

// Player 2's conversation cutscene runs (talk.cpp): the screen stays split
// (split.cpp).
bool mpPlayer2Conversation() {
    return mpState()->talkPlayer2 && MR::isDemoActive(TALK_DEMO_NAME);
}

// (Defined at the end of the file: one copy for both players.)
static bool startListening(MarioActor* listener, const MarioActor* partner);

// Before each of player 1's updates (player2.cpp): while player 2 talks to
// a character in a conversation cutscene (talk.cpp), player 1 stands and
// faces the speaker, as player 2 does for player 1's conversations below.
void mpPlayer1Listens(MarioActor* player1, MarioActor* player2) {
    MpState* state = mpState();
    Mario* mario = player1->getMario();
    bool talking = mpPlayer2Conversation();

    if (talking && !state->player1Listening) {
        if (startListening(player1, player2)) {
            state->player1Listening = true;
        }
    } else if (!talking && state->player1Listening) {
        // (The talk can have ended as player 1's: player 2 was parked in
        // the middle of it, by a cutscene it started or a Wii Remote 2 that
        // dropped out, and the game then ended player 1's talk state itself.
        // Ending it a second time writes through a null pointer.)
        if (mario->isStatusActive(MarioStatus_Talk)) {
            mario->endTalk();
        }
        state->player1Listening = false;
    }
}

// Before each of player 2's updates (player2.cpp): during a conversation
// player 2 stands and faces the speaker, like player 1 (Mario::startTalk),
// once free to (on the ground, in no other state such as swimming or hurt,
// bound to nothing, alive), and lets go when it ends.
void mpFollowConversation(MarioActor* player2, MarioActor* player1) {
    Mario* mario = player2->getMario();
    bool talking = MR::isDemoActive(TALK_DEMO_NAME);
    bool listening = mario->isStatusActive(MarioStatus_Talk);

    if (talking && !listening) {
        startListening(player2, player1);
    } else if (!talking && listening) {
        mario->endTalk();
    }
}

// A player starts listening (Mario::startTalk, facing the speaker, or the
// partner), once free to: on the ground, in no other state, bound to
// nothing, alive. False: not yet.
static bool startListening(MarioActor* listener, const MarioActor* partner) {
    Mario* mario = listener->getMario();
    const LiveActor* speaker;

    if (listener->getMovementStates()._1 && mario->_97C == nullptr && listener->isEnableNerveChange() &&
        !listener->_934 && listener->mHealth > 0) {
        speaker = MR::getTalkingActor();
        mario->startTalk(speaker != nullptr ? speaker : partner);
        return true;
    }
    return false;
}
