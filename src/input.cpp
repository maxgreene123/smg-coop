/* Player 2's controls: while player 2 updates (MpState::p2Context, set by
 * player2.cpp and interaction.cpp), the game's controller accessor
 * MR::getWPad swaps channels 0 and 1, so all of Mario's input code
 * ("player" = channel 0) reads Wii Remote 2.
 */
#include "kamek.h"
#include "mp.hpp"
#include "Game/System/WPad.hpp"
#include "Game/System/WPadHolder.hpp"

// Replaces MR::getWPad's call to WPadHolder::getWPad.
static WPad* getWPadForPlayer(WPadHolder* holder, s32 channel) {
    if (mpState()->p2Context && (channel == 0 || channel == 1)) {
        channel ^= 1;
    }
    return holder->getWPad(channel);
}

kmCall(0x803AB584, getWPadForPlayer);

// WPadButton's (private) words: +0x04 held, +0x08 just pressed.
static inline u32* padButtons(s32 channel) {
    WPad* pad = MR::getWPad(channel);
    return pad != nullptr ? reinterpret_cast< u32* >(pad->mButton) : nullptr;
}

#ifdef MP_DEBUG
// (Only the scripted tests write the words; release builds leave it out.)
u32* mpPadButtons(s32 channel) {
    return padButtons(channel);
}
#endif

u32 mpPadHold(s32 channel) {
    u32* buttons = padButtons(channel);
    return buttons != nullptr ? buttons[1] : 0;
}

u32 mpPadTrigger(s32 channel) {
    u32* buttons = padButtons(channel);
    return buttons != nullptr ? buttons[2] : 0;
}

/* Windows that wait for A on Wii Remote 1 ("A to continue"), any of which
 * player 2 can bring up (a talk, a form of their own, a star they took):
 * A on either Wii Remote (in a stage with player 2; the file select and
 * the galaxy map are left alone). The result screens, the system windows,
 * the prologue's letter and the skips of a stage's intro share
 * MR::testSystemPadTriggerDecide; the others read
 * MR::testCorePadTriggerA(0) / testCorePadButtonA(0), which also serve
 * player 1's controls (rides, talks): those calls are replaced one by one.
 * (Both remotes are read: the same inside player 2's scope.)
 */
static bool padTriggerAEither(s32) {
    u32 pressed = mpPadTrigger(0);

    if (mpState()->player2 != nullptr) {
        pressed |= mpPadTrigger(1);
    }
    return (pressed & KPAD_A) != 0;
}

static bool padButtonAEither(s32) {
    u32 held = mpPadHold(0);

    if (mpState()->player2 != nullptr) {
        held |= mpPadHold(1);
    }
    return (held & KPAD_A) != 0;
}

static bool systemPadTriggerDecide() {
    return padTriggerAEither(0);
}

kmBranch(0x803D2AD0, systemPadTriggerDecide);    // MR::testSystemPadTriggerDecide
kmCall(0x80365C84, padTriggerAEither);           // InformationObserver::exeDisp: first-time explanations
kmCall(0x80375444, padTriggerAEither);           // PeachLetter::exeWait
kmCall(0x803770D0, padTriggerAEither);           // PictureBookLayout::exeWaitWithText: Rosalina's storybook pages
kmCall(0x802915FC, padTriggerAEither);           // TicoFat::exeInfo: a hungry Luma's new planet
kmCall(0x8037B76C, padTriggerAEither);           // ProloguePictureBook::exeKeyWait
kmCall(0x8036ACE0, padButtonAEither);            // LuigiLetter::exeWait

bool mpPadConnected(s32 channel) {
    WPad* pad = MR::getWPad(channel);
    return pad != nullptr && pad->mIsConnected;
}
