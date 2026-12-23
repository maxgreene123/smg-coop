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
 *     pages, their talk pose ends with it). A short talk (a balloon a
 *     character shows by itself as a player comes near) holds nobody: it
 *     does not count as a talk here, so it does not keep the other player
 *     from theirs.
 * The talk camera is the game's, so player 1's: player 1's conversations
 * show full screen under it, as before. Player 2's start no camera and the
 * screen stays split (split.cpp): player 2 sees the character through their
 * own camera, player 1 keeps their view. The other player listens: player
 * 2 as before, player 1 through mpPlayer1Listens (cutscenes.cpp).
 *
 * The director keeps one candidate at a time (and one "A" prompt, above its
 * player). With the players at two different characters the mod keeps a
 * second slot for the other player:
 *   - each request is noted for the player it runs as: per player, the
 *     nearest character in talk range (talkNext), turned once a frame, after
 *     the director's movement, into the other player's slot (talkOther:
 *     their character, when it is not the director's candidate);
 *   - a second "A" prompt (an IconAButton the mod adds when the director is
 *     made) shows above that player, in their half: placed by the game's own
 *     code for its prompt (TalkStateNormal::updateButton, as that player,
 *     through their camera), open by the game's rule for it;
 *   - that player's A press, as the character's request comes, makes the
 *     character the director's candidate (the old one let go as exePrep lets
 *     a lost one go): the game's request then says yes, and the character's
 *     own start call tests A as that player and starts the talk.
 * One conversation runs at a time: while it runs there is no second slot.
 */
#include "kamek.h"
#include "mp.hpp"
#include "Game/Util/GamePadUtil.hpp"
#include "Game/LiveActor/LiveActor.hpp"
#include "Game/NPC/TalkDirector.hpp"
#include "Game/NPC/TalkMessageCtrl.hpp"
#include "Game/NPC/TalkMessageInfo.hpp"
#include "Game/NPC/TalkState.hpp"
#include "Game/NPC/TalkSupportPlayerWatcher.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Screen/IconAButton.hpp"
#include "Game/Util/LayoutUtil.hpp"
#include "Game/Util/EventUtil.hpp"
#include "Game/Util/PlayerUtil.hpp"
#include <revolution/os.h>
#ifdef MP_DEBUG
#include <JSystem/JKernel/JKRHeap.hpp>
#endif

// TalkDirector's nerves while no conversation runs (US addresses).
#define TALK_NRV_WAIT reinterpret_cast< const Nerve* >(0x806A1880)  // NrvTalkDirector::TalkDirectorNrvWait::sInstance
#define TALK_NRV_PREP reinterpret_cast< const Nerve* >(0x806A1884)  // ... TalkDirectorNrvPrep (a candidate, A not pressed yet)

// TalkMessageInfo::mTalkType values (TalkMessageInfo::isNormalTalk...).
#define TALK_TYPE_NORMAL 0
#define TALK_TYPE_COMPOSE 3

static inline bool isIdle(const TalkDirector* director) {
    return director->isNerve(TALK_NRV_WAIT) || director->isNerve(TALK_NRV_PREP);
}

