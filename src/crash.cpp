/* The game's crash screen, without its button code.
 *
 * The game has a crash screen (JSystem's JUTException: the exception, the
 * registers and a stack trace, printed straight into the frame buffer). On
 * a crash (an exception: a read or write through a bad pointer, a jump into
 * nothing) GameSystemException::handleException first waits, with a black
 * or frozen picture, until a Wii Remote enters a code: D-pad up, down,
 * left, right, A, then 1 and 2 held together. Only then is the screen
 * printed. Players never learn the code, so a crash looks like a hang.
 *
 * With the mod a crash prints the screen at once: the addresses on it say
 * where the mod (0x806C0000 and up) or the game went wrong, also on a real
 * Wii, where nothing else can be read out.
 *
 * -D MP_DIAG makes a test build for finding a fault on a real Wii (build.py's
 * wbfs takes it):
 *   - A hang is no exception: the game stops with nothing to print. A timer
 *     looks once a second whether the game still runs its frames. After
 *     WATCH_SECONDS without one it hands the frame thread's state to the
 *     crash screen, as the exception "SYSTEM RESET" (the game never raises
 *     that one): the stack trace says where the thread waits or loops.
 *     On that screen DSISR and DAR hold the GPU's state:
 *       DSISR  the command processor's status register in the upper half
 *              (bit 0x10: stopped at a breakpoint; 0x04 and 0x08: idle;
 *              0x01: its queue is over the high mark), its control
 *              register in the lower half
 *       DAR    0xD5 in the top byte, then the draw-sync manager's flags
 *              and how many breakpoints it has waiting (0xD5FFFFFF: none)
 *   - Wii Remote 1's buttons held while a stage loads choose a safer start
 *     for that stage (player2.cpp): 1: no player 2 at all (the game as it
 *     is); 2: split screen Off; B: split screen at 30 fps. So one image
 *     can say which part of the mod a fault needs.
 * Not in release builds: the HOME menu and a disc error screen also stop
 * the frames, for as long as the player likes.
 */
#include "kamek.h"
#include "mp.hpp"
#ifdef MP_DIAG
#include "Game/System/DrawSyncManager.hpp"
#include <JSystem/JUtility/JUTException.hpp>
#include <revolution/os.h>

#define WATCH_SECONDS 8
#define CP_STATUS (*reinterpret_cast< volatile u16* >(0xCC000000))   // the GPU's command processor
#define CP_CONTROL (*reinterpret_cast< volatile u16* >(0xCC000002))

// The timer (an interrupt: `interrupted` is the state of the thread it
// stopped; a thread that waits has its state in its OSThread).
static void watchTick(OSAlarm*, OSContext* interrupted) {
    MpState* state = mpState();
    OSThread* frames = static_cast< OSThread* >(state->watchThread);

    if (state->watchFrame != state->watchSeen) {
        state->watchSeen = state->watchFrame;
        state->watchStuck = 0;
        return;
    }
    if (++state->watchStuck == WATCH_SECONDS) {
        const DrawSyncManager* sync = DrawSyncManager::sInstance;
        u32 waiting = sync != nullptr ? (sync->mFlags << 16 | (sync->mFifo->getCount() & 0xFFFF)) & 0xFFFFFF : 0xFFFFFF;

        // (Does not come back: the crash screen's thread takes over.)
        JUTException::errorHandler(OS_ERROR_SYSTEM_RESET, OSGetCurrentThread() == frames ? interrupted : &frames->context,
                                   CP_STATUS << 16 | CP_CONTROL, 0xD5000000 | waiting);
    }
}

void mpWatchFrame() {
    MpState* state = mpState();
    OSAlarm* alarm = reinterpret_cast< OSAlarm* >(state->watchAlarm);

    if (state->watchThread == nullptr) {
        state->watchThread = OSGetCurrentThread();
        OSCreateAlarm(alarm);
        OSSetPeriodicAlarm(alarm, OSGetTime() + OS_TIME_SPEED, OS_TIME_SPEED, watchTick);  // (ticks in a second)
    }
    state->watchFrame++;
}
#endif

// handleException: "no Wii Remotes yet: skip the code" becomes "skip the
// code" (beq to the function's end, made a plain branch).
kmWrite32(0x8039AA8C, 0x48000068);

#ifdef MP_DEBUG
#include <revolution/os.h>
#include <revolution/vi.h>

// Debug builds: the crash to the log too (Dolphin's frame dumps stop at a
// crash, so the screen itself cannot be judged there). Replaces
// handleException's call of VIFlush; its arguments are still in r3 to r6.
static void logCrash(u32 error, const OSContext* context, u32 dsisr, u32 dar) {
    OSReport("[mp] crash screen: error %u at 0x%08x (lr 0x%08x), address 0x%08x, dsisr 0x%08x\n", error & 0xFFFF, context->srr0,
             context->lr, dar, dsisr);
    const u32* frame = reinterpret_cast< const u32* >(context->gpr[1]);

    for (s32 depth = 0; depth < 12 && reinterpret_cast< u32 >(frame) >= 0x80000000 && reinterpret_cast< u32 >(frame) < 0x81800000;
         depth++) {
        OSReport("[mp] crash screen: stack 0x%08x: lr 0x%08x\n", reinterpret_cast< u32 >(frame), frame[1]);
        frame = reinterpret_cast< const u32* >(frame[0]);
    }
    VIFlush();
}

kmCall(0x8039AA34, logCrash);
#endif
