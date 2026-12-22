/* Screen-centred layouts with split screen: the "Welcome to the Galaxy!"
 * banner, the comets' timer, the purple coin counter, the bomb timer; and
 * the shared counters (coins, star bits, Power Stars), in each half.
 *
 * Full-screen 2D layouts are drawn over the whole screen and clipped to the
 * half being drawn (split.cpp), so a banner centred on the screen comes out
 * cut in two: its left part in player 1's half, its right part in player
 * 2's. The banner (ScenarioStarter's "Welcome" layout, shown as the fly-in
 * lands, when player 2 has just joined and the screen splits) is instead
 * drawn once in each half, at half size, centred in that half: each player
 * sees the whole banner in their own picture. So are the timer of
 * speed-run comets and timed missions (TimeLimitLayout: bottom centre,
 * across the split line), the purple coin counter (PurpleCoinCounter: at
 * the left, in player 1's half only), the bomb timer (BombTimerLayout) and
 * a race's count-down, time and result (RaceManagerLayout).
 *
 * The layout is drawn twice with its panes placed for each half: the
 * layout's view matrix (nw4r::lyt::DrawInfo, the parent of the root pane)
 * scales it by a half around the screen centre and moves it to the half's
 * centre, and its pane matrices are recalculated before each draw (its
 * animations keep running untouched). In the 30 fps split mode the scissor
 * keeps only the copy of the half being drawn; in the 60 fps mode the 2D
 * pass covers both halves and both copies show.
 */
#include "kamek.h"
#include "mp.hpp"
#include "Game/Screen/LayoutActor.hpp"
#include "Game/Screen/LayoutManager.hpp"
#include "Game/Util/LayoutUtil.hpp"
#include "Game/Util/SceneUtil.hpp"
#include <nw4r/lyt/drawInfo.h>
#include <nw4r/lyt/layout.h>

// The banner's name (MR::createSimpleLayout's first argument in
// ScenarioStarter::init, a string in main.dol): "Welcome表示".
#define WELCOME_LAYOUT_NAME 0x8056376D
// A Hungry Luma's counter's (MR::createSimpleLayoutTalkParts's first
// argument in FullnessMeter's constructor): "満腹カウンター".
#define LUMA_COUNTER_NAME 0x805BFCE6
// Its box runs past the screen's right edge: in player 1's half it is moved
// this much further left, clear of the split line.
#define LUMA_COUNTER_IN 12.0f

// A half's centre in layout units (layouts are LAYOUT_HALF_WIDTH * 2 wide,
// centred on the screen).
#define HALF_CENTRE (LAYOUT_HALF_WIDTH * 0.5f)

// Half the layouts' height (they are 456 units high).
#define LAYOUT_HALF_HEIGHT 228.0f

// The layout's view matrix: scaled around the screen centre, then moved.
static void setLayoutView(nw4r::lyt::DrawInfo* info, f32 scale, f32 x, f32 y) {
    f32(*m)[4] = info->mViewMtx.m;

    m[0][0] = scale;
    m[0][1] = 0.0f;
    m[0][2] = 0.0f;
    m[0][3] = x;
    m[1][0] = 0.0f;
    m[1][1] = scale;
    m[1][2] = 0.0f;
    m[1][3] = y;
    m[2][0] = 0.0f;
    m[2][1] = 0.0f;
    m[2][2] = 1.0f;
    m[2][3] = 0.0f;
}

// Draw a full-screen layout twice, scaled, moved right by x1 and by x2 and
// up by y.
static void drawTwice(const LayoutActor* layout, f32 scale, f32 x1, f32 x2, f32 y) {
    LayoutManager* manager = layout->mLayoutManager;
    nw4r::lyt::DrawInfo* info = &manager->mDrawInfo;

    setLayoutView(info, scale, x1, y);
    manager->mLayout->CalculateMtx(*info);
    layout->LayoutActor::draw();
    setLayoutView(info, scale, x2, y);
    manager->mLayout->CalculateMtx(*info);
    layout->LayoutActor::draw();
    // Back to the whole screen (calcAnim recalculates from here next frame).
    setLayoutView(info, 1.0f, 0.0f, 0.0f);
    manager->mLayout->CalculateMtx(*info);
}

// ... once, at full size, moved right by x.
static void drawMoved(const LayoutActor* layout, f32 x) {
    LayoutManager* manager = layout->mLayoutManager;
    f32(*view)[4] = manager->mDrawInfo.mViewMtx.m;

    view[0][3] = x;
    manager->mLayout->CalculateMtx(manager->mDrawInfo);
    layout->LayoutActor::draw();
    view[0][3] = 0.0f;
    manager->mLayout->CalculateMtx(manager->mDrawInfo);
}

// ... once per half, centred in it.
static inline void drawInEachHalf(const LayoutActor* layout, f32 scale, f32 y) {
    drawTwice(layout, scale, -HALF_CENTRE, HALF_CENTRE, y);
}

