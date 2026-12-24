/* Side-by-side split screen.
 *
 * The left half shows player 1 through the game's own camera, the right
 * half player 2 through a second one (camera.cpp). Two modes (setting):
 *   - 60 fps (SPLIT_EVERY_FRAME): every frame draws the 3D scene twice,
 *     player 1's half, then (with every model's view recomputed for player
 *     2's camera) player 2's half; the HUD once over both. Twice the 3D
 *     drawing work per frame.
 *   - 30 fps (SPLIT_ALTERNATE): each frame draws one half, alternating; the
 *     half not drawn keeps its previous contents in the EFB, so each half
 *     updates at 30 fps, at the cost of one full-screen frame.
 *   - Auto (SPLIT_AUTO): 60 fps while the console keeps up with the TV;
 *     after a few frames that took too long, 30 fps for ten seconds.
 *
 * GameSystem::frameLoop runs draw, update (game logic, camera), calcAnim
 * (frame.cpp):
 *   - before calcAnim (30 fps mode): if the next frame draws player 2's
 *     half, swap player 2's view into the CameraContext, so culling,
 *     effects and the draw all use it (60 fps mode: during the draw);
 *   - before update: put player 1's view back, so game logic (including
 *     player 1's camera-relative controls) sees player 1's camera;
 *   - around player 2's movement (player2.cpp): player 2's view, so player
 *     2's controls follow player 2's camera.
 * The aspect ratio (and so the projection) is halved. Cutscenes (any
 * DemoDirector cutscene: conversations, a power-up's first transformation,
 * and the ones that park player 2) and a parked or absent player 2 (the
 * stage intro, the star-get, travel) use the whole screen. Event cameras
 * during play (a boss's, a ride's) stay split: a half shows the event
 * camera started for its player, both a boss's (camera.cpp).
 *
 * Drawing: the game's whole-screen viewport becomes, while split,
 *   - with a perspective projection (3D): the half being drawn;
 *   - with an orthographic projection (2D passes over the screen: the HUD,
 *     Mario's silhouette behind walls, the underwater filter, the screen
 *     clear...): the whole screen, so full-screen quads and screen
 *     captures line up with the screen;
 * and the scissor keeps all of it inside the half. Viewports set for other
 * purposes (rendering into a corner of the EFB to make a texture, like the
 * players' collision shadows) are left alone, scissor included. What
 * refracts the screen capture maps it to the half being drawn: the water
 * objects (splitTexProjection), "indirect" particles
 * (splitParticleProjection) and models (reloadBakedTexMtx: planets' waters,
 * ice, crystals...; their waves reach a few pixels over the split line:
 * splitfx.cpp patches the capture there). Bloom runs per half
 * (glow.cpp); screen blur and depth of field are off while split.
 */
#include "kamek.h"
#include "mp.hpp"
#include "Game/Camera/CameraContext.hpp"
#include "Game/Camera/CameraDirector.hpp"
#include "Game/Scene/GameSceneFunction.hpp"
#include "Game/LiveActor/MirrorCamera.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Player/Mario.hpp"
#include "Game/Scene/GameScene.hpp"
#include "Game/Scene/SceneFunction.hpp"
#include "Game/Scene/SceneObjHolder.hpp"
#include "Game/Screen/ImageEffectDirector.hpp"
#include "Game/Screen/ImageEffectState.hpp"
#include "Game/Screen/ImageEffectSystemHolder.hpp"
#include "Game/System/GameSystem.hpp"
#include "Game/Util/CameraUtil.hpp"
#include "Game/Util/DemoUtil.hpp"
#include "Game/Util/DrawUtil.hpp"
#include "Game/Util/MathUtil.hpp"
#include "Game/Util/PlayerUtil.hpp"
#include "Game/Util/ScreenUtil.hpp"
#include "Game/Util/SystemUtil.hpp"
#include <JSystem/J3DGraphAnimator/J3DJoint.hpp>
#include <JSystem/J3DGraphAnimator/J3DModel.hpp>
#include <JSystem/J3DGraphBase/J3DMaterial.hpp>
#include <JSystem/J3DGraphBase/J3DPacket.hpp>
#include <JSystem/J3DGraphBase/J3DShape.hpp>
#include <JSystem/J3DGraphBase/J3DStruct.hpp>
#include <JSystem/J3DGraphBase/J3DSys.hpp>
#include <JSystem/J3DGraphBase/J3DTexture.hpp>
#include <revolution/gx/GXTexture.h>
#include <revolution/gx/GXTransform.h>
#include <revolution/mtx.h>
#include <revolution/os.h>
#include <revolution/vi.h>
#include <cstring>

// (CameraContext::setViewMtx reads only the matrix: its flags and vector
// are not used.)
static inline void setView(CameraContext* context, f32 m[3][4]) {
    context->setViewMtx(*reinterpret_cast< TPos3f* >(m), false, false, reinterpret_cast< const TVec3f& >(gZeroVec));
}

/* --- view swapping ------------------------------------------------------- */

