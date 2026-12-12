/* MP_DEBUG_TOGETHER (debug builds): the setting "When close: One screen"
 * (split.cpp): one picture while the players are close together, split
 * when they are not. The setting is on from boot (boot.cpp).
 * t = frames since player 2 appeared.
 *   t=1100  player 2 is put beside player 1: after 45 frames close and in
 *           the picture, one screen
 *   t=1300-1309  Wii Remote 2's D-pad left (player 2 turns their camera):
 *           split at once, for ten seconds; then, still close, one screen
 *           again 45 frames later
 *   t=2100  player 2 is put 1600 above player 1: split at once (too far);
 *           they fall back, and it is one screen again once they have
 *           stood close for 45 frames
 *   t=2400  "test done: together"
 * Lines "together t=N: split S one screen T, D apart" on every change.
 */
#include "kamek.h"
#include "mp.hpp"

#ifdef MP_DEBUG
#ifndef MP_DEBUG_TOGETHER
void mpDebugTogetherFrame(MpState*) {
}

void mpDebugTogetherInput() {
}
#else
#include "Game/Player/MarioActor.hpp"
#include <revolution/os.h>

void mpDebugTogetherFrame(MpState* state) {
    MpDebug* debug = &state->debug;
    u32 t = debug->stageFrames;
    MarioActor* p1 = state->player1;
    MarioActor* p2 = mpActivePlayer2();
    u8 key;

    if (p1 == nullptr || p2 == nullptr || t < 1000) {
        return;
    }
    if (t == 1100) {
        mpWarpBeside(p2, p1);
        OSReport("[mp] together: player 2 put beside player 1\n");
    }
    if (t == 1300) {
        OSReport("[mp] together: player 2 turns their camera\n");
    }
    if (t == 2100) {
        mpWarpPlayer(p2, p1->mPosition - p1->getAirGravityVec() * 1600.0f);
        OSReport("[mp] together: player 2 put 1600 above player 1\n");
    }
    key = state->split.active | state->split.together << 1;
    if (key != debug->togetherWatch) {
        debug->togetherWatch = key;
        OSReport("[mp] together t=%u: split %d one screen %d, %d apart\n", t, state->split.active, state->split.together,
                 (int)p1->mPosition.distance(p2->mPosition));
    }
    if (t == 2400) {
        mpDebugTestDone("together");
    }
}

void mpDebugTogetherInput() {
    u32 t = mpState()->debug.stageFrames;

    if (t >= 1300 && t < 1310) {
        mpPadButtons(1)[1] |= KPAD_LEFT;
    }
}
#endif
#endif
