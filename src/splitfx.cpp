/* Split screen: the game's own screen effects, per half.
 *
 * split.cpp draws each half with its camera; these are the effects that
 * work out positions or on/off states as if the picture filled the screen,
 * or from player 1 alone. MpSplit::drawHalf is the half being drawn (0 =
 * player 1's, 1 = player 2's, -1 = the whole screen); in 60 fps mode both
 * halves are drawn every frame, in 30 fps mode one per frame.
 *   - Lens flares: off while split.
 *   - The talk balloon's beak: tested against the talker's half.
 *   - Mario's own screen effects (cold-water wobble, raster scroll, damage
 *     flash, speed blur): only in that player's half; the see-through
 *     screen box worked out for the half being drawn; TDDraw::project2D
 *     through the half's viewport.
 *   - The underwater filter: player 2's half follows player 2's camera.
 *   - The dark-matter void (FallOutFieldDraw): its scratch tiles are not
 *     cut off by player 2's half's scissor.
 *   - The screen capture (refraction): its columns across the split line
 *     are the half's own, mirrored.
 */
#include "kamek.h"
#include "mp.hpp"
#include "Game/Map/WaterAreaHolder.hpp"
#include "Game/Map/WaterInfo.hpp"
#include "Game/MapObj/FallOutFieldDraw.hpp"
#include "Game/NPC/TalkDirector.hpp"
#include "Game/NPC/TalkMessageCtrl.hpp"
#include "Game/NPC/TalkState.hpp"
#include "Game/Player/Mario.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Scene/SceneObjHolder.hpp"
#include "Game/Screen/ImageEffectLocalUtil.hpp"
#include "Game/Screen/LensFlare.hpp"
#include "Game/Screen/WaterCameraFilter.hpp"
#include "Game/Util/AreaObjUtil.hpp"
#include "Game/Util/CameraUtil.hpp"
#include "Game/Util/DrawUtil.hpp"
#include "Game/Util/ObjUtil.hpp"
#include "Game/Util/ScreenUtil.hpp"
#include <JSystem/JUtility/JUTTexture.hpp>
#include <JSystem/JUtility/JUTVideo.hpp>
#include <revolution/gx.h>
#include <revolution/gx/GXGet.h>
#include <revolution/mtx.h>

/* --- lens flares ---------------------------------------------------------- */

/* A flare is one set of 2D models (ring, glow, glare lines) with one fade
 * state, placed in whole-screen coordinates from player 1's camera, and
 * shown from depth read back from the drawn picture (BrightObj). Right for
 * two halves it would need a second flare, per-half read-backs and 2D
 * models clipped to a half; instead it fades out while the screen is split
 * (as when player 1 leaves the LensFlareArea) and comes back when it is
 * whole. The sun and bright objects themselves still draw.
 * Replaces LensFlareDirector::movement's call to checkArea (the flare bits
 * of the area player 1 is in, 0 = none).
 */
static s32 flareArea(LensFlareDirector* director) {
    if (mpState()->split.active) {
        return 0;
    }
    return director->checkArea();
}

kmCall(0x80369D10, flareArea);

/* --- talk balloons -------------------------------------------------------- */

/* A balloon's place on screen (the speaker's) comes from
 * MR::calcScreenPosition in the balloon's own update, which runs outside
 * the talk director's: player 1's view, mapped into player 1's half by
 * screenpos.cpp. That is right for player 1's talks and for the short
 * balloons characters show by themselves. In player 2's talk the screen
 * stays split (talk.cpp), and the big balloon's beak turned towards the
 * speaker's place in player 1's half: the balloon of player 2's running
 * talk now takes its place through player 2's view, in player 2's half.
 * The beak shows while the speaker is on screen, tested against the whole
 * screen's width: a speaker just right of player 1's view kept its beak,
 * pointing into player 2's half. Tested against both edges of the
 * talker's half now.
 */

// Player 2's talk runs (talk.cpp), with the screen split.
static inline bool isPlayer2Talk() {
    const MpState* state = mpState();

    return state->talkBusy && state->talkPlayer2 && state->split.active && !state->split.p2ViewSet;
}