// The CameraContext's field of view becomes fovy[set] (0: player 2's, 1:
// player 1's), the one it had kept in fovy[1] when setting player 2's; the
// projection follows. (Usually both are the same: nothing to do.)
static void setFovy(CameraContext* context, f32* fovy, s32 set) {
    if (set == 0) {
        fovy[1] = context->mFovy;
    }
    if (fovy[set] > 1.0f && fovy[set] != context->mFovy) {
        context->mFovy = fovy[set];
        context->updateProjectionMtx();
    }
}

/* --- camera shakes ------------------------------------------------------- */

/* The game's camera shake is an offset in the projection, so it showed in
 * both halves whoever caused it: player 2's ground pound shook player 1's
 * picture. A shake asked for by a player's own update (a ground pound, a
 * hard landing, a hit taken), or by code that acts for player 2 (a message
 * or collision of theirs, the object they ride), is that player's own: it
 * runs here, as the game's single shake does (CameraShakePatternSingly: 25
 * frames, two swings that die away), and is added to the projection of
 * that player's half only. Everything else (a boss's stomp, an earthquake)
 * stays the game's, in both halves. Only while the screen is split.
 */
#define SHAKE_FRAMES 25                  // CameraShakePatternSingly's length
#define SHAKE_TO_SCREEN (30.0f / 456.0f)  // CameraShaker::adjustOffsetToScreen, for the game's 456 rows

// A player's own shake now, as a projection offset.
static f32 ownShakeOffset(const MpState* state, s32 index) {
    f32 left;

    if (state->ownShake[index] == 0.0f) {
        return 0.0f;
    }
    left = static_cast< f32 >(SHAKE_FRAMES - state->ownShakeFrame[index]) / SHAKE_FRAMES;
    return state->ownShake[index] * MR::sin(MR::pi() * 4.0f * left) * MR::sin(MR::pi() * 0.5f * left) * SHAKE_TO_SCREEN;
}

// The CameraContext's projection gets the shake of the half of that player
// (0: player 1, 1: player 2): the world's and the player's own.
static void setShake(CameraContext* context, s32 index) {
    const MpState* state = mpState();
    f32 y = state->worldShake + ownShakeOffset(state, index);

    if (context->mShakeOffset.y != y) {
        context->mShakeOffset.y = y;
        context->updateProjectionMtx();
    }
#ifdef MP_DEBUG_SHAKE
    mpState()->debug.shakeSeen[index] = y;
#endif
}

// CameraShaker::shakeVertical's first instruction (overwritten below), then
// the rest of it.
static asm void shakeVerticalOriginal(register void* shaker, register s32 power) {
    nofralloc
    stwu r1, -16(r1)
    lis r12, 0x800A
    ori r12, r12, 0xD820  // CameraShaker::shakeVertical + 4
    mtctr r12
    bctr
}

// Replaces CameraShaker::shakeVertical (every single camera shake, by its
// strength 0 to 6): a player's own goes to that player's half.
static void shakeVertical(void* shaker, s32 power) {
    // (CameraShaker::createSinglyVerticalTask's strengths.)
    static const f32 strength[7] = { 0.08f, 0.2f, 0.5f, 1.0f, 3.0f, 6.0f, 9.0f };
    MpState* state = mpState();
    s32 index = state->p2Context ? 1 : state->player1Moving ? 0 : -1;

    if (index < 0 || !state->split.active || state->player2Parked) {
        shakeVerticalOriginal(shaker, power);
        return;
    }
    // (A weaker shake does not cut a stronger one short.)
    if (strength[power] >= state->ownShake[index]) {
        state->ownShake[index] = strength[power];
        state->ownShakeFrame[index] = 0;
    }
}

kmBranch(0x800AD81C, shakeVertical);

// Replaces CameraShaker::setOffset's call of MR::setShakeOffset (once a
// frame, the game's shake for the projection): kept as the world's, and the
// players' own shakes grow a frame older.
static void setShakeOffset(f32 x, f32 y) {
    MpState* state = mpState();
    s32 i;

    for (i = 0; i < 2; i++) {
        if (state->ownShake[i] != 0.0f && ++state->ownShakeFrame[i] >= SHAKE_FRAMES) {
            state->ownShake[i] = 0.0f;
        }
    }
    state->worldShake = y;
    MR::setShakeOffset(x, y + ownShakeOffset(state, 0));
}

kmCall(0x800ADC9C, setShakeOffset);

void mpUsePlayer2View() {
    MpSplit* split = &mpState()->split;
    CameraContext* context;

    if (!split->active || !split->p2CameraValid || split->p2ViewSet) {
        return;
    }
    context = mpCameraContext();
    if (context == nullptr) {
        return;
    }
    memcpy(split->p1View, &context->mView, sizeof(split->p1View));
    setView(context, split->p2View);
    split->p2ViewSet = true;
    // ... and player 2's field of view (some camera areas have their own, a
    // cannon's aim is narrow).
    setFovy(context, mpState()->splitFovy, 0);
    setShake(context, 1);
}

