/* MP_DEBUG_SELECT (debug builds): the selection screens with Wii Remote 2's
 * pointer and A (input.cpp). f: system frames since the stage was asked for.
 *   1  a dome (MP_DEBUG_STAGE=AstroDome, MP_DEBUG_SCENARIO=1 the Terrace,
 *      with MP_DEBUG_PROGRESS): Mario is pulled up by the dome's blue star
 *      (Wii Remote 1's pointer and A: his own way in, from f=300); once the
 *      galaxy select waits (60 frames), Wii Remote 2's pointer on the
 *      galaxy nearest the screen's middle, its A every 40 frames ("select
 *      f=N galaxy: ..." lines); the "go to this galaxy?" window: the
 *      pointer on its button, A; then the galaxy's scenario select as in 2
 *   2  a galaxy's scenario select straight from the title (debug.cpp asks
 *      for it: MR::requestStartScenarioSelect): Wii Remote 2's pointer on
 *      the first star (Star1), A every 40 frames. With MP_DEBUG_PROGRESS
 *      and MP_DEBUG_SCENARIO=2 star 1 is taken and star 2 new: an A from no
 *      pointer would pick star 2, Wii Remote 2's pointer picks star 1
 *   3  the scenario select the test's own script leads to (MP_DEBUG_TALK:
 *      Rosalina's question about the last battle, answered Yes by Luigi, its
 *      movie, then the select): Wii Remote 1's pointer on star 1 and its A
 *      (a talk still open at the stage's end left these menus to the
 *      talker's Wii Remote: player2.cpp, forgetPlayer2)
 * The stage that follows logs "select: in S scenario N" and ends the test
 * 300 frames into it ("test done: select").
 *
 * MP_DEBUG_SELECT_BACK (with MP_DEBUG_SELECT=1): Wii Remote 2's B first
 * leaves each screen once (input.cpp, menuCancel), then the way goes on as
 * above: B in the "go to this galaxy?" window (back at the galaxy select),
 * B in the scenario select (back in the dome: the blue star pulls Mario
 * up again), B in the galaxy select (Mario comes down; the same). Lines
 * "select f=N back: ..." for each, in that order.
 */
#include "kamek.h"
#include "mp.hpp"

#ifdef MP_DEBUG
#ifndef MP_DEBUG_SELECT
void mpDebugSelectFrame(MpState*) {
}

void mpDebugSelectInput() {
}
#else
#include "Game/LiveActor/AllLiveActorGroup.hpp"
#include "Game/LiveActor/LiveActor.hpp"
#include "Game/LiveActor/Spine.hpp"
#include "Game/Map/SphereSelector.hpp"
#include "Game/MapObj/AstroDomeGalaxySelector.hpp"
#include "Game/Scene/SceneObjHolder.hpp"
#include "Game/Screen/GalaxyConfirmLayout.hpp"
#include "Game/Screen/LayoutActor.hpp"
#include "Game/Screen/StarPointerController.hpp"
#include "Game/Screen/StarPointerDirector.hpp"
#include "Game/Util/CameraUtil.hpp"
#include "Game/Util/LayoutUtil.hpp"
#include "Game/Util/LiveActorUtil.hpp"
#include "Game/Util/ObjUtil.hpp"
#include "Game/Util/ScreenUtil.hpp"
#include "Game/Util/SceneUtil.hpp"
#include "Game/Util/StarPointerUtil.hpp"
#include "Game/Util/StringUtil.hpp"
#include <revolution/os.h>

#define DOME_SELECTOR_VTABLE 0x8057A174    // __vt__23AstroDomeGalaxySelector
#define MINIATURE_GALAXY_VTABLE 0x80585674  // __vt__15MiniatureGalaxy
#define SCENARIO_SELECT_VTABLE 0x805C45C4   // __vt__20ScenarioSelectLayout
#define BLUE_STAR_VTABLE 0x80579D08         // __vt__17AstroDomeBlueStar

