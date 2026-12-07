/* MP_DEBUG_GAPS (debug builds, sandbox "gaps"): checks of co-op gaps.
 * Run in a speed-run comet (EggStarGalaxy, MP_DEBUG_SCENARIO=4):
 *   t=5      who may spin (story-locked before the save's spin event) and
 *            which voice bank the sound system has (Mario's or Luigi's)
 *   t=1100   Wii Remote 2's + held 20 frames: the pause menu opens;
 *            t=1160 Wii Remote 2's + closes it
 *   t=1200   Wii Remote 1's + held 20 frames (control), + again at t=1250
 *   t=1300   30 star bits; t=1320-1400 Wii Remote 2's pointer at the
 *            centre of player 2's half, B held: does Wii Remote 2 shoot?
 *   t=1450   the comet timer is set to 2 seconds left: what a time-up does
 *            with "Respawn: At partner"
 */
#include "kamek.h"
#include "mp.hpp"

#ifdef MP_DEBUG
#ifndef MP_DEBUG_GAPS
void mpDebugGapsFrame(MpState*) {
}

void mpDebugGapsInput() {
}
#else
#include "Game/AudioLib/AudSceneMgr.hpp"
#include "Game/AudioLib/AudWrap.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Player/MarioHolder.hpp"
#include "Game/Screen/StarPointerController.hpp"
#include "Game/Screen/StarPointerDirector.hpp"
#include "Game/System/GameDataFunction.hpp"
#include "Game/Util/CameraUtil.hpp"
#include "Game/Util/EventUtil.hpp"
#include "Game/Util/PlayerUtil.hpp"
#include "Game/Util/ScreenUtil.hpp"
#include "Game/Util/StarPointerUtil.hpp"
#include <revolution/os.h>

#define KPAD_B 0x0400
#define TIMER_TIME 0x20   // TimeLimitLayout::mTime
#define TIMER_LIMIT 0x24  // TimeLimitLayout::mTimeLimit

static void press(s32 channel, u32 buttons, bool trigger) {
    u32* words = mpPadButtons(channel);

    if (words != nullptr) {
        words[1] |= buttons;
        if (trigger) {
            words[2] |= buttons;
        }
    }
}

