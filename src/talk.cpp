/* Player 2 talks to characters.
 *
 * Talking goes through one object, TalkDirector. Each character (through
 * its TalkMessageCtrl) asks it every frame whether "the player" is near
 * enough (request), whether they pressed A (test) and to start (start);
 * the director then runs the conversation from its own update: text pages
 * on A, the talk camera, the player's talk pose, the "会話" cutscene, the
 * events a talk can trigger. All of it meant player 1 and Wii Remote 1:
 * player 2 could only listen (cutscenes.cpp).
 *
 * Now each talk is with one of the players:
 *   - before it starts, the player nearer to the character: the
 *     character's requests and the A test run with that player as "the
 *     player" (interaction.cpp's scope: position, Wii Remote, talk pose),
 *     and the "A" prompt shows above that player, in their half;
 *   - once started, the player who started it, until the director is idle
 *     again: its update runs as that player (their Wii Remote turns the
 *     pages, their talk pose ends with it).
 * The talk camera is the game's, so player 1's: player 1's conversations
 * show full screen under it, as before. Player 2's start no camera and the
 * screen stays split (split.cpp): player 2 sees the character through their
 * own camera, player 1 keeps their view. The other player listens: player
 * 2 as before, player 1 through mpPlayer1Listens (cutscenes.cpp).
 * The director keeps one candidate at a time: with the players at two
 * different characters, only one of them gets the "A" balloon.
 */
#include "kamek.h"
#include "mp.hpp"
#include "Game/LiveActor/LiveActor.hpp"
#include "Game/NPC/TalkDirector.hpp"
#include "Game/NPC/TalkMessageCtrl.hpp"
#include "Game/Player/MarioActor.hpp"
#include <revolution/os.h>

// TalkDirector's nerves while no conversation runs (US addresses).
#define TALK_NRV_WAIT reinterpret_cast< const Nerve* >(0x806A1880)  // NrvTalkDirector::TalkDirectorNrvWait::sInstance
#define TALK_NRV_PREP reinterpret_cast< const Nerve* >(0x806A1884)  // ... TalkDirectorNrvPrep (a candidate, A not pressed yet)

static inline bool isIdle(const TalkDirector* director) {
    return director->isNerve(TALK_NRV_WAIT) || director->isNerve(TALK_NRV_PREP);
}

// A talk with this character is, or would be, player 2's.
static bool isPlayer2Talk(const TalkMessageCtrl* ctrl) {
    MpState* state = mpState();
    MarioActor* player2 = mpActivePlayer2();
    const LiveActor* host;

    if (player2 == nullptr || state->player1 == nullptr) {
        return false;
    }
    if (state->talkBusy) {
        return state->talkPlayer2;
    }
    if (ctrl == nullptr || ctrl->mHostActor == nullptr || state->respawnPending[1] || !player2->isEnableNerveChange() ||
        player2->_934) {
        return false;
    }
    host = ctrl->mHostActor;
    return host->mPosition.squared(player2->mPosition) < host->mPosition.squared(state->player1->mPosition);
}

// Player 2 is "the player" for a part of their talk. The talk's cameras are
// not started (binds.cpp): the screen stays split through player 2's
// conversations, each half on its own camera.
static inline void enterTalk(MpPlayerScope* saved) {
    mpEnterPlayer2(saved);
    mpState()->p2NoCamera = true;
}

// Each original's first instruction (overwritten by the hooks below), then
// the rest of it.
static asm bool requestOriginal(register TalkDirector*, register TalkMessageCtrl*, register bool) {
    nofralloc
    stwu r1, -32(r1)
    lis r12, 0x8029
    ori r12, r12, 0xE924  // TalkDirector::request + 4
    mtctr r12
    bctr
}

static asm bool testOriginal(register TalkDirector*, register TalkMessageCtrl*, register bool, register bool) {
    nofralloc
    stwu r1, -32(r1)
    lis r12, 0x8029
    ori r12, r12, 0xEB70  // TalkDirector::test + 4
    mtctr r12
    bctr
}

static asm bool startOriginal(register TalkDirector*, register TalkMessageCtrl*, register bool, register bool,
                              register bool) {
    nofralloc
    stwu r1, -32(r1)
    lis r12, 0x8029
    ori r12, r12, 0xEC68  // TalkDirector::start + 4
    mtctr r12
    bctr
}

static asm void movementOriginal(register TalkDirector*) {
    nofralloc
    stwu r1, -16(r1)
    lis r12, 0x8029
    ori r12, r12, 0xE8F0  // TalkDirector::movement + 4
    mtctr r12
    bctr
}

// Replaces TalkDirector::request (a character offers its talk: near enough?).
static bool request(TalkDirector* director, TalkMessageCtrl* ctrl, bool force) {
    MpPlayerScope saved;
    bool result;

    if (!isPlayer2Talk(ctrl)) {
        return requestOriginal(director, ctrl, force);
    }
    enterTalk(&saved);
    result = requestOriginal(director, ctrl, force);
    mpLeavePlayer2(&saved);
    return result;
}

// Replaces TalkDirector::test (may the talk start: A pressed, player free?).
static bool test(TalkDirector* director, TalkMessageCtrl* ctrl, bool noCheck, bool inDemo) {
    MpPlayerScope saved;
    bool result;

    if (!isPlayer2Talk(ctrl)) {
        return testOriginal(director, ctrl, noCheck, inDemo);
    }
    enterTalk(&saved);
    result = testOriginal(director, ctrl, noCheck, inDemo);
    mpLeavePlayer2(&saved);
    return result;
}

// Replaces TalkDirector::start: the talk that starts here is with the
// player it was tested for.
static bool start(TalkDirector* director, TalkMessageCtrl* ctrl, bool noCheck, bool inDemo, bool playerTalk) {
    MpState* state = mpState();
    bool player2Talk = isPlayer2Talk(ctrl);
    bool wasIdle = isIdle(director);
    MpPlayerScope saved;
    bool result;

    if (player2Talk) {
        enterTalk(&saved);
    }
    result = startOriginal(director, ctrl, noCheck, inDemo, playerTalk);
    if (player2Talk) {
        mpLeavePlayer2(&saved);
    }
    if (result && wasIdle && !isIdle(director)) {
        state->talkBusy = true;
        state->talkPlayer2 = player2Talk;
        if (player2Talk) {
            OSReport("[mp] player 2 talks\n");
        }
    }
    return result;
}

// Replaces TalkDirector::movement: the conversation itself, and before
// one, the "A" prompt above the head of the player who could start it,
// through that player's camera (it is placed on screen from there).
static void movement(TalkDirector* director) {
    MpState* state = mpState();
    const TalkMessageCtrl* candidate = director->_40 != nullptr ? director->_40 : director->_3C;
    bool player2Talk = state->talkBusy ? state->talkPlayer2 && mpActivePlayer2() != nullptr
                                       : candidate != nullptr && isPlayer2Talk(candidate);
    bool player2View = player2Talk && state->split.active;
    MpPlayerScope saved;

    if (player2Talk) {
        enterTalk(&saved);
    }
    if (player2View) {
        mpUsePlayer2View();
    }
    movementOriginal(director);
    if (player2View) {
        mpUsePlayer1View();
    }
    if (player2Talk) {
        mpLeavePlayer2(&saved);
    }
    state->talkBusy = !isIdle(director);
    if (!state->talkBusy) {
        state->talkPlayer2 = false;
    }
}

kmBranch(0x8029E920, request);
kmBranch(0x8029EB6C, test);
kmBranch(0x8029EC64, start);
kmBranch(0x8029E8EC, movement);
