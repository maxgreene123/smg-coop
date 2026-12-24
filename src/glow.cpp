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
 * Each half shows the effect of the bloom area its player is in (player 2's
 * below; the sea's bloom by their camera). Screen blur and depth of field
 * stay off while split (mpGlowSplitFrame).
 */
#include "kamek.h"
#include "mp.hpp"
#include "Game/AreaObj/BloomArea.hpp"
#include "Game/AreaObj/ImageEffectArea.hpp"
#include "Game/AreaObj/SimpleBloomArea.hpp"
#include "Game/Map/WaterAreaHolder.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Scene/SceneFunction.hpp"
#include "Game/Scene/SceneObjHolder.hpp"
#include "Game/Screen/BloomEffect.hpp"
#include "Game/Screen/BloomEffectSimple.hpp"
#include "Game/Screen/ImageEffectDirector.hpp"
#include "Game/Screen/ImageEffectLocalUtil.hpp"
#include "Game/Screen/ImageEffectState.hpp"
#include "Game/Screen/ImageEffectSystemHolder.hpp"
#include "Game/Util/AreaObjUtil.hpp"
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

/* --- the glow in player 2's half ------------------------------------------ */

/* The game chooses the effect for player 1: the bloom area player 1 is in
 * (ImageEffectDirector::updateAuto), the sea's bloom while player 1's camera
 * is under water in the two stages whose sea has one (Beach Bowl, Sea
 * Slide), or one set by hand (a boss, a cutscene). Player 2's half chooses
 * in the same way: the sea's while player 2's camera is under water, else
 * that of the bloom area player 2 is in; one set by hand shows in both.
 * As in the game one effect shows at a time, fading in and out over 15
 * frames, and the normal bloom's values glide from one area's to the
 * next's. MpSplit holds what player 2's half shows; the game's two effects
 * get it for the time that half is drawn. (Until 2026-12-23 player 2's half
 * showed player 1's area's glow: a bright desert's over a dark cave.)
 */
#define GLOW_FADE (1.0f / 15.0f)  // per frame (ImageEffectBase's)
#define GLOW_GLIDE 0.1f           // ... (StateBloomNormal::update's)

// The effect player 2's half should show: its kind, and its values in the
// order of MpSplit::p2GlowValues.
static u8 chooseGlow(const WaterAreaHolder* sea, f32* values) {
    const MpSplit* split = &mpState()->split;
    const ImageEffectArea* area;

    if (sea != nullptr && split->p2CameraInWater) {
        // WaterAreaHolder::movement's values.
        values[0] = 255.0f;
        values[1] = 128.0f;
        values[2] = 40.0f;
        values[3] = 20.0f;
        return GLOW_NORMAL;
    }
    area = static_cast< const ImageEffectArea* >(MR::getAreaObj("ImageEffectArea", mpState()->player2->mPosition));
    if (area == nullptr) {
        return GLOW_NONE;
    }
    if (area->mEffectType == ImageEffectArea::IMAGE_EFFECT_TYPE_BLOOM) {
        const BloomArea* bloom = static_cast< const BloomArea* >(area);

        values[0] = bloom->mIntensity;
        values[1] = bloom->mThreshold;
        values[2] = bloom->mIntensity1 >= 0 ? bloom->mIntensity1 : 42;  // BloomEffect::getIntensity1Default
        values[3] = bloom->mIntensity2 >= 0 ? bloom->mIntensity2 : 21;
        return GLOW_NORMAL;
    }
    if (area->mEffectType == ImageEffectArea::IMAGE_EFFECT_TYPE_SIMPLE_BLOOM) {
        const SimpleBloomArea* bloom = static_cast< const SimpleBloomArea* >(area);

        values[0] = bloom->mIntensity;
        values[1] = bloom->mThreshold;
        values[2] = bloom->mMaskFilterColor;
        return GLOW_SIMPLE;
    }
    return GLOW_NONE;
}

// Player 2's half takes over from the picture both halves showed (the split
// starts; an effect set by hand is over): what the game shows now.
static void takeOverGlow(const BloomEffect* normal, const BloomEffectSimple* simple) {
    MpSplit* split = &mpState()->split;

    split->p2Glow = GLOW_NONE;
    split->p2GlowFade = 0.0f;
    if (normal != nullptr && normal->isVisible()) {
        split->p2Glow = GLOW_NORMAL;
        split->p2GlowFade = normal->mFadeIntensity;
        split->p2GlowValues[0] = normal->_14;
        split->p2GlowValues[1] = normal->_20;
        split->p2GlowValues[2] = normal->_18 * 255.0f;
        split->p2GlowValues[3] = normal->_1C * 255.0f;
    } else if (simple != nullptr && simple->isVisible()) {
        split->p2Glow = GLOW_SIMPLE;
        split->p2GlowFade = simple->mFadeIntensity;
        split->p2GlowValues[0] = simple->mIntensity * 255.0f;
        split->p2GlowValues[1] = simple->mThreshold;
        split->p2GlowValues[2] = simple->mMaskFilter;
    }
}

// One picture of player 2's half further: the other effect fades out before
// the wanted one fades in.
static void stepGlow(u8 want, const f32* values) {
    MpSplit* split = &mpState()->split;
    s32 frames = split->everyFrame ? 1 : 2;  // (30 fps: the half is drawn every other frame)
    bool first = false;

    for (; frames > 0; frames--) {
        if (split->p2Glow != want) {
            split->p2GlowFade -= GLOW_FADE;
            if (split->p2GlowFade > 0.0f) {
                continue;
            }
            split->p2Glow = want;
            split->p2GlowFade = 0.0f;
            first = true;
        }
        if (want == GLOW_NONE) {
            continue;
        }
        split->p2GlowFade += GLOW_FADE;
        if (split->p2GlowFade > 1.0f) {
            split->p2GlowFade = 1.0f;
        }
        for (s32 i = 0; i < 4; i++) {
            f32* value = &split->p2GlowValues[i];
            // (Simple bloom's change at once in the game too.)
            *value = first || want == GLOW_SIMPLE ? values[i] : *value + (values[i] + 0.5f - *value) * GLOW_GLIDE;
        }
        first = false;
    }
}

#ifdef MP_DEBUG
// The tests' log: what each half shows, on a change and once a second.
static void logGlow(u8 want, const ImageEffectDirector* director, const BloomEffect* normal, const BloomEffectSimple* simple) {
    static const char kind[] = "-ns";
    MpDebug* debug = &mpState()->debug;
    const MpSplit* split = &mpState()->split;
    u8 game = normal != nullptr && normal->isVisible() ? GLOW_NORMAL : simple != nullptr && simple->isVisible() ? GLOW_SIMPLE : GLOW_NONE;
    u32 now = split->p2Glow | want << 4 | game << 8;

    if (now == debug->glowWatch && debug->stageFrames % 60 != 0) {
        return;
    }
    debug->glowWatch = now;
    OSReport("[mp] glow t=%u: player 2's half %c %d%% (%d %d %d %d) wants %c | the game's %c %d%%, auto %d | in water p2 %d\n",
             debug->stageFrames, kind[split->p2Glow], (int)(split->p2GlowFade * 100.0f), (int)split->p2GlowValues[0],
             (int)split->p2GlowValues[1], (int)split->p2GlowValues[2], (int)split->p2GlowValues[3], kind[want], kind[game],
             game == GLOW_NORMAL ? (int)(normal->mFadeIntensity * 100.0f) :
             game == GLOW_SIMPLE ? (int)(simple->mFadeIntensity * 100.0f) :
                                   0,
             director->mIsAuto, split->p2CameraInWater);
}
#endif

// Replaces GameScene::draw3D's call to SceneFunction::executeDrawImageEffect:
// in player 2's half, with the two blooms (visibility, fade, values) set to
// what that half shows for the call, then put back.
static void drawImageEffect() {
    MpSplit* split = &mpState()->split;
    const WaterAreaHolder* sea;
    ImageEffectDirector* director;
    BloomEffect* normal;
    BloomEffectSimple* simple;
    u8 savedNormal[0x18];  // from mIsActive: visibility, fade, values
    u8 savedSimple[0x08];  // visibility, fade
    u8 savedValues[0x0C];  // mMaskFilter, mThreshold, mIntensity
    f32 values[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    u8 want;

    if (!split->active || split->drawHalf != 1 || !MR::isExistImageEffectDirector()) {
        SceneFunction::executeDrawImageEffect();
        return;
    }
    director = MR::getImageEffectDirector();
    sea = static_cast< WaterAreaHolder* >(sceneObj(SceneObj_WaterAreaHolder));
    if (sea != nullptr && !sea->mUseBloom) {
        sea = nullptr;
    }
    normal = static_cast< BloomEffect* >(sceneObj(SceneObj_BloomEffect));
    simple = static_cast< BloomEffectSimple* >(sceneObj(SceneObj_BloomEffectSimple));
    if (!director->mIsAuto && !(sea != nullptr && sea->mCamInWater)) {
        split->p2Glow = GLOW_BY_HAND;
        SceneFunction::executeDrawImageEffect();
        return;
    }
    if (split->p2Glow == GLOW_BY_HAND) {
        takeOverGlow(normal, simple);
    }
    want = chooseGlow(sea, values);
    if (want == GLOW_NORMAL && normal == nullptr || want == GLOW_SIMPLE && simple == nullptr) {
        want = GLOW_NONE;
    }
    stepGlow(want, values);
#ifdef MP_DEBUG
    logGlow(want, director, normal, simple);
#endif
    if (normal != nullptr) {
        memcpy(savedNormal, &normal->mIsActive, sizeof(savedNormal));
        normal->mIsActive = false;
        normal->mIsFade = split->p2Glow == GLOW_NORMAL && split->p2GlowFade > 0.0f;
        normal->mFadeIntensity = split->p2GlowFade;
        normal->_14 = static_cast< u8 >(split->p2GlowValues[0]);
        normal->_20 = static_cast< u8 >(split->p2GlowValues[1]);
        normal->_18 = static_cast< u8 >(split->p2GlowValues[2]) / 255.0f;
        normal->_1C = static_cast< u8 >(split->p2GlowValues[3]) / 255.0f;
    }
    if (simple != nullptr) {
        memcpy(savedSimple, &simple->mIsActive, sizeof(savedSimple));
        memcpy(savedValues, &simple->mMaskFilter, sizeof(savedValues));
        simple->mIsActive = false;
        simple->mIsFade = split->p2Glow == GLOW_SIMPLE && split->p2GlowFade > 0.0f;
        simple->mFadeIntensity = split->p2GlowFade;
        if (simple->mIsFade) {
            simple->mIntensity = split->p2GlowValues[0] / 255.0f;
            simple->mThreshold = static_cast< u8 >(split->p2GlowValues[1]);
            simple->mMaskFilter = static_cast< s32 >(split->p2GlowValues[2]);
        }
    }
    SceneFunction::executeDrawImageEffect();
    if (normal != nullptr) {
        memcpy(&normal->mIsActive, savedNormal, sizeof(savedNormal));
    }
    if (simple != nullptr) {
        memcpy(&simple->mIsActive, savedSimple, sizeof(savedSimple));
        memcpy(&simple->mMaskFilter, savedValues, sizeof(savedValues));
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
