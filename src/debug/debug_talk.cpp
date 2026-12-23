/* MP_DEBUG_TALK (debug builds): a player talks to a character (talk.cpp).
 * t = frames since player 2 appeared.
 *   t=1150  the live character (a class of Game/NPC) nearest player 1 is
 *           the one to talk to
 *   t=1200  the player (player 2; player 1 with MP_DEBUG_TALK_WHO=1, for
 *           comparison) is put 150 units from it, on the side away from the
 *           other player, who stays where they stand
 *   t=1260  that player's A is pressed (held 6 frames), and again every 50
 *           frames until t=2000 (to turn the pages)
 * Every 20 frames (t=1160-2200): whether a conversation runs and whose,
 * each player's talk pose, player 1 listening, the conversation cutscene,
 * the split, each player's distance to the character.
 * Pass (player 2): "[mp] player 2 talks" after t=1260, then "busy 1 p2talk
 * 1" with "p2 pose 1"; player 1 keeps their place ("p1 pose 1 listening 1"
 * while a conversation cutscene runs); "busy 0" once the pages are through
 * and both poses 0 again. No "player 2 sits out".
 *
 * MP_DEBUG_TALK_WHO=3: each player at their own character (talk.cpp's
 * second slot and second "A" prompt). Stage: HeavenlyBeachGalaxy (Beach
 * Bowl; Honeyhive's start has no two characters with an A talk).
 *   t=1150  the talkers within 6000 of player 1 are logged (type: 0 normal,
 *           1 short, 2 event, 3 compose); character 1 and 2: the ones with
 *           a normal or compose talk nearest MP_DEBUG_TALK_AT1_X/_Y/_Z and
 *           _AT2_X/_Y/_Z (defaults: two penguins on the beach, 2115 apart),
 *           at least 800 units apart
 *   t=1200  player 1 put 150 units from character 1, player 2 150 from
 *           character 2, each on the side away from the other character
 *   t=1250  "talk: director chose player W, other slot player L": the
 *           player whose character is the director's candidate, and the
 *           one the mod's slot is for
 *   phase 1 (t=1260): player L presses A (held 6 frames), again every 50
 *           frames, until their talk has run and ended
 *   phase 2 (60 frames later): player W the same
 *   then 200 frames of logs and "test done: talk" (t=4000 at the latest)
 * Logged: each talk's start ("talk t=N starts: player P with character C")
 * and end (short talks, a character's own balloons, do not count); every 20
 * frames from t=1160 the director's idle flag, its candidate (cand: the
 * character number, 0 other or none), the other slot (other C for player
 * P), both prompts (prompt1: the game's, prompt2: the mod's, 1 shown),
 * poses and distances.
 * Pass: "player L takes the talk director with A", "starts: player L with
 * character L's", then busy 0; "starts: player W with character W's", then
 * busy 0. With FRAMES=1, frames around t=1240: an "A" prompt above each
 * player, in their own half.
 *
 * Talks that do something (sandbox "menus"), with the single-player mode:
 *   MP_DEBUG_TALK_AT_X/_Y/_Z  the character nearest that spot (not player
 *                             1): a shop Luma, a race's host, Polari, a sign
 *   MP_DEBUG_TALK_CHOOSE=1|2  a yes/no choice: while it shows, the talker's
 *                             pointer is put on Yes (1) or No (2) and their
 *                             A pressed (no A press for the pages then)
 *   MP_DEBUG_TALK_BITS=N      N star bits at t=1150 (a shop's price)
 *   MP_DEBUG_TALK_END=T       the test ends at t=T (default 2201), and the
 *                             logs (every 20 frames) go on until then
 *   MP_DEBUG_TALK_FRONT       the talker is put in front of the character
 *                             (its front), not on the side away from the
 *                             other player (signs)
 *   MP_DEBUG_TALK_BOTH        the other player at the same character too,
 *                             both pressing A on the same frames: one talk,
 *                             one talker (p2talk says whose)
 *   MP_DEBUG_TALK_BEAK=d      in player 2's talk the speaker's place on
 *                             screen is taken d pixels further left for the
 *                             big balloon's beak (splitfx.cpp): with 300 it
 *                             is left of player 2's half, and the beak is
 *                             hidden ("beak t=N: player 2's 1, speaker x
 *                             -1"; without the option x is in their half)
 *   MP_DEBUG_TALK_MAP=1|2     the talk opens the galaxy map (the Observatory's
 *                             map Luma, with MP_DEBUG_PROGRESS): 120 frames
 *                             after it opened Wii Remote 2's B (1), or its
 *                             pointer on the map's back button and its A (2),
 *                             every 30 frames; no page presses while it shows.
 *                             "map t=N: open", "closed", lines every 30
 *                             frames; "test done: map" 300 frames after
 *   MP_DEBUG_LETTER=1|2       (with MP_DEBUG_PROGRESS, the Observatory's mail
 *                             Toad) Peach's letter with its 1-Ups (1) or
 *                             Luigi's (2) waits at the Toad; "letter t=N:
 *                             ... shows", "closed"
 * Logged too: "talk t=N: yes/no shows", "pointer P on Yes (x y)", "yes/no
 * decided: yes Y", star bits, lives, health and the galaxy map.
 */
