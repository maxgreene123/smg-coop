/* Sling pods (SpaceCocoon) for player 2: aimed with Wii Remote 2.
 *
 * A sling pod holds the player who jumps into it; the pointer on the pod
 * and A grabs it, the pointer drags it back, and letting go of A shoots the
 * player off. The pod held by player 2 runs with player 2 as "the player"
 * (binds.cpp), so the buttons are Wii Remote 2's (MR::getWPad swaps), but
 * the pod names Wii Remote 1's pointer in its star pointer calls, which
 * nothing swaps: player 2 pressed A while player 1 had to aim, through
 * player 1's camera. Here the pod of player 2 asks Wii Remote 2's pointer,
 * through the camera of the half that pointer is in. (As bubbles.cpp does
 * for bubbles.) Player 1's pods: as the game does.
 *
 * A pod with a Toad stuck in it (Space Junk) is nobody's: a player who
 * stands within 3000 of it points at it, grabs the Toad with A and shoots
 * them off. The game asks Wii Remote 1 only; here either player grabs. The
 * pod keeps the Wii Remote that grabbed it (mPadChannel) and aims and
 * shoots by that one itself; the aim is a cutscene on one screen.
 *
 * Tarantox's sling pods (SlingShooter, on his web) work the same way and
 * named Wii Remote 1's pointer too: Luigi sat in the pod and could never
 * pull it (A pressed, the pod stayed in Wait). The same replacements serve
 * them.
 *
 * Tarantox's free pods shut (FreeInvalid) while "the player" sits in a pod
 * or flies from one (SlingShooter::exeFree: MR::isPlayerInBind) and open
 * again once "the player" stands (exeFreeInvalid: MR::isOnGroundPlayer).
 * A pod's own logic runs aimed at the nearer player (aiming.cpp), so its
 * ground check was already that player's; its bind check read player 1
 * only: Luigi could get no pod while Mario sat in one. Both ask the nearer
 * player now: a pod shuts while the player nearer it is in a pod or flying,
 * and opens once the player nearer it stands.
 *
 * A pod lets go of its rider through "the player" (startCancelWait /
 * endBind: MR::endBindAndPlayerJump, MR::getPlayerPos...). Tarantox tells
 * every actor when his cutscenes start (MR::sendMsgToAllLiveActor, no hit
 * sensor: interaction.cpp does not see it): with player 2's shot landing
 * his last hit, player 1's pod let go of player 2's bind and forgot its
 * rider while player 1 stayed bound to it (MarioActor's
 * ACTMES_UPDATE_BASEMTX to the pod then wrote through a null rider). A
 * pod's messages run with its own rider as "the player".
 */
#include "kamek.h"
#include "mp.hpp"
#include "Game/LiveActor/LiveActor.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Player/MarioHolder.hpp"
#include "Game/MapObj/SpiderThread.hpp"
#include "Game/Ride/SlingShooter.hpp"
#include "Game/Ride/SpaceCocoon.hpp"
#include "Game/Scene/SceneObjHolder.hpp"
#include "Game/Util/GamePadUtil.hpp"
#include "Game/Util/PlayerUtil.hpp"
#include "Game/Util/StarPointerUtil.hpp"

// The pod running now is player 2's (its logic runs as player 2).
static inline bool isPlayer2Pod() {
    return mpState()->p2Context;
}

// Replaces SpaceCocoon's calls of MR::isStarPointerInScreen.
static bool pointerInScreen(s32 channel) {
    return MR::isStarPointerInScreen(isPlayer2Pod() ? 1 : channel);
}

// Replaces SpaceCocoon's calls of MR::calcStarPointerPosOnPlane (where the
// pointer drags the pod to): Wii Remote 2's pointer in player 2's half
// converts through player 2's view.
static bool pointerOnPlane(TVec3f* pos, const TVec3f& base, const TVec3f& normal, s32 channel, bool clampEdge) {
    MpState* state = mpState();
    bool view, hit;

    if (!isPlayer2Pod()) {
        return MR::calcStarPointerPosOnPlane(pos, base, normal, channel, clampEdge);
    }
    view = mpPointerHalf(1) == 1 && !state->split.p2ViewSet;
    if (view) {
        mpUsePlayer2View();
    }
    hit = MR::calcStarPointerPosOnPlane(pos, base, normal, 1, clampEdge);
    if (view) {
        mpUsePlayer1View();
    }
    return hit;
}

