/* Player 2 in a bubble (BigBubble: Bubble Breeze, Bubble Blast).
 *
 * A player in a bubble blows it along with the pointer: A held, the
 * pointer beside the bubble (the bubble drifts away from it), or the
 * pointer stroked across it (it spins). The bubble player 2 is in runs its
 * logic as player 2's (binds.cpp), so its "A held" already reads Wii Remote
 * 2, but the pointer calls name Wii Remote 1's pointer (channel 0, which
 * MR::getWPad's swap does not cover: the star pointer keeps its own
 * controllers) and the game's camera. So Wii Remote 1's pointer blew
 * player 2's bubble while Wii Remote 2's A was held, and Wii Remote 2's
 * pointer did nothing. Here, while player 2's bubble runs, those calls take
 * Wii Remote 2's pointer, through the camera of the half it is in (as pull
 * stars do: costar.cpp, screenpos.cpp), and Wii Remote 1's cursor does not
 * turn into the bubble cursor for it; the guidance ("Point at the screen")
 * is Wii Remote 2's.
 * Player 2's pull star beam (binds.cpp: its logic always runs as player
 * 2's) holds player 2 in a bubble of its own, spun by the pointer stroked
 * across it: the same two redirects (stroke, pointing) for it.
 * The stages' camera areas and switches for "the player is in a bubble" go
 * by the bubble of the player who asks (isPlayerInBubble).
 */
#include "kamek.h"
#include "mp.hpp"
#include "Game/LiveActor/HitSensor.hpp"
#include "Game/LiveActor/LiveActor.hpp"
#include "Game/MapObj/BigBubbleHolder.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Util/StarPointerUtil.hpp"

// Player 2's bubble is running (its logic runs as player 2's).
static inline bool isPlayer2Bubble() {
    return mpState()->p2Context;
}

// Wii Remote 2's pointer is in player 2's half: convert through player 2's
// view (the CameraContext), else player 1's.
static void usePointer2View() {
    bool player2Half = mpPointerCamera(1);

    mpPointerCamera(0);
    if (player2Half) {
        mpUsePlayer2View();
    }
}

// Replaces BigBubble::addAccelMoment's call of
// MR::calcStarPointerStrokeRotateMoment (the pointer stroked across it).
static bool strokeMoment(TVec3f* moment, const TVec3f& pos, f32 radius, s32 channel) {
    bool stroked;

    if (!isPlayer2Bubble()) {
        return MR::calcStarPointerStrokeRotateMoment(moment, pos, radius, channel);
    }
    usePointer2View();
    stroked = MR::calcStarPointerStrokeRotateMoment(moment, pos, radius, 1);
    mpUsePlayer1View();
    return stroked;
}

// Replaces BigBubble::addAccelPointing's call of MR::isStarPointerInScreen.
static bool pointerInScreen(s32 channel) {
    return MR::isStarPointerInScreen(isPlayer2Bubble() ? 1 : channel);
}

// Replaces BigBubble::addAccelPointing's call of MR::isStarPointerPointing
// (the pointer on the bubble itself blows nothing).
static bool pointerOnBubble(const LiveActor* bubble, s32 channel, bool touch, const char* strength) {
    if (!isPlayer2Bubble()) {
        return MR::isStarPointerPointing(bubble, channel, touch, strength);
    }
    return mpPlayer2Pointing(bubble, strength) != 0;
}

// Replaces BigBubble::addAccelPointing's call of
// MR::calcStarPointerWorldPointingPos (where the wind comes from).
static void pointerWorldPos(TVec3f* world, const TVec3f& pos, s32 channel) {
    if (!isPlayer2Bubble()) {
        MR::calcStarPointerWorldPointingPos(world, pos, channel);
        return;
    }
    usePointer2View();
    MR::calcStarPointerWorldPointingPos(world, pos, 1);
    mpUsePlayer1View();
}

// Replaces BigBubble::exeCapture's call of MR::requestStarPointerModeBigBubble
// (Wii Remote 1's cursor becomes the bubble cursor): not for player 2's.
static void bubbleCursor(void* bubble, const TVec3f& pos) {
    if (!isPlayer2Bubble()) {
        MR::requestStarPointerModeBigBubble(bubble, pos);
    }
}

// Replaces BigBubble::exeCapture's call of MR::requestBigBubbleGuidance
// ("Point at the screen", and the text): for player 2's bubble it is Wii
// Remote 2's guidance, in player 2's half (starbits.cpp).
static bool bubbleGuidance() {
    MpState* state = mpState();
    bool result;

    state->guidanceAsk2 = isPlayer2Bubble();
    result = MR::requestBigBubbleGuidance();
    state->guidanceAsk2 = false;
    return result;
}

kmCall(0x80320150, strokeMoment);     // BigBubble::addAccelMoment
kmCall(0x80320200, pointerInScreen);  // BigBubble::addAccelPointing
kmCall(0x80320224, pointerOnBubble);  // BigBubble::addAccelPointing
kmCall(0x80320244, pointerWorldPos);  // BigBubble::addAccelPointing
kmCall(0x8031F828, bubbleCursor);     // BigBubble::exeCapture
kmCall(0x8031F82C, bubbleGuidance);   // BigBubble::exeCapture
kmCall(0x801E07C8, strokeMoment);     // GCapture::addRotateAccelPointing
kmCall(0x801E000C, pointerOnBubble);  // GCapture::exeHold (MR::isStarPointerPointing: the cursor's reaction)

// Replaces the MR::isPlayerBindedBigBubble of BigBubbleCameraArea::isInVolume
// and BigBubbleSwitchArea::isInVolume (does any bubble hold a player?):
// whether the player who asks is in one. Player 2's bubble moved player 1's
// camera to the bubbles' camera area, and the other way round.
#define BIG_BUBBLE_VTABLE 0x805BA458

static bool isPlayerInBubble() {
    const MpState* state = mpState();
    const MarioActor* player = state->p2Context ? state->player2 : state->player1;

    if (player == nullptr) {
        return MR::isPlayerBindedBigBubble();
    }
    return player->_934 && player->_924 != nullptr &&
           *reinterpret_cast< const u32* >(player->_924->mHost) == BIG_BUBBLE_VTABLE;
}

kmCall(0x8001F60C, isPlayerInBubble);
kmCall(0x8001F6F8, isPlayerInBubble);