#include "kamek.h"
#include "mp.hpp"

#ifdef MP_DEBUG
#ifndef MP_DEBUG_TALK
void mpDebugTalkFrame(MpState* state) {
}

void mpDebugTalkInput() {
}
#else
#include "Game/LiveActor/AllLiveActorGroup.hpp"
#include "Game/LiveActor/LiveActor.hpp"
#include "Game/NPC/KinopioAstro.hpp"
#include "Game/NPC/TalkDirector.hpp"
#include "Game/Util/ActorMovementUtil.hpp"
#include "Game/NPC/TalkMessageCtrl.hpp"
#include "Game/NPC/TalkState.hpp"
#include "Game/Player/Mario.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Player/MarioState.hpp"
#include "Game/Scene/SceneObjHolder.hpp"
#include "Game/Screen/IconAButton.hpp"
#include "Game/Screen/LayoutActor.hpp"
#include "Game/Util/DemoUtil.hpp"
#include "Game/Util/EventUtil.hpp"
#include "Game/Util/LayoutUtil.hpp"
#include "Game/Util/LiveActorUtil.hpp"
#include "Game/Screen/BackButton.hpp"
#include "Game/Screen/GalaxyMapController.hpp"
#include "Game/Util/StarPointerUtil.hpp"
#include <revolution/os.h>

#ifndef MP_DEBUG_TALK_WHO
#define MP_DEBUG_TALK_WHO 2
#endif
#define NPC_TEXT_START 0x8026C118  // the game's Game/NPC code (US main.dol, from Petari's splits)
#define NPC_TEXT_END 0x802A37A8
#define KINOPIO_ASTRO_VTABLE 0x8059BD6C  // __vt__12KinopioAstro
#define VTABLE_INIT 3              // NameObj's vtable entry for init
#define TALK_APART 800.0f          // WHO=3: the second character at least this far from the first
// WHO=3: the characters nearest these spots (MP_DEBUG_TALK_AT1_X/_Y/_Z,
// _AT2_X/_Y/_Z). Defaults: two penguins on Beach Bowl's beach.
#ifndef MP_DEBUG_TALK_AT1_X
#define MP_DEBUG_TALK_AT1_X -5121.0f
#define MP_DEBUG_TALK_AT1_Y -727.0f
#define MP_DEBUG_TALK_AT1_Z 129.0f
#endif
#ifndef MP_DEBUG_TALK_AT2_X
#define MP_DEBUG_TALK_AT2_X -3050.0f
#define MP_DEBUG_TALK_AT2_Y -723.0f
#define MP_DEBUG_TALK_AT2_Z -300.0f
#endif
#define TALK_AT1 MP_DEBUG_TALK_AT1_X, MP_DEBUG_TALK_AT1_Y, MP_DEBUG_TALK_AT1_Z
#define TALK_AT2 MP_DEBUG_TALK_AT2_X, MP_DEBUG_TALK_AT2_Y, MP_DEBUG_TALK_AT2_Z

