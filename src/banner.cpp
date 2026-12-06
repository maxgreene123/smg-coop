/* Screen-centred layouts with split screen: the "Welcome to the Galaxy!"
 * banner, the comets' timer, the purple coin counter, the bomb timer.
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
 * the left, in player 1's half only) and the bomb timer (BombTimerLayout).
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

// Draw a full-screen layout once per half, scaled, its centre moved up or
// down by y.
static void drawInEachHalf(const LayoutActor* layout, f32 scale, f32 y) {
    LayoutManager* manager = layout->mLayoutManager;
    nw4r::lyt::DrawInfo* info = &manager->mDrawInfo;

    setLayoutView(info, scale, -HALF_CENTRE, y);
    manager->mLayout->CalculateMtx(*info);
    layout->LayoutActor::draw();
    setLayoutView(info, scale, HALF_CENTRE, y);
    manager->mLayout->CalculateMtx(*info);
    layout->LayoutActor::draw();
    // Back to the whole screen (calcAnim recalculates from here next frame).
    setLayoutView(info, 1.0f, 0.0f, 0.0f);
    manager->mLayout->CalculateMtx(*info);
}

// SimpleLayout's vtable entry for draw (every frame, shown or not).
static void drawSimpleLayout(const LayoutActor* layout) {
    if (mpState()->split.active && layout->mName == reinterpret_cast< const char* >(WELCOME_LAYOUT_NAME) &&
        !MR::isDead(layout)) {
        drawInEachHalf(layout, 0.5f, 0.0f);
        return;
    }
    layout->LayoutActor::draw();
}

kmWritePointer(0x805C48C0, drawSimpleLayout);

// TimeLimitLayout's vtable entry for draw (LayoutActor's). The timer is
// narrow and sits at the bottom centre: it keeps most of its size, and the
// bottom of the screen.
#define TIMER_SCALE 0.75f

static void drawTimer(const LayoutActor* layout) {
#ifdef MP_DEBUG_GAPS
    if (!MR::isDead(layout)) {
        mpState()->debug.gapsTimer = const_cast< LayoutActor* >(layout);
    }
#endif
    if (mpState()->split.active && !MR::isDead(layout)) {
        drawInEachHalf(layout, TIMER_SCALE, -(1.0f - TIMER_SCALE) * LAYOUT_HALF_HEIGHT);
        return;
    }
    layout->LayoutActor::draw();
}

kmWritePointer(0x805C5F28, drawTimer);

// PurpleCoinCounter's and BombTimerLayout's vtable entries for draw
// (LayoutActor's): the whole layout in each half, at half size (the purple
// coin counter sits at the left of the screen: it was in player 1's half
// only).
static void drawCounter(const LayoutActor* layout) {
    if (mpState()->split.active && !MR::isDead(layout)) {
        drawInEachHalf(layout, 0.5f, 0.0f);
        return;
    }
    layout->LayoutActor::draw();
}

// StarPieceCounter's vtable entry for draw (LayoutActor's). In the Comet
// Observatory the star bit counter sits at the bottom centre, across the
// split line and over player 2's lives counter: moved left, into player
// 1's half. (In galaxies it is at the bottom right, in player 2's half.)
#define ASTRO_PIECES_LEFT 48.0f

static void drawStarPieceCounter(const LayoutActor* layout) {
    LayoutManager* manager = layout->mLayoutManager;
    nw4r::lyt::DrawInfo* info = &manager->mDrawInfo;

    if (!mpState()->split.active || !MR::isStageAstroLocation() || MR::isDead(layout)) {
        layout->LayoutActor::draw();
        return;
    }
    setLayoutView(info, 1.0f, -ASTRO_PIECES_LEFT, 0.0f);
    manager->mLayout->CalculateMtx(*info);
    layout->LayoutActor::draw();
    setLayoutView(info, 1.0f, 0.0f, 0.0f);
    manager->mLayout->CalculateMtx(*info);
}

kmWritePointer(0x805C51AC, drawStarPieceCounter);

kmWritePointer(0x805C4238, drawCounter);  // PurpleCoinCounter
kmWritePointer(0x805BE3D4, drawCounter);  // BombTimerLayout
