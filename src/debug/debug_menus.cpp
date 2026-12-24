/* Menus, lives, the hub, comets and races with two players (debug builds,
 * sandbox "menus"). t = frames since player 2 appeared.
 *
 * In every debug build (helpers for debug_talk.cpp):
 *   mpDebugPointAt     puts a Wii Remote's pointer on a layout's pane
 *   mpDebugChooseYesNo a talk's yes/no choice with one Wii Remote
 *   mpDebugTalkEvents  logs what a talk did (yes/no, star bits, lives)
 *
 * MP_DEBUG_MENUS=N, one test per build. Every MENUS build also logs each
 * stage change ("menus f=F: stage S") and, while no stage has player 2 (the
 * title, the ending, the domes), a line every 600 frames.
 *   1  lives (EggStarGalaxy). t=1100: the game's lives 0, player 2's 2;
 *      t=1150 player 1 dies: one of player 2's lives ("player 1 down:
 *      respawning at partner", lives 0/1). t=1300: player 2's lives 0,
 *      player 2 dies: sits out ("player 2 down with no lives left"). t=1450
 *      a 1-up: lives 1/1, player 2 joins again (full health). t=1700 both
 *      0 lives, player 2 dies (sits out), t=1750 player 1 dies: the game's
 *      miss, GAME OVER, "Save your progress and quit?" (Wii Remote 2's
 *      No), "Quit without saving?" (its Yes), the file select with the
 *      lives back at 4/4; 300 frames into it: "test done: menus 1"
 *   2  pause menu buttons (EggStarGalaxy): t=1100 Wii Remote 2's + opens
 *      the pause menu; t=1160-1220 Wii Remote 2's pointer on its first
 *      button (continue), A at t=1200: the menu closes by the button.
 *      t=1300 Wii Remote 1 opens it again, t=1360-1420 Wii Remote 1's
 *      pointer and A (the control). "test done: menus 2" at t=1600
 *   3  skipped fly-in (EggStarGalaxy): the stage counts as visited
 *      (debug.cpp sets the save's flag before the load); Wii Remote 2's A
 *      every 30 frames from t=150 until player 2 joins: the intro is
 *      skipped, both players appear. "test done: menus 3" 300 frames after
 *      the join
 *   4  first-person view, the players touching (EggStarGalaxy): t=1050-1079
 *      Nunchuk 2's stick right (to the partner, then a stop), t=1160 Wii
 *      Remote 2's D-pad up, t=1190-1249 the stick right, t=1250-1309 up,
 *      t=1340 D-pad down; t=1400 Wii Remote 1's D-pad up, t=1430-1489 Nunchuk 1's stick
 *      up, t=1500 D-pad down. "fp" lines every 10 frames. Done t=1600
 *   5  purple coins (EggStarGalaxy, MP_DEBUG_SCENARIO=5): from t=1200
 *      player 2 is put on a live purple coin every 4 frames until none is
 *      left; then player 2 waits; "coins" lines; the Power Star appears for
 *      both. Done 600 frames after the last coin (t=3600 at the latest)
 *   6  daredevil comet (BattleShipGalaxy, MP_DEBUG_SCENARIO=4: 1 HP each):
 *      t=1200 player 2 is hurt once: the game's miss for both, not a
 *      respawn at the partner (`daredevil comet: player 2 down ...`, `player
 *      2 sits out the miss`). A comet's miss ends at its "retry?" buttons:
 *      t=1700 answers Yes. After the restart (t=1200 again) player 1 is
 *      hurt: the same. "test done: menus 6" at t=600 of the third start
 */
#include "kamek.h"
#include "mp.hpp"

