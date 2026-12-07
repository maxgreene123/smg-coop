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
    state->split.drawHalf = -1;
}

// Replaces OSInit's call to OSSetMEM1ArenaLo.
static void setMem1ArenaLo(void* lo) {
    if (reinterpret_cast< u32 >(lo) < MP_ARENA_LO) {
        lo = reinterpret_cast< void* >(MP_ARENA_LO);
    }
    OSSetMEM1ArenaLo(lo);
    initState();
}

kmCall(0x804A16D4, setMem1ArenaLo);