// Replaces SpaceCocoon::updateBindWait's calls of MR::isStarPointerPointing.
static bool pointerOnPod(const LiveActor* pod, s32 channel, bool touch, const char* strength) {
    if (!isPlayer2Pod()) {
        return MR::isStarPointerPointing(pod, channel, touch, strength);
    }
    return mpPlayer2Pointing(pod, strength, touch) != 0;
}

// Replaces SpaceCocoon::updateBindWait's call of
// MR::requestStarPointerModeBlueStarReady (Wii Remote 1's cursor becomes
// the hand): not for player 2's pod.
static void podCursor(void* pod) {
    if (!isPlayer2Pod()) {
        MR::requestStarPointerModeBlueStarReady(pod);
    }
}

// Replaces SpaceCocoon::updateBindWait's call of
// MR::tryStartStarPointerCommandStream (the line from the pointer to the
// pod while it is dragged).
static bool startDrag(const LiveActor* pod, const TVec3f* pos, s32 channel, bool b) {
    return MR::tryStartStarPointerCommandStream(pod, pos, isPlayer2Pod() ? 1 : channel, b);
}

// Wii Remote 2 grabs the pod's Toad: its pointer is on the pod and its A
// was just pressed.
static bool isToadGrabbedBy2(const SpaceCocoon* pod, const char* strength) {
    return pod->isKinopioAttached() && (mpPadTrigger(1) & KPAD_A) && mpPlayer2Pointing(pod, strength) != 0;
}

// Replaces SpaceCocoon::updateBindWait's second call of
// MR::isStarPointerPointing, the one before A is asked for. Wii Remote 2
// grabs a Toad here, whatever Wii Remote 1 does; the answer "no" then keeps
// the game from writing Wii Remote 1 over it, and its next line goes on
// with the pod grabbed (mPadChannel is set).
static bool grabPod(SpaceCocoon* pod, s32 channel, bool touch, const char* strength) {
    if (isToadGrabbedBy2(pod, strength) && MR::tryStartStarPointerCommandStream(pod, &pod->mPosition, 1, false)) {
        pod->mPadChannel = 1;
        return false;
    }
    return pointerOnPod(pod, channel, touch, strength);
}

// Replace SpaceCocoon::endCommandStream's calls of
// MR::isStarPointerCommandStream and MR::tryEndStarPointerCommandStream:
// the pod's line ends whichever pointer drew it (the pod may end it outside
// player 2's turn).
static bool isDragged(const LiveActor* pod, s32 channel) {
    return MR::isStarPointerCommandStream(pod, channel) || MR::isStarPointerCommandStream(pod, 1);
}

static bool endDrag(const LiveActor* pod, s32 channel) {
    bool ended = MR::tryEndStarPointerCommandStream(pod, channel);

    return MR::tryEndStarPointerCommandStream(pod, 1) || ended;
}