#define SELECT_CHANNEL (MP_DEBUG_SELECT == 3 ? 0 : 1)  // the Wii Remote that picks the star

enum { STEP_WAIT, STEP_GALAXY, STEP_CONFIRM, STEP_SCENARIO, STEP_STAGE };

// The live actor with that vtable (for the galaxies: the one nearest the
// screen's middle, on screen).
static LiveActor* findActor(u32 vtable, bool onScreen) {
    AllLiveActorGroup* group = MR::getAllLiveActorGroup();
    LiveActor* best = nullptr;
    f32 bestDistance = 0.0f;
    TVec2f screen;

    for (s32 i = 0; i < group->getObjNum(); i++) {
        LiveActor* actor = group->getActor(i);
        if (*reinterpret_cast< u32* >(actor) != vtable || MR::isDead(actor)) {
            continue;
        }
        if (!onScreen) {
            return actor;
        }
        if (MR::calcScreenPosition(&screen, actor->mPosition)) {
            f32 dx = screen.x - MR::getScreenWidth() * 0.5f;
            f32 dy = screen.y - 228.0f;
            if (best == nullptr || dx * dx + dy * dy < bestDistance) {
                best = actor;
                bestDistance = dx * dx + dy * dy;
            }
        }
    }
    return best;
}

static void pointerAt(s32 channel, const TVec2f& pos) {
    StarPointerController* controller = &StarPointerFunction::getStarPointerDirector()->mControllers[channel];

    controller->mInfo.mPos = pos;
    controller->mInfo.mInScreen = true;
}

static void pressA(s32 channel, u32 since) {
    u32* buttons = mpPadButtons(channel);

    if (buttons != nullptr && since % 40 < 4) {
        buttons[1] |= KPAD_A;
        if (since % 40 == 0) {
            buttons[2] |= KPAD_A;
        }
    }
}

#ifdef MP_DEBUG_SELECT_BACK
#define BACK_WINDOW 1
#define BACK_SCENARIO 2
#define BACK_GALAXY 4
#define BACK_PENDING 8

// Wii Remote 2's B, this frame.
static void pressB(MpDebug* debug, const char* where) {
    u32* buttons = mpPadButtons(1);

    if (buttons != nullptr) {
        buttons[1] |= KPAD_B;
        buttons[2] |= KPAD_B;
        debug->selectBacked |= BACK_PENDING;
        OSReport("[mp] select f=%u back: Wii Remote 2's B in %s\n", debug->selectTicks, where);
    }
}
#endif

static void step(MpDebug* debug, u8 next, const char* what) {
    debug->selectStep = next;
    debug->selectFrame = debug->selectTicks;
    OSReport("[mp] select f=%u: step %d, %s\n", debug->selectTicks, next, what);
}

// (Not while scenes change: no actors then.)
static AstroDomeGalaxySelector* domeSelector() {
    return mpDebugSceneRuns() && MR::isEqualStageName("AstroDome") ? static_cast< AstroDomeGalaxySelector* >(findActor(DOME_SELECTOR_VTABLE, false))
                                             : nullptr;
}

static const LayoutActor* scenarioSelect() {
    const LayoutActor* layout = mpState()->debug.menusLayout;  // input.cpp: the last layout asked about

    return layout != nullptr && *reinterpret_cast< const u32* >(layout) == SCENARIO_SELECT_VTABLE && !MR::isDead(layout)
               ? layout
               : nullptr;
}

// Every frame of a stage (the scenario select's scene has no such frames:
// the rest runs with the input, every frame of the system).
void mpDebugSelectFrame(MpState* state) {
    MpDebug* debug = &state->debug;

    if (state->player2 == nullptr || (MP_DEBUG_SELECT == 3 && debug->selectStep < STEP_SCENARIO)) {
        return;
    }
    if (debug->selectStep != STEP_STAGE) {
        OSReport("[mp] select f=%u: in %s scenario %ld\n", debug->selectTicks, MR::getCurrentStageName(),
                 MR::getCurrentScenarioNo());
        step(debug, STEP_STAGE, "the stage runs");
    }
    if (debug->stageFrames == 300) {
        mpDebugTestDone("select");
    }
}

