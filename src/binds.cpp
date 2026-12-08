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
 * Pull stars (the last part of this file): a pull star (GCaptureTarget; the
 * capsule planets too) only marks a place. The pulling is done by the
 * stage's one beam (GCapture, a scene object): the pull star under Wii
 * Remote 1's pointer asks the beam to take it, and the beam does the rest
 * for "the player" (A pressed: it reaches from the player to the star,
 * binds the player after half a second, pulls, holds, lets go), reading
 * "the player's" Wii Remote and position all along. One beam holds one
 * player and one star, so player 2 has a second beam:
 *   - made with the stage's own (the first pull star's constructor);
 *   - its logic always runs with player 2 as "the player" (mpEnterBind:
 *     Wii Remote 2's buttons, player 2's position), the stage's own beam
 *     never does;
 *   - each player binds to their own beam only (addRushSensor);
 *   - a pull star is asked about by either pointer: Wii Remote 1's as
 *     before, Wii Remote 2's through the camera of the half it is in
 *     (costar.cpp), and asks the beam of the player who points;
 *   - the "hand" pointer the beam and a pointed star turn on is Wii
 *     Remote 1's: not for player 2's beam or pointing; player 2's beam
 *     turns Wii Remote 2's cursor into its hand instead;
 *   - player 2's beam spins under Wii Remote 2's strokes, not Wii Remote
 *     1's (bubbles.cpp);
 *   - a parked player 2's beam lets go (it would go on for player 1).
 * So both players use pull stars on their own, also at the same time. The
 * game's camera asks about the stage's own beam only (player 1's), and a
 * beam starts no event camera.
 * Cannons: either player, both at once while split (split screen "Off":
 * one at a time, a player is not let into a cannon while the partner is in
 * one). Player 2's cannon aims with Wii Remote 2's pointer through player
 * 2's own aim view (cannon.cpp). Its camera resets and shakes are dropped
 * like its event cameras. With split screen "Off" player 2 rides along,
 * parked, in player 1's cannon (player2.cpp).
 * Not for player 2: the stage intro's flight (flyin.cpp binds player 2
 * itself).
 */
#include "kamek.h"
#include "mp.hpp"
#include "Game/Camera/CameraTargetArg.hpp"
#include "Game/Camera/CameraTargetMtx.hpp"
#include "Game/LiveActor/HitSensor.hpp"
#include "Game/MapObj/GCapture.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Player/MarioHolder.hpp"
#include "Game/Player/RushEndInfo.hpp"
#include "Game/Scene/SceneObjHolder.hpp"
#include "Game/Screen/StarPointerLayout.hpp"
#include "Game/Util/ActorSensorUtil.hpp"
#include "Game/Util/StarPointerUtil.hpp"
#include <revolution/os.h>

class CameraDirector;

bool mpIsBindHost(const MarioActor* player, const LiveActor* actor) {
    return player->_934 && player->_924 != nullptr && player->_924->mHost == actor;
}

bool mpPlayer2TakesStar() {
    const MarioActor* player2 = mpState()->player2;

    return player2 != nullptr && player2->_934 && player2->_924 != nullptr && player2->_924->isType(ATYPE_POWER_STAR_BIND);
}

// The player holds the actor or is picking it up (a shell, a Bob-omb):
// MarioActor::_428[0.._468-1] are the held objects' sensors
// (MarioActor::memorizeSensorThrow), _424 the one being taken.
static bool isHeldBy(const MarioActor* player, const LiveActor* actor) {
    u32 i;

    if (player->_424 != nullptr && player->_424->mHost == actor) {
        return true;
    }
    for (i = 0; i < player->_468 && i < 4; i++) {
        if (player->_428[i] != nullptr && player->_428[i]->mHost == actor) {
            return true;
        }
    }
    return false;
}

