/* Split screen: the game's bloom ("glow"), per half.
 *
 * Normal bloom (BloomEffect: bloom areas, the sea under water) and simple
 * bloom (BloomEffectSimple) copy the screen, work in tiles drawn into the
 * screen's top rows (normal bloom's lie in both halves), then draw the
 * picture back and add the glow over the whole screen. They run inside
 * draw3D, so once per half (60 fps: both halves every frame; 30 fps: the
 * half drawn this frame). Per half, the passes get their own scissor:
 *   - the black fill under the bloom models, the tiles and the picture
 *     drawn back: the whole screen (the other half, copied whole at the
 *     start, comes back as it was; it is black while the glow source is
 *     made, so it adds nothing);
 *   - the bloom models and the glow: the half (split.cpp's rule).
 * Simple bloom only puts its tile back; its source holds the other half's
 * picture, whose part of the tile is drawn black.
 * What is drawn back uses the nearest texel: the game's linear filter
 * blends in 1/12 of the neighbouring texel (the GPU's pixel centre is at
 * 7/12), which, done to the other half at every run, blurred it frame by
 * frame.
 * Every effect copy while split is followed by a texture cache invalidation
 * (two runs per frame read textures the other run copied: stale texels on a
 * Wii).
 * Both halves show the game's effect (player 1's), but for the sea's bloom
 * (by each player's camera, below). Screen blur and depth of field stay off
 * while split (mpGlowSplitFrame).
 */
#include "kamek.h"
#include "mp.hpp"
#include "Game/Map/WaterAreaHolder.hpp"
#include "Game/Scene/SceneFunction.hpp"
#include "Game/Scene/SceneObjHolder.hpp"
#include "Game/Screen/BloomEffect.hpp"
#include "Game/Screen/BloomEffectSimple.hpp"
#include "Game/Screen/ImageEffectDirector.hpp"
#include "Game/Screen/ImageEffectLocalUtil.hpp"
#include "Game/Screen/ImageEffectState.hpp"
#include "Game/Screen/ImageEffectSystemHolder.hpp"
#include "Game/Util/DrawUtil.hpp"
#include "Game/Util/ScreenUtil.hpp"
#include <JSystem/JUtility/JUTTexture.hpp>
#include <revolution/gx.h>
#include <cstring>

#ifndef MP_DEBUG_GLOW_OFF

// A scene object, or null. (MR::getSceneObj, without a copy of the
// template.)
static inline void* sceneObj(int id) {
    return MR::isExistSceneObj(id) ? MR::getSceneObjHolder()->getObj(id) : nullptr;
}

// A half is being drawn.
static bool drawingHalf() {
    const MpSplit* split = &mpState()->split;
    return split->active && split->drawHalf >= 0;
}

static inline void openScissor() {
    mpSetScissorUnclipped(0, 0, mpState()->split.fbWidth, MR::getFrameBufferHeight());
}

// The screen's scissor, which split.cpp keeps inside the half.
static inline void halfScissor() {
    GXSetScissor(0, 0, mpState()->split.fbWidth, MR::getFrameBufferHeight());
}

/* --- the passes ----------------------------------------------------------- */

// Replaces ImageEffectLocalUtil::capture's call to JUTTexture::capture (every
// image effect's EFB copy).
static void effectCopy(JUTTexture* texture, int x, int y, GXTexFmt format, bool mipmap, u8 clear) {
    texture->capture(x, y, format, mipmap, clear);
    if (mpState()->split.active) {
        GXInvalidateTexAll();
    }
}

kmCall(0x80363D88, effectCopy);

// Replaces BloomEffect::preDraw's call to MR::fillScreen (black under the
// bloom models): the whole screen.
static void bloomFill(const GXColor& color) {
    bool half = drawingHalf();

    if (half) {
        openScissor();
    }
    MR::fillScreen(color);
    if (half) {
        halfScissor();
    }
}

kmCall(0x80349F80, bloomFill);

