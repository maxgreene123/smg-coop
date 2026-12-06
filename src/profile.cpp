/* Frame time on a real Wii (see docs/research/wii.md, section 6).
 *
 *   python scripts/build.py wbfs -D MP_PROFILE
 *
 * Times each frame of GameSystem::frameLoop with the Wii's own clock and
 * shows the averages of the last 4 seconds of play in the pause menu (in
 * place of the scenario name; the Multiplayer page works as usual):
 *   2P cpu 10.9/14.8 draw 3.1/4.0 gpu 2.0
 *   1P cpu 8.1/11.0 draw 2.4/3.0 gpu 1.2
 *   slow 2P 3% 1P 0% split 60
 * (milliseconds)
 * 2P: both players playing; 1P: player 2 absent or parked ("Player 2: Off"
 * in the Multiplayer page gives the same stage without player 2, for
 * comparison).
 *   cpu   update + calcAnim (game logic, both players, view matrices): average/most
 *   draw  beginRender..endRender: the CPU building this frame's GX commands
 *         (twice the 3D in the 60 fps split)
 *   gpu   endFrame: the CPU waiting for the GPU to finish the frame (time
 *         the GPU needs beyond what the CPU took)
 *   slow  frames that missed a retrace (shown at 30 fps or less)
 * At 60 Hz a frame has 16.7 ms: cpu + draw + gpu must stay below it.
 * Dolphin logs the same numbers ([mp] profile ...), with its emulated clock.
 *
 * Its state is MpState::profile (zeroed at boot). Not in release builds.
 */
#include "kamek.h"
#include "mp.hpp"

#ifdef MP_PROFILE
#include "Game/Screen/PauseMenu.hpp"
#include "Game/System/GameSystemObjHolder.hpp"
#include "Game/System/MainLoopFramework.hpp"
#include "Game/Util/LayoutUtil.hpp"
#include <revolution/os.h>
#include <revolution/vi.h>
#include <mem.h>

#define PROFILE_WINDOW 240  // frames per average (4 s at 60 Hz)

static MpProfile* mpProfile() {
    return &mpState()->profile;
}

static u32 toUs(u32 ticks) {
    return OSTicksToMicroseconds(ticks);
}

/* --- text ---------------------------------------------------------------- */

static wchar_t* appendText(wchar_t* p, const wchar_t* text) {
    while (*text != 0) {
        *p++ = *text++;
    }
    *p = 0;
    return p;
}

static wchar_t* appendUInt(wchar_t* p, u32 value) {
    wchar_t digits[10];
    s32 count = 0;

    do {
        digits[count++] = static_cast< wchar_t >(L'0' + value % 10);
        value /= 10;
    } while (value != 0);
    while (count > 0) {
        *p++ = digits[--count];
    }
    *p = 0;
    return p;
}

// Microseconds as milliseconds with one decimal.
static wchar_t* appendMs(wchar_t* p, u32 us) {
    u32 tenths = (us + 50) / 100;

    p = appendUInt(p, tenths / 10);
    *p++ = L'.';
    *p++ = static_cast< wchar_t >(L'0' + tenths % 10);
    *p = 0;
    return p;
}

static wchar_t* appendStats(wchar_t* p, const wchar_t* label, const MpProfileStats* stats) {
    u32 frames = stats->frames;

    p = appendText(p, label);
    if (frames == 0) {
        return appendText(p, L" -");
    }
    p = appendText(p, L" cpu ");
    p = appendMs(p, stats->logicUs / frames);
    p = appendText(p, L"/");
    p = appendMs(p, stats->logicMaxUs);
    p = appendText(p, L" draw ");
    p = appendMs(p, stats->drawUs / frames);
    p = appendText(p, L"/");
    p = appendMs(p, stats->drawMaxUs);
    p = appendText(p, L" gpu ");
    return appendMs(p, stats->gpuWaitUs / frames);
}

// The share of frames that took more than one TV frame.
static wchar_t* appendSlow(wchar_t* p, const wchar_t* label, const MpProfileStats* stats) {
    p = appendText(p, label);
    p = appendUInt(p, stats->frames != 0 ? stats->slowFrames * 100 / stats->frames : 0);
    return appendText(p, L"%");
}

