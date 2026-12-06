/* Player 2 holding on to things: poles, vines, swings, rides, launch stars,
 * sling stars, pipes (the game's "rush" binds).
 *
 * A player binds to an object in three steps, and only the first is the
 * player's own:
 *   - MarioActor lists the bindable sensors it touches (addRushSensor),
 *     picks one and asks it (ACTMES_RUSH_BEGIN / ACTMES_AUTORUSH_BEGIN);
 *   - the object takes over "the player" from its own logic: animations,
 *     position, the release jump (MR::startBckPlayer, MR::setPlayerPos,
 *     MR::endBindAndPlayerJump...), reading "the player's" Wii Remote;
 *   - the object starts cameras for "the player" (pole, vine, flight and
 *     pipe cameras): event cameras on the game's one camera.
 * The game's player is player 1, so an object player 2 bound to drove
 * player 1. Here:
 *   - while the object player 2 is bound to runs its logic (nerve and
 *     control, from aiming.cpp's hooks in LiveActor::movement) or handles a
 *     message or a collision (interaction.cpp), player 2 is "the player"
 *     (interaction.cpp's scope: MarioHolder, Wii Remote 2, the Luigi flag);
 *   - event cameras asked for on player 2's behalf are not started, and
 *     the game's camera is not told to follow someone else: the game's
 *     camera is player 1's, and player 2's own (split.cpp) follows them
 *     anyway. That goes for the bound object's logic and messages, and
 *     for player 2's own update (warp pads);
 *   - an object holds one player: a player cannot grab what the other
 *     holds (interaction.cpp refuses the request);
 *   - a player 2 who is parked (cutscene, "Player 2: Off"...) or respawns
 *     lets go first.
 * Power Stars are binds too: the star holds the player who touched it and
 * plays the star-get around "the player" from its own logic. Player 2
 * takes a star like any other bind, with one difference: the star's
 * cameras are wanted (the star-get is shown full screen, split.cpp), so
 * they are started. Player 1 sits the star-get out (cutscenes.cpp).
 * Not for player 2:
 *   - the stage intro's flight (flyin.cpp binds player 2 itself);
 *   - pull stars and cannons: aimed with Wii Remote 1's pointer through
 *     player 1's camera. Player 2 rides along in player 1's cannon
 *     (player2.cpp).
 */
#include "kamek.h"
#include "mp.hpp"
#include "Game/LiveActor/HitSensor.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Player/MarioHolder.hpp"
#include "Game/Player/RushEndInfo.hpp"
#include "Game/Util/ActorSensorUtil.hpp"
#include <revolution/os.h>

class CameraDirector;
class CameraTargetArg;

bool mpIsBindHost(const MarioActor* player, const LiveActor* actor) {
    return player->_934 && player->_924 != nullptr && player->_924->mHost == actor;
}

bool mpPlayer2TakesStar() {
    const MarioActor* player2 = mpState()->player2;

    return player2 != nullptr && player2->_934 && player2->_924 != nullptr && player2->_924->isType(ATYPE_POWER_STAR_BIND);
}

// For the logic of the object player 2 is bound to, or of a Bomb Boo
// player 2 swings (LiveActor::movement's nerve and control, aiming.cpp):
// player 2 is "the player".
bool mpEnterBind(const LiveActor* actor, MpPlayerScope* saved) {
    MpState* state = mpState();
    MarioActor* player2 = mpActivePlayer2();

    if (player2 == nullptr ||
        !mpIsBindHost(player2, actor) && !(state->player2BooCount != 0 && mpIsPlayer2Boo(actor))) {
        return false;
    }
    mpEnterPlayer2(saved);
    mpState()->p2NoCamera = !mpPlayer2TakesStar();
#ifdef MP_DEBUG_BINDS
    mpState()->debug.bindScopes++;
#endif
    return true;
}