void mpUsePlayer1View() {
    MpSplit* split = &mpState()->split;
    CameraContext* context;

    if (!split->p2ViewSet) {
        return;
    }
    context = mpCameraContext();
    if (context != nullptr) {
        setView(context, split->p1View);
        setFovy(context, mpState()->splitFovy, 1);
        setShake(context, 0);
    }
    split->p2ViewSet = false;
}

// A matrix that maps to the whole screen's width (row 0: x, row 2: w) maps
// to half of it: x' = 0.5 x + offset w.
static void squeezeToHalf(f32 m[3][4], f32 offset) {
    for (s32 i = 0; i < 4; i++) {
        m[0][i] = 0.5f * m[0][i] + offset * m[2][i];
    }
}

/* --- mirror reflections ------------------------------------------------- */

// Reflections in water (Beach Bowl's lake between the waterfalls): the scene drawn
// through a mirror camera (the camera reflected in the water's plane,
// MirrorCamera) is captured from the screen and mapped onto the water by a
// texture matrix that assumes the picture fills the screen. Split, each
// half reflects its own camera, mapped to the half: recompute the mirror
// camera for the camera in the CameraContext, then squeeze the mapping
// into the half (normalised x' = 0.5 x + (half - 0.5)).
static void updateMirror(s32 half) {
    MirrorCamera* mirror;

    if (!MR::isExistMirrorCamera() || !MR::isPlayerInAreaObj("MirrorArea")) {
        return;
    }
    mirror = MR::getMirrorCamera();
    mirror->updateViewMtx();
    mirror->updateModelTexMtx();
    squeezeToHalf(mirror->mModelTexMtx.mMtx, half - 0.5f);
}

/* --- frame loop (frame.cpp) ---------------------------------------------- */

void mpSplitBeforeUpdate() {
    mpUsePlayer1View();
}

// SPLIT_AUTO: both halves every frame while the frames keep up with the TV.
// A frame that took more than one TV frame (a missed retrace) counts 16, one
// that did not takes 1 off: at 48 (three slow frames close together), one
// half per frame for the next AUTO_FALLBACK_FRAMES.
#define AUTO_SLOW_SCORE 16
#define AUTO_SLOW_LIMIT 48
#define AUTO_FALLBACK_FRAMES 600

static bool autoEveryFrame(MpSplit* split) {
    u32 retrace = VIGetRetraceCount();
    bool slow = retrace - split->lastRetrace > 1;

    split->lastRetrace = retrace;
#ifdef MP_DEBUG_AUTO
    // Debug builds: three frames count as slow, t=1300 to 1302.
    {
        u32 t = mpState()->debug.stageFrames;
        slow = t >= 1300 && t <= 1302;
    }
#endif
#ifdef MP_DEBUG_SLOW
    // Debug builds: every frame counts as slow, as on a Wii that cannot
    // draw this place twice in a TV frame: 30 fps from the third frame of
    // every split, three frames at 60 fps every ten seconds.
    slow = true;
#endif
    if (split->fallbackFrames != 0) {
        if (--split->fallbackFrames == 0) {
            mpLog("[mp] split: back to 60 fps\n");
        }
        return false;
    }
    if (slow) {
        split->slowScore += AUTO_SLOW_SCORE;
    } else if (split->slowScore != 0) {
        split->slowScore--;
    }
    if (split->slowScore >= AUTO_SLOW_LIMIT) {
        split->slowScore = 0;
        split->fallbackFrames = AUTO_FALLBACK_FRAMES;
        mpLog("[mp] split: slow frames, 30 fps for a while\n");
        return false;
    }
    return true;
}

/* Setting "When close: One screen". The two players share player 1's
 * picture (the game's camera, full screen, as with split screen "Off")
 * while they are close together and player 2 is in that picture, and the
 * screen splits when they are not:
 *   - one screen after TOGETHER_FRAMES closer than TOGETHER_NEAR with
 *     player 2 inside the picture (a margin from its edges);
 *   - split again at once beyond TOGETHER_FAR, or after
 *     TOGETHER_OUT_FRAMES with player 2 out of the picture;
 *   - split for OWN_VIEW_FRAMES after player 2 turns their camera (D-pad,
 *     C): they ask for their own view;
 *   - always split where a player's view is their own business: a cannon
 *     (either player's), player 2's first-person view, a talk.
 * One picture is also half the drawing: on a Wii the 60 fps come back.
 */
#define TOGETHER_NEAR 700.0f
#define TOGETHER_FAR 1100.0f
#define TOGETHER_FRAMES 45
#define TOGETHER_OUT_FRAMES 20
#define TOGETHER_MARGIN 0.85f  // of the picture's half width and height
#define OWN_VIEW_FRAMES 600