// The screens shown: logs and steps.
static void watch(MpState* state) {
    MpDebug* debug = &state->debug;
    u32 since = debug->selectTicks - debug->selectFrame;
    AstroDomeGalaxySelector* selector;

    if (scenarioSelect() != nullptr && debug->selectStep < STEP_SCENARIO) {
        debug->selectLayout = scenarioSelect();
        step(debug, STEP_SCENARIO, "the scenario select shows");
    }
    selector = domeSelector();
#ifdef MP_DEBUG_SELECT_BACK
    if (debug->selectTicks % 100 == 0) {
        OSReport("[mp] select f=%u back: stage %s, selector %p waits %d, step %d, backed %d\n", debug->selectTicks,
                 mpDebugSceneRuns() ? MR::getCurrentStageName() : "(none)", selector,
                 selector != nullptr && SphereSelectorFunction::isSelectWait(), debug->selectStep, debug->selectBacked);
    }
    if (debug->selectBacked & BACK_PENDING) {
        // The screen B was pressed in is gone: back a step.
        if (debug->selectStep == STEP_CONFIRM && selector != nullptr && MR::isDead(selector->mConfirmLayout)) {
            debug->selectBacked = (debug->selectBacked & ~BACK_PENDING) | BACK_WINDOW;
            step(debug, STEP_WAIT, "back: the galaxy's window is gone, the galaxy select again");
        } else if (debug->selectStep == STEP_SCENARIO && mpDebugSceneRuns() && MR::isEqualStageName("AstroDome")) {
            // (Mario stands in the dome again: the blue star pulls him up.)
            debug->selectBacked = (debug->selectBacked & ~BACK_PENDING) | BACK_SCENARIO;
            step(debug, STEP_WAIT, "back: the scenario select is gone, the dome again");
        } else if (debug->selectStep == STEP_GALAXY && (selector == nullptr || !SphereSelectorFunction::isSelectWait())) {
            debug->selectBacked = (debug->selectBacked & ~BACK_PENDING) | BACK_GALAXY;
            step(debug, STEP_WAIT, "back: the galaxy select is left");
        }
        return;
    }
#endif
    if (debug->selectTicks % 300 == 0) {
        OSReport("[mp] select f=%u: stage %s, dome's selector %p, step %d\n", debug->selectTicks, MR::getCurrentStageName(),
                 selector, debug->selectStep);
    }
    if (selector == nullptr) {
        return;
    }
    if (debug->selectStep == STEP_WAIT) {
        if (!SphereSelectorFunction::isSelectWait()) {
            debug->selectFrame = debug->selectTicks;
        } else if (since == 60) {
            debug->selectGalaxy = findActor(MINIATURE_GALAXY_VTABLE, true);
            step(debug, STEP_GALAXY, "the galaxy select waits: Wii Remote 2 on a galaxy");
        }
    }
    if (debug->selectStep == STEP_GALAXY && !MR::isDead(selector->mConfirmLayout)) {
        step(debug, STEP_CONFIRM, "the galaxy's window shows: Wii Remote 2 on its button");
    }
    if (debug->selectStep >= STEP_GALAXY && debug->selectStep <= STEP_CONFIRM && since % 20 == 0) {
        LiveActor* pointed = MR::isExistSceneObj(SceneObj_SphereSelector)  // (the dome runs: selector found)
                                 ? MR::getSceneObj< SphereSelector >(SceneObj_SphereSelector)->mPointingTarget
                                 : nullptr;
        TVec2f screen;
        if (debug->selectGalaxy != nullptr) {
            MR::calcScreenPosition(&screen, debug->selectGalaxy->mPosition);
        }
        OSReport("[mp] select f=%u galaxy: %p at (%d %d) | pointed %p (the galaxy %d) | selector nrv %p | window %d | pointer 1 in screen %d, 2 (%d %d) in screen %d\n",
                 debug->selectTicks, debug->selectGalaxy, (int)screen.x, (int)screen.y, pointed, pointed == debug->selectGalaxy,
                 selector->mSpine->getCurrentNerve(), !MR::isDead(selector->mConfirmLayout), MR::isStarPointerInScreen(0),
                 (int)MR::getStarPointerScreenPositionOrEdge(1).x, (int)MR::getStarPointerScreenPositionOrEdge(1).y,
                 MR::isStarPointerInScreen(1));
    }
}