#ifdef MP_DEBUG
#include "Game/LiveActor/AllLiveActorGroup.hpp"
#include "Game/LiveActor/LiveActor.hpp"
#include "Game/MapObj/Coin.hpp"
#include "Game/Player/Mario.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Player/MarioState.hpp"
#include "Game/Camera/CameraContext.hpp"
#include "Game/Camera/CameraDirector.hpp"
#include "Game/Camera/CameraManSubjective.hpp"
#include "Game/Camera/CameraSubjective.hpp"
#include "Game/Scene/SceneObjHolder.hpp"
#include "Game/Screen/ButtonPaneController.hpp"
#include "Game/Screen/GameSceneLayoutHolder.hpp"
#include "Game/Screen/LayoutActor.hpp"
#include "Game/Screen/LayoutManager.hpp"
#include "Game/Screen/PauseMenu.hpp"
#include "Game/Screen/StarPointerController.hpp"
#include "Game/Screen/StarPointerDirector.hpp"
#include "Game/Screen/YesNoController.hpp"
#include "Game/Screen/YesNoLayout.hpp"
#include "Game/System/GameDataFunction.hpp"
#include "Game/System/GameSequenceDirector.hpp"
#include "Game/System/GameSystem.hpp"
#include "Game/System/SaveDataHandleSequence.hpp"
#include "Game/LiveActor/Spine.hpp"
#include "Game/System/WPad.hpp"
#include "Game/System/WPadHolder.hpp"
#include "Game/System/WPadStick.hpp"
#include "Game/Util/CameraUtil.hpp"
#include "Game/Util/DemoUtil.hpp"
#include "Game/Util/EventUtil.hpp"
#include "Game/Util/GamePadUtil.hpp"
#include "Game/Util/LayoutUtil.hpp"
#include "Game/Util/LiveActorUtil.hpp"
#include "Game/Util/ObjUtil.hpp"
#include "Game/Util/SequenceUtil.hpp"
#include "Game/Util/PlayerUtil.hpp"
#include "Game/Util/SceneUtil.hpp"
#include "Game/Util/ScreenUtil.hpp"
#include "Game/Util/StarPointerUtil.hpp"
#include <revolution/os.h>

#define KPAD_MINUS 0x1000
#define GAME_SYSTEM_INSTANCE 0x806A1228  // SingletonHolder<GameSystem>::sInstance
#define SAVE_REMIND_NERVE 0x806A25FC     // SaveDataHandleSequenceNoSaveConfirmRemind::sInstance ("Quit without saving?")
#define POWER_STAR_VTABLE 0x80587430  // __vt__9PowerStar
#define COIN_VTABLE 0x8057D894        // __vt__4Coin

static void press(s32 channel, u32 buttons, bool trigger) {
    u32* words = mpPadButtons(channel);

    if (words != nullptr) {
        words[1] |= buttons;
        if (trigger) {
            words[2] |= buttons;
        }
    }
}

// A Wii Remote's pointer on a layout's pane (found by trying the screen in
// 8-pixel steps): written where the game reads the pointer (after the
// remotes are read). False if the pane is nowhere on the screen.
bool mpDebugPointAt(const LayoutActor* layout, const char* pane, s32 channel) {
    LayoutManager* manager = layout->getLayoutManager();
    StarPointerController* controller = &StarPointerFunction::getStarPointerDirector()->mControllers[channel];

    for (f32 y = 8.0f; y < 456.0f; y += 8.0f) {
        for (f32 x = 8.0f; x < MR::getScreenWidth(); x += 8.0f) {
            TVec2f pos(x, y);
            if (manager->isPointing(pane, pos)) {
                controller->mInfo.mPos = pos;
                controller->mInfo.mInScreen = true;
                return true;
            }
        }
    }
    return false;
}

static YesNoLayout* yesNoLayout() {
    YesNoLayout* layout = MR::getGameSceneLayoutHolder()->mYesNoLayout;

    return layout != nullptr && !MR::isDead(layout) && layout->mController->_C ? layout : nullptr;
}

// While a yes/no choice shows: the Wii Remote's pointer on the answer, its
// A every 30 frames (held 4). True while it shows.
bool mpDebugChooseYesNo(s32 channel, bool yes, u32 t) {
    YesNoLayout* layout = yesNoLayout();
    bool found;

    if (layout == nullptr) {
        return false;
    }
    found = mpDebugPointAt(layout, yes ? "BoxRight" : "BoxLeft", channel);
    if (t % 30 < 4) {
        press(channel, KPAD_A, t % 30 == 0);
    }
    if (t % 30 == 0) {
        StarPointerController* c = &StarPointerFunction::getStarPointerDirector()->mControllers[channel];
        OSReport("[mp] talk t=%u: Wii Remote %d's pointer on %s at (%d %d) found %d, button pointed %d, A\n", t, channel + 1,
                 yes ? "Yes" : "No", (int)c->mInfo.mPos.x, (int)c->mInfo.mPos.y, found,
                 (yes ? layout->mController->mButtonYesPaneCtrl : layout->mController->mButtonNoPaneCtrl)->isPointing());
    }
    return true;
}