// The point is inside player 1's whole-screen picture (the CameraContext
// holds player 1's view; its aspect is a half's while split).
static bool isInPicture(const CameraContext* context, const TVec3f& point, bool split) {
    const f32(*m)[4] = reinterpret_cast< const f32(*)[4] >(&context->mView);
    f32 x = m[0][0] * point.x + m[0][1] * point.y + m[0][2] * point.z + m[0][3];
    f32 y = m[1][0] * point.x + m[1][1] * point.y + m[1][2] * point.z + m[1][3];
    f32 depth = -(m[2][0] * point.x + m[2][1] * point.y + m[2][2] * point.z + m[2][3]);
    f32 reach = depth * MR::tanDegree(context->mFovy * 0.5f) * TOGETHER_MARGIN;
    f32 aspect = context->getAspect() * (split ? 2.0f : 1.0f);

    return depth > 100.0f && y < reach && y > -reach && x < reach * aspect && x > -reach * aspect;
}

static bool isTogether(MpState* state, const MarioActor* player2, const CameraContext* context, bool wasSplit) {
    MpSplit* split = &state->split;
    const MarioActor* player1 = state->player1;
    f32 distance2;
    bool seen;

    if ((mpPadHold(1) & (KPAD_LEFT | KPAD_RIGHT | KPAD_UP)) || (mpPadTrigger(1) & KPAD_C)) {
        split->ownViewFrames = OWN_VIEW_FRAMES;
    } else if (split->ownViewFrames != 0) {
        split->ownViewFrames--;
    }
    if (!state->settings.together || state->settings.splitScreen == SPLIT_OFF || player1 == nullptr ||
        split->ownViewFrames != 0 || mpInCannon(player2) || mpInCannon(player1) || state->talkBusy ||
        state->camera2 != nullptr && state->camera2->mIsSubjectiveCamera) {
        split->together = false;
        split->togetherFrames = 0;
        return false;
    }
    distance2 = player1->mPosition.squared(player2->mPosition);
    seen = isInPicture(context, player2->mPosition, wasSplit);
    if (split->together) {
        if (distance2 > TOGETHER_FAR * TOGETHER_FAR || !seen && ++split->togetherFrames > TOGETHER_OUT_FRAMES) {
            split->together = false;
            split->togetherFrames = 0;
        } else if (seen) {
            split->togetherFrames = 0;
        }
    } else if (distance2 < TOGETHER_NEAR * TOGETHER_NEAR && seen) {
        if (++split->togetherFrames >= TOGETHER_FRAMES) {
            split->together = true;
            split->togetherFrames = 0;
        }
    } else {
        split->togetherFrames = 0;
    }
    return split->together;
}

// Decide whether the next frame is split, and which half it draws.
void mpSplitBeforeCalcAnim() {
    MpState* state = mpState();
    MpSplit* split = &state->split;
    MarioActor* player2 = mpActivePlayer2();
    CameraContext* context = mpCameraContext();
    bool wasActive = split->active;

    split->fbWidth = MR::getFrameBufferWidth();
    // (Not CameraDirector::isEventCameraActive: bosses fight under event
    // cameras, and player 2 must keep their half there.)
    // Full screen in cutscenes (not player 2's conversations: talk.cpp) and
    // for the star-get, whoever took the star. Setting "Off": split while
    // player 2 is in a cannon (the aim view, the flight), as Auto. And only
    // once player 2's camera runs (camera.cpp).
    split->active = (state->settings.splitScreen != SPLIT_OFF || mpInCannon(player2)) && player2 != nullptr &&
                    context != nullptr && state->camera2Runs && (!MR::isDemoActive() || mpSplitInCutscene()) &&
                    !GameSceneFunction::isExecStageClearDemo();
    if (split->active && isTogether(state, player2, context, wasActive)) {
        split->active = false;
    }
    if (!wasActive) {
        // SPLIT_AUTO: count from now, not from before the cutscene or load
        // (that gap is not a slow frame).
        split->lastRetrace = VIGetRetraceCount();
    }
    split->everyFrame = split->active && (state->settings.splitScreen == SPLIT_EVERY_FRAME ||
                                          (state->settings.splitScreen != SPLIT_ALTERNATE && autoEveryFrame(split)));
    if (split->active != wasActive && context != nullptr) {
        context->updateProjectionMtx();  // the aspect ratio changed
    }
    if (!split->active) {
        split->half = 0;
        split->drawHalf = -1;
        split->p2CameraValid = false;
        split->p2Glow = GLOW_BY_HAND;
        return;
    }
    // Screen blur or depth of field still on when the screen splits would
    // fade out over the next frames, drawn over half a picture at a time.
    // Off at once, before the first split frame is drawn (glow.cpp; bloom
    // works per half).
    mpGlowSplitFrame();
    split->p2CameraValid = true;
    if (split->everyFrame) {
        split->half = 0;
        split->drawHalf = -1;  // drawScene3D draws both
    } else {
        split->half ^= 1;
        split->drawHalf = split->half;
        if (split->half == 1) {
            mpUsePlayer2View();
        }
    }
    updateMirror(split->half);  // the half calcAnim prepares models for
    // What calcAnim bakes into texture matrices (reloadBakedTexMtx): J3D's
    // view matrix, made the CameraContext's, as when the camera was updated
    // (30 fps mode: the view just swapped in); and the mirror matrix.
    MR::loadViewMtx();
    memcpy(split->bakedView, j3dSys.mViewMtx, sizeof(split->bakedView));
    if (MR::isExistMirrorCamera()) {
        memcpy(split->bakedMirror, &MR::getMirrorCamera()->mModelTexMtx, sizeof(split->bakedMirror));
    }
}

