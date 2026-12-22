/* Per-player HUD: a life meter for each player.
 *
 * The game has one MarioMeter (the "LIFE" meter, top right), and every
 * MarioActor writes its health into it each frame (MarioActor::update2D),
 * so player 2 would overwrite player 1's. Player 2's update2D and life-meter
 * mode changes (water, bee) are dropped instead, and a second MarioMeter,
 * created next to the game's, shows player 2's health.
 *
 * With split screen, the HUD is drawn full screen across both halves
 * (split.cpp): player 1's meter moves left by half the screen, into player
 * 1's half; player 2's stays at the top right, in player 2's half. Without
 * split screen, player 2's meter sits left of player 1's. Like the game's
 * own meter, player 2's hides while player 2 moves (or presses anything)
 * and shows once they have stood still for a second, by the game's own
 * rule.
 */
#include "kamek.h"
#include "mp.hpp"
#include "Game/Player/Mario.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Player/MarioConst.hpp"
#include "Game/Player/MarioSwim.hpp"
#include "Game/Scene/SceneObjHolder.hpp"
#include "Game/Screen/GameSceneLayoutHolder.hpp"
#include "Game/Screen/MarioMeter.hpp"
#include "Game/Screen/MarioSubMeter.hpp"
#include "Game/Screen/MeterLayout.hpp"
#include "Game/Screen/SubMeterLayout.hpp"
#include "Game/Util/GamePadUtil.hpp"
#include "Game/Util/LayoutUtil.hpp"
#include "Game/Util/MathUtil.hpp"
#include "Game/Util/PlayerUtil.hpp"
#include <nw4r/lyt/pane.h>

#define METER2_BESIDE (-130.0f)   // player 2's meter, left of player 1's (no split screen)
#define STOPPED_FRAMES 60         // a player counts as standing after this long without input (the game's cJudgeNotMovingFrame)

// Replaces GameSceneLayoutHolder's constructor's NameObj::initWithoutIter
// call for its MarioMeter: initialise it, then create player 2's.
static void createMeters(MarioMeter* meter1) {
    MpHud* hud = &mpState()->hud;
    MarioMeter* meter2;

    meter1->initWithoutIter();
    hud->meter1 = meter1;
    hud->meter2 = nullptr;
    hud->shown = false;
#ifdef MP_DEBUG_MEMORY
    u32 mark[2];
    mpDebugMemoryMark(mark);
#endif
    meter2 = new MarioMeter("MultiplayerMeter2");
    meter2->initWithoutIter();
#ifdef MP_DEBUG_MEMORY
    mpDebugMemoryCost("player 2's life meter", mark);
#endif
    // A MarioMeter holds two meters (normal and one-hit) and deactivate()
    // only hides the one in use: initLifeCount hides the other, as it does
    // for the game's meter. Then both stay hidden until player 2 plays.
    meter2->initLifeCount(3);
    meter2->deactivate();
    hud->meter2 = meter2;
}

kmCall(0x80361330, createMeters);

// Replaces MarioActor::controlMain's call to MarioActor::update2D.
static void update2D(MarioActor* actor) {
    if (actor != mpState()->player2) {
        actor->update2D();
    }
}

kmCall(0x802B0A68, update2D);

// GameSceneLayoutHolder::changeLifeMeterMode*: not for player 2.
static void lifeMeterModeGround(GameSceneLayoutHolder* holder) {
    if (!mpState()->p2Context) {
        holder->mMarioSubMeter->frameOutSubMeter();
    }
}

static void lifeMeterModeWater(GameSceneLayoutHolder* holder) {
    if (!mpState()->p2Context) {
        holder->mMarioSubMeter->activeSubMeterWater();
    }
}

static void lifeMeterModeBee(GameSceneLayoutHolder* holder) {
    if (!mpState()->p2Context) {
        holder->mMarioSubMeter->activeSubMeterBee();
    }
}

kmBranch(0x803614FC, lifeMeterModeGround);
kmBranch(0x80361504, lifeMeterModeWater);
kmBranch(0x8036150C, lifeMeterModeBee);

// Replaces GameSceneLayoutHolder::requestPowerUpHPMeter (a Life Mushroom
// taken: the meter grows to six): the meter of the player who took it.
static void powerUpMeter(GameSceneLayoutHolder* holder) {
    const MpState* state = mpState();

    if (state->p2Context && state->hud.meter2 != nullptr) {
        state->hud.meter2->powerUp();
    } else {
        holder->mMarioMeter->powerUp();
    }
}

kmBranch(0x8036151C, powerUpMeter);