// What a talk did: the yes/no choice showing and decided; every 20 frames
// star bits, lives, health.
void mpDebugTalkEvents(MpState* state, u32 t) {
    MpDebug* debug = &state->debug;
    YesNoLayout* layout = MR::getGameSceneLayoutHolder()->mYesNoLayout;
    bool shows = yesNoLayout() != nullptr;

    if (shows != debug->menusYesNo) {
        debug->menusYesNo = shows;
        OSReport("[mp] talk t=%u: yes/no %s\n", t, shows ? "shows" : "gone");
    }
    if (layout != nullptr && layout->mController->isSelected() && !debug->menusDecided) {
        debug->menusDecided = true;
        OSReport("[mp] talk t=%u: yes/no decided: yes %d\n", t, layout->mController->isSelectedYes());
    }
    if (t >= 1150 && t % 20 == 0) {
        OSReport("[mp] talk t=%u events: star bits %ld | lives %ld/%ld | p1 life %u/%u mode %u | p2 life %u/%u mode %u parked %d | demo %d\n",
                 t, MR::getStarPieceNum(), GameDataFunction::getPlayerLeft(), state->player2Lives, state->player1->mHealth,
                 state->player1->mMaxHealth, state->player1->mPlayerMode, state->player2->mHealth, state->player2->mMaxHealth,
                 state->player2->mPlayerMode, state->player2Parked, MR::isDemoActive());
    }
}

#ifndef MP_DEBUG_MENUS
void mpDebugMenusFrame(MpState*) {
}

void mpDebugMenusInput() {
}
#else

// A stage name's hash (stage changes).
static u32 nameHash(const char* name) {
    u32 hash = 5381;

    while (*name != 0) {
        hash = hash * 33 + *name++;
    }
    return hash;
}

static void logLives(MpState* state, u32 t, const char* what) {
    MarioActor* p1 = state->player1;
    MarioActor* p2 = state->player2;

    OSReport("[mp] menus t=%u %s: lives %ld/%ld out %d pending %d %d | p1 life %u free %d | p2 life %u parked %d free %d (%d %d %d) %d from p1\n",
             t, what, GameDataFunction::getPlayerLeft(), state->player2Lives, state->player2Out, state->respawnPending[0],
             state->respawnPending[1], p1->mHealth, p1->isEnableNerveChange(), p2->mHealth, state->player2Parked,
             p2->isEnableNerveChange(), (int)p2->mPosition.x, (int)p2->mPosition.y, (int)p2->mPosition.z,
             (int)p2->mPosition.distance(p1->mPosition));
}

#if MP_DEBUG_MENUS == 1
static void livesTest(MpState* state, u32 t) {
    MpDebug* debug = &state->debug;
    MarioActor* p1 = state->player1;
    MarioActor* p2 = state->player2;

    if (debug->menusStep == 0) {
        if (t == 1100) {
            GameDataFunction::addPlayerLeft(-GameDataFunction::getPlayerLeft());
            state->lastGameLives = 0;
            state->player2Lives = 2;
            logLives(state, t, "lives set to 0/2");
        }
        if (t == 1150) {
            p1->forceKill(0);
            OSReport("[mp] menus t=%u: player 1 killed at 0 lives\n", t);
        }
        if (t == 1300) {
            // A hit at the last health point (not an instant kill: health 0).
            state->player2Lives = 0;
            p2->mHealth = 1;
            p2->decLife(0);
            p2->setNerve(&NrvMarioActor::MarioActorNrvGameOver::sInstance);  // as the damage state does at 0
            OSReport("[mp] menus t=%u: player 2 hurt at 1 health, 0 lives\n", t);
        }
        if (t == 1450) {
            MR::incPlayerLeft();
            OSReport("[mp] menus t=%u: a 1-up\n", t);
        }
        if (t == 1700) {
            GameDataFunction::addPlayerLeft(-GameDataFunction::getPlayerLeft());
            state->lastGameLives = 0;
            state->player2Lives = 0;
            p2->setNerve(&NrvMarioActor::MarioActorNrvGameOver::sInstance);
            OSReport("[mp] menus t=%u: both at 0 lives, player 2 killed\n", t);
        }
        if (t == 1750) {
            p1->mHealth = 1;
            p1->decLife(0);
            p1->setNerve(&NrvMarioActor::MarioActorNrvGameOver::sInstance);
            debug->menusStep = 1;
            debug->menusFrame = debug->frame;
            OSReport("[mp] menus t=%u: player 1 hurt at 1 health, no lives anywhere\n", t);
        }
        if (t >= 1090 && t < 1760 && t % 10 == 0) {
            logLives(state, t, "");
        }
        return;
    }
    // After the game over: the next stage with player 2.
    if (t % 60 == 0 || t == 1) {
        logLives(state, t, "after");
    }
    if (debug->menusStep == 2 && t == 300) {
        mpDebugTestDone("menus 1");
    }
}