static inline bool isDrawingBothHalves(const MpSplit* split) {
    return split->everyFrame && split->p2CameraValid;
}

// Replaces GameScene::draw's call to GameScene::drawMirror (reflections): in
// 60 fps mode drawScene3D draws them, once per half.
static void drawSceneMirror(const GameScene* scene) {
    if (!isDrawingBothHalves(&mpState()->split)) {
        scene->drawMirror();
    }
}

kmCall(0x8033E818, drawSceneMirror);

// Replaces GameScene::draw's call to GameScene::draw3D. 60 fps mode: player
// 1's half (the models' view matrices are player 1's, from calcAnim), then
// player 2's half, with every model's view recomputed for player 2's
// camera (CategoryList::entryDrawBuffer3D, as calcAnim does).
static void drawScene3D(const GameScene* scene) {
    MpSplit* split = &mpState()->split;
#ifdef MP_DEBUG
    u32 start = OSGetTick();
#endif

    split->drawing3D = true;
    if (!isDrawingBothHalves(split)) {
        scene->draw3D();
        split->drawing3D = false;
#ifdef MP_DEBUG
        mpState()->debug.drawTicks += OSGetTick() - start;
#endif
        return;
    }
    split->drawHalf = 0;
    MR::setDefaultViewportAndScissor();
    scene->drawMirror();
    scene->draw3D();
    mpUsePlayer2View();
    updateMirror(1);
    split->drawHalf = 1;
    // Player 2's half copies the screen into the textures player 1's half
    // copied and read (screen capture, water filter, Mario's screen box,
    // dark-matter tiles) and reads them again. GXCopyTex does not update
    // the GPU's texture cache, which may still hold player 1's lines: the
    // game clears it once a frame (MainLoopFramework::preGX), so clear it
    // again for the second picture. (Dolphin has no such cache.)
    GXInvalidateTexAll();
    MR::setDefaultViewportAndScissor();
    scene->drawMirror();
    MR::loadViewMtx();
    CategoryList::entryDrawBuffer3D();
    scene->draw3D();
    mpUsePlayer1View();
    MR::loadViewMtx();
    split->drawing3D = false;
    split->drawHalf = -1;
    MR::setDefaultViewportAndScissor();  // the HUD (draw2D) goes over both halves
#ifdef MP_DEBUG
    mpState()->debug.drawTicks += OSGetTick() - start;
#endif
}

kmCall(0x8033E820, drawScene3D);

// MR::setLensFlareDrawSyncToken and MR::setTalkDirectorDrawSyncToken (read
// the depth of the drawn picture back for lens flares and talk balloons):
// once a frame. In 60 fps mode draw3D runs twice: skip player 2's pass.
static asm void setLensFlareDrawSyncTokenOriginal() {
    nofralloc
    stwu r1, -16(r1)
    lis r12, 0x8036
    ori r12, r12, 0xA350  // MR::setLensFlareDrawSyncToken + 4
    mtctr r12
    bctr
}

static asm void setTalkDirectorDrawSyncTokenOriginal() {
    nofralloc
    stwu r1, -16(r1)
    lis r12, 0x8029
    ori r12, r12, 0xFBF4  // MR::setTalkDirectorDrawSyncToken + 4
    mtctr r12
    bctr
}

static bool isSecondPass() {
    const MpSplit* split = &mpState()->split;
    return split->everyFrame && split->drawHalf == 1;
}

static void setLensFlareDrawSyncToken() {
    if (!isSecondPass()) {
        setLensFlareDrawSyncTokenOriginal();
    }
}

static void setTalkDirectorDrawSyncToken() {
    if (!isSecondPass()) {
        setTalkDirectorDrawSyncTokenOriginal();
    }
}

kmBranch(0x8036A34C, setLensFlareDrawSyncToken);
kmBranch(0x8029FBF0, setTalkDirectorDrawSyncToken);

/* --- viewport, projection, scissor --------------------------------------- */

// Each GX function's first instruction (overwritten by the hooks below),
// then the rest of it.
static asm void GXSetViewportOriginal(register f32 left, register f32 top, register f32 width, register f32 height,
                                      register f32 nearZ, register f32 farZ) {
    nofralloc
    lwz r3, 0x2500(r2)
    lis r12, 0x804B
    ori r12, r12, 0xE438  // GXSetViewport + 4
    mtctr r12
    bctr
}

static asm void GXSetProjectionOriginal(register const f32 mtx[4][4], register GXProjectionType type) {
    nofralloc
    lwz r5, 0x2500(r2)
    lis r12, 0x804B
    ori r12, r12, 0xE0EC  // GXSetProjection + 4
    mtctr r12
    bctr
}