// Replaces TalkBalloon::updateBalloon's call (every balloon, every frame)
// to TalkMessageCtrl::updateBalloonPos: through player 2's view for the
// balloon of player 2's running talk (says whether it was that one).
static bool updateBalloonPos(TalkMessageCtrl* ctrl) {
    bool view = false;

    if (isPlayer2Talk()) {
        // (MR::getSceneObj< TalkDirector >, without a copy of the template.)
        const TalkState* talk =
            static_cast< TalkDirector* >(MR::getSceneObjHolder()->getObj(SceneObj_TalkDirector))->mTalkState;

        view = talk != nullptr && talk->_04 == ctrl;
    }
    if (view) {
        mpUsePlayer2View();
    }
    ctrl->updateBalloonPos();
    if (view) {
        mpUsePlayer1View();
    }
#ifdef MP_DEBUG_TALK
    if (mpState()->talkBusy && mpState()->debug.stageFrames % 20 == 0) {
        OSReport("[mp] balloon t=%u: player 2's %d, speaker at (%d %d) of %d\n", mpState()->debug.stageFrames, view,
                 (int)ctrl->_1C.x, (int)ctrl->_1C.y, MR::getScreenWidth());
    }
#endif
    return view;
}

kmCall(0x8029CFA0, updateBalloonPos);  // TalkBalloon::updateBalloon

// Replaces TalkBalloonEvent::updateBeak's call of the same (the big
// balloon, as it opens; the beak shows if that place is on screen, from x=0
// to the width asked below). In player 2's talk a speaker left of player
// 2's half is off their picture: its place is put off screen for this test
// (TalkBalloon::updateBalloon works it out again).
static void updateBeakPos(TalkMessageCtrl* ctrl) {
    bool player2s = updateBalloonPos(ctrl);

#ifdef MP_DEBUG_TALK_BEAK
    if (player2s) {
        ctrl->_1C.x -= MP_DEBUG_TALK_BEAK;  // as if the speaker stood that far to the left in the picture
    }
#endif
    if (player2s && ctrl->_1C.x < static_cast< f32 >(MR::getScreenWidth() / 2)) {
        ctrl->_1C.x = -1.0f;
    }
#ifdef MP_DEBUG_TALK
    if (mpState()->talkBusy && mpState()->debug.beakLogs < 8) {
        mpState()->debug.beakLogs++;  // (asked only as the big balloon opens or turns its page)
        OSReport("[mp] beak t=%u: player 2's %d, speaker x %d\n", mpState()->debug.stageFrames, player2s, (int)ctrl->_1C.x);
    }
#endif
}

kmCall(0x8029D724, updateBeakPos);  // TalkBalloonEvent::updateBeak

// Replaces TalkBalloonEvent::updateBeak's call to MR::getScreenWidth: the
// right edge of the talker's half.
static s32 beakScreenWidth() {
    const MpState* state = mpState();
    s32 width = MR::getScreenWidth();

    return state->split.active && !state->talkPlayer2 ? width / 2 : width;
}

kmCall(0x8029D750, beakScreenWidth);

/* --- Mario's own screen effects ------------------------------------------- */

/* Each MarioActor draws some effects over "the screen", meaning its
 * camera's picture: the cold-water wobble and the raster scroll (rows of
 * the picture shifted sideways), the damage and cold-water colour flash,
 * the speed blur (swimming dash, Red Star flight, first-person view). Both
 * MarioActors draw in every half, so one player's effect showed over the
 * other player's camera too: they now draw only in their own player's
 * half. The speed blur keeps a downscaled copy of the screen at the EFB's
 * left edge, which player 2's half's scissor cuts off: player 2 gets no
 * speed blur.
 */

// The half that shows this player's camera.
static inline s32 playerHalf(const MarioActor* actor) {
    return actor == mpState()->player2 ? 1 : 0;
}

// Drawing the half of the other player's camera.
static bool isOtherHalf(const MarioActor* actor) {
    const MpSplit* split = &mpState()->split;
    return split->active && split->drawHalf >= 0 && split->drawHalf != playerHalf(actor);
}

// Replaces MarioActor::drawIndirect's call to drawColdWaterDamage.
static void drawColdWaterDamage(const MarioActor* actor) {
    if (!isOtherHalf(actor)) {
        actor->drawColdWaterDamage();
    }
}

kmCall(0x802B6DE8, drawColdWaterDamage);