// After the last death: Wii Remote 2's A every 120 frames from 900 frames on
// (a screen waiting for A).
static void livesInput(MpState* state) {
    MpDebug* debug = &state->debug;
    u32 since = debug->frame - debug->menusFrame;

    // The game over's "Save your progress and quit?": Wii Remote 2's pointer
    // on No (MP_DEBUG_MENUS_YES: Yes), its A. Then "Quit without saving?":
    // Yes (its No is "Back", to the first window: answering No to both went
    // round for ever). The save sequence's state says which window shows.
    // (After 600 frames of that: Wii Remote 1's, the control.)
    if (debug->menusStep == 1 && since >= 700 && debug->menusLayout != nullptr) {
        s32 channel = since < 1300 ? 1 : 0;
        const GameSystem* system = *reinterpret_cast< GameSystem** >(GAME_SYSTEM_INSTANCE);
        const SaveDataHandleSequence* save = system->mSequenceDirector->mSaveDataHandleSequence;
        bool remind = save != nullptr && save->mSpine->getCurrentNerve() == reinterpret_cast< const Nerve* >(SAVE_REMIND_NERVE);
#ifdef MP_DEBUG_MENUS_YES
        const char* pane = "BoxRight";
#else
        const char* pane = remind ? "BoxRight" : "BoxLeft";
#endif
        bool found = mpDebugPointAt(debug->menusLayout, pane, channel);
        if (since % 120 < 4) {
            press(channel, KPAD_A, since % 120 == 0);
        }
        if (since % 120 == 0) {
            OSReport("[mp] menus f=%u: Wii Remote %d's pointer on the window's button (quit without saving %d, found %d), A | valid %d %d in screen %d %d pointing %d %d\n",
                     debug->frame, channel + 1, remind, found, MR::isStarPointerValid(0), MR::isStarPointerValid(1),
                     MR::isStarPointerInScreen(0), MR::isStarPointerInScreen(1),
                     MR::isStarPointerPointingPane(debug->menusLayout, pane, 0, false, nullptr),
                     MR::isStarPointerPointingPane(debug->menusLayout, pane, 1, false, nullptr));
        }
    }
}
#endif

#if MP_DEBUG_MENUS == 2
static void pauseTest(MpState* state, u32 t) {
    PauseMenu* menu = static_cast< PauseMenu* >(state->debug.menusPause);

    if (t >= 1090 && t < 1600 && t % 10 == 0) {
        OSReport("[mp] menus t=%u pause: menu %p dead %d | button pointed %d selected %d | pointer 1 (%d %d) 2 (%d %d)\n", t, menu,
                 menu != nullptr ? MR::isDead(menu) : -1, menu != nullptr ? menu->_20->isPointing() : -1,
                 menu != nullptr ? menu->_20->mIsSelected : -1,
                 (int)StarPointerFunction::getStarPointerDirector()->mControllers[0].mPastInfo.mPos.x,
                 (int)StarPointerFunction::getStarPointerDirector()->mControllers[0].mPastInfo.mPos.y,
                 (int)StarPointerFunction::getStarPointerDirector()->mControllers[1].mPastInfo.mPos.x,
                 (int)StarPointerFunction::getStarPointerDirector()->mControllers[1].mPastInfo.mPos.y);
    }
    if (t == 1600) {
        mpDebugTestDone("menus 2");
    }
}

static void pauseInput(MpState* state, u32 t) {
    PauseMenu* menu = static_cast< PauseMenu* >(state->debug.menusPause);
    s32 channel = t < 1300 ? 1 : 0;
    u32 from = t < 1300 ? 1100 : 1300;

    if (t >= from && t < from + 20) {
        press(channel, KPAD_PLUS, t == from);  // held: the pause menu opens
    }
    if (menu != nullptr && !MR::isDead(menu) && t >= from + 60 && t < from + 120) {
        bool found = mpDebugPointAt(menu, "BoxButton1", channel);
        if (t == from + 60) {
            OSReport("[mp] menus t=%u: Wii Remote %d's pointer on the pause menu's first button: found %d\n", t, channel + 1, found);
        }
        if (t >= from + 100 && t < from + 104) {
            press(channel, KPAD_A, t == from + 100);
        }
    }
}
#endif

