/* The co-star (a second player pointing with Wii Remote 2) is off while
 * player 2 plays: Wii Remote 2 controls player 2, and its A button would
 * also make player 1 jump, or hold enemies, when its pointer is on them.
 * The three MR::isStarPointerPointing2P* checks report "not pointing";
 * with player 2 off or away (parked), the co-star works as usual.
 * What player 2 does with the pointer themselves (pull stars: binds.cpp)
 * asks mpPlayer2Pointing instead: the game's own check, through the camera
 * of the half Wii Remote 2's pointer is in (screenpos.cpp).
 */
#include "kamek.h"
#include "mp.hpp"

// Each original's first instruction (overwritten by the hooks below), then
// the rest of it.
static asm bool pointing2POriginal(register const LiveActor*, register const char*, register bool, register bool) {
    nofralloc
    stwu r1, -32(r1)
    lis r12, 0x803F
    ori r12, r12, 0xAEE0  // MR::isStarPointerPointing2P + 4
    mtctr r12
    bctr
}

static asm bool pointing2POnPressOriginal(register const LiveActor*, register const char*, register bool, register bool) {
    nofralloc
    stwu r1, -32(r1)
    lis r12, 0x803F
    ori r12, r12, 0xAF98  // MR::isStarPointerPointing2POnPressButton + 4
    mtctr r12
    bctr
}

static asm bool pointing2POnTriggerOriginal(register const LiveActor*, register const char*, register bool, register bool) {
    nofralloc
    stwu r1, -32(r1)
    lis r12, 0x803F
    ori r12, r12, 0xB050  // MR::isStarPointerPointing2POnTriggerButton + 4
    mtctr r12
    bctr
}

// Player 2 plays (mpActivePlayer2() != nullptr, its two fields read here:
// the checks below run per actor; with no call to make, they need no stack
// frame and end in a jump to the original).
#pragma push
#pragma always_inline on
static inline bool isPlayer2Playing() {
    const MpState* state = mpState();

    return state->player2 != nullptr && !state->player2Parked;
}

static bool pointing2P(const LiveActor* actor, const char* strength, bool touch, bool noShoot) {
    if (isPlayer2Playing()) {
        return false;
    }
    return pointing2POriginal(actor, strength, touch, noShoot);
}

static bool pointing2POnPress(const LiveActor* actor, const char* strength, bool touch, bool noShoot) {
    if (isPlayer2Playing()) {
        return false;
    }
    return pointing2POnPressOriginal(actor, strength, touch, noShoot);
}

static bool pointing2POnTrigger(const LiveActor* actor, const char* strength, bool touch, bool noShoot) {
    if (isPlayer2Playing()) {
        return false;
    }
    return pointing2POnTriggerOriginal(actor, strength, touch, noShoot);
}
#pragma pop

#define POINTER2_SETTLE 4  // frames on screen in a half before Wii Remote 2's pointer counts

// The depth under Wii Remote 2's pointer is the one of the half it is in
// now (screenpos.cpp reads it with a delay).
bool mpPointer2DepthRead() {
    return mpState()->pointer2Frames >= POINTER2_SETTLE;
}

// Wii Remote 2's pointer is on the actor (with the pointer's reaction and
// the rumble, as for Wii Remote 1's): 0 no, 1 in player 1's half, 2 in
// player 2's. The pointer's camera is switched only when Wii Remote 2's
// pointer is in the other half than Wii Remote 1's (star bits ask this of
// every loose bit, every frame).
s32 mpPlayer2Pointing(const LiveActor* actor, const char* strength, bool touch) {
    s32 half;
    bool other;

    if (!mpPointer2DepthRead()) {
        return 0;
    }
    half = mpPointerHalf(1);
    other = half != mpState()->split.pointerHalf;
    if (other) {
        mpPointerCamera(1);
    }
    if (!pointing2POriginal(actor, strength, touch, false)) {
        half = -1;
    }
    if (other) {
        mpPointerCamera(0);
    }
    return half + 1;
}

kmBranch(0x803FAEDC, pointing2P);
kmBranch(0x803FAF94, pointing2POnPress);
kmBranch(0x803FB04C, pointing2POnTrigger);
