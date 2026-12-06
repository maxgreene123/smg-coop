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

bool mpPadConnected(s32 channel) {
    WPad* pad = MR::getWPad(channel);
    return pad != nullptr && pad->mIsConnected;
}