// After the Wii Remotes are read.
void mpDebugSelectInput() {
    MpState* state = mpState();
    MpDebug* debug = &state->debug;
    u32 since;
    AstroDomeGalaxySelector* selector;
    const LayoutActor* layout;
    TVec2f screen;

    if (state->player2 != nullptr || debug->titleFrame != 0xFFFFFFFF) {
        return;  // (a stage, or the title before the debug stage is asked for)
    }
    debug->selectTicks++;
    watch(state);
    since = debug->selectTicks - debug->selectFrame;
#ifdef MP_DEBUG_SELECT_BACK
    if (debug->selectBacked & BACK_PENDING) {
        return;
    }
    if (debug->selectStep == STEP_SCENARIO && since == 160 && !(debug->selectBacked & BACK_SCENARIO)) {
        pressB(debug, "the scenario select");
        return;
    }
#endif
    if (debug->selectStep == STEP_SCENARIO && since >= 120) {
        layout = debug->selectLayout;
        if (!MR::isDead(layout)) {
            bool found = mpDebugPointAt(layout, "Star1", SELECT_CHANNEL);
            if (since % 40 == 0) {
                OSReport("[mp] select f=%u scenario: Wii Remote %d's pointer on star 1 found %d, A %d\n", debug->selectTicks,
                         SELECT_CHANNEL + 1, found, since >= 160);
            }
            if (since >= 160) {
                pressA(SELECT_CHANNEL, since);  // (after 40 frames on the star: an A before the pointing counts picks the first new star)
            }
        }
        return;
    }
    selector = domeSelector();
    if (selector == nullptr && debug->selectStep == STEP_WAIT && mpDebugSceneRuns() && MR::isEqualStageName("AstroDome") &&
        debug->selectTicks >= 300) {
        // Mario is pulled up to the dome's sky by its blue star: player 1's
        // own way in (Wii Remote 1's pointer on it, A).
        LiveActor* star = findActor(BLUE_STAR_VTABLE, false);
        if (star != nullptr && MR::calcScreenPosition(&screen, star->mPosition)) {
            pointerAt(0, screen);
            pressA(0, debug->selectTicks);
        }
    }
    if (selector == nullptr || since < 30) {
        return;
    }
#ifdef MP_DEBUG_SELECT_BACK
    // The window first, then the scenario select (above), then the galaxy
    // select itself.
    // (No A before a screen's B.)
    if (debug->selectStep == STEP_CONFIRM && !(debug->selectBacked & BACK_WINDOW)) {
        mpDebugPointAt(selector->mConfirmLayout, "BoxStartButton", 1);
        if (since == 60) {
            pressB(debug, "the galaxy's window");
        }
        return;
    }
    if (debug->selectStep == STEP_GALAXY && (debug->selectBacked & (BACK_SCENARIO | BACK_GALAXY)) == BACK_SCENARIO) {
        if (since == 40) {
            pressB(debug, "the galaxy select");
        }
        return;
    }
#endif
    if (debug->selectStep == STEP_GALAXY && debug->selectGalaxy != nullptr) {
        MR::calcScreenPosition(&screen, debug->selectGalaxy->mPosition);
        pointerAt(1, screen);
        pressA(1, since);
    }
    if (debug->selectStep == STEP_CONFIRM) {
        mpDebugPointAt(selector->mConfirmLayout, "BoxStartButton", 1);
        pressA(1, since);
    }
}
#endif
#endif