// A talk holds a player: past the waiting nerves, and not a short talk (a
// balloon a character shows by itself, which holds nobody and gives way to
// the next candidate).
static bool isTalking(const TalkDirector* director) {
    return !isIdle(director) && director->mTalkState != nullptr &&
           !TalkFunction::isShortTalk(director->mTalkState->_04);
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

// The other player pressed A at their character: it becomes the director's
// candidate. The old one is let go as exePrep lets a lost one go (its
// state's prep closes the game's prompt and a compose balloon), or a short
// talk's balloon (the director is past Prep) closed and ended as exeTalk and
// exeNext end a lost one; the new one taken as request takes one in Wait.
static void takeTalk(TalkDirector* director, TalkMessageCtrl* ctrl) {
    TalkState* old = director->mTalkState;

    if (old != nullptr) {
        if (isIdle(director)) {
            old->prep(nullptr);
        } else {
            old->clos();
            director->termTalk();
        }
        old->_04->_18 = 0;  // TalkFunction::onTalkStateNone
    }
    director->mMsgCtrl = ctrl;
    director->_3C = ctrl;
    director->_40 = ctrl;
    director->mTalkState = director->initState(ctrl);
    director->setNerve(TALK_NRV_PREP);
    mpState()->talkOther = nullptr;
#ifdef MP_DEBUG
    OSReport("[mp] player %d takes the talk director with A\n", mpState()->talkOtherPlayer + 1);
#endif
}

// A character offering its talk to "the player" (the one it runs as): the
// nearest one in talk range is noted for that player. Only talks started
// with A (normal and compose talks: the ones with the game's "A" prompt).
static void noteTalk(TalkDirector* director, TalkMessageCtrl* ctrl, bool player2Talk) {
    MpState* state = mpState();
    s32 player = player2Talk ? 1 : 0;
    u8 type = TalkFunction::getMessageInfo(ctrl)->mTalkType;
    f32 distance;

    if ((type != TALK_TYPE_NORMAL && type != TALK_TYPE_COMPOSE) || director->isInvalidTalk() ||
        MR::isPlayerElementModeHopper() || !ctrl->isNearPlayer(ctrl->mTalkDistance)) {
        return;
    }
    distance = ctrl->mHostActor->mPosition.squared(*MR::getPlayerPos());
    if (state->talkNext[player] == nullptr || distance < state->talkNextDistance[player]) {
        state->talkNext[player] = ctrl;
        state->talkNextDistance[player] = distance;
    }
}

// Replaces TalkDirector::request (a character offers its talk: near enough?).
static bool request(TalkDirector* director, TalkMessageCtrl* ctrl, bool force) {
    MpState* state = mpState();
    bool player2Talk = isPlayer2Talk(ctrl);
    // That player's own Wii Remote (in player 2's scope remotes 1 and 2 swap).
    bool take = ctrl == state->talkOther && (mpPadTrigger(state->talkOtherPlayer ^ state->p2Context) & KPAD_A) &&
                !state->talkBusy;
    MpPlayerScope saved;
    bool result;

    if (player2Talk) {
        enterTalk(&saved);
    }
    if (take) {
        takeTalk(director, ctrl);
    }
    result = requestOriginal(director, ctrl, force);
    if (!force && !state->talkBusy && mpActivePlayer2() != nullptr) {
        noteTalk(director, ctrl, player2Talk);
    }
    if (player2Talk) {
        mpLeavePlayer2(&saved);
    }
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
    if (result && wasIdle && isTalking(director)) {
        state->talkBusy = true;
        state->talkPlayer2 = player2Talk;
        if (player2Talk) {
            mpLog("[mp] player 2 talks\n");
        }
    }
    return result;
}

// After the director's movement (once a frame): the other player's slot
// (their nearest character, when it is not the director's candidate) and
// its prompt, placed and opened as the game's own (TalkStateNormal::prep)
// by that player and through their camera.
static void updateOther(TalkDirector* director) {
    MpState* state = mpState();
    IconAButton* button = static_cast< IconAButton* >(state->talkButton);
    const TalkMessageCtrl* candidate = director->isNerve(TALK_NRV_PREP) ? director->mTalkState->_04 : director->_3C;
    s32 other = candidate != nullptr && isPlayer2Talk(candidate) ? 0 : 1;
    TalkMessageCtrl* ctrl = state->talkNext[other];
    TalkStateNormal* normal = director->mStateHolder->mTalkNormal;
    IconAButton* own;
    MpPlayerScope saved;

    state->talkNext[0] = nullptr;
    state->talkNext[1] = nullptr;
    if (candidate == nullptr || ctrl == candidate || state->talkBusy) {
        ctrl = nullptr;
    }
    state->talkOther = ctrl;
    state->talkOtherPlayer = other;
    if (button == nullptr) {
        return;
    }
    if (ctrl == nullptr) {
        if (state->talkBusy) {
            button->kill();  // at once: a conversation may pause the prompt's own movement
        } else {
            button->term();
        }
        return;
    }
    if (other == 1) {
        enterTalk(&saved);
        if (state->split.active) {
            mpUsePlayer2View();
        }
    }
    if (director->mStateHolder->_00->isEnableTalkPlayerStateNormal()) {
        own = normal->mAButton;
        normal->mAButton = button;
        normal->updateButton();
        normal->mAButton = own;
        if (MR::isDead(button)) {
            if (TalkFunction::getMessageInfo(ctrl)->isBalloonSign()) {
                button->openWithRead();
            } else {
                button->openWithTalk();
            }
        }
    } else {
        button->term();
    }
    if (other == 1) {
        if (state->split.active) {
            mpUsePlayer1View();
        }
        mpLeavePlayer2(&saved);
    }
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
    state->talkBusy = isTalking(director);
    if (!state->talkBusy) {
        state->talkPlayer2 = false;
    }
    updateOther(director);
}

// Replaces TalkDirector's vtable entry for init (the director is made with
// the stage's first character): the second "A" prompt, made and connected
// as the game's own (TalkStateHolder's constructor).
static void initDirector(TalkDirector* director, const JMapInfoIter& iter) {
    MpState* state = mpState();
    LayoutActor* button;
#ifdef MP_DEBUG
    s32 heapFree;
#endif

    director->TalkDirector::init(iter);
#ifdef MP_DEBUG
    heapFree = JKRHeap::getCurrentHeap()->getFreeSize();
#endif
    button = new IconAButton(true, false);
    button->initWithoutIter();
    state->talkButton = button;
    state->talkNext[0] = nullptr;
    state->talkNext[1] = nullptr;
    state->talkOther = nullptr;
#ifdef MP_DEBUG
    OSReport("[mp] talk director: second A prompt made (%d bytes of heap)\n",
             heapFree - JKRHeap::getCurrentHeap()->getFreeSize());
#endif
}

kmWritePointer(0x805A237C, initDirector);
kmBranch(0x8029E920, request);
kmBranch(0x8029EB6C, test);
kmBranch(0x8029EC64, start);
kmBranch(0x8029E8EC, movement);

/* The pages of a talk are turned by its talker's A (TalkStateEvent::talk,
 * for every kind of talk; Wii Remote 1, which is Wii Remote 2 in player 2's
 * talk). A talk of player 1's that comes with a cutscene (a race's result,
 * which the game gives player 1 whoever won; a boss's words) leaves player
 * 2 sitting it out with nothing to do: then Wii Remote 2's A turns the pages
 * too. (Player 2 finished the penguins' race and could not answer the
 * coach.) The same where player 2 has no character: Rosalina's reading in
 * the Library, the talks in a dome.
 */
static bool otherTurnsPages() {
    const MpState* state = mpState();

    // (Only while player 2 plays: switched off, Wii Remote 2 is a co-star's
    // pointer, and its A is not player 1's.)
    return (state->player2 == nullptr || (state->player2Parked && !state->talkPlayer2)) && state->settings.player2 &&
           mpPadConnected(1);
}

// Replaces TalkStateEvent::talk's calls of MR::testCorePadButtonA(0)...
static bool pageButtonA(s32 channel) {
    return MR::testCorePadButtonA(channel) || (otherTurnsPages() && (mpPadHold(1) & KPAD_A) != 0);
}

// ... and of MR::testCorePadTriggerA(0).
static bool pageTriggerA(s32 channel) {
    return MR::testCorePadTriggerA(channel) || (otherTurnsPages() && (mpPadTrigger(1) & KPAD_A) != 0);
}

kmCall(0x802A25BC, pageButtonA);   // TalkStateEvent::talk: A held (the text is skipped ahead)
kmCall(0x802A2644, pageButtonA);   // ... A still held from the last page
kmCall(0x802A2654, pageButtonA);   // ... A held,
kmCall(0x802A2664, pageTriggerA);  // ... and not pressed this frame: the page turns

/* Who the characters talk to: the talk's branches (TalkMessageCtrl's "is
 * the player Luigi") and the message tags for the player's name and icon
 * (ReplaceTagProcessor) ask MR::isPlayerLuigi, the save's character. While
 * player 2's talk runs (its requests and updates run as player 2) the
 * answer is player 2's character. The save file and the file select still
 * see the save's.
 */
static bool isTalkPlayerLuigi() {
    MpState* state = mpState();

    if (state->p2Context || (state->talkBusy && state->talkPlayer2)) {
#ifdef MP_DEBUG_TALK
        OSReport("[mp] talk: the player is %s (player 2's talk)\n", state->player1Luigi ? "Mario" : "Luigi");
#endif
        return !state->player1Luigi;
    }
    return MR::isPlayerLuigi();
}

kmCall(0x802A04DC, isTalkPlayerLuigi);  // TalkMessageCtrl::rootNodePre: the "player is Luigi" branch
kmCall(0x8037C084, isTalkPlayerLuigi);  // ReplaceTagProcessor::exePictureGroup: the player's icon
kmCall(0x8037C384, isTalkPlayerLuigi);  // ReplaceTagProcessor::exeLocalizeGroupPlayerName: the player's name

/* Characters that start an event when "the player" comes near their talk
 * (MR::isNearPlayer(const TalkMessageCtrl*, f32): the Gateway Galaxy's
 * bunnies before their hide and seek, Rosalina there, a Toad's event, the
 * Honey Queen, the skating penguin, Luigi waiting to be found...): either
 * player coming near starts it. On a Wii only Mario could start the
 * bunnies' game; Luigi stood in front of them and nothing happened.
 * The game's check, asked again with player 2 as the player.
 */
static bool isNearPlayerTalk(const TalkMessageCtrl* ctrl, f32 distance) {
    MpPlayerScope saved;
    bool isNear;

    if (ctrl->isNearPlayer(distance)) {
        return true;
    }
    if (mpActivePlayer2() == nullptr) {
        return false;
    }
    mpEnterPlayer2(&saved);
    isNear = ctrl->isNearPlayer(distance);
    mpLeavePlayer2(&saved);
    return isNear;
}

kmBranch(0x803FE6D4, isNearPlayerTalk);  // MR::isNearPlayer(const TalkMessageCtrl*, f32): one branch to the member