#ifndef MP_DEBUG_TALK_END
#define MP_DEBUG_TALK_END 2201
#endif

// The live character nearest a spot (player 1, or MP_DEBUG_TALK_AT_X/_Y/_Z).
static LiveActor* findCharacter(const TVec3f& spot) {
    AllLiveActorGroup* group = MR::getAllLiveActorGroup();
    LiveActor* best = nullptr;
    f32 bestDistance = 0.0f;

    for (s32 i = 0; i < group->getObjNum(); i++) {
        LiveActor* actor = group->getActor(i);
        u32 init = (*reinterpret_cast< u32* const* >(actor))[VTABLE_INIT];
        f32 distance = actor->mPosition.squared(spot);
        if (init >= NPC_TEXT_START && init < NPC_TEXT_END && !MR::isDead(actor) &&
            (best == nullptr || distance < bestDistance)) {
            best = actor;
            bestDistance = distance;
        }
    }
    return best;
}

#ifdef MP_DEBUG_TALK_MAP
// The galaxy map while it shows (the map Luma's talk opens it), or null.
static GalaxyMapController* galaxyMap() {
    GalaxyMapController* map;

    if (!MR::isExistSceneObj(SceneObj_GalaxyMapController)) {
        return nullptr;
    }
    map = MR::getSceneObj< GalaxyMapController >(SceneObj_GalaxyMapController);
    return MR::isDead(map) ? nullptr : map;
}

// Its opening and closing, a line every 30 frames while it shows; the
// test is over 300 frames after it closed.
static void mapFrame(MpState* state, u32 t) {
    MpDebug* debug = &state->debug;
    GalaxyMapController* map = galaxyMap();

    if (map != nullptr && debug->talkMapOpen == 0) {
        debug->talkMapOpen = t;
        OSReport("[mp] map t=%u: open, mode %ld | talk busy %d p2talk %d\n", t, map->mMode, state->talkBusy,
                 state->talkPlayer2);
    }
    if (map == nullptr && debug->talkMapOpen != 0 && debug->talkMapClosed == 0) {
        debug->talkMapClosed = t;
        OSReport("[mp] map t=%u: closed after %u frames\n", t, t - debug->talkMapOpen);
    }
    if (map != nullptr && (t - debug->talkMapOpen) % 30 == 0) {
        OSReport("[mp] map t=%u: mode %ld, back button hidden %d pointing %d pressed %d | Wii Remote 2 pointer (%d %d)\n", t,
                 map->mMode, map->mBackButton->isHidden(), map->mBackButton->isPointing(), map->mBackButton->_24,
                 (int)MR::getStarPointerScreenPositionOrEdge(1).x, (int)MR::getStarPointerScreenPositionOrEdge(1).y);
    }
    if (debug->talkMapClosed != 0 && t == debug->talkMapClosed + 300) {
        mpDebugTestDone("map");
    }
}
#endif

#ifdef MP_DEBUG_LETTER
// The mail Toad's letter: when it shows and when it is put away.
static void letterFrame(MpDebug* debug, const LiveActor* toad, u32 t) {
    const KinopioAstro* mail = static_cast< const KinopioAstro* >(toad);
    const LayoutActor* letter = MP_DEBUG_LETTER == 2 ? reinterpret_cast< const LayoutActor* >(mail->mLuigiLetter)
                                                     : reinterpret_cast< const LayoutActor* >(mail->mPeachLetter);
    bool shows;

    if (*reinterpret_cast< const u32* >(toad) != KINOPIO_ASTRO_VTABLE) {
        return;
    }
    shows = letter != nullptr && !MR::isDead(letter);
    if (t == 1160) {
        OSReport("[mp] letter t=%u: %s letter waits at the Toad %d\n", t, MP_DEBUG_LETTER == 2 ? "Luigi's" : "Peach's", letter != nullptr);
    }
    if (shows != (debug->talkMapOpen != 0)) {
        OSReport("[mp] letter t=%u: %s\n", t, shows ? "shows" : "closed");
        debug->talkMapOpen = shows ? t : 0;
    }
}
#endif

