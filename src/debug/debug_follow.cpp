/* MP_DEBUG_FOLLOW (debug builds): player 1's own camera while player 1
 * runs about, with and without the mod's second player.
 *
 * The game's camera is player 1's; the mod must leave it as it is. The test
 * runs the same stick script for Wii Remote 1 in any build, also with
 * -D MP_DEBUG_NO_PLAYER2 (the game as it is), so the two logs can be laid
 * side by side. Player 2 gets no input: they stand where they joined.
 *
 * Until player 1 is free (on the ground, no cutscene, no opening camera)
 * for 90 frames in a row, A is held for 5 frames in every 40 while a
 * cutscene runs (talks, letters). Then r counts the script's frames:
 *   r=0     stick forward          r=300   forward and right
 *   r=600   right                  r=900   forward
 *   r=1200  left                   r=1500  "test done: follow"
 * Every 30 frames:
 *   follow r=N p1 (x y z) cam (x y z) fwd (x y z) behind B dist D
 *       [| p2 (x y z) cam back K height H fwd (x y z) turned T]
 * cam and fwd are player 1's camera (place, direction x1000); "behind" is
 * the cosine x1000 between that direction, levelled, and the way player 1
 * faces (1000: straight behind them); "dist" the camera's distance from
 * player 1. The p2 part: how far back and how high player 2's camera is,
 * its direction, and "turned": the cosine x1000 between that direction now
 * and at r=0 (player 2 stands still: it should stay 1000).
 *
 * MP_DEBUG_FOLLOW=2: player 2 is busy too (runs to and fro, jumps, spins,
 * turns their camera with the D-pad and C). Player 1's part of every line
 * must still be the same as with -D MP_DEBUG_NO_PLAYER2.
 */
#include "kamek.h"
#include "mp.hpp"

#ifdef MP_DEBUG
#ifndef MP_DEBUG_FOLLOW
void mpDebugFollowFrame(MpState*) {
}

void mpDebugFollowInput() {
}
#else
#include "Game/Camera/CameraContext.hpp"
#include "Game/Player/Mario.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Player/MarioHolder.hpp"
#include "Game/Scene/SceneObjHolder.hpp"
#include "Game/System/WPad.hpp"
#include "Game/System/WPadHolder.hpp"
#include "Game/System/WPadHVSwing.hpp"
#include "Game/System/WPadStick.hpp"
#include "Game/Util/DemoUtil.hpp"
#include "Game/Util/GamePadUtil.hpp"
#include "Game/Util/MathUtil.hpp"
#include "Game/Util/ObjUtil.hpp"
#include "Game/Util/SceneUtil.hpp"
#include <revolution/os.h>

#define FREE_FRAMES 90
#define RUN_END 1500

// Player 1 in a stage (not the file select, not while a stage loads).
static MarioActor* stagePlayer1() {
    if (!MR::isExistSceneObj(SceneObj_MarioHolder) || !MR::isExistSceneObj(SceneObj_CameraContext) ||
        !MR::isEqualSceneName("Game") || MR::isStageFileSelect()) {
        return nullptr;
    }
    return MR::getMarioHolder()->getMarioActor();
}

static s32 cosine1000(const f32* a, const f32* b) {
    f32 dot = a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
    f32 len = MR::sqrt< f32 >((a[0] * a[0] + a[1] * a[1] + a[2] * a[2]) * (b[0] * b[0] + b[1] * b[1] + b[2] * b[2]));

    return len > 0.001f ? static_cast< s32 >(dot / len * 1000.0f) : 0;
}

