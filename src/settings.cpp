/* Multiplayer settings page in the pause menu.
 *
 * In the pause menu, button 2 (Wii Remote 1) swaps the galaxy and scenario
 * titles for the settings: D-pad up/down chooses a setting, left/right
 * changes it, button 2 again shows the titles. Settings last until the
 * game is turned off.
 *
 * Test builds (-D MP_WARP) add a last row, Warp: left/right chooses a
 * galaxy and scenario, button 1 goes there.
 */
#include "kamek.h"
#include "mp.hpp"
#include "Game/Screen/PauseMenu.hpp"
#include "Game/Util/GamePadUtil.hpp"
#include "Game/Util/LayoutUtil.hpp"
#include "Game/Util/MessageUtil.hpp"
#include "Game/Util/SceneUtil.hpp"
#include "Game/Util/SoundUtil.hpp"
#include <cstddef>
#ifdef MP_WARP
#include "Game/Util/SequenceUtil.hpp"
#endif

struct Setting {
    const wchar_t* name;
    const wchar_t* values[4];
    u8 count;    // of values
    u32 offset;  // u8 in MpSettings: the value's index
};

static const Setting sSettings[] = {
    { L"Split screen", { L"Off", L"30 fps", L"60 fps", L"Auto" }, 4, offsetof(MpSettings, splitScreen) },
    { L"Player 2", { L"Off", L"On" }, 2, offsetof(MpSettings, player2) },
    { L"Respawn", { L"Lose a life", L"At partner" }, 2, offsetof(MpSettings, respawnAtPartner) },
    { L"When close", { L"Stay split", L"One screen" }, 2, offsetof(MpSettings, together) },
};

#define SETTING_COUNT (sizeof(sSettings) / sizeof(sSettings[0]))

#ifdef MP_WARP
struct Destination {
    const wchar_t* name;
    const char* stage;
    s32 scenario;
};

static const Destination sDestinations[] = {
    { L"Comet Observatory", "AstroGalaxy", 1 },
    { L"Good Egg 1", "EggStarGalaxy", 1 },
    { L"Good Egg 3", "EggStarGalaxy", 3 },
    { L"Honeyhive 1", "HoneyBeeKingdomGalaxy", 1 },
    { L"Beach Bowl 1", "HeavenlyBeachGalaxy", 1 },
    { L"Beach Bowl 2", "HeavenlyBeachGalaxy", 2 },
    { L"Ghostly 1", "PhantomGalaxy", 1 },
    { L"Battlerock 1", "BattleShipGalaxy", 1 },
    { L"Gusty Garden 1", "CosmosGardenGalaxy", 1 },
    { L"Gusty Garden 2", "CosmosGardenGalaxy", 2 },
    { L"Ghostly 3", "PhantomGalaxy", 3 },
    { L"Peach's Castle", "PeachCastleGardenGalaxy", 1 },
    { L"Rolling Green 1", "TamakoroExLv1Galaxy", 1 },
    { L"Loopdeeloop 1", "SurfingLv1Galaxy", 1 },
    { L"Freezeflame 1", "IceVolcanoGalaxy", 1 },
    { L"Airship Armada 1", "KoopaJrShipLv1Galaxy", 1 },
    { L"Bowser's Star Reactor", "KoopaBattleVs1Galaxy", 1 },
};

#define DESTINATION_COUNT (sizeof(sDestinations) / sizeof(sDestinations[0]))
#define WARP_ROW SETTING_COUNT
#define ROW_COUNT (SETTING_COUNT + 1)
#else
#define ROW_COUNT SETTING_COUNT
#endif

static inline u8* settingValue(u32 index) {
    return reinterpret_cast< u8* >(reinterpret_cast< char* >(&mpState()->settings) + sSettings[index].offset);
}

static wchar_t* append(wchar_t* dst, const wchar_t* src) {
    while (*src != 0) {
        *dst++ = *src++;
    }
    *dst = 0;
    return dst;
}

// The scenario title is hidden in the prologue and the Comet Observatory.
static inline bool isScenarioTitleHidden() {
    return MR::isStageBeginPrologueEvent() || MR::isStageAstroLocation();
}

static void showSettings(PauseMenu* menu) {
    MpMenu* page = &mpState()->menu;
    wchar_t* p = page->text;

#ifdef MP_WARP
    if (page->selected == WARP_ROW) {
        p = append(p, L"Warp:  < ");
        p = append(p, sDestinations[page->warpChoice].name);
        p = append(p, L" >\nLeft/Right: choose   1: go");
    } else
#endif
    {
        const Setting& setting = sSettings[page->selected];
        p = append(p, setting.name);
        p = append(p, L":  < ");
        p = append(p, setting.values[*settingValue(page->selected)]);
        p = append(p, L" >\nUp/Down: choose   Left/Right: change");
    }
    MR::setTextBoxMessageRecursive(menu, "ShaStageTitle", L"Multiplayer");
    MR::setTextBoxMessageRecursive(menu, "ScenarioTitle", page->text);
    MR::showPaneRecursive(menu, "ScenarioTitle");
}

// What PauseMenu::init puts there.
static void showTitles(PauseMenu* menu) {
    if (MR::isEqualStageName("AstroDome")) {
        MR::setTextBoxMessageRecursive(menu, "ShaStageTitle", MR::getCurrentScenarioNameOnCurrentLanguage());
    } else {
        MR::setTextBoxMessageRecursive(menu, "ShaStageTitle", MR::getCurrentGalaxyNameOnCurrentLanguage());
    }
    if (isScenarioTitleHidden()) {
        MR::hidePaneRecursive(menu, "ScenarioTitle");
    } else {
        MR::setTextBoxMessageRecursive(menu, "ScenarioTitle", MR::getCurrentScenarioNameOnCurrentLanguage());
    }
}