// Replaces MarioActor::drawIndirect's call to drawRasterScroll.
static void drawRasterScroll(const MarioActor* actor, f32 amplitude, s16 period, f32 wavelength) {
    if (!isOtherHalf(actor)) {
        actor->drawRasterScroll(amplitude, period, wavelength);
    }
}

kmCall(0x802B6E08, drawRasterScroll);

// MarioActor::drawScreenBlend's first instruction (overwritten below), then
// the rest of it.
static asm void drawScreenBlendOriginal(register const MarioActor* actor) {
    nofralloc
    stwu r1, -176(r1)
    lis r12, 0x802C
    ori r12, r12, 0x2334  // MarioActor::drawScreenBlend + 4
    mtctr r12
    bctr
}

// Replaces MarioActor::drawScreenBlend: the speed blur (Mario's status
// object's blur, or the blur set on the actor) only in player 1's own half,
// the colour flash only in the player's own half. The fields that switch
// them on are cleared for the call and put back; the Bee wall-walk shading
// (placed in the world) draws everywhere.
static void drawScreenBlend(const MarioActor* actor) {
    const MpSplit* split = &mpState()->split;
    MarioActor* writable = const_cast< MarioActor* >(actor);
    MarioState* status;
    u16 blur;
    u16 flash;

    if (!split->active || split->drawHalf < 0 || (split->drawHalf == 0 && playerHalf(actor) == 0)) {
        drawScreenBlendOriginal(actor);
        return;
    }
    status = writable->mMario->_97C;
    blur = writable->_1C6;
    flash = writable->_BC4;
    writable->mMario->_97C = nullptr;
    writable->_1C6 = 0;
    if (isOtherHalf(actor)) {
        writable->_BC4 = 0;
    }
    drawScreenBlendOriginal(actor);
    writable->mMario->_97C = status;
    writable->_1C6 = blur;
    writable->_BC4 = flash;
}

kmBranch(0x802C2330, drawScreenBlend);

// The see-through screen box (the patch of picture around Mario copied
// before his model is drawn and blended back after, while he swims near the
// surface with the camera under water) comes from calcAnim's view; in 60
// fps mode player 2's half is drawn after the same calcAnim, so the box was
// in player 1's half. Replaces MarioActor::drawReflectModel's call to
// captureScreenBox: the box from the view being drawn (screenpos.cpp maps
// it into its half), cut to that half; the EFB copy needs even edges, and
// the half's edges are even.
static void captureScreenBox(const MarioActor* actor) {
    const MpSplit* split = &mpState()->split;
    MarioActor* box = const_cast< MarioActor* >(actor);
    f32 low, high, left, right;

    if (split->active && split->drawHalf >= 0) {
        box->calcScreenBoxRange();
        low = split->drawHalf ? split->fbWidth * 0.5f : 0.0f;
        high = low + split->fbWidth * 0.5f;
        left = box->mScreenBoxPos.x;
        right = left + box->mScreenBoxSize.x;
        if (left < low) {
            left = low;
        }
        if (right > high) {
            right = high;
        }
        box->mScreenBoxPos.x = left;
        box->mScreenBoxSize.x = right > left ? right - left : 0.0f;  // under 1: no copy, no blend
    }
#ifdef MP_DEBUG
    if (mpState()->debug.stageFrames % 30 < 2) {  // (two frames: at 30 fps the halves take turns)
        OSReport("[mp] screen box t=%u: player %d's, half %d, x %d w %d y %d h %d\n", mpState()->debug.stageFrames,
                 actor == mpState()->player2 ? 2 : 1, split->active ? split->drawHalf : -1, (int)box->mScreenBoxPos.x,
                 (int)box->mScreenBoxSize.x, (int)box->mScreenBoxPos.y, (int)box->mScreenBoxSize.y);
    }
#endif
    actor->captureScreenBox();
}

kmCall(0x802B7030, captureScreenBox);