void mpDebugFollowFrame(MpState* state) {
    MpDebug* debug = &state->debug;
    const MpSplit* split = &state->split;
    MarioActor* player1 = stagePlayer1();
    const f32(*view)[4];
    f32 eye[3], forward[3], level[3], front[3], up[3];
    f32 d, dist;
    s32 r;

    if (player1 == nullptr || player1->getMario() == nullptr) {
        debug->followFree = 0;
        debug->followRun = 0;
        return;
    }
    if (debug->followRun == 0) {
        bool isFree = player1->getMovementStates()._1 && !player1->_482 && !MR::isDemoActive() &&
                      !MR::isStageStateScenarioOpeningCamera();

        debug->followFree = isFree ? debug->followFree + 1 : 0;
        if (debug->followFree == 0) {
            return;
        }
        if (debug->followFree >= FREE_FRAMES) {
            debug->followRun = 1;
            debug->followForward[0] = split->p2Forward[0];
            debug->followForward[1] = split->p2Forward[1];
            debug->followForward[2] = split->p2Forward[2];
        }
    }
    if (debug->followRun != 0) {
        r = debug->followRun - 1;
        debug->followRun++;
    } else {
        r = static_cast< s32 >(debug->followFree) - FREE_FRAMES;  // free, the script not started: -89 to -1
    }
    if (r == RUN_END) {
        mpDebugTestDone("follow");
    }
    if (r % (r < 0 ? 10 : 30) != 0 || r > RUN_END) {
        return;
    }
    // Player 1's view: the CameraContext's, or the copy kept while player
    // 2's is swapped in (30 fps split: until the next update).
    view = split->p2ViewSet ? split->p1View : MR::getSceneObj< CameraContext >(SceneObj_CameraContext)->mView.mMtx;
    for (s32 i = 0; i < 3; i++) {
        forward[i] = -view[2][i];
        eye[i] = -(view[0][i] * view[0][3] + view[1][i] * view[1][3] + view[2][i] * view[2][3]);
        up[i] = -(&player1->getAirGravityVec().x)[i];
        front[i] = (&player1->getMario()->mFrontVec.x)[i];
    }
    d = forward[0] * up[0] + forward[1] * up[1] + forward[2] * up[2];
    for (s32 i = 0; i < 3; i++) {
        level[i] = forward[i] - d * up[i];
    }
    dist = MR::sqrt< f32 >((eye[0] - player1->mPosition.x) * (eye[0] - player1->mPosition.x) +
                           (eye[1] - player1->mPosition.y) * (eye[1] - player1->mPosition.y) +
                           (eye[2] - player1->mPosition.z) * (eye[2] - player1->mPosition.z));
    if (r < 0) {
        // Before the script: how the game's camera comes to rest after the
        // opening (the mod must not change that either).
        OSReport("[mp] follow before r=%d p1 (%d %d %d) cam (%d %d %d) dist %d\n", r, (int)player1->mPosition.x,
                 (int)player1->mPosition.y, (int)player1->mPosition.z, (int)eye[0], (int)eye[1], (int)eye[2], (int)dist);
    } else if (state->player2 != nullptr && split->active) {
        OSReport("[mp] follow r=%d p1 (%d %d %d) cam (%d %d %d) fwd (%d %d %d) behind %d dist %d | p2 (%d %d %d) cam back %d height %d "
                 "fwd (%d %d %d) turned %d\n",
                 r, (int)player1->mPosition.x, (int)player1->mPosition.y, (int)player1->mPosition.z, (int)eye[0], (int)eye[1],
                 (int)eye[2], (int)(forward[0] * 1000.0f), (int)(forward[1] * 1000.0f), (int)(forward[2] * 1000.0f),
                 cosine1000(level, front), (int)dist, (int)state->player2->mPosition.x, (int)state->player2->mPosition.y,
                 (int)state->player2->mPosition.z, (int)split->p2Back, (int)split->p2Height, (int)(split->p2Forward[0] * 1000.0f),
                 (int)(split->p2Forward[1] * 1000.0f), (int)(split->p2Forward[2] * 1000.0f),
                 cosine1000(split->p2Forward, debug->followForward));
    } else {
        OSReport("[mp] follow r=%d p1 (%d %d %d) cam (%d %d %d) fwd (%d %d %d) behind %d dist %d\n", r, (int)player1->mPosition.x,
                 (int)player1->mPosition.y, (int)player1->mPosition.z, (int)eye[0], (int)eye[1], (int)eye[2],
                 (int)(forward[0] * 1000.0f), (int)(forward[1] * 1000.0f), (int)(forward[2] * 1000.0f), cosine1000(level, front),
                 (int)dist);
    }
}

void mpDebugFollowInput() {
    MpDebug* debug = &mpState()->debug;
    WPad* pad = MR::getWPad(0);
    s32 r = debug->followRun - 1;
    f32 x = 0.0f;
    f32 y = 1.0f;

    if (r < 0) {
        // Talks and letters before play: A now and then.
        if (stagePlayer1() != nullptr && MR::isDemoActive() && debug->frame % 40 < 5) {
            u32* words = mpPadButtons(0);

            if (words != nullptr) {
                words[1] |= KPAD_A;  // (a talk wants A held for a few frames)
                if (debug->frame % 40 == 0) {
                    words[2] |= KPAD_A;
                }
            }
        }
        return;
    }
    if (r >= RUN_END || pad == nullptr) {
        return;
    }
    if (r >= 300 && r < 600) {
        x = 0.7f;
        y = 0.7f;
    } else if (r >= 600 && r < 900) {
        x = 1.0f;
        y = 0.0f;
    } else if (r >= 1200) {
        x = -1.0f;
        y = 0.0f;
    }
    pad->mStick->mStick.x = x;
    pad->mStick->mStick.y = y;
    pad->mStick->mSpeed = 1.0f;
#if MP_DEBUG_FOLLOW == 2
    // Player 2 is busy too: runs to and fro, jumps, spins, turns their
    // camera (D-pad left, C). None of it may show in player 1's camera.
    {
        WPad* pad2 = MR::getWPad(1);
        u32* words = mpPadButtons(1);

        if (pad2 == nullptr || words == nullptr || mpState()->player2 == nullptr) {
            return;
        }
        // (To and fro about where they joined: out of player 1's way.)
        pad2->mStick->mStick.x = r % 60 < 30 ? 1.0f : -1.0f;
        pad2->mStick->mStick.y = 0.0f;
        pad2->mStick->mSpeed = 1.0f;
        if ((r >= 100 && r < 250) || (r >= 700 && r < 850)) {
            words[1] |= KPAD_LEFT;
        }
        if (r == 500 || r == 1000) {
            words[1] |= KPAD_C;
            words[2] |= KPAD_C;
        }
        if (r % 90 < 10) {
            words[1] |= KPAD_A;
            if (r % 90 == 0) {
                words[2] |= KPAD_A;
            }
        }
        if (r % 150 == 75) {
            pad2->mCorePadSwing->mIsSwing = true;
            pad2->mCorePadSwing->mIsTriggerSwing = true;
        }
    }
#endif
}
#endif
#endif
