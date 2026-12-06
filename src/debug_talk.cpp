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
#include "Game/Player/Mario.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Player/MarioState.hpp"
#include "Game/Util/DemoUtil.hpp"
#include "Game/Util/LiveActorUtil.hpp"
#include <revolution/os.h>

#ifndef MP_DEBUG_TALK_WHO
#define MP_DEBUG_TALK_WHO 2
#endif
#define NPC_TEXT_START 0x8026C118  // the game's Game/NPC code (US main.dol, from Petari's splits)
#define NPC_TEXT_END 0x802A37A8
#define VTABLE_INIT 3              // NameObj's vtable entry for init

// The live character nearest player 1.
static LiveActor* findCharacter(const MarioActor* player1) {
    AllLiveActorGroup* group = MR::getAllLiveActorGroup();
    LiveActor* best = nullptr;
    f32 bestDistance = 0.0f;

    for (s32 i = 0; i < group->getObjNum(); i++) {
        LiveActor* actor = group->getActor(i);
        u32 init = (*reinterpret_cast< u32* const* >(actor))[VTABLE_INIT];
        f32 distance = actor->mPosition.squared(player1->mPosition);
        if (init >= NPC_TEXT_START && init < NPC_TEXT_END && !MR::isDead(actor) &&
            (best == nullptr || distance < bestDistance)) {
            best = actor;
            bestDistance = distance;
        }
    }
    return best;
}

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
        return;
    }
    if (t == 1150) {
        debug->bindTarget = findCharacter(p1);
        target = debug->bindTarget;
        OSReport("[mp] talk: character %p", target);
        if (target != nullptr) {
            OSReport(" (vtable %08x) at (%d %d %d)", *reinterpret_cast< u32* >(target), (int)target->mPosition.x,
                     (int)target->mPosition.y, (int)target->mPosition.z);
        }
        OSReport("\n");
    }
    // Over after the last log line (t=2200); at once with no character.
    if (t == (debug->bindTarget != nullptr ? 2201 : 1200)) {
        mpDebugTestDone("talk");
    }
    target = debug->bindTarget;
    if (target == nullptr || state->player2Parked) {
        return;
    }
    if (t == 1200) {
        const TVec3f& gravity = other->getAirGravityVec();
        TVec3f side = target->mPosition - other->mPosition;
        TVec3f pos = target->mPosition;

        side -= gravity * side.dot(gravity);  // across "up"
        if (side.squared() > 0.01f) {
            side.setLength(150.0f);
            pos += side;
        }
        pos -= gravity * 60.0f;
        mpWarpPlayer(who, pos);
        OSReport("[mp] talk t=%u: player %d put beside the character\n", t, MP_DEBUG_TALK_WHO);
    }
    if (t >= 1160 && t <= 2200 && t % 20 == 0) {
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
    u32* buttons = mpPadButtons(MP_DEBUG_TALK_WHO == 1 ? 0 : 1);  // [1] held, [2] just pressed

    if (state->player2 == nullptr || state->debug.bindTarget == nullptr || buttons == nullptr) {
        return;
    }
    if (t >= 1260 && t < 2000 && (t - 1260) % 50 < 6 && (t < 1266 || t >= 1310)) {
        buttons[1] |= KPAD_A;
        if ((t - 1260) % 50 == 0) {
            buttons[2] |= KPAD_A;
        }
    }
}
#endif
#endif
