/* The game's frame loop (GameSystem::frameLoop: draw, update, calcAnim):
 * the mod's once-per-frame work.
 */
#include "kamek.h"
#include "mp.hpp"
#include "Game/System/GameSystem.hpp"
#include <revolution/os.h>

#ifdef MP_DEBUG
#define TIMED_FRAMES 120

// Debug builds: CPU time per frame in a stage with both players (Dolphin's
// emulated clock; a real Wii is slower, and the GPU works in parallel).
static void logFrameTimes(MpState* state) {
    MpDebug* debug = &state->debug;

    debug->logicTicks += OSGetTick() - debug->frameStartTick;
    if (++debug->timedFrames < TIMED_FRAMES) {
        return;
    }
    OSReport("[mp] cpu per frame: logic %u us, 3D drawing %u us (split %d, every frame %d)\n",
             OSTicksToMicroseconds(debug->logicTicks / TIMED_FRAMES), OSTicksToMicroseconds(debug->drawTicks / TIMED_FRAMES),
             state->split.active, state->split.everyFrame);
    debug->logicTicks = 0;
    debug->drawTicks = 0;
    debug->timedFrames = 0;
}
#endif

// Replaces GameSystem::frameLoop's call to GameSystem::update.
static void updateFrame(GameSystem* system) {
    MpState* state = mpState();

#ifdef MP_DEBUG
    state->debug.frameStartTick = OSGetTick();
#endif
#if defined(MP_DEBUG) || defined(MP_WARP) || defined(MP_LOG)  // mpLog's builds (mp.hpp): a release build logs nothing here
    if (!state->bootLogged) {
        state->bootLogged = true;
        mpLog("[mp] multiplayer mod loaded\n");
#ifdef MP_DEBUG_DIRTY
        OSReport("[mp] dirty memory: MEM1 to 0x%08x, MEM2 0x%08x to 0x%08x\n", state->debug.dirty[0], state->debug.dirty[1],
                 state->debug.dirty[2]);
#endif
    }
#endif
#ifdef MP_DIAG
    mpWatchFrame();
#endif
    mpDebugFrame();
    mpSplitBeforeUpdate();
    mpRidesFrame();
    system->update();
}

kmCall(0x80399B20, updateFrame);

// Replaces GameSystem::frameLoop's call to GameSystem::calcAnim.
static void calcAnimFrame(GameSystem* system) {
    mpSplitBeforeCalcAnim();
    mpHudFrame();
    system->calcAnim();
#ifdef MP_DEBUG
    if (mpActivePlayer2() != nullptr) {
        logFrameTimes(mpState());
    }
#endif
}

kmCall(0x80399B28, calcAnimFrame);