static TalkDirector* director() {
    return MR::isExistSceneObj(SceneObj_TalkDirector) ? MR::getSceneObj< TalkDirector >(SceneObj_TalkDirector)
                                                       : nullptr;
}

// WHO=3: the live character with a talk started with A (a normal or compose
// talk) nearest pos, at least `apart` from it.
static LiveActor* findTalker(const TVec3f& pos, f32 apart) {
    TalkDirector* talk = director();
    LiveActor* best = nullptr;
    f32 bestDistance = 0.0f;

    if (talk == nullptr) {
        return nullptr;
    }
    for (TalkMessageCtrl** it = talk->mMsgControls.begin(); it != talk->mMsgControls.end(); it++) {
        LiveActor* actor = (*it)->mHostActor;
        f32 distance;
        u8 type = TalkFunction::getMessageInfo(*it)->mTalkType;
        if (actor == nullptr || MR::isDead(actor) || (type != 0 && type != 3)) {  // started with A only
            continue;
        }
        distance = actor->mPosition.squared(pos);
        if (distance >= apart * apart && (best == nullptr || distance < bestDistance)) {
            best = actor;
            bestDistance = distance;
        }
    }
    return best;
}

// The player put 150 units from the character, on the side away from `away`.
static void putBeside(MarioActor* who, const LiveActor* target, const TVec3f& away) {
    const TVec3f& gravity = who->getAirGravityVec();
    TVec3f side = target->mPosition - away;
    TVec3f pos = target->mPosition;

#ifdef MP_DEBUG_TALK_FRONT
    // In front of the character (a sign is read from the front; away from
    // the other player, Good Egg's sign put the player off the disk's edge).
    MR::calcFrontVec(&side, target);
#endif
    side -= gravity * side.dot(gravity);  // across "up"
    if (side.squared() > 0.01f) {
        side.setLength(150.0f);
        pos += side;
    }
    pos -= gravity * 60.0f;
    mpWarpPlayer(who, pos);
    // Standing on moving ground (Ghostly Galaxy's start), the player was
    // carried straight back to it (Mario::moveRelativePosition).
    who->getMario()->invalidateRelativePosition();
}

// WHO=3: 1 or 2 for the two characters, 0 for another one or none.
static int characterNumber(const LiveActor* actor) {
    const MpDebug* debug = &mpState()->debug;
    return actor == nullptr ? 0 : actor == debug->bindTarget ? 1 : actor == debug->talkTarget2 ? 2 : 0;
}

static int ctrlNumber(const TalkMessageCtrl* ctrl) {
    return ctrl != nullptr ? characterNumber(ctrl->mHostActor) : 0;
}