// Before one of an effect's textures is drawn while a half is drawn: the
// glow (a whole-screen texture added) over the half, the rest over the
// whole screen; what is drawn back from nearest texels (the texture's
// sampler is saved in `saved` and changed: true).
static bool beforeDraw(JUTTexture* texture, s32 divisions, bool back, GXTexObj* saved) {
    if (!drawingHalf()) {
        return false;
    }
    if (divisions == 1 && !back) {
        halfScissor();
        return false;
    }
    openScissor();
    if (!back) {
        return false;
    }
    memcpy(saved, &texture->mObj, sizeof(GXTexObj));
    GXInitTexObjLOD(&texture->mObj, GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    return true;
}

// Replaces three of BloomEffect::postDraw's calls to drawTexture: the first
// tile, the picture drawn back (whole screen, no blending), the glow.
static void bloomDraw(const BloomEffect* effect, JUTTexture* texture, s32 divisions, s32 tile, u8 intensity,
                      BloomEffect::BLOOM_TEX_DRAW_TYPE type) {
    GXTexObj saved;
    bool nearest = beforeDraw(texture, divisions, divisions == 1 && type == BloomEffect::DrawType_0, &saved);

    effect->drawTexture(texture, divisions, tile, intensity, type);
    if (nearest) {
        memcpy(&texture->mObj, &saved, sizeof(GXTexObj));
    }
}

kmCall(0x8034A08C, bloomDraw);  // the first tile (the tiles lie in both halves)
kmCall(0x8034A32C, bloomDraw);  // the picture drawn back
kmCall(0x8034A348, bloomDraw);  // the glow

// Replaces three of BloomEffectSimple::draw's calls to drawTexture: the
// screen shrunk into tile 0 (the glow's source: then the other half's part
// of it black), tile 0 put back (its texture is a quarter of the screen's
// width), the glow.
static void simpleDraw(JUTTexture* texture, s32 divisions, s32 tile, u8 intensity, ImageEffectLocalUtil::ETexDrawType type) {
    const MpSplit* split = &mpState()->split;
    GXTexObj saved;
    bool back = divisions != 1 && texture->getWidth() * 4 == split->fbWidth;
    bool nearest = beforeDraw(texture, divisions, back, &saved);

    ImageEffectLocalUtil::drawTexture(texture, divisions, tile, intensity, type);
    if (nearest) {
        memcpy(&texture->mObj, &saved, sizeof(GXTexObj));
    } else if (!back && divisions != 1 && drawingHalf()) {
        u32 eighth = split->fbWidth / 8;
        mpSetScissorUnclipped(split->drawHalf ? 0 : eighth, 0, eighth, MR::getFrameBufferHeight() / 4);
        ImageEffectLocalUtil::drawTexture(texture, divisions, tile, 0, type);
        openScissor();
    }
}

kmCall(0x8034B1C0, simpleDraw);  // the source
kmCall(0x8034B3D4, simpleDraw);  // tile 0 put back
kmCall(0x8034B40C, simpleDraw);  // the glow

/* --- the sea's glow in player 2's half ------------------------------------- */

/* Which effect is on is the game's, for player 1 (the area player 1 is in,
 * or set by hand: a boss, a cutscene, and the sea while player 1's camera is
 * under water), and both halves show it; except for the sea's bloom in the
 * two stages whose sea uses it (Beach Bowl, Sea Slide): player 2's half
 * shows it while player 2's camera is under water (fading in and out like
 * the game's), and not while only player 1's is.
 */
#define GLOW_FADE (1.0f / 15.0f)  // per frame (ImageEffectBase's)

// Replaces GameScene::draw3D's call to SceneFunction::executeDrawImageEffect.
// Player 2's half in a sea that uses bloom: the normal bloom set for player
// 2's camera for the call (shown or not, fade, the sea's values; the simple
// bloom hidden while the sea's shows), then put back.
static void drawImageEffect() {
    MpSplit* split = &mpState()->split;
    const WaterAreaHolder* water = static_cast< WaterAreaHolder* >(sceneObj(SceneObj_WaterAreaHolder));
    BloomEffect* normal = static_cast< BloomEffect* >(sceneObj(SceneObj_BloomEffect));
    ImageEffectBase* simple = static_cast< ImageEffectBase* >(sceneObj(SceneObj_BloomEffectSimple));
    u8 savedNormal[0x18];  // from mIsActive: visibility, fade, values
    u8 savedSimple[0x08];  // visibility, fade
    f32 fade = split->p2GlowFade;
    f32 step = split->everyFrame ? GLOW_FADE : 2.0f * GLOW_FADE;

    if (!split->active || split->drawHalf != 1 || water == nullptr || !water->mUseBloom || normal == nullptr ||
        (fade == 0.0f && !split->p2CameraInWater && !water->mCamInWater)) {
        SceneFunction::executeDrawImageEffect();
        return;
    }
    fade += split->p2CameraInWater ? step : -step;
    if (fade < 0.0f) {
        fade = 0.0f;
    } else if (fade > 1.0f) {
        fade = 1.0f;
    }
    split->p2GlowFade = fade;
    memcpy(savedNormal, &normal->mIsActive, sizeof(savedNormal));
    normal->mIsActive = false;
    normal->mIsFade = fade > 0.0f;
    normal->mFadeIntensity = fade;
    // WaterAreaHolder::movement's values.
    normal->_14 = 255;
    normal->_20 = 128;
    normal->_18 = 40.0f / 255.0f;
    normal->_1C = 20.0f / 255.0f;
    if (simple != nullptr) {
        memcpy(savedSimple, &simple->mIsActive, sizeof(savedSimple));
        if (normal->mIsFade) {
            simple->mIsActive = false;
            simple->mIsFade = false;
        }
    }
#ifdef MP_DEBUG
    if (mpState()->debug.stageFrames % 60 == 0) {
        OSReport("[mp] t=%u glow: sea bloom in player 2's half %d%% | cameras in water: player 1 %d, player 2 %d\n",
                 mpState()->debug.stageFrames, (int)(fade * 100.0f), water->mCamInWater, split->p2CameraInWater);
    }
#endif
    SceneFunction::executeDrawImageEffect();
    memcpy(&normal->mIsActive, savedNormal, sizeof(savedNormal));
    if (simple != nullptr) {
        memcpy(&simple->mIsActive, savedSimple, sizeof(savedSimple));
    }
}

kmCall(0x8033EFEC, drawImageEffect);

#endif  // MP_DEBUG_GLOW_OFF

// Every frame while split (split.cpp, before the frame is drawn): screen
// blur and depth of field off at once (one still on when the screen splits
// would fade out over half pictures); bloom stays.
// MP_DEBUG_GLOW_OFF: every image effect off while split (as before the glow).
void mpGlowSplitFrame() {
    ImageEffectDirector* director;

    if (!MR::isExistImageEffectDirector()) {
        return;
    }
    director = MR::getImageEffectDirector();
#ifdef MP_DEBUG_GLOW_OFF
    director->mState->forceOff();
#else
    director->mStateScreenBlur->forceOff();
    director->mStateDepthOfField->forceOff();
#endif
}

// The director's state may run while split: the two blooms.
bool mpGlowAllowed(const ImageEffectDirector* director, const ImageEffectState* state) {
#ifdef MP_DEBUG_GLOW_OFF
    return false;
#else
    return state == director->mStateBloomNormal || state == director->mStateBloomSimple;
#endif
}
