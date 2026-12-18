/* Player 2's controls: while player 2 updates (MpState::p2Context, set by
 * player2.cpp and interaction.cpp), the game's controller accessor
 * MR::getWPad swaps channels 0 and 1, so all of Mario's input code
 * ("player" = channel 0) reads Wii Remote 2. So do the sounds of the
 * remote's speaker: player 2's come from Wii Remote 2.
 */
#include "kamek.h"
#include "mp.hpp"
#include "Game/AudioLib/AudSpeakerWrap.hpp"
#include "Game/LiveActor/LiveActor.hpp"
#include "Game/Screen/LayoutActor.hpp"
#include "Game/Screen/LayoutManager.hpp"
#include "Game/Screen/StarPointerController.hpp"
#include "Game/Screen/StarPointerDirector.hpp"
#include "Game/Screen/StarPointerLayout.hpp"
#include "Game/System/WPad.hpp"
#include "Game/System/WPadHolder.hpp"
#include "Game/Util/StarPointerUtil.hpp"

// Replaces MR::getWPad's call to WPadHolder::getWPad.
static WPad* getWPadForPlayer(WPadHolder* holder, s32 channel) {
    if (mpState()->p2Context && (channel == 0 || channel == 1)) {
        channel ^= 1;
    }
    return holder->getWPad(channel);
}

kmCall(0x803AB584, getWPadForPlayer);

// Replaces MR::getWPad in the game's three Wii Remote callbacks (a remote
// connects or drops out, its extension changes, its battery level arrives).
// They come from the Wii Remote library's interrupt, at any moment: one that
// lands inside player 2's update would get the other remote, and mark that
// one as connected, gone or without its Nunchuk. They name a real channel:
// no swap. (Only on a real Wii: Dolphin's remotes connect at boot.)
static WPad* getWPadOfChannel(s32 channel) {
    MpState* state = mpState();
    bool context = state->p2Context;
    WPad* pad;

    state->p2Context = false;
    pad = MR::getWPad(channel);
    state->p2Context = context;
    return pad;
}

kmCall(0x803AA420, getWPadOfChannel);  // WPad::connectCallback
kmCall(0x803AA480, getWPadOfChannel);  // WPad::extensionCallback
kmCall(0x803AA500, getWPadOfChannel);  // WPad::getInfoCallback

// Replaces MR::startCSSound's call of AudSpeakerWrap::start (a sound from a
// Wii Remote's speaker: the spin's chime, a star bit caught, a launch
// star's pull...; nearly all ask for Wii Remote 1's): what is played for
// player 2 comes from Wii Remote 2. (The co-star's own sounds name Wii
// Remote 2 already.)
static void startSpeakerSound(s32 sound, s32 channel) {
    if (channel == 0 && mpState()->p2Context) {
        channel = 1;
    }
    AudSpeakerWrap::start(sound, channel);
}

kmCall(0x803F9D60, startSpeakerSound);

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
#ifdef MP_DEBUG_PAD2_FROM
    // Debug: Wii Remote 2 counts as switched off until t=N of each stage
    // (the test Dolphin has it on from boot; a player switches it on at
    // any moment: in a cutscene, in the middle of play).
    if (channel == 1 && mpState()->debug.stageFrames < MP_DEBUG_PAD2_FROM) {
        return false;
    }
#endif
#ifdef MP_DEBUG_PAD2_GONE
    // Debug: Wii Remote 2 drops out at t=N for two seconds (in the middle of
    // what the test has player 2 doing then: a talk, a ride).
    if (channel == 1 && mpState()->debug.stageFrames - MP_DEBUG_PAD2_GONE < 120u) {
        return false;
    }
#endif
#ifdef MP_DEBUG_FUZZ
    // Random play (debug_fuzz.cpp): Wii Remote 2 drops out now and then, at
    // whatever moment that is for player 2 (on a pole, in a talk, in the
    // air, down).
    if (channel == 1 && mpDebugFuzzPadGone()) {
        return false;
    }