#if MP_DEBUG_MENUS == 3
static void flyInTest(MpState* state, u32 t) {
    MpDebug* debug = &state->debug;

    if (t % 30 == 0 && t < 1500 && debug->menusStep == 0) {
        logLives(state, t, MR::isStageStateScenarioOpeningCamera() ? "opening" : "play");
    }
    if (debug->menusStep == 0 && !state->player2Parked && t > 10) {
        debug->menusStep = 1;
        debug->menusFrame = t;
        logLives(state, t, "player 2 in play");
    }
    if (debug->menusStep == 1 && (t - debug->menusFrame) % 60 == 0) {
        logLives(state, t, "");
    }
    if (debug->menusStep == 1 && t == debug->menusFrame + 300) {
        mpDebugTestDone("menus 3");
    }
}

static void flyInInput(MpState* state, u32 t) {
    if (state->debug.menusStep == 0 && t >= 150 && t % 30 < 4) {
        press(1, KPAD_A, t % 30 == 0);
        if (t % 30 == 0) {
            OSReport("[mp] menus t=%u: Wii Remote 2's A (opening camera %d)\n", t, MR::isStageStateScenarioOpeningCamera());
        }
    }
}
#endif

#if MP_DEBUG_MENUS == 4
static void stick(s32 channel, f32 x, f32 y) {
    WPad* pad = MR::getWPad(channel);

    pad->mStick->mStick.x = x;
    pad->mStick->mStick.y = y;
    pad->mStick->mSpeed = 1.0f;
}

static void fpTest(MpState* state, u32 t) {
    MarioActor* p1 = state->player1;
    MarioActor* p2 = state->player2;
    const f32(*view)[4] = state->split.p2View;
    CameraContext* context = MR::getSceneObj< CameraContext >(SceneObj_CameraContext);
    const TVec3f& up1 = p1->getAirGravityVec();
    const TVec3f& up2 = p2->getAirGravityVec();

    if (t >= 1399 && t <= 1403) {
        OSReport("[mp] fp check t=%u: player 1: possible %d disabled %d, Wii Remote 1 trigger %x, ground %d, demo %d\n", t,
                 MR::isPossibleToShiftToFirstPersonCamera(), MR::isPlayerDisableFpView(), mpPadTrigger(0),
                 p1->getMovementStates()._1, MR::isDemoActive());
    }
    if (t >= 1159 && t <= 1163) {
        // Why player 2's first-person view starts or not: the game's two
        // conditions, asked as player 2.
        MpPlayerScope saved;
        bool possible, disabled;
        mpEnterPlayer2(&saved);
        state->p2Camera = true;
        possible = MR::isPossibleToShiftToFirstPersonCamera();
        disabled = MR::isPlayerDisableFpView();
        mpLeavePlayer2(&saved);
        OSReport("[mp] fp check t=%u: possible %d, player 2 disabled %d, Wii Remote 2 trigger %x hold %x, p2 ground %d\n", t, possible, disabled,
                 mpPadTrigger(1), mpPadHold(1), p2->getMovementStates()._1);
    }
    if (t >= 1090 && t < 1600 && t % 10 == 0) {
        // Each camera's forward (-Z) and how much of it points up.
        f32 f1[3] = { -context->mViewInv.mMtx[0][2], -context->mViewInv.mMtx[1][2], -context->mViewInv.mMtx[2][2] };
        f32 f2[3] = { -view[2][0], -view[2][1], -view[2][2] };
        const TVec2f& look = static_cast< CameraSubjective* >(state->camera2->mCameraManSubjective->mCamera)->mAngle;
        OSReport("[mp] fp t=%u: p1 fp %d subjective %d forward (%d %d %d) up %d (%d %d %d) | p2 fp %d look %d %d forward (%d %d %d) up %d (%d %d %d) split %d\n",
                 t, p1->getMario()->isStatusActive(MarioStatus_FpView), MR::isSubjectiveCameraOnForObjClipping(),
                 (int)(f1[0] * 100.0f), (int)(f1[1] * 100.0f), (int)(f1[2] * 100.0f),
                 (int)(-(f1[0] * up1.x + f1[1] * up1.y + f1[2] * up1.z) * 100.0f), (int)p1->mPosition.x, (int)p1->mPosition.y,
                 (int)p1->mPosition.z, p2->getMario()->isStatusActive(MarioStatus_FpView), (int)look.x,
                 (int)look.y, (int)(f2[0] * 100.0f), (int)(f2[1] * 100.0f), (int)(f2[2] * 100.0f),
                 (int)(-(f2[0] * up2.x + f2[1] * up2.y + f2[2] * up2.z) * 100.0f), (int)p2->mPosition.x, (int)p2->mPosition.y,
                 (int)p2->mPosition.z, state->split.active);
    }
    if (t == 1600) {
        mpDebugTestDone("menus 4");
    }
}