// A player lets go of what they are bound to, as MarioAccess::readyDemo
// does for player 1 before a cutscene: the object is asked, then told.
void mpDropBind(MarioActor* actor) {
    MpState* state = mpState();
    bool isPlayer2 = actor == state->player2;
    MpPlayerScope saved;
    HitSensor* body;

    if (!actor->_934 || actor->_924 == nullptr) {
        return;
    }
    if (isPlayer2) {
        mpEnterPlayer2(&saved);
        state->p2NoCamera = true;
    }
    body = actor->getSensor("body");
    if (!actor->_924->receiveMessage(ACTMES_RUSH_CANCEL, body)) {
        actor->_924->receiveMessage(ACTMES_RUSH_FORCE_CANCEL, body);
    }
    if (actor->_934) {
        RushEndInfo info(nullptr, 4, TVec3f(0.0f, 0.0f, 0.0f), false, 0);
        actor->endRush(&info);
    }
    if (isPlayer2) {
        mpLeavePlayer2(&saved);
    }
    OSReport("[mp] player %d lets go\n", isPlayer2 ? 2 : 1);
}

// Replaces MarioActor::addRushSensor, which lists the objects a player can
// bind to (every way of binding picks from that list): the same, without
// the ones that are not for player 2.
static void addRushSensor(MarioActor* actor, HitSensor* sensor, bool flag) {
    if (!MR::isSensorAutoRush(sensor) && !MR::isSensorRush(sensor)) {
        return;
    }
    if (actor == mpState()->player2) {
        switch (sensor->mType) {
        case ATYPE_SCENARIO_STARTER_BIND:
        case ATYPE_G_CAPTURE_BIND:
        case ATYPE_MARIO_LAUNCHER_BIND:
            return;
        }
    }
    actor->_7E4[actor->_930] = sensor;
    actor->_8E4[actor->_930] = flag;
    actor->_930++;
}

kmBranch(0x802C824C, addRushSensor);

/* --- event cameras -------------------------------------------------------- */

// Each original's first instruction (overwritten by the hooks below), then
// the rest of it.
static asm void startEventOriginal(register CameraDirector*, register s32, register const char*,
                                   register const CameraTargetArg&, register s32) {
    nofralloc
    stwu r1, -32(r1)
    lis r12, 0x8009
    ori r12, r12, 0x9A78  // CameraDirector::startEvent + 4
    mtctr r12
    bctr
}

static asm void endEventOriginal(register CameraDirector*, register s32, register const char*, register bool,
                                 register s32) {
    nofralloc
    stwu r1, -32(r1)
    lis r12, 0x8009
    ori r12, r12, 0x9B48  // CameraDirector::endEvent + 4
    mtctr r12
    bctr
}

static asm void endEventAtLandingOriginal(register CameraDirector*, register s32, register const char*,
                                          register s32) {
    nofralloc
    stwu r1, -32(r1)
    lis r12, 0x8009
    ori r12, r12, 0x9C1C  // CameraDirector::endEventAtLanding + 4
    mtctr r12
    bctr
}

static asm void setTargetOriginal(register const CameraTargetArg*) {
    nofralloc
    stwu r1, -16(r1)
    lis r12, 0x800A
    ori r12, r12, 0xF750  // CameraTargetArg::setTarget + 4
    mtctr r12
    bctr
}

// Replace CameraDirector::startEvent, endEvent and endEventAtLanding (every
// event camera goes through them) and CameraTargetArg::setTarget (what the
// game's camera follows; a launch star hands it back to "the player" after
// the flight): not on player 2's behalf.
static void startEvent(CameraDirector* director, s32 zone, const char* name, const CameraTargetArg& target,
                       s32 frames) {
    if (!mpState()->p2NoCamera) {
        startEventOriginal(director, zone, name, target, frames);
    }
}

static void endEvent(CameraDirector* director, s32 zone, const char* name, bool resetView, s32 frames) {
    if (!mpState()->p2NoCamera) {
        endEventOriginal(director, zone, name, resetView, frames);
    }
}

static void endEventAtLanding(CameraDirector* director, s32 zone, const char* name, s32 frames) {
    if (!mpState()->p2NoCamera) {
        endEventAtLandingOriginal(director, zone, name, frames);
    }
}

static void setTarget(const CameraTargetArg* target) {
    if (!mpState()->p2NoCamera) {
        setTargetOriginal(target);
    }
}

kmBranch(0x80099A74, startEvent);
kmBranch(0x80099B44, endEvent);
kmBranch(0x80099C18, endEventAtLanding);
kmBranch(0x800AF74C, setTarget);