#if MP_DEBUG_TALK_WHO == 3
static void bothFrame(MpState* state, u32 t) {
    MpDebug* debug = &state->debug;
    MarioActor* p1 = state->player1;
    MarioActor* p2 = state->player2;
    TalkDirector* talk = director();
    const TalkMessageCtrl* candidate;
    LiveActor* talking;

    if (t == 1150 && talk != nullptr) {
        for (TalkMessageCtrl** it = talk->mMsgControls.begin(); it != talk->mMsgControls.end(); it++) {
            const LiveActor* actor = (*it)->mHostActor;
            if (actor != nullptr && actor->mPosition.squared(p1->mPosition) < 6000.0f * 6000.0f) {
                OSReport("[mp] talk: talker %p (vtable %08x) at (%d %d %d) type %d dead %d distance %d\n", actor,
                         *reinterpret_cast< const u32* >(actor), (int)actor->mPosition.x, (int)actor->mPosition.y, (int)actor->mPosition.z,
                         TalkFunction::getMessageInfo(*it)->mTalkType, MR::isDead(actor), (int)(*it)->mTalkDistance);
            }
        }
    }
    if (t == 1150) {
        debug->bindTarget = findTalker(TVec3f(TALK_AT1), 0.0f);
        debug->talkTarget2 = findTalker(TVec3f(TALK_AT2), 0.0f);
        if (debug->bindTarget == nullptr || debug->talkTarget2 == nullptr ||
            debug->bindTarget->mPosition.squared(debug->talkTarget2->mPosition) < TALK_APART * TALK_APART) {
            debug->talkTarget2 = nullptr;
        }
        debug->talkPhase = 0;
        debug->talkSeenBusy = false;
        OSReport("[mp] talk: character 1 %p, character 2 %p", debug->bindTarget, debug->talkTarget2);
        if (debug->talkTarget2 != nullptr) {
            OSReport(" at (%d %d %d) and (%d %d %d), %d apart", (int)debug->bindTarget->mPosition.x,
                     (int)debug->bindTarget->mPosition.y, (int)debug->bindTarget->mPosition.z,
                     (int)debug->talkTarget2->mPosition.x, (int)debug->talkTarget2->mPosition.y,
                     (int)debug->talkTarget2->mPosition.z,
                     (int)debug->bindTarget->mPosition.distance(debug->talkTarget2->mPosition));
        }
        OSReport("\n");
    }
    if (debug->talkTarget2 == nullptr || talk == nullptr) {
        if (t == 1200) {
            mpDebugTestDone("talk");
        }
        return;
    }
    if (t == 1200) {
        putBeside(p1, debug->bindTarget, debug->talkTarget2->mPosition);
        putBeside(p2, debug->talkTarget2, debug->bindTarget->mPosition);
        OSReport("[mp] talk t=%u: player 1 put beside character 1, player 2 beside character 2\n", t);
    }
    if (t == 1250) {
        candidate = talk->isNerve(reinterpret_cast< const Nerve* >(0x806A1884)) ? talk->mTalkState->_04 : talk->_3C;
        debug->talkFirst = state->talkOther != nullptr ? state->talkOtherPlayer + 1 : 2;
        debug->talkPhase = 1;
        debug->talkPhaseFrame = 1260;
        OSReport("[mp] talk: director chose character %d (player %d), other slot character %d for player %d\n",
                 ctrlNumber(candidate), 3 - debug->talkFirst, ctrlNumber(state->talkOther), debug->talkFirst);
    }
    // Each talk's start and end.
    if (state->talkBusy != debug->talkSeenBusy && debug->talkPhase >= 1 && debug->talkPhase <= 2) {
        talking = state->talkBusy && talk->mTalkState != nullptr ? talk->mTalkState->_04->mHostActor : nullptr;
        if (state->talkBusy) {
            OSReport("[mp] talk t=%u starts: player %d with character %d\n", t, state->talkPlayer2 ? 2 : 1,
                     characterNumber(talking));
            debug->talkSeenBusy = true;
        } else {
            OSReport("[mp] talk t=%u ends (phase %d)\n", t, debug->talkPhase);
            debug->talkSeenBusy = false;
            debug->talkPhase++;
            debug->talkPhaseFrame = t + 60;
            if (debug->talkPhase == 3) {
                debug->talkPhaseFrame = t + 200;
            }
        }
    }
    if ((debug->talkPhase == 3 && t == debug->talkPhaseFrame) || t == 4000) {
        mpDebugTestDone("talk");
    }
    if (t >= 1160 && t % 20 == 0 && debug->talkPhase < 4) {
        candidate = talk->isNerve(reinterpret_cast< const Nerve* >(0x806A1884)) ? talk->mTalkState->_04 : talk->_3C;
        OSReport("[mp] talk t=%u phase %d busy %d p2talk %d idle %d | cand %d other %d for p%d | prompt1 %d prompt2 %d | p1 pose %d "
                 "listening %d d1 %d | p2 pose %d d2 %d | demo %d split %d\n",
                 t, debug->talkPhase, state->talkBusy, state->talkPlayer2,
                 talk->isNerve(reinterpret_cast< const Nerve* >(0x806A1880)) || talk->isNerve(reinterpret_cast< const Nerve* >(0x806A1884)),
                 ctrlNumber(candidate),
                 ctrlNumber(state->talkOther), state->talkOtherPlayer + 1, !MR::isDead(talk->mStateHolder->mAButton),
                 state->talkButton != nullptr && !MR::isDead(state->talkButton),
                 p1->getMario()->isStatusActive(MarioStatus_Talk), state->player1Listening,
                 (int)debug->bindTarget->mPosition.distance(p1->mPosition),
                 p2->getMario()->isStatusActive(MarioStatus_Talk),
                 (int)debug->talkTarget2->mPosition.distance(p2->mPosition), MR::isDemoActive(), state->split.active);
    }
}
#endif