// PauseMenu's vtable entry for control: the settings page's input.
static void controlPauseMenu(PauseMenu* menu) {
    MpMenu* page = &mpState()->menu;

    menu->PauseMenu::control();

    if (mpPadTrigger(0) & KPAD_2) {  // button 2 (the game has no MR:: helper for it)
        page->open = !page->open;
        MR::startSystemSE("SE_SY_SELECT_PAUSE_ITEM");
        if (page->open) {
            showSettings(menu);
        } else {
            showTitles(menu);
        }
        return;
    }
    if (!page->open) {
        return;
    }
    if (MR::testCorePadTriggerUp(0) || MR::testCorePadTriggerDown(0)) {
        if (MR::testCorePadTriggerUp(0)) {
            page->selected = page->selected == 0 ? ROW_COUNT - 1 : page->selected - 1;
        } else {
            page->selected = (page->selected + 1) % ROW_COUNT;
        }
        MR::startSystemSE("SE_SY_SELECT_PAUSE_ITEM");
        showSettings(menu);
    }
#ifdef MP_WARP
    else if (page->selected == WARP_ROW) {
        if (MR::testCorePadTriggerLeft(0)) {
            page->warpChoice = page->warpChoice == 0 ? DESTINATION_COUNT - 1 : page->warpChoice - 1;
        } else if (MR::testCorePadTriggerRight(0)) {
            page->warpChoice = (page->warpChoice + 1) % DESTINATION_COUNT;
        } else if (mpPadTrigger(0) & KPAD_1) {
            const Destination& destination = sDestinations[page->warpChoice];
            MR::startSystemSE("SE_SY_DECIDE_PAUSE_ITEM");
            MR::requestChangeStageInGameMoving(destination.stage, destination.scenario);
            return;
        } else {
            return;
        }
        MR::startSystemSE("SE_SY_SELECT_PAUSE_ITEM");
        showSettings(menu);
    }
#endif
    else if (MR::testCorePadTriggerLeft(0) || MR::testCorePadTriggerRight(0)) {
        const Setting& setting = sSettings[page->selected];
        u8* value = settingValue(page->selected);
        if (MR::testCorePadTriggerLeft(0)) {
            *value = *value == 0 ? setting.count - 1 : *value - 1;
        } else {
            *value = (*value + 1) % setting.count;
        }
        MR::startSystemSE("SE_SY_SELECT_PAUSE_ITEM");
        showSettings(menu);
    }
}

kmWritePointer(0x805C3344, controlPauseMenu);

// PauseMenu's vtable entry for appear: the pause menu opens on its titles.
static void appearPauseMenu(PauseMenu* menu) {
    MpMenu* page = &mpState()->menu;

    menu->PauseMenu::appear();
#ifdef MP_DEBUG_GAPS
    OSReport("[mp] gaps t=%u: pause menu appears\n", mpState()->debug.stageFrames);
#endif
#ifdef MP_DEBUG_MENUS
    mpState()->debug.menusPause = menu;  // debug_menus.cpp
    OSReport("[mp] menus t=%u: pause menu appears\n", mpState()->debug.stageFrames);
#endif
    if (page->open) {
        page->open = false;
        showTitles(menu);
    }
}

kmWritePointer(0x805C333C, appearPauseMenu);

/* Pausing from either Wii Remote. The game opens the pause menu once + or -
 * has been held for 12 frames on Wii Remote 1 (PauseButtonCheckerInGame),
 * and closes it on a press of + or - on Wii Remote 1 (PauseMenu's
 * Selecting step): Wii Remote 2 counts too, while player 2 plays (opening)
 * or is in the stage (closing). The menu itself stays Wii Remote 1's (its
 * buttons are pointed at with Wii Remote 1's pointer).
 */
#define KPAD_MINUS 0x1000

// Replaces PauseButtonCheckerInGame::update (its two words: frames + and -
// have been held).
static void updatePauseChecker(s32* heldFrames) {
    u32 held = mpPadHold(0);

    if (mpActivePlayer2() != nullptr) {
        held |= mpPadHold(1);
    }
    heldFrames[0] = (held & KPAD_PLUS) ? heldFrames[0] + 1 : 0;
    heldFrames[1] = (held & KPAD_MINUS) ? heldFrames[1] + 1 : 0;
}

kmBranch(0x803A5AEC, updatePauseChecker);

// Replaces PauseMenu::exeSelecting's MR::testCorePadTriggerPlus(0) (+ or -
// closes the menu; its own test of - on Wii Remote 1 follows).
static bool pauseMenuClosePressed(s32) {
    u32 pressed = mpPadTrigger(0);

    if (mpState()->player2 != nullptr) {
        pressed |= mpPadTrigger(1);
    }
#ifdef MP_DEBUG_GAPS
    if (pressed & (KPAD_PLUS | KPAD_MINUS)) {
        OSReport("[mp] gaps t=%u: pause menu closes (Wii Remote 1 %d, 2 %d)\n", mpState()->debug.stageFrames,
                 (mpPadTrigger(0) & (KPAD_PLUS | KPAD_MINUS)) != 0, (mpPadTrigger(1) & (KPAD_PLUS | KPAD_MINUS)) != 0);
    }
#endif
    return (pressed & (KPAD_PLUS | KPAD_MINUS)) != 0;
}

kmCall(0x80374C0C, pauseMenuClosePressed);
