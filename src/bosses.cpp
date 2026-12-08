/* Boss fights: places where a boss (or its weapons) only counts player 1.
 *
 * interaction.cpp makes player 2 "the player" while a message or collision
 * involves player 2, so hits on bosses work for both players. What is left
 * are checks a boss makes on its own, outside any message, and effects it
 * applies a frame later:
 *   - Major Burrows (Dodoryu) checks every frame whether "the player" just
 *     landed a ground pound (MR::isPlayerHipDropLand): the way to make him
 *     jump out of the ground. Player 2's ground pounds are now checked too.
 *   - Bomb Boos (Bouldergeist's weapon, also in Ghostly's mansion): a spin
 *     catches one, and from then on it hangs from player 1's right hand and
 *     swings with Wii Remote 1, so player 2's spin made one fly to player 1.
 *     A Bomb Boo player 2 caught is remembered, and while it is on the
 *     tongue its logic runs with player 2 as "the player" (aiming.cpp's
 *     hooks, as for the objects player 2 is bound to: binds.cpp): it hangs
 *     from player 2's hand and swings with Wii Remote 2.
 *   - Bowser Jr.'s cannon shells (airship fights): a ground pound knocks one
 *     down and bounces "the player" up a frame later, which was player 1
 *     even when player 2 did the ground pound. The bounce now goes to the
 *     player nearer the shell (the one who just landed on it).
 */
#include "kamek.h"
#include "mp.hpp"
#include "Game/Boss/Dodoryu.hpp"
#include "Game/Enemy/BombTeresa.hpp"
#include "Game/LiveActor/LiveActor.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Player/MarioHolder.hpp"
#include "Game/Util/PlayerUtil.hpp"

// Replaces Dodoryu::control's call to Dodoryu::checkHipDrop: player 1's
// ground pound, then player 2's (as "the player").
static void checkHipDrops(Dodoryu* boss) {
    MpPlayerScope saved;
    MarioActor* aim = mpState()->aimPlayer;  // aiming.cpp: each check reads its own player's ground pound

    mpState()->aimPlayer = nullptr;
    boss->checkHipDrop();
    if (mpActivePlayer2() != nullptr) {
        mpEnterPlayer2(&saved);
        boss->checkHipDrop();
        mpLeavePlayer2(&saved);
    }
    mpState()->aimPlayer = aim;
}

kmCall(0x8004ED3C, checkHipDrops);

// A Bomb Boo player 2 caught and still swings (it is on the tongue).
bool mpIsPlayer2Boo(const LiveActor* actor) {
    MpState* state = mpState();

    for (s32 i = 0; i < MP_PLAYER2_BOOS; i++) {
        if (state->player2Boos[i] == actor) {
            if (static_cast< const BombTeresa* >(actor)->isTouchTongue()) {
                return true;
            }
            state->player2Boos[i] = nullptr;  // thrown, burst or let go
            state->player2BooCount--;
        }
    }
    return false;
}

// Replaces BombTeresa::receiveMsgPlayerAttack's (spin attack) and
// BombTeresa::receiveOtherMsg's (spin range) calls to requestDrift, the
// catch. During a message from player 2, "the player" is player 2
// (interaction.cpp): then the Bomb Boo is player 2's.
static bool requestDrift(BombTeresa* bomb) {
    MpState* state = mpState();
    MarioActor* player2 = mpActivePlayer2();
    bool caught = bomb->requestDrift();

    if (!caught) {
        return false;
    }
    for (s32 i = 0; i < MP_PLAYER2_BOOS; i++) {
        if (state->player2Boos[i] == bomb) {  // (left from an earlier catch)
            state->player2Boos[i] = nullptr;
            state->player2BooCount--;
        }
    }
    if (player2 != nullptr && MR::getMarioHolder()->getMarioActor() == player2) {
        for (s32 i = 0; i < MP_PLAYER2_BOOS; i++) {
            if (state->player2Boos[i] == nullptr) {
                state->player2Boos[i] = bomb;
                state->player2BooCount++;
                break;
            }
        }
    }
    return true;
}

kmCall(0x800E0E98, requestDrift);
kmCall(0x800E108C, requestDrift);

// The bounce off a knocked-down cannon shell, for the player nearer it.
static void jumpShellPlayer(const TVec3f& up, const LiveActor* shell) {
    MarioActor* player2 = mpActivePlayer2();
    MpPlayerScope saved;

    if (player2 == nullptr || shell->mPosition.squared(player2->mPosition) >= shell->mPosition.squared(*MR::getPlayerPos())) {
        MR::jumpPlayer(up);
        return;
    }
    mpEnterPlayer2(&saved);
    MR::jumpPlayer(up);
    mpLeavePlayer2(&saved);
}

// Replaces KoopaJrShipCannonShell::exeDown's call to MR::jumpPlayer; the
// shell is in r31 there (exeDown keeps `this` in r31).
static asm void jumpShellPlayerFromExeDown(register const TVec3f& up) {
    nofralloc
    mr r4, r31
    b jumpShellPlayer
}

kmCall(0x801153F0, jumpShellPlayerFromExeDown);