void mpDebugTalkFrame(MpState* state) {
    MpDebug* debug = &state->debug;
    u32 t = debug->stageFrames;
    MarioActor* p1 = state->player1;
    MarioActor* p2 = state->player2;
    MarioActor* who = MP_DEBUG_TALK_WHO == 1 ? p1 : p2;
    MarioActor* other = MP_DEBUG_TALK_WHO == 1 ? p2 : p1;
    LiveActor* target;

    if (t < 1150) {
        debug->bindTarget = nullptr;  // (shares MP_DEBUG_BINDS' slot: one test per build)
        debug->talkTarget2 = nullptr;
        debug->talkPhase = 0;
        return;
    }
#if MP_DEBUG_TALK_WHO == 3
    if (!state->player2Parked) {
        bothFrame(state, t);
    }
    return;
#endif
    if (t == 1150) {
#ifdef MP_DEBUG_TALK_AT_X
        debug->bindTarget = findCharacter(TVec3f(MP_DEBUG_TALK_AT_X, MP_DEBUG_TALK_AT_Y, MP_DEBUG_TALK_AT_Z));
#else
        debug->bindTarget = findCharacter(p1->mPosition);
#endif
#ifdef MP_DEBUG_TALK_BITS
        MR::addStarPiece(MP_DEBUG_TALK_BITS);
#endif
        target = debug->bindTarget;
        OSReport("[mp] talk: character %p", target);
        if (target != nullptr) {
            OSReport(" (vtable %08x) at (%d %d %d)", *reinterpret_cast< u32* >(target), (int)target->mPosition.x,
                     (int)target->mPosition.y, (int)target->mPosition.z);
        }
        OSReport("\n");
    }
    // Over after the last log line (t=2200); at once with no character.
    if (t == (debug->bindTarget != nullptr ? MP_DEBUG_TALK_END : 1200)) {
        mpDebugTestDone("talk");
    }
    target = debug->bindTarget;
    if (target == nullptr) {
        return;
    }
    mpDebugTalkEvents(state, t);  // debug_menus.cpp: yes/no, star bits, lives, health
#ifdef MP_DEBUG_TALK_MAP
    mapFrame(state, t);
#endif
#ifdef MP_DEBUG_LETTER
    letterFrame(debug, target, t);
#endif
    if (state->player2Parked) {
        return;
    }
    if (t == 1200) {
        putBeside(who, target, other->mPosition);
        OSReport("[mp] talk t=%u: player %d put beside the character\n", t, MP_DEBUG_TALK_WHO);
#ifdef MP_DEBUG_TALK_BOTH
        // The other player at the same character, on the other side: both
        // press A on the same frames (debugInput).
        putBeside(other, target, who->mPosition);
#endif
    }
    if (t >= 1160 && t < MP_DEBUG_TALK_END && t % 20 == 0) {
        OSReport("[mp] talk t=%u busy %d p2talk %d | p2 pose %d (%d %d %d) | p1 pose %d listening %d (%d %d %d) | demo %d split %d d1 %d d2 %d\n",
                 t, state->talkBusy, state->talkPlayer2, p2->getMario()->isStatusActive(MarioStatus_Talk), (int)p2->mPosition.x,
                 (int)p2->mPosition.y, (int)p2->mPosition.z, p1->getMario()->isStatusActive(MarioStatus_Talk),
                 state->player1Listening, (int)p1->mPosition.x, (int)p1->mPosition.y, (int)p1->mPosition.z,
                 MR::isDemoActive(), state->split.active, (int)target->mPosition.distance(p1->mPosition),
                 (int)target->mPosition.distance(p2->mPosition));
    }
}