#endif
    // Player 2 needs the Nunchuk (the stick): a Wii Remote 2 without one
    // leaves player 2 out, as a Wii Remote 2 that is off does, and its
    // pointer stays the game's co-star pointer. Plugged in, player 2 joins.
    return pad != nullptr && pad->mIsConnected && (channel == 0 || pad->mIsSubPadConnected);
}

/* Pointer menus: the pause menu's buttons, a talk's yes/no choice, the
 * scenario select's stars, the galaxy map. The game asks for Wii Remote 1's
 * pointer (channel 0) and its A. With player 2 on and Wii Remote 2
 * connected, either pointer picks and either A decides; in a conversation
 * (its yes/no choice) only the talker's Wii Remote. Bit 0: Wii Remote 1,
 * bit 1: Wii Remote 2.
 */
static u32 menuRemotes() {
    MpState* state = mpState();

    if (!state->settings.player2 || !mpPadConnected(1)) {
        return 1;
    }
    if (state->talkBusy) {
        return state->talkPlayer2 ? 2 : 1;
    }
    return 3;
}

static asm bool pointingPaneOriginal(register const LayoutActor*, register const char*, register s32, register bool,
                                     register const char*) {
    nofralloc
    stwu r1, -32(r1)
    lis r12, 0x803F
    ori r12, r12, 0xA9F0  // MR::isStarPointerPointingPane + 4
    mtctr r12
    bctr
}

static asm bool pointingTargetOriginal(register const LayoutActor*, register const char*, register s32, register bool,
                                       register const char*) {
    nofralloc
    stwu r1, -64(r1)
    lis r12, 0x803F
    ori r12, r12, 0xABD8  // MR::isStarPointerPointingTarget + 4
    mtctr r12
    bctr
}

typedef bool (*PanePointing)(const LayoutActor*, const char*, s32, bool, const char*);

// Wii Remote 2's pointer on a pane. The game's own question says no while
// the pointer is in one of the modes that count Wii Remote 2 out (a talk's
// yes/no choice, the pause menu, the scenario select): then the pane is
// asked itself, so that player 2 can answer the yes/no of their own talk and
// pick a scenario's star.
static bool pointing2(PanePointing original, const LayoutActor* layout, const char* pane, bool touch,
                      const char* strength) {
    if (original(layout, pane, 1, touch, strength)) {
        return true;
    }
    return mpPadConnected(1) && MR::isStarPointerInScreen(1) &&
           layout->getLayoutManager()->isPointing(pane, MR::getStarPointerScreenPositionOrEdge(1));
}

// Wii Remote 1's pointer on a layout's pane (channel 0): the menu's remotes.
static bool menuPointing(PanePointing original, const LayoutActor* layout, const char* pane, s32 channel, bool touch,
                         const char* strength) {
    u32 remotes = channel == 0 ? menuRemotes() : 1 << channel;

#if defined(MP_DEBUG_MENUS) || defined(MP_DEBUG_SELECT)
    mpState()->debug.menusLayout = layout;  // debug_menus.cpp: the menu to point at
#endif
    return ((remotes & 1) && original(layout, pane, 0, touch, strength)) ||
           ((remotes & 2) && pointing2(original, layout, pane, touch, strength));
}

static bool pointingPane(const LayoutActor* layout, const char* pane, s32 channel, bool touch, const char* strength) {
    return menuPointing(pointingPaneOriginal, layout, pane, channel, touch, strength);
}

static bool pointingTarget(const LayoutActor* layout, const char* pane, s32 channel, bool touch, const char* strength) {
    return menuPointing(pointingTargetOriginal, layout, pane, channel, touch, strength);
}

// A dome's galaxy select (SphereSelector) asks whether Wii Remote 1's
// pointer is on a galaxy, its back button or the globe
// (MR::isStarPointerPointing1PWithoutCheckZ): the menu's remotes' pointers.
// Wii Remote 2's pointer counts as invalid there (the dome has no player 2):
// its position is put to the game's own hit check for that question
// (checkPointingWithoutCheckZ). (Turning the globe by holding A stays Wii
// Remote 1's.)
typedef bool (*PointingCheck)(u32* info, const TVec3f& world, const TVec2f& screen, f32 depth, f32 radius);