static asm void GXSetProjectionvOriginal(register const f32* projection) {
    nofralloc
    lfs f1, 0x25E8(r2)
    lis r12, 0x804B
    ori r12, r12, 0xE150  // GXSetProjectionv + 4
    mtctr r12
    bctr
}

asm void mpSetScissorUnclipped(register u32 left, register u32 top, register u32 width, register u32 height) {
    nofralloc
    lwz r8, 0x2500(r2)
    lis r12, 0x804B
    ori r12, r12, 0xE4B4  // GXSetScissor + 4
    mtctr r12
    bctr
}

// The game's whole-screen viewport, for the current projection.
static void setScreenViewport(const MpSplit* split) {
    const f32* viewport = split->viewport;
    f32 left = viewport[0];
    f32 width = viewport[2];

    if (split->active && !split->ortho && split->drawHalf >= 0) {
        width *= 0.5f;
        if (split->drawHalf) {
            left += width;
        }
    }
    GXSetViewportOriginal(left, viewport[1], width, viewport[3], viewport[4], viewport[5]);
}

// Replaces GXSetViewport.
static void splitViewport(f32 left, f32 top, f32 width, f32 height, f32 nearZ, f32 farZ) {
    MpSplit* split = &mpState()->split;

    split->screenViewport = left == 0.0f && top == 0.0f && split->fbWidth != 0 && width == split->fbWidth;
    if (!split->screenViewport) {
        GXSetViewportOriginal(left, top, width, height, nearZ, farZ);
        return;
    }
    split->viewport[0] = left;
    split->viewport[1] = top;
    split->viewport[2] = width;
    split->viewport[3] = height;
    split->viewport[4] = nearZ;
    split->viewport[5] = farZ;
    setScreenViewport(split);
}

kmBranch(0x804BE434, splitViewport);

static void setProjectionType(bool ortho) {
    MpSplit* split = &mpState()->split;

    if (split->ortho != ortho) {
        split->ortho = ortho;
        if (split->active && split->screenViewport) {
            setScreenViewport(split);
        }
    }
}

// Replaces GXSetProjection and GXSetProjectionv.
static void splitProjection(const f32 mtx[4][4], GXProjectionType type) {
    GXSetProjectionOriginal(mtx, type);
    setProjectionType(type == GX_ORTHOGRAPHIC);
}

static void splitProjectionv(const f32* projection) {
    GXSetProjectionvOriginal(projection);
    setProjectionType(projection[0] != 0.0f);
}

kmBranch(0x804BE0E8, splitProjection);
kmBranch(0x804BE14C, splitProjectionv);

// Replaces GXSetScissor: keep the screen's scissors inside the half being
// drawn.
static void splitScissor(u32 left, u32 top, u32 width, u32 height) {
    MpSplit* split = &mpState()->split;

    if (split->active && split->screenViewport && split->drawHalf >= 0) {
        u32 half = split->fbWidth / 2;
        u32 lo = split->drawHalf ? half : 0;
        u32 hi = lo + half;
        u32 right = left + width;
        if (left < lo) {
            left = lo;
        }
        if (right > hi) {
            right = hi;
        }
        width = right > left ? right - left : 0;
    }
    mpSetScissorUnclipped(left, top, width, height);
}

kmBranch(0x804BE4B0, splitScissor);

// CameraContext::getAspect's first instruction (overwritten below), then the
// rest of it (16:9, or the screen's width over its height).
static asm f32 getAspectOriginal(register const CameraContext* context) {
    nofralloc
    stwu r1, -48(r1)
    lis r12, 0x8009
    ori r12, r12, 0x728C  // CameraContext::getAspect + 4
    mtctr r12
    bctr
}

// Replaces CameraContext::getAspect (the projection, culling, effects): each
// half is half as wide.
static f32 splitAspect(const CameraContext* context) {
    f32 aspect = getAspectOriginal(context);

    return mpState()->split.active ? aspect * 0.5f : aspect;
}

kmBranch(0x80097288, splitAspect);

// Replaces MR::loadTexProjectionMtx's GXLoadTexMtxImm call. The matrix maps
// what the camera sees to the screen capture (water refraction: OceanBowl,
// OceanRing, WaterRoad, WhirlPool) as if the picture filled the screen,
// u = (0.5 x + 0.5 w) / w; split, it maps to the half being drawn,
// u = (0.25 x + (0.25 + 0.5 half) w) / w. Row 2 is w.
static void splitTexProjection(const f32 mtx[3][4], u32 id, GXTexMtxType type) {
    const MpSplit* split = &mpState()->split;
    f32 m[3][4];

    if (!split->active || split->drawHalf < 0) {
        GXLoadTexMtxImm(mtx, id, type);
        return;
    }
    memcpy(m, mtx, sizeof(m));
    squeezeToHalf(m, split->drawHalf * 0.5f);
    GXLoadTexMtxImm(m, id, type);
}

kmCall(0x803CB7A0, splitTexProjection);