// A layout drawn twice while split (drawTwice), else once, as the game draws
// it (LayoutActor's draw).
static void drawSplit(const LayoutActor* layout, f32 scale, f32 x1, f32 x2, f32 y) {
    if (mpState()->split.active && !MR::isDead(layout)) {
        drawTwice(layout, scale, x1, x2, y);
        return;
    }
    layout->LayoutActor::draw();
}

// SimpleLayout's vtable entry for draw (every frame, shown or not). A Hungry
// Luma's counter (at the screen's right: player 2's half) goes to the
// feeder's half, at the same place in it (starbits.cpp's feedHalf).
static void drawSimpleLayout(const LayoutActor* layout) {
    const MpState* state = mpState();

#ifdef MP_DEBUG_STARBITS_FEED
    if (layout->mName == reinterpret_cast< const char* >(LUMA_COUNTER_NAME) && !MR::isDead(layout)) {
        mpState()->debug.counterHalf = state->split.active ? state->feedHalf : -1;
    }
#endif
    if (state->split.active && !MR::isDead(layout)) {
        if (layout->mName == reinterpret_cast< const char* >(WELCOME_LAYOUT_NAME)) {
            drawInEachHalf(layout, 0.5f, 0.0f);
            return;
        }
        if (layout->mName == reinterpret_cast< const char* >(LUMA_COUNTER_NAME)) {
            drawMoved(layout, state->feedHalf ? 0.0f : -LAYOUT_HALF_WIDTH - LUMA_COUNTER_IN);
            return;
        }
    }
    layout->LayoutActor::draw();
}

kmWritePointer(0x805C48C0, drawSimpleLayout);

// TimeLimitLayout's vtable entry for draw (LayoutActor's). The timer is
// narrow and sits at the bottom centre: it keeps most of its size, and is
// raised above the coin and star bit counters at each half's bottom right
// (the half is too narrow for the lives counter, the timer and those in
// one row).
#define TIMER_SCALE 0.75f
#define TIMER_RAISE 85.0f

static void drawTimer(const LayoutActor* layout) {
#ifdef MP_DEBUG_GAPS
    if (!MR::isDead(layout)) {
        mpState()->debug.gapsTimer = const_cast< LayoutActor* >(layout);
    }
#endif
    drawSplit(layout, TIMER_SCALE, -HALF_CENTRE, HALF_CENTRE, TIMER_RAISE - (1.0f - TIMER_SCALE) * LAYOUT_HALF_HEIGHT);
}

kmWritePointer(0x805C5F28, drawTimer);
kmWritePointer(0x80577894, drawTimer);  // RaceManagerLayout's (a race's count-down, time, rank and result: centred, across the split line)

// PurpleCoinCounter's and BombTimerLayout's vtable entries for draw
// (LayoutActor's): the whole layout in each half, at half size (the purple
// coin counter sits at the left of the screen: it was in player 1's half
// only).
static void drawCounter(const LayoutActor* layout) {
    drawSplit(layout, 0.5f, -HALF_CENTRE, HALF_CENTRE, 0.0f);
}

/* The shared counters: coins and star bits (bottom right of the screen:
 * player 2's half) and the Power Star count (top left: player 1's half).
 * With split screen each is drawn twice at full size, once in each half at
 * the same place in it as in the whole screen: coins and star bits at each
 * half's bottom right, the stars at each half's top left (clear of the life
 * meters at each half's top right and the lives counters at its bottom
 * left). In the Comet Observatory the star bit counter sits at the bottom
 * centre, across the split line: it goes to each half's bottom, a little
 * right of the half's centre.
 * Their own show and hide animations move panes inside the layout and run
 * untouched.
 */
static inline void drawCounterTwice(const LayoutActor* layout, f32 x1, f32 x2) {
    drawSplit(layout, 1.0f, x1, x2, 0.0f);
}

// CoinCounter's vtable entry for draw (LayoutActor's).
static void drawBottomRightCounter(const LayoutActor* layout) {
    drawCounterTwice(layout, -LAYOUT_HALF_WIDTH, 0.0f);
}

// StarPieceCounter's. In the Comet Observatory: a little right of each
// half's centre, clear of the lives counter at its left.
#define ASTRO_PIECES_RIGHT 40.0f

static void drawStarPieceCounter(const LayoutActor* layout) {
    if (MR::isStageAstroLocation()) {
        drawCounterTwice(layout, ASTRO_PIECES_RIGHT - HALF_CENTRE, ASTRO_PIECES_RIGHT + HALF_CENTRE);
        return;
    }
    drawBottomRightCounter(layout);
}

// StarCounter's (LayoutActor's).
static void drawTopLeftCounter(const LayoutActor* layout) {
    drawCounterTwice(layout, 0.0f, LAYOUT_HALF_WIDTH);
}

kmWritePointer(0x805C51AC, drawStarPieceCounter);    // StarPieceCounter
kmWritePointer(0x805BE94C, drawBottomRightCounter);  // CoinCounter
kmWritePointer(0x805C5058, drawTopLeftCounter);      // StarCounter

kmWritePointer(0x805C4238, drawCounter);  // PurpleCoinCounter
kmWritePointer(0x805BE3D4, drawCounter);  // BombTimerLayout