static void fpInput(MpState*, u32 t) {
    if (t >= 1050 && t < 1080) {
        // (The stage's start camera, which has no first-person view, stays
        // until its player moves; and the view starts only for a player who
        // has come to a stop, about 70 frames after this.)
        stick(1, 1.0f, 0.0f);
    }
    if (t == 1160) {
        press(1, KPAD_UP, true);
    }
    if (t >= 1190 && t < 1250) {
        stick(1, 1.0f, 0.0f);
    }
    if (t >= 1250 && t < 1310) {
        stick(1, 0.0f, 1.0f);
    }
    if (t == 1340) {
        press(1, KPAD_DOWN, true);
    }
    if (t == 1400) {
        press(0, KPAD_UP, true);
    }
    if (t >= 1430 && t < 1490) {
        stick(0, 0.0f, 1.0f);
    }
    if (t == 1500) {
        press(0, KPAD_DOWN, true);
    }
}
#endif

#if MP_DEBUG_MENUS == 5
static void purpleTest(MpState* state, u32 t) {
    MpDebug* debug = &state->debug;
    AllLiveActorGroup* group = MR::getAllLiveActorGroup();
    LiveActor* coin = nullptr;
    LiveActor* star = nullptr;
    s32 left = 0;

    if (t < 1150 || t % 4 != 0) {
        return;
    }
    for (s32 i = 0; i < group->getObjNum(); i++) {
        LiveActor* actor = group->getActor(i);
        u32 vtable = *reinterpret_cast< u32* >(actor);
        if (vtable == COIN_VTABLE && static_cast< Coin* >(actor)->mIsPurpleCoin && !MR::isDead(actor) &&
            !MR::isHiddenModel(actor)) {
            left++;
            coin = actor;
        }
        if (vtable == POWER_STAR_VTABLE && star == nullptr) {
            star = actor;
        }
    }
    if (t >= 1200 && coin != nullptr && debug->menusStep == 0 && !state->player2Parked && !MR::isDemoActive()) {
        mpWarpPlayer(state->player2, coin->mPosition);
        state->player2->getMario()->invalidateRelativePosition();
    }
    if (t >= 1200 && coin == nullptr && debug->menusStep == 0) {
        debug->menusStep = 1;
        debug->menusFrame = t;
        OSReport("[mp] menus t=%u: no purple coin left\n", t);
    }
    if (t % 40 == 0) {
        OSReport("[mp] coins t=%u: %d left, %ld collected | star %p dead %d hidden %d (%d %d %d) | demo %d split %d | p1 (%d %d %d) p2 (%d %d %d) parked %d\n",
                 t, left, MR::getPurpleCoinNum(), star, star != nullptr ? MR::isDead(star) : -1,
                 star != nullptr ? MR::isHiddenModel(star) : -1, star != nullptr ? (int)star->mPosition.x : 0,
                 star != nullptr ? (int)star->mPosition.y : 0, star != nullptr ? (int)star->mPosition.z : 0, MR::isDemoActive(),
                 state->split.active, (int)state->player1->mPosition.x, (int)state->player1->mPosition.y,
                 (int)state->player1->mPosition.z, (int)state->player2->mPosition.x, (int)state->player2->mPosition.y,
                 (int)state->player2->mPosition.z, state->player2Parked);
    }
    if ((debug->menusStep == 1 && t == debug->menusFrame + 600) || t == 3600) {
        mpDebugTestDone("menus 5");
    }
}
#endif