// TDDraw::project2D (a world position to the screen: Mario's dark-mask
// dissolve, the Bee wall-walk shading, the shell search light) maps through
// the GX viewport in effect, which while split is the half for 3D but the
// whole screen once a 2D projection is loaded (the dark mask loads one
// first). Replaces its call to GXGetViewportv: while a half is drawn and
// the game's viewport is the screen's (not a texture pass), the half's.
static void project2DViewport(f32* viewport) {
    const MpSplit* split = &mpState()->split;

    GXGetViewportv(viewport);
    if (!split->active || split->drawHalf < 0 || !split->screenViewport) {
        return;
    }
    viewport[2] = split->viewport[2] * 0.5f;
    viewport[0] = split->viewport[0] + (split->drawHalf ? viewport[2] : 0.0f);
    viewport[1] = split->viewport[1];
    viewport[3] = split->viewport[3];
    viewport[4] = split->viewport[4];
    viewport[5] = split->viewport[5];
}

kmCall(0x80402C0C, project2DViewport);

/* --- the underwater filter ------------------------------------------------ */

/* With the camera under water the game copies the picture and draws it
 * back warped by a ripple centred on the player, tinted. Whether it shows
 * (and its fade) follows player 1's camera (MR::isCameraInWater) and the
 * ripple centres on player 1, so player 2's half got the filter whenever
 * player 1's camera was in water, and never when only player 2's was. In
 * player 2's half the filter now fades by whether player 2's camera is in
 * water, centres on player 2 and is tinted by player 2's camera depth (the
 * game takes red and green out of the picture, more the deeper the camera:
 * the blue of deep water). The drawing already suits a half (whole-EFB
 * copy, quad over the screen clipped to the half, screenpos.cpp for the
 * centre).
 * The sea itself also asks whether the camera is under water
 * (MR::isCameraInWater: its surface seen from below, its glow): while
 * player 2's half is drawn, the answer is player 2's camera's.
 */
#define WATER_FADE 20.0f  // alpha per frame (WaterCameraFilter's own fade)
#define WATER_ALPHA 255.0f
#define WAVE_SPEED 0.5f   // ripple turn per frame, degrees (WaterCameraFilter::control)
#define WATER_TINT 50.0f  // red and green taken out at full depth (WaterCameraFilter's sWaterColor)
#define WATER_DEEP 3000.0f  // ... reached this far under the surface

// The screen copied for refraction, its columns across the split line
// patched (below).
static void captureScreen(JUTTexture* texture, int x, int y, GXTexFmt format, bool mipmap, u8 clear);

// Where a view's camera is: minus the translation turned back by the
// rotation (the view is a rotation and a translation).
static void cameraPosition(TVec3f* eye, const f32 view[3][4]) {
    eye->x = -(view[0][0] * view[0][3] + view[1][0] * view[1][3] + view[2][0] * view[2][3]);
    eye->y = -(view[0][1] * view[0][3] + view[1][1] * view[1][3] + view[2][1] * view[2][3]);
    eye->z = -(view[0][2] * view[0][3] + view[1][2] * view[1][3] + view[2][2] * view[2][3]);
}

// WaterCameraFilter's vtable entry for control: the game's, then player
// 2's fade. Runs in the update, with player 2's view from the last calcAnim.
static void controlFilter(WaterCameraFilter* filter) {
    MpSplit* split = &mpState()->split;
    f32 alpha = split->p2WaterAlpha;
    TVec3f eye;
    WaterInfo water;

    filter->WaterCameraFilter::control();
    if (!split->active || !split->p2CameraValid) {
        split->p2WaterAlpha = 0.0f;
        split->p2CameraInWater = false;
        return;
    }
    cameraPosition(&eye, split->p2View);
    // As WaterAreaHolder::movement does for the game's camera.
    split->p2CameraInWater = MR::getWaterAreaObj(&water, eye);
    if (split->p2CameraInWater) {
        f32 depth;

        MR::getWaterAreaInfo(&water, eye, TVec3f(0.0f, -1.0f, 0.0f), false);
        depth = water.mCamWaterDepth;
        if (depth < 0.0f) {
            depth = 0.0f;
        } else if (depth > WATER_DEEP) {
            depth = WATER_DEEP;
        }
        split->p2WaterTint = static_cast< u8 >(depth / WATER_DEEP * WATER_TINT);
        alpha += WATER_FADE;
        // The game turns the ripple only while player 1's camera is in water.
        if (!MR::isCameraInWater()) {
            filter->mWavePhase += WAVE_SPEED;
            if (filter->mWavePhase > 360.0f) {
                filter->mWavePhase -= 360.0f;
            }
        }
    } else {
        alpha -= WATER_FADE;
    }
    if (alpha < 0.0f) {
        alpha = 0.0f;
    } else if (alpha > WATER_ALPHA) {
        alpha = WATER_ALPHA;
    }
    split->p2WaterAlpha = alpha;
}