// Shift a meter horizontally (layout units; 0 = where the game puts it).
static void moveMeter(MarioMeter* meter, f32 x) {
    if (meter->mHitPointMeter != nullptr) {
        MR::getRootPane(meter->mHitPointMeter)->mTranslate.x = x;
    }
}

// Every frame, before calcAnim (frame.cpp).
void mpHudFrame() {
    MpState* state = mpState();
    MpHud* hud = &state->hud;
    MarioActor* player2 = mpActivePlayer2();
    GameSceneLayoutHolder* holder;
    s32 life;

    // Only touch the meters if they belong to the current scene.
    if (!MR::isExistSceneObj(SceneObj_GameSceneLayoutHolder) || hud->meter2 == nullptr) {
        return;
    }
    holder = MR::getGameSceneLayoutHolder();
    if (holder->mMarioMeter != hud->meter1) {
        return;
    }
    mpLivesFrame();

    if (player2 == nullptr) {
        if (hud->shown) {
            hud->meter2->deactivate();
            moveMeter(hud->meter1, 0.0f);
            hud->shown = false;
        }
        return;
    }

    if (state->split.active) {
        moveMeter(hud->meter1, -LAYOUT_HALF_WIDTH);
        moveMeter(hud->meter2, 0.0f);
    } else {
        moveMeter(hud->meter1, 0.0f);
        moveMeter(hud->meter2, METER2_BESIDE);
    }

    life = player2->mHealth;
    if (!hud->shown) {
        // The count must be set before activating: the meter appears with
        // its current count. Which of its two meters shows goes by the most
        // player 2 can have, as the game picks player 1's (the one-hit
        // meter only where that is 1: a daredevil comet). Until 2026-12-22
        // it went by the health at that moment: a player 2 who came back
        // with one life left got the one-hit meter, and a Life Mushroom
        // then asked it for an animation it does not have (a null read in
        // LayoutAnmPlayer::start: random play, Melty Molten 5, seed 14).
        hud->meter2->initLifeCount(player2->mMaxHealth);
        if (!hud->meter2->mUseSuddenDeath) {
            hud->meter2->mHitPointMeter->initCount(life);
        }
        hud->meter2->activate();
        hud->shown = true;
        hud->lastLife = life;
    }
    if (life != hud->lastLife) {
        hud->meter2->setLifeCount(life);
        hud->meter2->requestForceAppearHPMeter();
        hud->lastLife = life;
    }

    // Moving or standing still, by the game's own rule for player 1's
    // meter (CounterLayoutController::isPlayerMoving: in the air, or any
    // stick, button or shake of the player's Wii Remote), asked with
    // player 2 as the player: both meters hide and show alike. The meter
    // fades a step per call, so tell it every frame.
    {
        MpPlayerScope saved;
        bool moving;

        mpEnterPlayer2(&saved);
        moving = !MR::isPlayerElementModeHopper() && !MR::isPlayerElementModeTeresa() && !MR::isPlayerSwimming() &&
                 !MR::isOnGroundPlayer() ||
                 !MR::isNearZero(MR::getSubPadStickX(0)) || !MR::isNearZero(MR::getSubPadStickY(0)) ||
                 MR::testPadButtonAnyWithoutHome(0) || MR::isCorePadSwing(0) || MR::isSubPadSwing(0);
        mpLeavePlayer2(&saved);
        if (moving) {
            hud->stillFrames = 0;
        } else if (hud->stillFrames <= STOPPED_FRAMES) {
            hud->stillFrames++;
        }
        if (hud->stillFrames > STOPPED_FRAMES) {
            hud->meter2->requestPlayerStopped();
        } else {
            hud->meter2->requestPlayerMoving();
        }
    }
}


/* --- player 2's air meter (and Bee flight meter) -------------------------- */

/* Under water each player has their own air (MarioSwim::mOxygen), but the
 * game has one sub meter (MarioSubMeter: an air meter and a Bee flight meter
 * shown beside Mario), fed by MarioActor::update2D and switched by
 * GameSceneLayoutHolder::changeLifeMeterMode*, both kept away from player 2
 * above: player 2 drowned without a meter. A second MarioSubMeter, created
 * next to the game's, shows player 2's: swimming shows the air meter, Bee
 * Mario the flight meter, anything else lets it go; its fill is player 2's
 * air (or flight time), as update2D does it; its layouts run their own
 * logic (beside "the player", hidden once full and standing, "danger" when
 * low) with player 2 as the player and player 2's camera, so with split
 * screen it stays beside player 2 in player 2's half; it shows and hides
 * with the game's HUD.
 */
#define SUB_NONE 0
#define SUB_WATER 1
#define SUB_BEE 2