#if MP_DEBUG_MENUS == 6
static void daredevilTest(MpState* state, u32 t) {
    MpDebug* debug = &state->debug;

    if (t == 1 && debug->frame - debug->menusFrame > 100) {
        debug->menusFrame = debug->frame;
        debug->menusStep++;  // the stage's starts: 1, 2 (restart), 3
        OSReport("[mp] menus: start %u, daredevil %d\n", debug->menusStep, MR::isGalaxyDarkCometAppearInCurrentStage());
    }
    if (t == 1200 && debug->menusStep <= 2) {
        MarioActor* hurt = debug->menusStep == 1 ? state->player2 : state->player1;
        // (Not while a miss runs already: the stage itself may have hit a
        // player first.)
        if (hurt->mHealth != 0 && !state->player2Parked && state->player1->isEnableNerveChange()) {
            hurt->decLife(0);
            hurt->setNerve(&NrvMarioActor::MarioActorNrvGameOver::sInstance);  // as the damage state does at 0
            OSReport("[mp] menus t=%u: player %d hurt\n", t, debug->menusStep == 1 ? 2 : 1);
        }
    }
    if (t >= 1190 && t < 1500 && t % 10 == 0) {
        logLives(state, t, "");
    }
    // A comet's miss ends at its "retry?" buttons (CometRetryButton, pointer
    // buttons): answered here as its Yes does.
    if (t == 1700 && !state->player1->isEnableNerveChange()) {
        OSReport("[mp] menus t=%u: player 1 is down, lives %ld: the comet's retry, yes\n", t, GameDataFunction::getPlayerLeft());
        MR::requestChangeStageAfterMiss();
    }
    if (debug->menusStep >= 3 && t == 600) {
        mpDebugTestDone("menus 6");
    }
}
#endif

// Every frame from mpDebugFrame, with or without player 2.
void mpDebugMenusFrame(MpState* state) {
    MpDebug* debug = &state->debug;
    const char* stage = MR::getCurrentStageName();
    u32 hash;
    u32 t = debug->stageFrames;

    if (stage == nullptr || stage[0] == 0) {
        return;  // booting: no stage and no save data yet
    }
    hash = nameHash(stage);
    if (hash != debug->menusStage) {
        debug->menusStage = hash;
        OSReport("[mp] menus f=%u: stage %s, player 2 %p, lives %ld/%ld\n", debug->frame, stage != nullptr ? stage : "-",
                 state->player2, GameDataFunction::getPlayerLeft(), state->player2Lives);
    }
    if (state->player2 == nullptr) {
        if (debug->frame % 600 == 0) {
            OSReport("[mp] menus f=%u: no player 2 in %s, demo %d, lives %ld/%ld\n", debug->frame,
                     stage != nullptr ? stage : "-", MR::isDemoActive(), GameDataFunction::getPlayerLeft(), state->player2Lives);
        }
#if MP_DEBUG_MENUS == 1
        if (debug->menusStep == 1) {
            debug->menusStep = 2;  // the game over took the game elsewhere
            debug->menusFrame = debug->frame;
        }
        // (Quit without saving ends at the file select, where a debug build
        // stays: the test ends there, 300 frames in.)
        if (debug->menusStep == 2 && debug->frame == debug->menusFrame + 300) {
            OSReport("[mp] menus f=%u: after the game over: %s, lives %ld/%ld
", debug->frame, stage != nullptr ? stage : "-",
                     GameDataFunction::getPlayerLeft(), state->player2Lives);
            mpDebugTestDone("menus 1");
        }
#endif
        return;
    }
#if MP_DEBUG_MENUS == 1
    livesTest(state, t);
#elif MP_DEBUG_MENUS == 2
    pauseTest(state, t);
#elif MP_DEBUG_MENUS == 3
    flyInTest(state, t);
#elif MP_DEBUG_MENUS == 4
    fpTest(state, t);
#elif MP_DEBUG_MENUS == 5
    purpleTest(state, t);
#elif MP_DEBUG_MENUS == 6
    daredevilTest(state, t);
#endif
}

// After the Wii Remotes are read.
void mpDebugMenusInput() {
    MpState* state = mpState();
    u32 t = state->debug.stageFrames;

#if MP_DEBUG_MENUS == 1
    livesInput(state);
#endif
    if (state->player2 == nullptr) {
        return;
    }
#if MP_DEBUG_MENUS == 2
    pauseInput(state, t);
#elif MP_DEBUG_MENUS == 3
    flyInInput(state, t);
#elif MP_DEBUG_MENUS == 4
    fpInput(state, t);
#endif
}
#endif
#endif