kmWritePointer(0x805C6214, controlFilter);

// WaterCameraFilter::draw without its state check, at the given strength
// and tint, with the ripple centred on the given position.
static void drawFilter(const WaterCameraFilter* filter, const TVec3f& center, f32 alpha, u8 tint) {
    WaterCameraFilter* writable = const_cast< WaterCameraFilter* >(filter);
    GXColor gameColor = writable->mWaterColor.mGXColor;
    GXRenderModeObj* mode = JUTVideo::getManager()->getRenderMode();
    f32 gameAlpha = writable->mWaterAlpha;
    TVec2f screen(0.0f, 0.0f);
    u16 width = MR::getFrameBufferWidth();
    u16 height = MR::getScreenHeight();
    f32 u, v;

    GXSetCopyFilter(GX_FALSE, mode->sample_pattern, GX_FALSE, mode->vfilter);
    captureScreen(filter->mScreenTex, 0, 0, GX_TF_RGB565, false, 0);
    GXSetCopyFilter(GX_FALSE, mode->sample_pattern, GX_TRUE, mode->vfilter);
    writable->mWaterAlpha = alpha;  // loadMaterial puts both in the tint colour
    writable->mWaterColor.mGXColor.r = tint;
    writable->mWaterColor.mGXColor.g = tint;
    writable->mWaterColor.mGXColor.b = 0;
    filter->loadMaterial();
    writable->mWaterAlpha = gameAlpha;
    writable->mWaterColor.mGXColor = gameColor;

    // Texture coordinate 0.5 of the ripple falls on the centre.
    MR::calcScreenPosition(&screen, center);
    u = 1.0f - screen.x / MR::getScreenWidth();
    v = 1.0f - screen.y / MR::getScreenHeight();
    GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT0, 4);
    GXPosition2u16(0, 0);
    GXTexCoord2f32(u - 0.5f, v - 0.5f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition2u16(width, 0);
    GXTexCoord2f32(u + 0.5f, v - 0.5f);
    GXTexCoord2f32(1.0f, 0.0f);
    GXPosition2u16(0, height);
    GXTexCoord2f32(u - 0.5f, v + 0.5f);
    GXTexCoord2f32(0.0f, 1.0f);
    GXPosition2u16(width, height);
    GXTexCoord2f32(u + 0.5f, v + 0.5f);
    GXTexCoord2f32(1.0f, 1.0f);
    GXEnd();

    MR::loadProjectionMtx();
    MR::loadViewMtx();
}

// WaterCameraFilter's vtable entry for draw (inside draw3D, so once per
// half): player 2's half follows player 2's camera; everything else is the
// game's.
static void drawWaterFilter(const WaterCameraFilter* filter) {
    const MpSplit* split = &mpState()->split;
    MarioActor* player2 = mpActivePlayer2();
    f32 alpha = split->p2WaterAlpha;

    if (!split->active || split->drawHalf != 1 || player2 == nullptr) {
        filter->WaterCameraFilter::draw();
        return;
    }
    if (alpha > 0.0f) {
        drawFilter(filter, player2->_2A0, alpha, split->p2WaterTint);  // _2A0: the centre (MR::getPlayerCenterPos)
    }
}

kmWritePointer(0x805C61E4, drawWaterFilter);

// Replaces MR::isCameraInWater (one branch to
// WaterAreaFunction::isCameraInWaterForCameraUtil): player 2's camera's
// answer while the CameraContext holds player 2's view (their half is being
// drawn).
static bool isCameraInWater() {
    const MpSplit* split = &mpState()->split;

    if (split->active && split->p2ViewSet) {
        return split->p2CameraInWater;
    }
    return WaterAreaFunction::isCameraInWaterForCameraUtil();
}

kmBranch(0x803C8A3C, isCameraInWater);

/* --- the dark-matter void ------------------------------------------------- */