// Replaces ParticleDrawExecutor::drawIndirect's call to
// C_MTXLightPerspective, which makes the matrix that maps particles to the
// screen capture they refract (the "...Ind" effects: heat haze over fire and
// lava, shock waves): u = (0.5 x + 0.5 w) / w, as if the picture filled the
// screen. Split: to the half being drawn, as above. Row 2 is w.
static void splitParticleProjection(f32 m[3][4], f32 fovY, f32 aspect, f32 scaleS, f32 scaleT, f32 transS, f32 transT) {
    const MpSplit* split = &mpState()->split;

    C_MTXLightPerspective(m, fovY, aspect, scaleS, scaleT, transS, transT);
    if (split->active && split->drawHalf >= 0) {
        squeezeToHalf(m, split->drawHalf * 0.5f);
    }
#ifdef MP_DEBUG
    if (mpState()->debug.stageFrames % 60 == 0) {
        OSReport("[mp] indirect particles t=%u: drawn in half %d\n", mpState()->debug.stageFrames,
                 split->active ? split->drawHalf : -1);
    }
#endif
}

kmCall(0x800C9470, splitParticleProjection);

// Texture matrices that calcAnim bakes for one view of the scene.
//
// Model materials whose texture matrix mode is J3DTexMtxMode_ViewProjmap (9;
// or 3, its older form): texture coordinates from where the vertex is on
// screen. With the texture "IndDummy" (which the game swaps for the screen
// capture) this is refraction in models: the Star Festival's lake
// (PeachCastleGardenPlanetIndirect), other planets' "Indirect" waters,
// crystals, ice, Boos, Rosalina...; a few models map an ordinary texture to
// the screen this way (the Lumas' inside). ViewProjmapEffectMtxSetter makes
// the camera's projection each such matrix's effect matrix during calcAnim,
// and J3D bakes
//   texture matrix * (0.5 x + 0.5 w, -0.5 y + 0.5 w, w) * projection
//       * J3D's view matrix * the model's (the material's joint's) matrix
// into the display list of the shape's packet (J3DTexGenBlockPatched::calc,
// J3DMaterial::diff): the view calcAnim ran with (60 fps mode: player 1's),
// and as if the camera's picture filled the screen. Split, the half being
// drawn has its own view, and the picture fills the half: clip
// x' = 0.5 x + (half - 0.5) w, which in view space (x = p00 xv, w = -zv) is
// xv' = 0.5 xv - (half - 0.5) / p00 zv.
//
// Mirror reflections (MirrorReflectionMtxSetter; updateMirror): mode Projmap
// with the mirror camera's matrix as effect matrix, baked as
//   texture matrix * (...) * mirror matrix * the model's matrix:
// in 60 fps mode, player 1's half's mirror matrix, also for player 2's half.
//
// So, whatever the material's own texture matrix is, the matrix for the
// half is baked * (baked space * model)^-1 * (the half's space * model),
// space being the squeezed view, or the mirror matrix. False if there is
// none (a model scaled to nothing).
static bool bakedMatrixChange(f32 change[3][4], J3DShapePacket* packet, const f32 bakedSpace[3][4], const f32 space[3][4]) {
    J3DModel* model = packet->getModel();
    f32 baked[3][4];
    f32 now[3][4];

    if (model->checkFlag(J3DMdlFlag_SkinPosCpu)) {  // (the vertices are in world space: no model matrix)
        memcpy(baked, bakedSpace, sizeof(baked));
        memcpy(now, space, sizeof(now));
    } else {
        const f32(*world)[4] = model->getAnmMtx(packet->getShape()->getMaterial()->getJoint()->getJntNo());
        PSMTXConcat(bakedSpace, world, baked);
        PSMTXConcat(space, world, now);
    }
    if (PSMTXInverse(baked, baked) == 0) {
        return false;
    }
    PSMTXConcat(baked, now, change);
    return true;
}

// The change for a texture matrix in a packet's display list, if it is one
// of the two kinds.
static bool texMtxChange(f32 change[3][4], J3DShapePacket* packet, u32 index, const MpSplit* split) {
    J3DTexMtx* texMtx = packet->getShape()->getMaterial()->getTexGenBlock()->getTexMtx(index);
    u32 mode;

    if (texMtx == nullptr) {
        return false;
    }
    mode = texMtx->getTexMtxInfo().mInfo & 0x3F;
    if (mode == J3DTexMtxMode_ViewProjmap || mode == J3DTexMtxMode_ViewProjmapBasic) {
        f32 p00 = texMtx->getTexMtxInfo().mEffectMtx[0][0];
        f32 view[3][4];
        f32 shift;
        if (p00 == 0.0f) {
            return false;
        }
        // The half's camera (not J3D's view: a mirror camera's while
        // reflections are drawn), squeezed.
        shift = (split->drawHalf - 0.5f) / p00;
        memcpy(view, &MR::getCameraViewMtx(), sizeof(view));
        for (s32 i = 0; i < 4; i++) {
            view[0][i] = 0.5f * view[0][i] - shift * view[2][i];
        }
        return bakedMatrixChange(change, packet, split->bakedView, view);
    }
    if ((mode == J3DTexMtxMode_Projmap || mode == J3DTexMtxMode_ProjmapBasic) && split->everyFrame && split->drawHalf == 1 &&
        memcmp(texMtx->getTexMtxInfo().mEffectMtx, split->bakedMirror, sizeof(split->bakedMirror)) == 0 &&
        MR::isExistMirrorCamera()) {
        return bakedMatrixChange(change, packet, split->bakedMirror, MR::getMirrorCamera()->mModelTexMtx.mMtx);
    }
    return false;
}