// For the logic of the object player 2 is bound to, of the object player 2
// holds (isHeldBy: a shell picks its swim or carry look and bubbles by
// "the player's" water state, JetTurtle::exeThrowWait), of player
// 2's pull star beam, or of a Bomb Boo player 2 swings (LiveActor::movement's
// nerve and control, aiming.cpp): player 2 is "the player".
bool mpEnterBind(const LiveActor* actor, MpPlayerScope* saved) {
    MpState* state = mpState();
    MarioActor* player2 = mpActivePlayer2();

    if (player2 == nullptr ||
        !mpIsBindHost(player2, actor) && !isHeldBy(player2, actor) &&
            actor != state->pullBeam2 &&
            !(state->player2BooCount != 0 && mpIsPlayer2Boo(actor))) {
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
// the ones that are not for player 2, with each pull star beam for its own
// player only, and with split screen "Off" cannons for one player at a time
// (one picture; cannon.cpp).
static void addRushSensor(MarioActor* actor, HitSensor* sensor, bool flag) {
    const MpState* state = mpState();
    bool isPlayer2 = actor == state->player2;
    const MarioActor* partner = isPlayer2 ? state->player1 : state->player2;

    if (!MR::isSensorAutoRush(sensor) && !MR::isSensorRush(sensor)) {
        return;
    }
    switch (sensor->mType) {
    case ATYPE_G_CAPTURE_BIND:
        if ((sensor->mHost == state->pullBeam2) != isPlayer2) {
            return;
        }
        break;
    case ATYPE_SCENARIO_STARTER_BIND:
        if (isPlayer2) {
            return;
        }
        break;
    case ATYPE_MARIO_LAUNCHER_BIND:
        if (state->settings.splitScreen == SPLIT_OFF && mpInCannon(partner)) {
            return;
        }
        break;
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
    } else if (target.mTargetMtx != nullptr) {
        // The camera would bring a target matrix up to date (its place,
        // axes): objects read it (a cannon's shot starts at its place).
        target.mTargetMtx->movement();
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

// MR::resetCameraMan's and MR::shakeCameraStrong's first instruction
// (overwritten below), then the rest of each.
static asm void resetCameraManOriginal() {
    nofralloc
    stwu r1, -16(r1)
    lis r12, 0x803C
    ori r12, r12, 0x7864  // MR::resetCameraMan + 4
    mtctr r12
    bctr
}

static asm void shakeCameraStrongOriginal() {
    nofralloc
    stwu r1, -16(r1)
    lis r12, 0x803F
    ori r12, r12, 0x13B4  // MR::shakeCameraStrong + 4
    mtctr r12
    bctr
}

// Replace MR::resetCameraMan (the game's camera starts over: a cut) and
// MR::shakeCameraStrong (a cannon's shot): not on player 2's behalf either.
static void resetCameraMan() {
    if (!mpState()->p2NoCamera) {
        resetCameraManOriginal();
    }
}

static void shakeCameraStrong() {
    if (!mpState()->p2NoCamera) {
        shakeCameraStrongOriginal();
    }
}

kmBranch(0x803C7860, resetCameraMan);
kmBranch(0x803F13B0, shakeCameraStrong);

/* --- pull stars ----------------------------------------------------------- */

// MpState::pullAsk: who points at the pull star whose logic runs.
#define ASK_PLAYER1 1       // Wii Remote 1's pointer
#define ASK_PLAYER2 6       // Wii Remote 2's (mpPlayer2Pointing's answer, times two)...
#define ASK_PLAYER2_VIEW 4  // ... in player 2's half

// The stage's own beam: player 1's.
static GCapture* beam1() {
    return MR::getSceneObj< GCapture >(SceneObj_GCapture);
}

// Player 2's, or null.
static GCapture* beam2() {
    return static_cast< GCapture* >(mpState()->pullBeam2);
}

// Replaces MR::createGCapture (every pull star's constructor asks for the
// stage's beam): with the first, player 2's beam. Same name: Mario's
// auto-bind rules go by it.
static void createGCapture() {
    GCapture* beam;

    if (MR::isExistSceneObj(SceneObj_GCapture)) {
        return;
    }
    MR::createSceneObj(SceneObj_GCapture);
#ifdef MP_DEBUG_MEMORY
    u32 mark[2];
    mpDebugMemoryMark(mark);
#endif
    beam = new GCapture(beam1()->mName);
    beam->initWithoutIter();
#ifdef MP_DEBUG_MEMORY
    mpDebugMemoryCost("player 2's pull star beam", mark);
#endif
    mpState()->pullBeam2 = beam;
}

kmBranch(0x801E0AD0, createGCapture);

// Replaces the pull stars' calls of MR::isStarPointerPointing (Wii Remote
// 1's pointer is on this one): or Wii Remote 2's, while player 2 plays.
static bool isPointing(const LiveActor* actor, s32, bool touch, const char* strength) {
    MpState* state = mpState();
    u8 ask = MR::isStarPointerPointing(actor, 0, touch, strength) ? ASK_PLAYER1 : 0;

    if (state->pullBeam2 != nullptr && mpActivePlayer2() != nullptr) {
        ask |= mpPlayer2Pointing(actor, strength) << 1;
    }
    state->pullAsk = ask;
    return ask != 0;
}

kmCall(0x801E1DDC, isPointing);  // GCaptureTarget::exePointable
kmCall(0x801E1F60, isPointing);  // GCaptureTarget::exeHitPointer
kmCall(0x801B8FA8, isPointing);  // BlueStarCupsulePlanet::exePointable
kmCall(0x801B90C4, isPointing);  // BlueStarCupsulePlanet::exeHitPointer

// BlueStarCupsulePlanet::isPointable's first instruction (overwritten
// below), then the rest of it.
static asm bool isCapsulePointableOriginal(register const LiveActor*) {
    nofralloc
    stwu r1, -80(r1)
    lis r12, 0x801B
    ori r12, r12, 0x9284  // BlueStarCupsulePlanet::isPointable + 4
    mtctr r12
    bctr
}

// Replaces BlueStarCupsulePlanet::isPointable (a capsule planet's pull
// point may be pointed at: "the player" is near enough and so on): for
// either player. (It read player 1 only: player 2 alone at one could not
// use it.)
static bool isCapsulePointable(const LiveActor* planet) {
    MpPlayerScope saved;
    bool pointable = isCapsulePointableOriginal(planet);

    if (!pointable && mpState()->pullBeam2 != nullptr && mpActivePlayer2() != nullptr) {
        mpEnterPlayer2(&saved);
        pointable = isCapsulePointableOriginal(planet);
        mpLeavePlayer2(&saved);
    }
    return pointable;
}

kmBranch(0x801B9280, isCapsulePointable);

// Replaces MR::requestGCaptureTarget (a pointed pull star asks the beam to
// take it; the beam keeps the one nearest the pointer, unless A is held):
// the beam of each player who points. Player 2's as player 2 (Wii Remote
// 2's A), on screen where player 2's pointer sees it.
static bool requestGCaptureTarget(GCaptureTargetable* target) {
    MpState* state = mpState();
    u8 ask = state->pullAsk;
    bool taken = false;
    MpPlayerScope saved;

    state->pullAsk = 0;
    if (ask & ASK_PLAYER1) {
        taken = beam1()->requestTarget(target);
    }
    if (ask & ASK_PLAYER2) {
        if (ask & ASK_PLAYER2_VIEW) {
            mpUsePlayer2View();
        }
        mpEnterPlayer2(&saved);
        if (beam2()->requestTarget(target)) {
            taken = true;
        }
        mpLeavePlayer2(&saved);
        mpUsePlayer1View();
    }
    return taken;
}

kmBranch(0x801E0B14, requestGCaptureTarget);

static void forget(GCapture* beam, const GCaptureTargetable* target) {
    if (beam != nullptr && beam->mTarget == target) {
        beam->mTarget = nullptr;
    }
}

// Replaces MR::unrequestGCaptureTarget (the pull star is out of reach or
// gone): neither beam's.
static void unrequestGCaptureTarget(GCaptureTargetable* target) {
    forget(beam1(), target);
    forget(beam2(), target);
}

kmBranch(0x801E0B50, unrequestGCaptureTarget);

// Replaces MR::isRequestedGCaptureTarget (the pull star glows while a beam
// has it in view): either beam's.
static bool isRequestedGCaptureTarget(GCaptureTargetable* target) {
    const GCapture* player2s = beam2();

    return target != nullptr && (beam1()->mTarget == target || player2s != nullptr && player2s->mTarget == target);
}

kmBranch(0x801E0BA8, isRequestedGCaptureTarget);

// Replaces GCapture::requestTarget's call of MR::getStarPointerScreenPosition
// (where Wii Remote 1 points): the pointer of the beam's player.
static TVec2f* pointerPosition(s32) {
    return MR::getStarPointerScreenPosition(mpState()->p2Context ? 1 : 0);
}

kmCall(0x801E08E0, pointerPosition);

// Replaces GCapture::requestBind's call of MR::startStarPointerModeBlueStar
// (Wii Remote 1's pointer becomes a hand while the beam holds the player):
// not for player 2's beam. (The beam's MR::endStarPointerMode then finds
// nothing to end.)
static void startHandPointer(void* beam) {
    if (beam != mpState()->pullBeam2) {
        MR::startStarPointerModeBlueStar(beam);
    }
}

kmCall(0x801DF224, startHandPointer);

// Replaces GCaptureTarget::exeHitPointer's call of
// MR::requestStarPointerModeBlueStarReady (Wii Remote 1's pointer becomes a
// hand while a beam has a pull star in view): only while player 1's has.
static void requestHandPointer(void* pullStar) {
    if (beam1()->mTarget != nullptr) {
        MR::requestStarPointerModeBlueStarReady(pullStar);
    }
}

kmCall(0x801E1EB0, requestHandPointer);

// Replaces StarPointerLayout::control (vtable: each cursor's update): Wii
// Remote 2's cursor is the hand (with its "P2") while player 2's beam has a
// pull star in view or holds player 2, as Wii Remote 1's is for player 1's
// beam. (The game's pointer modes change Wii Remote 1's cursor only.)
static void controlCursor(StarPointerLayout* cursor) {
    const GCapture* beam = beam2();

    if (cursor->mPadChannel == 1 && beam != nullptr) {
        const MarioActor* player2 = mpActivePlayer2();
        bool hand = player2 != nullptr && (beam->mTarget != nullptr || mpIsBindHost(player2, beam));
        cursor->changeLayout(hand ? StarPointerKind_HandPointer : StarPointerKind_StarPointer);  // nothing when it is that already
    }
    cursor->StarPointerLayout::control();
}

kmWritePointer(0x805C56E8, controlCursor);

// Player 2 is parked (and has let go: mpDropBind): their beam drops its
// pull star and waits. Outside player 2's scope it would go on for player 1.
void mpPullStarLetGo() {
    GCapture* beam = beam2();

    if (beam != nullptr) {
        beam->_108 = nullptr;
        beam->mTarget = nullptr;
        beam->reset();
    }
}