/* Where clip areas hide the stage (Matter Splatter, Bowser's Dark Matter
 * Plant, a room in Ghostly Galaxy), FallOutFieldDraw copies the picture's
 * alpha, shrinks and blurs it in scratch tiles drawn into the EFB's
 * top-left corner, and draws the glowing edge and dark fill from them. In
 * player 2's half the half's scissor cut the tiles off (they lie in the
 * left half), so the edge glow there came from stale alpha. The scissor now
 * covers the whole screen for the tiles (split.cpp's unclipped
 * GXSetScissor) and goes back to the half before the edge and fill. The
 * left half only has its alpha changed, which never reaches the TV (the
 * copy to the screen is RGB, and that half is finished or redrawn first).
 */

// Replaces FallOutFieldDraw::draw's first call to drawTexture (the first
// scratch tile).
static void drawFirstTile(JUTTexture* texture, s32 divisions, s32 tile, u8 intensity,
                          ImageEffectLocalUtil::ETexDrawType type) {
    MpSplit* split = &mpState()->split;

    split->scissorOpened = false;
    if (split->active && split->drawHalf == 1 && split->fbWidth != 0) {
        u32* saved = split->savedScissor;
        GXGetScissor(&saved[0], &saved[1], &saved[2], &saved[3]);
        mpSetScissorUnclipped(0, saved[1], split->fbWidth, saved[3]);
        split->scissorOpened = true;
    }
    ImageEffectLocalUtil::drawTexture(texture, divisions, tile, intensity, type);
}

kmCall(0x801D9264, drawFirstTile);

// Replaces FallOutFieldDraw::draw's call to setUpEdgeAndClearAlpha (the
// tiles are done; the edge and fill follow): the half's scissor back.
static void setUpEdge(const FallOutFieldDraw* draw) {
    MpSplit* split = &mpState()->split;

    if (split->scissorOpened) {
        const u32* saved = split->savedScissor;
        mpSetScissorUnclipped(saved[0], saved[1], saved[2], saved[3]);
        split->scissorOpened = false;
    }
    draw->setUpEdgeAndClearAlpha();
}

kmCall(0x801D9328, setUpEdge);

/* --- the screen capture at the split line -------------------------------- */

/* What refracts (water ripples, ice, crystals) samples the screen capture a
 * little beside where it is drawn. Next to the split line that reaches the
 * other half's part of the capture: the cleared screen (60 fps, player 1's
 * half), player 1's finished picture (player 2's half), the other player's
 * last picture (30 fps): a jagged band of the wrong colours along the line.
 * So after each half's capture, the capture texture's EDGE_STRIP columns
 * across the line get the half's own last columns, mirrored. Nothing is
 * drawn over a picture: the mirrored strip is drawn into the EFB's rows
 * below the picture (BAND_TOP.., the scratch rows FullScreenBlur uses too),
 * in pieces of BAND_ROWS rows side by side, and each piece is copied into
 * the texture. An EFB copy writes texture rows with the stride of the width
 * given to GXSetTexCopyDst: with the whole texture's width and the address
 * of the piece's first 4x4 block, it fills exactly that part of the
 * texture.
 */
#ifndef MP_DEBUG_BAND_OFF  // A/B tests: no patch
#define EDGE_STRIP 32
#define BAND_TOP 464
#define BAND_ROWS 64   // up to the EFB's last row (528)
#define RGB565_BLOCK 32  // bytes per 4x4 texels

// The game's GX state (GXSetViewport's first instruction loads the same).
static asm GXData* gxData() {
    nofralloc
    lwz r3, 0x2500(r2)
    blr
}

