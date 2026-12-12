/* At boot: reserve MEM1 for the mod and set up its state.
 *
 * The game's heap (MEM1 arena) must start at or above MP_ARENA_LO, leaving
 * MP_CODE_ADDR..MP_ARENA_LO to the mod. OSInit picks the arena start from
 * the boot info (set by whatever loaded the game: on a real Wii that is the
 * disc loader, e.g. USB Loader GX), the debugger stack end, or __ArenaLo
 * (0x806BFFA0), and every path ends in one OSSetMEM1ArenaLo call. That call
 * raises whatever was picked to MP_ARENA_LO, so the mod is safe whichever
 * path the loader takes, and sets up MpState (the loader leaves whatever
 * was there before) before any game code runs.
 */
#include "kamek.h"
#include "mp.hpp"
#include <mem.h>

extern "C" void OSSetMEM1ArenaLo(void* lo);

// MpState must fit below the game's heap.
typedef char MpStateFits[MP_STATE_ADDR + sizeof(MpState) <= MP_ARENA_LO ? 1 : -1];

static void initState() {
    MpState* state = mpState();

    memset(state, 0, sizeof(*state));
#ifdef MP_DEBUG_SPLIT
    state->settings.splitScreen = MP_DEBUG_SPLIT;  // debug builds: start in that split mode
#else
    // 60 fps while the Wii keeps up, 30 fps for a while when it does not (a
    // frame-locked game that misses retraces runs in slow motion).
    state->settings.splitScreen = SPLIT_AUTO;
#endif
    state->settings.player2 = 1;
    state->settings.respawnAtPartner = 1;
#ifdef MP_DEBUG_TOGETHER
    state->settings.together = 1;  // debug builds: "When close: One screen"
#endif
    state->split.drawHalf = -1;
}

// Replaces OSInit's call to OSSetMEM1ArenaLo.
static void setMem1ArenaLo(void* lo) {
    if (reinterpret_cast< u32 >(lo) < MP_ARENA_LO) {
        lo = reinterpret_cast< void* >(MP_ARENA_LO);
    }
    OSSetMEM1ArenaLo(lo);
    initState();
#ifdef MP_DEBUG_DIRTY
    // Debug: memory as a real Wii has it. Dolphin starts with all memory
    // zero; on a Wii the game's heaps lie over whatever the loader left
    // there, so code that reads a field nothing has set gets rubbish, not
    // 0. Fill everything the heaps will be made from (MEM1 from the arena
    // start to the boot info's arena end, the file table; MEM2 between the
    // arena bounds IOS sets) with a pattern that is no pointer, no small
    // number and "true" as a flag.
    {
        u32 mem1Hi = *reinterpret_cast< u32* >(0x80000034);
        u32 mem2Lo = *reinterpret_cast< u32* >(0x80003124);
        u32 mem2Hi = *reinterpret_cast< u32* >(0x80003128);

        // The main thread's stack below where it is now (64 KB above the
        // game's data, 0x806ADF90 to 0x806BDF90): never cleared either.
        u32 stackNow = reinterpret_cast< u32 >(&mem2Hi) - 0x200;

        memset(reinterpret_cast< void* >(0x806ADFA0), MP_DEBUG_DIRTY, stackNow - 0x806ADFA0);
        if (mem1Hi > reinterpret_cast< u32 >(lo) && mem1Hi <= 0x81800000) {
            memset(lo, MP_DEBUG_DIRTY, mem1Hi - reinterpret_cast< u32 >(lo));
        }
        if (mem2Lo >= 0x90000000 && mem2Hi > mem2Lo && mem2Hi <= 0x94000000) {
            memset(reinterpret_cast< void* >(mem2Lo), MP_DEBUG_DIRTY, mem2Hi - mem2Lo);
        }
        mpState()->debug.dirty[0] = mem1Hi;
        mpState()->debug.dirty[1] = mem2Lo;
        mpState()->debug.dirty[2] = mem2Hi;
    }
#endif
}

kmCall(0x804A16D4, setMem1ArenaLo);