kmCall(0x8032E658, pointerInScreen);  // SpaceCocoon::receiveOtherMsg
kmCall(0x8032E678, pointerOnPlane);   // SpaceCocoon::receiveOtherMsg
kmCall(0x8032E794, pointerOnPod);     // SpaceCocoon::updateBindWait
kmCall(0x8032E7A4, podCursor);        // SpaceCocoon::updateBindWait
kmCall(0x8032E7B8, grabPod);          // SpaceCocoon::updateBindWait
kmCall(0x8032E7E4, startDrag);        // SpaceCocoon::updateBindWait
kmCall(0x8032E9E4, pointerInScreen);  // SpaceCocoon::updateHang
kmCall(0x8032EA50, pointerInScreen);  // SpaceCocoon::updateHang
kmCall(0x8032EA70, pointerOnPlane);   // SpaceCocoon::updateHang
kmCall(0x8032F644, isDragged);        // SpaceCocoon::endCommandStream
kmCall(0x8032F658, endDrag);          // SpaceCocoon::endCommandStream
kmCall(0x8032C6BC, pointerOnPod);     // SlingShooter::updateWait
kmCall(0x8032C6CC, podCursor);        // SlingShooter::updateWait
kmCall(0x8032C6E0, pointerOnPod);     // SlingShooter::updateWait
kmCall(0x8032C70C, startDrag);        // SlingShooter::updateWait
kmCall(0x8032C798, pointerOnPlane);   // SlingShooter::updateWait
kmCall(0x8032C868, pointerInScreen);  // SlingShooter::updateHang
kmCall(0x8032C89C, pointerOnPlane);   // SlingShooter::updateHang
kmCall(0x8032D3DC, isDragged);        // SlingShooter::endCommandStream
kmCall(0x8032D3F0, endDrag);          // SlingShooter::endCommandStream

// Replaces SlingShooter::exeFree's call of MR::isPlayerInBind: the player
// the pod aims at (the nearer one, aiming.cpp).
static bool podPlayerInBind() {
    MpState* state = mpState();
    MpPlayerScope saved;
    bool bound;

    if (state->aimPlayer == nullptr || state->aimPlayer != state->player2) {
        return MR::isPlayerInBind();
    }
    mpEnterPlayer2(&saved);
    bound = MR::isPlayerInBind();
    mpLeavePlayer2(&saved);
    return bound;
}

kmCall(0x8032B7E4, podPlayerInBind);  // SlingShooter::exeFree: MR::isPlayerInBind

// Replaces SlingShooter's vtable entry for receiveOtherMsg.
static bool podMessage(SlingShooter* pod, u32 msg, HitSensor* sender, HitSensor* receiver) {
    MpState* state = mpState();
    const LiveActor* rider = pod->mRider;
    bool player1 = rider != nullptr && rider == state->player1 && state->p2Context;
    MpPlayerScope saved;
    bool result;

    if (!player1 && (rider == nullptr || rider != state->player2 || state->p2Context)) {
        return pod->SlingShooter::receiveOtherMsg(msg, sender, receiver);
    }
    mpEnterPlayer2(&saved);
    if (player1) {
        MR::getMarioHolder()->mActor = state->player1;
        state->p2Context = false;
        gIsLuigi = state->player1Luigi;
    }
    state->p2NoCamera = !player1;  // (binds.cpp: a bind's cameras are not for player 2)
    result = pod->SlingShooter::receiveOtherMsg(msg, sender, receiver);
    mpLeavePlayer2(&saved);
    return result;
}

kmWritePointer(0x805BB884, podMessage);  // SlingShooter's vtable: receiveOtherMsg

/* --- the web's coins without a web ----------------------------------------- */

// Replaces SpiderCoin::exeWait's call of MR::startActorBindToSpiderThread
// (a coin's first step: it finds its place on the web). Space Junk has the
// web's coins in every scenario, the web (made by Tarantox) only in the
// third: in the others the coins read through a null web once they first
// move, when a camera first holds them unclipped (a crash; found by random
// play, which puts a player beside far planets). Without a web the coin
// goes away; its three pointers get something to point at for the rest of
// that step.
static void bindCoinToWeb(LiveActor* coin, const TVec3f** point, const TVec3f** neutral, const TVec3f** up, const TVec3f& position,
                          const TVec3f& velocity) {
    if (MR::isExistSceneObj(SceneObj_SpiderThread)) {
        MR::startActorBindToSpiderThread(coin, point, neutral, up, position, velocity);
        return;
    }
    *point = &coin->mPosition;
    *neutral = &coin->mPosition;
    *up = &coin->mPosition;
    coin->makeActorDead();
}

kmCall(0x8022F2B4, bindCoinToWeb);