static void patchAcrossLine(JUTTexture* texture, s32 half) {
    u16 width = texture->getWidth();
    u16 height = texture->getHeight();
    u16 line = width / 2;
    u32 pieces = (height + BAND_ROWS - 1) / BAND_ROWS;
    u32 cmode0 = gxData()->cmode0;  // dither, colour and alpha update: bits 2, 3, 4
    // The texture's columns across the line, and the half's columns
    // mirrored into them (u at the strip's left and right edges).
    u8* target = texture->mImage + (half ? line - EDGE_STRIP : line) / 4 * RGB565_BLOCK;
    f32 u0 = static_cast< f32 >(half ? line + EDGE_STRIP : line) / width;
    f32 u1 = static_cast< f32 >(half ? line : line - EDGE_STRIP) / width;
    f32 projection[7];
    Mtx44 ortho;
    GXTexObj capture;
    GXColor white = { 255, 255, 255, 255 };

    GXInvalidateTexAll();  // (the texture was just written; the other half's run may have read it)
    GXGetProjectionv(projection);
    ImageEffectLocalUtil::setupDrawTexture();
    C_MTXOrtho(ortho, BAND_TOP, BAND_TOP + BAND_ROWS, 0.0f, pieces * EDGE_STRIP, -1.0f, 1.0f);
    GXSetProjection(ortho, GX_ORTHOGRAPHIC);
    GXSetViewport(0.0f, BAND_TOP, pieces * EDGE_STRIP, BAND_ROWS, 0.0f, 1.0f);
    mpSetScissorUnclipped(0, BAND_TOP, pieces * EDGE_STRIP, BAND_ROWS);
    GXInitTexObj(&capture, texture->mImage, width, height, GX_TF_RGB565, GX_CLAMP, GX_CLAMP, GX_FALSE);
    GXInitTexObjLOD(&capture, GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    GXLoadTexObj(&capture, GX_TEXMAP0);
    GXSetChanMatColor(GX_COLOR0A0, white);
    GXSetBlendMode(GX_BM_NONE, GX_BL_ZERO, GX_BL_ZERO, GX_LO_CLEAR);
    GXBegin(GX_QUADS, GX_VTXFMT0, pieces * 4);
    for (u32 i = 0; i < pieces; i++) {
        f32 left = i * EDGE_STRIP;
        f32 right = left + EDGE_STRIP;
        f32 top = static_cast< f32 >(i * BAND_ROWS) / height;
        f32 bottom = static_cast< f32 >((i + 1) * BAND_ROWS) / height;
        GXPosition3f32(left, BAND_TOP, 0.0f);
        GXTexCoord2f32(u0, top);
        GXPosition3f32(right, BAND_TOP, 0.0f);
        GXTexCoord2f32(u1, top);
        GXPosition3f32(right, BAND_TOP + BAND_ROWS, 0.0f);
        GXTexCoord2f32(u1, bottom);
        GXPosition3f32(left, BAND_TOP + BAND_ROWS, 0.0f);
        GXTexCoord2f32(u0, bottom);
    }
    GXEnd();
    for (u32 i = 0; i < pieces; i++) {
        u32 rows = height - i * BAND_ROWS;
        if (rows > BAND_ROWS) {
            rows = BAND_ROWS;  // (the last piece: only the texture's rows)
        }
        GXSetTexCopySrc(i * EDGE_STRIP, BAND_TOP, EDGE_STRIP, rows);
        GXSetTexCopyDst(width, rows, GX_TF_RGB565, GX_FALSE);
        GXCopyTex(target + i * (BAND_ROWS / 4) * (width / 4) * RGB565_BLOCK, GX_FALSE);
    }
    GXPixModeSync();
    GXInvalidateTexAll();
    // Back to the 3D pass's state: what setupDrawTexture changed and the
    // materials drawn next do not set themselves.
    GXSetDither((cmode0 >> 2) & 1);
    GXSetColorUpdate((cmode0 >> 3) & 1);
    GXSetAlphaUpdate((cmode0 >> 4) & 1);
    GXSetProjectionv(projection);
    MR::setDefaultViewportAndScissor();
}

#endif

// Replaces CaptureScreenDirector::capture's (the capture refracting models,
// water and particles sample) and WaterCameraFilter::draw's (the underwater
// filter's ripple) call to JUTTexture::capture.
static void captureScreen(JUTTexture* texture, int x, int y, GXTexFmt format, bool mipmap, u8 clear) {
    const MpSplit* split = &mpState()->split;

    texture->capture(x, y, format, mipmap, clear);
#ifndef MP_DEBUG_BAND_OFF
    // All the game's render modes have 456 EFB rows, so the rows from
    // BAND_TOP are free. A loader that forces another video mode can give a
    // taller picture (480 rows): then there is no room, and no patch.
    if (split->active && split->drawing3D && split->drawHalf >= 0 && format == GX_TF_RGB565 &&
        JUTVideo::getManager()->getRenderMode()->efbHeight <= BAND_TOP) {
        patchAcrossLine(texture, split->drawHalf);
    }
#endif
}

kmCall(0x8034D3DC, captureScreen);
kmCall(0x8038FB5C, captureScreen);