// After the Wii Remotes are read (debug.cpp's debugInput).
void mpDebugTalkInput() {
    MpState* state = mpState();
    u32 t = state->debug.stageFrames;
    u32* buttons;
    u32 from = 1260;
    s32 channel = MP_DEBUG_TALK_WHO == 1 ? 0 : 1;

    if (state->player2 == nullptr || state->debug.bindTarget == nullptr) {
        return;
    }
#if MP_DEBUG_TALK_WHO == 3
    // The phase's player, from the phase's first frame.
    if (state->debug.talkPhase < 1 || state->debug.talkPhase > 2 || t < state->debug.talkPhaseFrame) {
        return;
    }
    from = state->debug.talkPhaseFrame;
    channel = (state->debug.talkPhase == 1 ? state->debug.talkFirst : 3 - state->debug.talkFirst) - 1;
    buttons = mpPadButtons(channel);
    if (buttons != nullptr && (t - from) % 50 < 6) {
#else
#ifdef MP_DEBUG_TALK_MAP
    // The galaxy map shows (no page presses then): from 120 frames after it
    // opened, every 30 frames Wii Remote 2's B (MAP=1), or its pointer on
    // the map's back button and its A (MAP=2).
    if (galaxyMap() != nullptr) {
        u32 since = t - state->debug.talkMapOpen;
        buttons = mpPadButtons(1);
        if (since >= 120 && buttons != nullptr) {
#if MP_DEBUG_TALK_MAP == 2
            mpDebugPointAt(galaxyMap()->mBackButton, "BoxButton", 1);
            buttons[1] |= since % 30 < 4 ? KPAD_A : 0;
            buttons[2] |= since % 30 == 0 ? KPAD_A : 0;
#else
            buttons[1] |= since % 30 < 4 ? KPAD_B : 0;
            buttons[2] |= since % 30 == 0 ? KPAD_B : 0;
#endif
        }
        return;
    }
#endif
#ifdef MP_DEBUG_TALK_CHOOSE
    // A yes/no choice shows: the talker's pointer on the answer, their A
    // (instead of the page presses).
    if (mpDebugChooseYesNo(channel, MP_DEBUG_TALK_CHOOSE == 1, t)) {
        return;
    }
#endif
    buttons = mpPadButtons(channel);
    if (buttons != nullptr && t >= 1260 && t < MP_DEBUG_TALK_END - 200 && (t - 1260) % 50 < 6 && (t < 1266 || t >= 1310)) {
#endif
        buttons[1] |= KPAD_A;
        if ((t - from) % 50 == 0) {
            buttons[2] |= KPAD_A;
        }
#ifdef MP_DEBUG_TALK_BOTH
        buttons = mpPadButtons(channel ^ 1);
        buttons[1] |= KPAD_A;
        if ((t - from) % 50 == 0) {
            buttons[2] |= KPAD_A;
        }
#endif
    }
}
#endif
#endif