static void formatText(MpProfile* profile) {
    static const wchar_t* const cSplit[] = { L" no split", L" split 30", L" split 60", L" split auto" };
    wchar_t* p = profile->text;
    u8 split = mpState()->settings.splitScreen;

    p = appendStats(p, L"2P", &profile->shown[1]);
    p = appendText(p, L"\n");
    p = appendStats(p, L"1P", &profile->shown[0]);
    p = appendSlow(p, L"\nslow 2P ", &profile->shown[1]);
    p = appendSlow(p, L" 1P ", &profile->shown[0]);
    appendText(p, split <= SPLIT_AUTO ? cSplit[split] : L"");
}

/* --- timing -------------------------------------------------------------- */

static void finishWindow(MpProfile* profile, s32 bucket) {
    MpProfileStats* stats = &profile->window[bucket];
    u32 frames = stats->frames;

    profile->shown[bucket] = *stats;
    OSReport("[mp] profile %dP: logic %u us (max %u), draw %u us (max %u), gpu wait %u us, slow %u/%u, split %d\n",
             bucket + 1, stats->logicUs / frames, stats->logicMaxUs, stats->drawUs / frames, stats->drawMaxUs,
             stats->gpuWaitUs / frames, stats->slowFrames, frames, mpState()->settings.splitScreen);
    memset(stats, 0, sizeof(*stats));
}

// The frame that just ended (at the next frame's start).
static void countFrame(MpProfile* profile, u32 now, u32 retraces) {
    MpProfileStats* stats = &profile->window[profile->bucket];
    u32 logic = toUs(profile->logicEnd - profile->drawEnd);
    u32 draw = toUs(profile->drawEnd - profile->frameStart);

    stats->frames++;
    if (retraces - profile->retraceCount > 1) {
        stats->slowFrames++;
    }
    stats->logicUs += logic;
    if (logic > stats->logicMaxUs) {
        stats->logicMaxUs = logic;
    }
    stats->drawUs += draw;
    if (draw > stats->drawMaxUs) {
        stats->drawMaxUs = draw;
    }
    stats->gpuWaitUs += toUs(profile->gpuWait);
    if (stats->frames >= PROFILE_WINDOW) {
        finishWindow(profile, profile->bucket);
    }
}

// Replaces GameSystem::frameLoop's call to MainLoopFramework::beginRender:
// a frame starts.
static void beginRender(MainLoopFramework* framework) {
    MpProfile* profile = mpProfile();
    MpState* state = mpState();
    u32 now = OSGetTick();
    u32 retraces = VIGetRetraceCount();

    if (profile->counted) {
        countFrame(profile, now, retraces);
    }
    profile->frame++;
    profile->frameStart = now;
    profile->retraceCount = retraces;
    profile->gpuWait = 0;
    // Play in a stage, the pause menu not up in the last frames.
    profile->counted = state->player2 != nullptr && profile->frame - profile->pauseFrame > 2;
    profile->bucket = mpActivePlayer2() != nullptr ? 1 : 0;
    framework->beginRender();
}

// Replaces frameLoop's call to MainLoopFramework::endRender: the frame's
// GX commands are built.
static void endRender(MainLoopFramework* framework) {
    framework->endRender();
    mpProfile()->drawEnd = OSGetTick();
}

// Replaces frameLoop's call to GameSystemObjHolder::captureIfAllowForScreenPreserver,
// right after update and calcAnim.
static void afterLogic(GameSystemObjHolder* holder) {
    mpProfile()->logicEnd = OSGetTick();
    holder->captureIfAllowForScreenPreserver();
}

// Replaces frameLoop's call to MainLoopFramework::endFrame (waits for the
// GPU to finish the frame).
static void endFrame(MainLoopFramework* framework) {
    u32 start = OSGetTick();

    framework->endFrame();
    mpProfile()->gpuWait = OSGetTick() - start;
}

kmCall(0x80399B08, beginRender);
kmCall(0x80399B18, endRender);
kmCall(0x80399B30, afterLogic);
kmCall(0x80399B38, endFrame);

// PauseMenu's vtable entry for calcAnim (LayoutActor's): the numbers in
// place of the scenario name, unless the Multiplayer page is open.
static void calcAnimPauseMenu(PauseMenu* menu) {
    MpProfile* profile = mpProfile();

    if (!MR::isDead(menu)) {
        profile->pauseFrame = profile->frame;
        if (!mpState()->menu.open) {
            formatText(profile);
            MR::setTextBoxMessageRecursive(menu, "ScenarioTitle", profile->text);
            MR::showPaneRecursive(menu, "ScenarioTitle");
        }
    }
    menu->LayoutActor::calcAnim();
}

kmWritePointer(0x805C3334, calcAnimPauseMenu);
#endif