// Replaces GameSceneLayoutHolder's constructor's NameObj::initWithoutIter
// call for its MarioSubMeter: initialise it, then create player 2's.
static void createSubMeters(MarioSubMeter* subMeter1) {
    MpHud* hud = &mpState()->hud;
    MarioSubMeter* subMeter2;

    hud->subMeter2 = nullptr;
    hud->subMode2 = SUB_NONE;
    subMeter1->initWithoutIter();
#ifdef MP_DEBUG_MEMORY
    u32 mark[2];
    mpDebugMemoryMark(mark);
#endif
    subMeter2 = new MarioSubMeter("MultiplayerSubMeter2");
    subMeter2->initWithoutIter();  // both layouts start hidden, as the game's
#ifdef MP_DEBUG_MEMORY
    mpDebugMemoryCost("player 2's air meter", mark);
#endif
    hud->subMeter2 = subMeter2;
}

kmCall(0x803613EC, createSubMeters);

// GameSceneLayoutHolder::activateDefaultGameLayout / deactivateDefaultGameLayout
// / invalidateStatusLayout: player 2's meter does what the game's does.
static void activateSubMeters(MarioSubMeter* subMeter1) {
    MpHud* hud = &mpState()->hud;

    subMeter1->activate();
    if (hud->subMeter2 != nullptr && mpActivePlayer2() != nullptr) {
        hud->subMeter2->activate();
    }
}

static void deactivateSubMeters(MarioSubMeter* subMeter1) {
    MpHud* hud = &mpState()->hud;

    subMeter1->deactivate();
    if (hud->subMeter2 != nullptr) {
        hud->subMeter2->deactivate();
    }
}

kmCall(0x803615C8, activateSubMeters);
kmCall(0x80361644, deactivateSubMeters);
kmCall(0x803616EC, deactivateSubMeters);

// Once a frame: player 2's meter follows player 2's state and air.
static void updateSubMeter2(MpHud* hud, MarioSubMeter* subMeter2) {
    MarioActor* player2 = mpActivePlayer2();
    const MarioConstTable* table;
    Mario* mario = nullptr;
    u8 mode = SUB_NONE;

    if (player2 != nullptr) {
        mario = player2->getMario();
        if (mario->isSwimming()) {
            mode = SUB_WATER;
        } else if (player2->mPlayerMode == PlayerMode_Bee) {
            mode = SUB_BEE;
        }
    }
    // Mode changes wait while the HUD is off (cutscenes): the game's meter
    // is hidden then and would be shown again by them.
    if (mode != hud->subMode2 && MR::getGameSceneLayoutHolder()->mIsActiveDefaultGameLayout) {
        // Set first: showing a meter runs its control (SubMeterLayout::
        // requestAppear), which comes back here.
        hud->subMode2 = mode;
        if (mode == SUB_WATER) {
            subMeter2->activeSubMeterWater();
        } else if (mode == SUB_BEE) {
            subMeter2->activeSubMeterBee();
        } else {
            subMeter2->frameOutSubMeter();
        }
    }
    if (mario == nullptr) {
        return;
    }
    table = player2->mConst->getTable();
    if (mode == SUB_WATER) {
        subMeter2->setWaterLifeRatio(static_cast< f32 >(mario->mSwim->mOxygen) / table->mOxygenMax);
    } else if (mode == SUB_BEE) {
        subMeter2->setBeeLifeRatio(static_cast< f32 >(mario->_402) / table->mAirWalkTime);
    }
}

// SubMeterLayout's vtable entry for control. Player 2's layouts run the
// game's control with player 2 as the player and player 2's camera.
static void controlSubMeterLayout(SubMeterLayout* layout) {
    MpHud* hud = &mpState()->hud;
    MarioSubMeter* subMeter2 = hud->subMeter2;
    MpPlayerScope saved;
    bool viewWasSet;

    if (subMeter2 == nullptr || (layout != subMeter2->mAirMeter && layout != subMeter2->mFlyMeter)) {
        layout->SubMeterLayout::control();
        return;
    }
    if (layout == subMeter2->mAirMeter) {
        updateSubMeter2(hud, subMeter2);
    }
    if (mpActivePlayer2() == nullptr) {
        layout->SubMeterLayout::control();
        return;
    }
    viewWasSet = mpState()->split.p2ViewSet;
    mpUsePlayer2View();  // MR::calcScreenPosition: player 2's half (split screen)
    mpEnterPlayer2(&saved);
    layout->SubMeterLayout::control();
    mpLeavePlayer2(&saved);
    if (!viewWasSet) {
        mpUsePlayer1View();
    }
}

kmWritePointer(0x805C57F8, controlSubMeterLayout);