static bool spherePointing(const LiveActor* actor, const char* strength, bool touch, bool noShoot) {
    u32 remotes = menuRemotes();
    StarPointerDirector* director;
    StarPointerController* controller;
    u32 info[3];

    if ((remotes & 1) && MR::isStarPointerPointing1PWithoutCheckZ(actor, strength, touch, noShoot)) {
        return true;
    }
    if (!(remotes & 2) || !MR::isStarPointerInScreen(1)) {
        return false;
    }
    director = StarPointerFunction::getStarPointerDirector();
    controller = &director->mControllers[1];
    info[0] = reinterpret_cast< u32 >(actor->mStarPointerTarget);  // StarPointerTargetInfo(target, null, null)
    info[1] = 0;
    info[2] = 0;
    return reinterpret_cast< PointingCheck >(0x803FA478)(info, controller->mWorldPos, controller->mPastInfo.mPos,
                                                       controller->mPastInfo.mViewDistZ,
                                                       director->getStarPointerLayout(1)->getRadius());
}

kmCall(0x8019CAC0, spherePointing);  // SphereSelectorFunction::tryRegisterPointingTarget's MR::isStarPointerPointing1PWithoutCheckZ

// A on the menu's remotes (menus run outside player 2's update: not swapped).
static bool menuDecide() {
    u32 remotes = menuRemotes();
    u32 pressed = 0;

    if (remotes & 1) {
        pressed = mpPadTrigger(0);
    }
    if (remotes & 2) {
        pressed |= mpPadTrigger(1);
    }
    return (pressed & KPAD_A) != 0;
}

static bool menuDecideA(s32) {
    return menuDecide();
}

// B on the menu's remotes: a menu's "back" (the galaxy map player 2 opened
// with the map Luma could only be left with Wii Remote 1's B).
static bool menuCancel() {
    u32 remotes = menuRemotes();
    u32 pressed = 0;

    if (remotes & 1) {
        pressed = mpPadTrigger(0);
    }
    if (remotes & 2) {
        pressed |= mpPadTrigger(1);
    }
    return (pressed & KPAD_B) != 0;
}

static bool menuCancelB(s32) {
    return menuCancel();
}

kmBranch(0x803FA9EC, pointingPane);    // MR::isStarPointerPointingPane: buttons (pause menu, yes/no), galaxy map icons
kmBranch(0x803FABD4, pointingTarget);  // MR::isStarPointerPointingTarget: the scenario select's stars
kmBranch(0x803D2B6C, menuDecide);      // MR::testDPDMenuPadDecideTrigger: a pointed button's A
kmCall(0x8035A6F0, menuDecideA);       // GalaxyMap::tryFocusIn's MR::testCorePadTriggerA(0): a galaxy icon
kmCall(0x8035C5D8, menuDecideA);       // GalaxyMapController::tryChangeMode's MR::testCorePadTriggerA(0)
kmCall(0x8035C73C, menuDecideA);       // GalaxyMapController::tryDisplayAndKeyWait's MR::testCorePadTriggerA(0)
kmCall(0x8035DBCC, menuDecideA);       // GalaxyMapGalaxyDetail::exeDisplay's MR::testCorePadTriggerA(0)
kmCall(0x8035C50C, menuCancel);        // GalaxyMapController::tryPushBackButton's MR::testSystemTriggerB(): leave the map
kmCall(0x8037DD00, menuCancelB);       // ScenarioSelectLayout::tryCancel's MR::testCorePadTriggerB(0): back from the scenario select
kmCall(0x801ACDFC, menuCancelB);       // AstroDomeGalaxySelector::exeGalaxySelect's MR::testCorePadTriggerB(0): leave the dome's galaxy select
kmCall(0x80357C74, menuCancelB);       // GalaxyConfirmLayout::exeSelecting's MR::testCorePadTriggerB(0): the dome's "go to this galaxy?" back