// A shape is about to be drawn; its packet's display list (the material's
// changing settings, texture matrices among them) has just been called.
// Load the texture matrices in it that are baked for one view again,
// changed for the half being drawn (both halves of a 60 fps frame are drawn
// from the same display lists, so the list itself has to stay). The list:
// BP commands (0x61, 4 bytes), indexed XF loads (0x20 to 0x38, 4 bytes), CP
// commands (0x08, 5 bytes), XF commands (0x10, count - 1, address, count
// words); texture matrix i is XF address 0x78 + 12 i (2 or 3 rows), or, as
// a post-transform matrix, 0x500 + 12 i.
static void reloadBakedTexMtx(J3DShapePacket* packet, const MpSplit* split) {
    J3DDisplayListObj* list = packet->getDisplayListObj();
    const u8* p;
    const u8* end;

    if (list == nullptr || packet->getShape() == nullptr) {
        return;
    }
    p = list->getDisplayList(0);
    end = p + list->getDisplayListSize();
    while (p + 5 <= end) {
        u32 command = p[0];
        if (command == 0x61 || (command & 0xE7) == 0x20) {
            p += 5;
        } else if (command == 0x08) {
            p += 6;
        } else if (command == 0x10) {
            u32 count = ((p[1] << 8) | p[2]) + 1;
            u32 address = (p[3] << 8) | p[4];
            u32 offset = address >= 0x500 ? address - 0x500 : address - 0x78;
            const u8* words = p + 5;
            f32 change[3][4];
            p = words + count * 4;
            if (offset < 8 * 12 && offset % 12 == 0 && (count == 12 || (count == 8 && address < 0x500)) && p <= end &&
                texMtxChange(change, packet, offset / 12, split)) {
                u32 index = offset / 12;
                f32 baked[3][4];
                f32 m[3][4];
                baked[2][0] = baked[2][1] = baked[2][2] = baked[2][3] = 0.0f;  // (a matrix of 2 rows)
                memcpy(baked, words, count * 4);  // (the list's words are not aligned)
                PSMTXConcat(baked, change, m);
                GXLoadTexMtxImm(m, address >= 0x500 ? GX_PTTEXMTX0 + index * 3 : GX_TEXMTX0 + index * 3,
                                count == 8 ? GX_MTX2x4 : GX_MTX3x4);
            }
        } else if (command == 0) {
            p++;
        } else {
            return;
        }
    }
}

// Replaces J3DShapePacket::drawFast's (every model drawn from the game's
// draw buffers) and J3DModelX::shapePacketDrawFast's (the players' models)
// call to J3DShapePacket::prepareDraw. Only packets whose display list
// holds texture matrices (diff flag 0xF00: their number) are looked at.
// Every shape drawn, twice a frame at 60 fps: the others go straight on to
// prepareDraw (which changes none of what is tested here) with no stack
// frame (prepareAndReload is defined after it so that it is called, not
// inlined).
static void prepareAndReload(J3DShapePacket* packet);

static void prepareShapeDraw(J3DShapePacket* packet) {
    const MpSplit* split = &mpState()->split;

    if (split->active && split->drawHalf >= 0 && (packet->mDiffFlag & 0xF00) != 0) {
        prepareAndReload(packet);
        return;
    }
    packet->prepareDraw();
}

static void prepareAndReload(J3DShapePacket* packet) {
    packet->prepareDraw();
    reloadBakedTexMtx(packet, &mpState()->split);
}

kmCall(0x804234BC, prepareShapeDraw);  // J3DShapePacket::drawFast
kmCall(0x802A7E44, prepareShapeDraw);  // J3DModelX::shapePacketDrawFast

// The image effect state ImageEffectDirector::movement applies this frame:
// while split, bloom (glow.cpp draws it per half) or none. The director
// keeps its own state (the effect of the area player 1 is in, or one turned
// on by hand: the sea turns bloom on when player 1's camera goes under
// water), which comes back when the screen is whole again.
static ImageEffectState* imageEffectState(ImageEffectDirector* director) {
    if (mpState()->split.active && !mpGlowAllowed(director, director->mState)) {
        return director->mStateNull;
    }
    return director->mState;
}

// Replaces ImageEffectDirector::movement's load of mState for its update
// (lwz r3, 0x2C(r30)); movement keeps the director in r30.
static asm ImageEffectState* imageEffectStateInMovement() {
    nofralloc
    mr r3, r30
    b imageEffectState
}

kmCall(0x803634E4, imageEffectStateInMovement);