void mpDebugGapsFrame(MpState* state) {
    MpDebug* debug = &state->debug;
    u32 t = debug->stageFrames;
    MarioActor* p1 = state->player1;
    MarioActor* p2 = state->player2;

    if (p1 == nullptr || p2 == nullptr) {
        return;
    }
    if (t == 5) {
        OSReport("[mp] gaps t=5: may spin p1 %d p2 %d | voice bank luigi %d | p1 luigi %d\n", p1->_EEB, p2->_EEB,
                 AudWrap::getSceneMgr()->isPlayerModeLuigi(), state->player1Luigi);
        MR::setPlayerSwingPermission(false);  // as a scene before the save's spin event starts
    }
    if (t == 6 || t == 11) {
        OSReport("[mp] gaps t=%u: may spin p1 %d p2 %d\n", t, p1->_EEB, p2->_EEB);  // t=10: debug.cpp grants the spin
    }
    if (t == 1095 || t == 1130 || t == 1180 || t == 1250) {
        OSReport("[mp] gaps t=%u: p2 parked %d, p1 (%d %d %d)\n", t, state->player2Parked, (int)p1->mPosition.x,
                 (int)p1->mPosition.y, (int)p1->mPosition.z);
    }
    if (t == 1260) {
        p2->decLife(0);  // which life meter is whose (comet scenario)
    }
    if (t == 1300) {
        MR::addStarPiece(30);
    }
    if (t >= 1300 && t <= 1570 && t % 10 == 0) {
        StarPointerController* c2 = &StarPointerFunction::getStarPointerDirector()->mControllers[t < 1440 ? 0 : 1];
        OSReport("[mp] gaps t=%u: star bits %ld | pointer %d (%d %d) in screen %d valid %d | cam (%d %d %d) p1 (%d %d %d) p2 (%d %d %d)\n",
                 t, MR::getStarPieceNum(), t < 1440 ? 1 : 2, (int)c2->mPastInfo.mPos.x, (int)c2->mPastInfo.mPos.y,
                 MR::isStarPointerInScreen(t < 1440 ? 0 : 1), MR::isStarPointerValid(t < 1440 ? 0 : 1), (int)MR::getCamPos().x,
                 (int)MR::getCamPos().y, (int)MR::getCamPos().z, (int)p1->mPosition.x, (int)p1->mPosition.y,
                 (int)p1->mPosition.z, (int)p2->mPosition.x, (int)p2->mPosition.y, (int)p2->mPosition.z);
    }
    // Power-up music: both players Fire, player 1's ends (the music should
    // be kept), then player 2's (it stops).
    if (t == 1290) {
        MpPlayerScope saved;
        MR::onGameEventFlagFireMarioAtFirst();  // (the first time's camera turns to the item: there is none)
        p1->setPlayerMode(2, false);
        mpEnterPlayer2(&saved);
        p2->setPlayerMode(2, false);
        mpLeavePlayer2(&saved);
        OSReport("[mp] gaps t=1290: both Fire: p1 mode %u p2 mode %u\n", p1->mPlayerMode, p2->mPlayerMode);
    }
    if (t == 1295) {
        p1->setPlayerMode(0, false);
    }
    if (t == 1298) {
        MpPlayerScope saved;
        mpEnterPlayer2(&saved);
        p2->setPlayerMode(0, false);
        mpLeavePlayer2(&saved);
    }
    if (t == 1580 && debug->gapsTimer != nullptr) {
        char* timer = reinterpret_cast< char* >(debug->gapsTimer);
        u32* time = reinterpret_cast< u32* >(timer + TIMER_TIME);
        u32 limit = *reinterpret_cast< u32* >(timer + TIMER_LIMIT);
        OSReport("[mp] gaps t=1580: comet timer %u of %u frames: set to 120 frames left\n", *time, limit);
        *time = limit - 120;
    }
    if (t == 1580 && debug->gapsTimer == nullptr) {
        OSReport("[mp] gaps t=1580: no comet timer\n");
    }
    if (t >= 1580) {
        u32 lives = (u32)GameDataFunction::getPlayerLeft() | (u32)state->player2Lives << 8 | state->respawnPending[0] << 16 |
                    state->respawnPending[1] << 17 | p1->isEnableNerveChange() << 18;
        if (lives != debug->gapsLastLives || t % 60 == 0) {
            debug->gapsLastLives = lives;
            OSReport("[mp] gaps t=%u: lives %ld/%ld pending %d %d p1 free %d life %u\n", t,
                     GameDataFunction::getPlayerLeft(), state->player2Lives, state->respawnPending[0],
                     state->respawnPending[1], p1->isEnableNerveChange(), p1->mHealth);
        }
    }
    if (t == 2000) {
        mpDebugTestDone("gaps");
    }
}

// After the Wii Remotes are read.
void mpDebugGapsInput() {
    MpState* state = mpState();
    u32 t = state->debug.stageFrames;

    if (state->player2 == nullptr) {
        return;
    }
    // Pause: Wii Remote 2 opens (held) and closes (pressed) the pause
    // menu, then Wii Remote 1 the same (control).
    if (t >= 1100 && t < 1120) {
        press(1, KPAD_PLUS, t == 1100);
    }
    if (t == 1160) {
        press(1, KPAD_PLUS, true);
    }
    if (t >= 1200 && t < 1220) {
        press(0, KPAD_PLUS, t == 1200);
    }
    if (t == 1250) {
        press(0, KPAD_PLUS, true);
    }
    // Star bits: Wii Remote 1 in player 1's half, Wii Remote 1 in player
    // 2's half, Wii Remote 2 in player 2's half, B held each time.
    if (t >= 1320 && t < 1560) {
        s32 channel = t < 1440 ? 0 : 1;
        f32 x = (t < 1380 || t >= 1500) ? 0.25f : 0.75f;
        StarPointerController* c = &StarPointerFunction::getStarPointerDirector()->mControllers[channel];
        c->mInfo.mPos.x = MR::getScreenWidth() * x;
        c->mInfo.mPos.y = 228.0f;
        c->mInfo.mInScreen = true;
        if (t % 60 >= 10 && t % 60 < 55) {
            press(channel, KPAD_B, t % 60 == 10);
        }
    }
}
#endif
#endif
