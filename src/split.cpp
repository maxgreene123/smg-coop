/* Side-by-side split screen.
 *
 * The left half shows player 1 through the game's own camera, the right
 * half player 2 through a chase camera computed here. Two modes (setting):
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
 * during play (boss arenas such as Bowser's, fixed cameras) stay split:
 * player 1's half shows the event camera, player 2 keeps their own half.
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
#include "Game/AreaObj/CubeCamera.hpp"
#include "Game/Camera/CameraCalc.hpp"
#include "Game/Camera/CameraContext.hpp"
#include "Game/Camera/CameraDirector.hpp"
#include "Game/Camera/CameraParamChunk.hpp"
#include "Game/Camera/CameraParamChunkHolder.hpp"
#include "Game/Camera/CameraParamChunkID.hpp"
#include "Game/Camera/CameraRegisterHolder.hpp"
#include "Game/Util/AreaObjUtil.hpp"
#include "Game/Scene/GameSceneFunction.hpp"
#include "Game/LiveActor/MirrorCamera.hpp"
#include "Game/Player/MarioHolder.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Player/Mario.hpp"
#include "Game/Player/MarioState.hpp"
#include "Game/Player/MarioSwim.hpp"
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
#include "Game/Util/GamePadUtil.hpp"
#include "Game/Util/MapUtil.hpp"
#include "Game/Util/MathUtil.hpp"
#include "Game/Util/PlayerUtil.hpp"
#include "Game/Util/ScreenUtil.hpp"
#include "Game/Util/SceneUtil.hpp"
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
#include <cstdio>
#include <cstring>

extern "C" void C_MTXLookAt(f32 m[3][4], const f32* eye, const f32* up, const f32* target);

// Player 2's chase camera (game units: Mario is about 160 tall).
// Player 2's camera stays about as far behind and as high above player 2
// as player 1's camera is from player 1 (the game's camera follows per-area
// settings: further out on big planets and in space, closer in tight
// spots), within:
#define P2_CAMERA_BACK_MIN 600.0f
#define P2_CAMERA_BACK_MAX 3000.0f
#define P2_CAMERA_HEIGHT_MIN (-200.0f)
#define P2_CAMERA_HEIGHT_MAX 1500.0f
// ... taken only while player 1 stands still beside player 2 (the game's
// camera at rest, showing the place both are in): the game's camera also
// swings in and out as player 1 runs (900 to 1600 behind on plain ground,
// more round a small planet), and followed all the time that swing showed
// in player 2's picture with player 2 standing still ("both cameras move
// and only one should": from play on a Wii). While player 1 moves, or is
// somewhere else, player 2's camera keeps the distance it has. Nothing
// else of player 1's camera moves player 2's.
#define P2_STEADY_SPEED 2.0f         // player 1 moves less than this a frame...
#define P2_STEADY_FRAMES 90          // ... for this long: their camera has come to rest
#define P2_STEADY_NEAR 1500.0f       // ... and stands this near player 2
#define P2_CAMERA_ZOOM_FOLLOW 0.02f  // easing to it then
#define P2_CAMERA_ZOOM_PLANE 0.05f   // ... and into a 2D section's framing
#define P2_LOOK_HEIGHT 120.0f
#define P2_EYE_FOLLOW 0.12f       // fraction of the way to its goal per frame
#define P2_TARGET_FOLLOW_H 0.35f  // the look-at point follows player 2 sideways...
#define P2_TARGET_FOLLOW_V 0.15f  // ... and, more calmly, up and down (jumps)
#define P2_UP_FOLLOW 0.15f        // "up" turns towards a new gravity
#define P2_CUT_DISTANCE 1500.0f   // player 2 moved this far at once (teleport, respawn): cut
#define P2_SETTLE_FRAMES 30       // ... and for this long after, a new gravity is the place's, not a flip
#define P2_WALL_GAP 40.0f         // the camera stops this far in front of a wall
#define P2_WALL_RETURN 0.08f      // pulled in by a wall: back out this fraction per frame
#define P2_PULL_MIN 0.05f
#define P2_NEAR 100.0f           // the game's near plane distance (CameraContext)
#define P2_NEAR_CLEAR 75.0f      // nothing nearer than this beside, above or below the near plane's centre
#define P2_BLOCKED_DISTANCE 250.0f // walls hold the camera nearer than this (a close-up of player 2's head)...
#define P2_BLOCKED_FRAMES 30       // ... for this long: it turns round player 2 until they let go,
#define P2_BLOCKED_TURNS 144       // ... a full circle at most (frames of 2.5 degrees)
#define P2_TURN_COS 0.9990482f    // cos/sin of 2.5 degrees per frame
#define P2_TURN_SIN 0.0436194f
#define P2_LINE_MAX 1200.0f       // pulled along behind player 2: the longest line (the farthest the game's cameras get there)
#define P2_PLANE_TURN 0.1f        // a 2D section: the camera turns head-on this fraction per frame
#define P2_PLANE_SAME 500.0f      // ... the players are in the same plane: this near along its normal
#define P2_PLANE_BACK_MIN 1800.0f // ... and stays at least this far back

static f32 dot(const f32* a, const f32* b) {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

static void cross(f32* out, const f32* a, const f32* b) {
    f32 x = a[1] * b[2] - a[2] * b[1];
    f32 y = a[2] * b[0] - a[0] * b[2];
    f32 z = a[0] * b[1] - a[1] * b[0];
    out[0] = x;
    out[1] = y;
    out[2] = z;
}

static void copy(f32* dst, const f32* src) {
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
}

// out = a - b.
static void sub(f32* out, const f32* a, const f32* b) {
    out[0] = a[0] - b[0];
    out[1] = a[1] - b[1];
    out[2] = a[2] - b[2];
}

// v takes away s times w.
static void subScaled(f32* v, f32 s, const f32* w) {
    v[0] -= s * w[0];
    v[1] -= s * w[1];
    v[2] -= s * w[2];
}

// v moves the given fraction of the way to goal.
static void ease(f32* v, const f32* goal, f32 fraction) {
    v[0] += (goal[0] - v[0]) * fraction;
    v[1] += (goal[1] - v[1]) * fraction;
    v[2] += (goal[2] - v[2]) * fraction;
}

static f32 rsqrt(f32 x) {
    f32 y = __frsqrte(x);
    y = y * (1.5f - 0.5f * x * y * y);
    return y * (1.5f - 0.5f * x * y * y);
}

static f32 length(f32 len2) {
    return len2 > 0.0f ? len2 * rsqrt(len2) : 0.0f;
}

// Normalise v; false (v unchanged) if it is too short.
static bool normalize(f32* v) {
    f32 len2 = dot(v, v);
    f32 inv;
    if (len2 < 1e-6f) {
        return false;
    }
    inv = rsqrt(len2);
    v[0] *= inv;
    v[1] *= inv;
    v[2] *= inv;
    return true;
}

static CameraContext* cameraContext() {
    if (!MR::isExistSceneObj(SceneObj_CameraContext)) {
        return nullptr;
    }
    // (MR::getSceneObj< CameraContext >, without a copy of the template.)
    return static_cast< CameraContext* >(MR::getSceneObjHolder()->getObj(SceneObj_CameraContext));
}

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
    context = cameraContext();
    if (context == nullptr) {
        return;
    }
    memcpy(split->p1View, &context->mView, sizeof(split->p1View));
    setView(context, split->p2View);
    split->p2ViewSet = true;
    // ... and player 2's field of view (cannon.cpp: a cannon's aim).
    setFovy(context, mpState()->cannonFovy, 0);
    setShake(context, 1);
}

void mpUsePlayer1View() {
    MpSplit* split = &mpState()->split;
    CameraContext* context;

    if (!split->p2ViewSet) {
        return;
    }
    context = cameraContext();
    if (context != nullptr) {
        setView(context, split->p1View);
        setFovy(context, mpState()->cannonFovy, 1);
        setShake(context, 0);
    }
    split->p2ViewSet = false;
}

/* --- player 2's camera --------------------------------------------------- */

// "Up" for the camera: away from player 2's gravity. The gravity field's
// direction (the air gravity): Mario's getGravityVec follows the slope of
// the floor, which would tilt and shake the camera.
static void gravityUp(f32* up, const MpSplit* split, const MarioActor* player2) {
    const TVec3f& gravity = player2->getAirGravityVec();

    up[0] = -gravity.x;
    up[1] = -gravity.y;
    up[2] = -gravity.z;
    if (!normalize(up)) {
        if (split->p2CameraValid) {
            copy(up, split->p2Up);
        } else {
            up[0] = 0.0f;
            up[1] = 1.0f;
            up[2] = 0.0f;
        }
    }
}

// Keep the forward direction perpendicular to "up" (as gravity changes,
// walking around a planet), so the camera stays level.
static void levelForward(f32* forward, const f32* up) {
    f32 d = dot(forward, up);

    subScaled(forward, d, up);
    if (!normalize(forward)) {
        f32 any[3] = { 1.0f, 0.0f, 0.0f };
        cross(forward, up, any);
        if (!normalize(forward)) {
            f32 other[3] = { 0.0f, 0.0f, 1.0f };
            cross(forward, up, other);
            normalize(forward);
        }
    }
}

// Walls and floors between the look-at point and the camera: the camera
// moves in front of them at once (easing would show the inside of the
// wall) and eases back out once they are gone.
static void pullInFrontOfWalls(MpSplit* split, bool cut) {
    TVec3f from(split->p2Target[0], split->p2Target[1], split->p2Target[2]);
    TVec3f toEye(split->p2Eye[0] - from.x, split->p2Eye[1] - from.y, split->p2Eye[2] - from.z);
    TVec3f hit;
    f32 clear = 1.0f;
    f32 len = length(toEye.squared());

    if (len > 1.0f && MR::getFirstPolyOnLineToMap(&hit, nullptr, from, toEye)) {
        clear = (length(from.squared(hit)) - P2_WALL_GAP) / len;
    }
    if (clear < P2_PULL_MIN) {
        clear = P2_PULL_MIN;
    }
    // Held close by a wall behind player 2 (Baron Brrr's arena: the whole
    // fight was a close-up of player 2's head): count the frames.
    if (clear * len < P2_BLOCKED_DISTANCE && len > P2_BLOCKED_DISTANCE) {
        if (split->p2Blocked < 255) {
            split->p2Blocked++;
        }
    } else {
        split->p2Blocked = 0;
    }
    if (cut || clear < split->p2Pull) {
        split->p2Pull = clear;
    } else {
        split->p2Pull += (clear - split->p2Pull) * P2_WALL_RETURN;
    }
}

// Walls, floors and ceilings beside the camera. The line above keeps the
// camera's point out of them, but the picture starts at the near plane
// (P2_NEAR in front, about P2_NEAR_CLEAR to each side and up and down): a
// camera sliding along a wall, or low over a floor, had the plane's edge
// inside it, and the picture showed through the wall. From the near
// plane's centre a short line to each side, up and down: the camera moves
// away from what it finds, by how far that is inside the clearance. (The
// game's own camera has places and paths set by hand per stage for this.)
static void keepNearPlaneClear(f32* eye, const f32* target, const f32* up) {
    f32 forward[3];
    f32 right[3];
    f32 above[3];
    s32 i;

    sub(forward, target, eye);
    if (!normalize(forward)) {
        return;
    }
    cross(right, up, forward);
    if (!normalize(right)) {
        return;
    }
    cross(above, forward, right);
    for (i = 0; i < 4; i++) {
        const f32* axis = i < 2 ? right : above;
        f32 sign = (i & 1) ? -1.0f : 1.0f;
        TVec3f from(eye[0] + forward[0] * P2_NEAR, eye[1] + forward[1] * P2_NEAR, eye[2] + forward[2] * P2_NEAR);
        TVec3f line(axis[0] * sign * P2_NEAR_CLEAR, axis[1] * sign * P2_NEAR_CLEAR, axis[2] * sign * P2_NEAR_CLEAR);
        TVec3f hit;

        if (MR::getFirstPolyOnLineToMap(&hit, nullptr, from, line)) {
            f32 inside = (P2_NEAR_CLEAR - length(from.squared(hit))) * sign;
            subScaled(eye, inside, axis);
        }
    }
}

#ifdef MP_DEBUG_CAMERA_WALL
// debug_camera.cpp: the same for a camera the test makes up.
void mpDebugNearPlaneClear(f32* eye, const f32* target, const f32* up) {
    keepNearPlaneClear(eye, target, up);
}
#endif

static inline f32 clamp(f32 x, f32 lo, f32 hi) {
    return x < lo ? lo : (x > hi ? hi : x);
}

// The way player 1's camera looks (its -Z axis): the CameraContext holds
// player 1's view here.
static void player1Forward(f32* forward, const CameraContext* context) {
    forward[0] = -context->mViewInv.mMtx[0][2];
    forward[1] = -context->mViewInv.mMtx[1][2];
    forward[2] = -context->mViewInv.mMtx[2][2];
}

// A camera area (CubeCamera) at that spot, of one of three kinds:
//   1  its camera looks one fixed way (CAM_TYPE_XZ_PARA, CameraParallel:
//      the most common camera of the areas; CAM_TYPE_2D_SLIDE,
//      CameraSlide: 2D sections), or circles a tower
//      (CAM_TYPE_TOWER, CAM_TYPE_TOWER_POS, CAM_TYPE_CHARMED_VECREG_TOWER:
//      from outside, on the line from the tower's axis through the player,
//      or up to the area's angle off that line; CAM_TYPE_INWARD_TOWER: from
//      the axis outward), or faces a boss (CAM_TYPE_CHARMED_VECREG), or
//      hangs over a roller or a round planet
//      (CAM_TYPE_TRUNDLE, CAM_TYPE_CHARMED_FIX): that way, from the camera
//      to the player, goes in out (one that looks steeply down: the way its
//      picture's top points, headingOf);
//   2  its camera stands at a fixed point and turns to the player
//      (CAM_TYPE_EYEPOS_FIX, CameraFixedPoint: rooms of the Comet
//      Observatory, corners of many stages; CAM_TYPE_POINT_FIX, CameraFix,
//      whose camera looks at a fixed point too): that point goes in out;
//   3  its camera stays where it is (CAM_TYPE_EYEPOS_FIX_THERE,
//      CameraFixedThere) and turns to the player.
// 0: no such area, or a tower's whose angle lets the camera be where it is.
// category: which areas count (cameraCategory: by the player's state); up:
// the player's; forward: the way the camera looks now (none: a tower's line
// alone counts); areaUp: takes the area's own "up" (a fixed way only: the
// game's camera there does not turn with the player's gravity; else it is
// left alone). CameraManGame::setCubeChunk finds the
// area's camera so: chunk "c:%04x" of its ID in its zone.
#define AREA_NONE 0
#define AREA_HEADING 1
#define AREA_POINT 2
#define AREA_THERE 3

// The areas the game's camera would take for that player
// (CameraManGame::checkStateShift, CameraTargetPlayer::isWaterMode,
// isOnWaterSurface): swimming, those for swimming or for the water's
// surface; else those for walking. (Its other two, a Gravity Capture and a
// flight, have no camera areas of this mod's kinds.)
static s32 cameraCategory(const Mario* mario) {
    if (!mario->isStatusActive(MarioStatus_Swim)) {
        return 1 << CubeCameraArea::ECategory_Normal;
    }
    if (mario->mSwim->isOnWaterSurface()) {
        return 1 << CubeCameraArea::ECategory_WaterSurface;
    }
    return 1 << CubeCameraArea::ECategory_Swim;
}

// The heading, for a level camera, of a camera of the game's that looks
// along look (a unit vector) with camUp at its picture's top: the way it
// looks, or, where that is within 30 degrees of straight down (or up), the
// way across the ground its picture's top points: "ahead" on the stick.
static s32 headingOf(f32* out, const f32* look, const f32* camUp, const f32* up) {
    f32 d = dot(look, up);

    if (d * d > 0.75f) {
        copy(out, camUp);
        if (d > 0.0f) {
            out[0] = -out[0];
            out[1] = -out[1];
            out[2] = -out[2];
        }
        d = dot(out, up);
        subScaled(out, d, up);
    } else {
        copy(out, look);
    }
    return dot(out, out) > 0.04f ? AREA_HEADING : AREA_NONE;
}

static s32 cameraArea(f32* out, const TVec3f& position, s32 category, const f32* up, const f32* forward = nullptr,
                      f32* areaUp = nullptr) {
    s32 saved = CubeCameraArea::sCubeCategory;
    CubeCameraArea* area;
    CameraParamChunk* chunk;
    const CameraGeneralParam* param;
    const f32(*zone)[4];
    s32 type;
    // A CameraParamChunkID as getChunk reads it (its zone and name only).
    struct {
        void* vtable;
        s8 zone;
        const char* name;
    } id;
    char name[8];

    CubeCameraArea::sCubeCategory = category;
    area = static_cast< CubeCameraArea* >(MR::getAreaObj("CubeCamera", position));
    CubeCameraArea::sCubeCategory = saved;
    if (area == nullptr) {
        return AREA_NONE;
    }
    sprintf(name, "c:%04x", static_cast< u16 >(area->mObjArg0));
    id.zone = area->mZoneID;
    id.name = name;
    chunk = MR::getCameraDirector()->mChunkHolder->getChunk(reinterpret_cast< const CameraParamChunkID& >(id));
    if (chunk == nullptr) {
        return AREA_NONE;
    }
    param = chunk->mGeneralParam;
    zone = MR::getZonePlacementMtx(area->mZoneID)->mMtx;
    type = chunk->mCameraTypeIndex;
    if (areaUp != nullptr && (type == 0 || type == 34)) {
        // CameraParallel::calcIdealPose, CameraSlide::calc.
        TVec3f y(0.0f, 1.0f, 0.0f);

        PSMTXMultVecSR(zone, type == 0 ? &y : &param->mUp, reinterpret_cast< Vec* >(areaUp));
    }
    // (The types are indices into CameraHolder's table.)
    if (type == 8) {
        return AREA_THERE;  // CAM_TYPE_EYEPOS_FIX_THERE
    }
    if (type == 5 || type == 4) {
        // CAM_TYPE_EYEPOS_FIX. CameraFixedPoint::calc: the point, placed by
        // its zone. CAM_TYPE_POINT_FIX: CamTranslatorFix::setParam and
        // CameraFix::calc: the camera is polarToCross(dist, axis x, axis y)
        // from the point it looks at.
        TVec3f offset(0.0f, 0.0f, 0.0f);
        f32 turned[3];

        if (type == 4) {
            MR::polarToCross(offset, &offset, param->mDist, param->mAxis.x, param->mAxis.y);
        }
        PSMTXMultVec(zone, &param->mWPoint, reinterpret_cast< Vec* >(out));
        PSMTXMultVecSR(zone, &offset, reinterpret_cast< Vec* >(turned));
        out[0] += turned[0];
        out[1] += turned[1];
        out[2] += turned[2];
        return AREA_POINT;
    }
    if (type == 1 || type == 10 || type == 7 || type == 31 || type == 27) {
        // CAM_TYPE_TOWER, CAM_TYPE_TOWER_POS. CameraTower::calcIdealPos (and
        // CameraTowerPos::calcIdealPose): the camera is out from the axis
        // (through the point, placed by its zone; none: up) past the player,
        // so it looks from the player to the axis.
        // CAM_TYPE_CHARMED_VECREG_TOWER (CameraCharmedVecRegTower::calc: the
        // arenas of Major Burrows and Bugaboom): the same, turned towards
        // the boss (the camera register the area's string names) by up to
        // angle B.
        // CAM_TYPE_INWARD_TOWER (CameraInwardTower::calcIdealPose: Honeyhive's
        // hollow, Freezeflame's corridor round the peak): the other way, from
        // the axis' side to the player and outward.
        // CAM_TYPE_CHARMED_VECREG (CameraCharmedVecReg::calc: Bouldergeist's
        // arena, Bowser's first): the "tower" is the boss, its axis the
        // player's up. Only an axis within 45
        // degrees of the player's "up": round a tower lying on its side
        // (Dreadnought's first planet) that way is down, and this camera
        // needs a level heading.
        TVec3f axis(param->mAxis);
        const TVec3f* boss = MR::getCameraDirector()->mRegisterHolder->getVec(param->mString.getCharPtr());
        f32 a[3];
        f32 d;

        if (MR::isNearZero(axis)) {
            axis.set(0.0f, 1.0f, 0.0f);
        }
        PSMTXMultVecSR(zone, &axis, reinterpret_cast< Vec* >(a));
        PSMTXMultVec(zone, &param->mWPoint, reinterpret_cast< Vec* >(out));
        if (type == 27) {
            copy(a, up);
            copy(out, &boss->x);
        }
        if (!normalize(a)) {
            return AREA_NONE;
        }
        d = dot(a, up);
        if (d * d < 0.5f) {
            return AREA_NONE;
        }
        sub(out, out, &position.x);
        d = dot(out, a);
        subScaled(out, d, a);
        // (On the axis itself the way is none: the camera stays free.)
        if (!(dot(out, out) > 1.0f)) {
            return AREA_NONE;
        }
        if (type == 7) {
            out[0] = -out[0];
            out[1] = -out[1];
            out[2] = -out[2];
        }
        if (type == 31 || forward != nullptr) {
            // The game's camera may be off that line by up to
            // pi * (1 - angle A) / 2 round the axis (CamTranslatorTower::
            // setParam, CameraTower::arrangeHorizontalPose: it stays where
            // it is inside that angle, the D-pad turns it there, and past
            // it the camera is held at the angle's edge). Angle A is 1 in a
            // third of the towers (no room: the line itself), 0 in others
            // (a quarter turn to each side). Inside the angle (and a degree
            // past it: eased, the camera only comes near the edge) this
            // camera is free too; past it, it goes to the edge on its side.
            // (The inward tower's camera leads player 1 by up to angle A,
            // the one that faces a boss may be off the line by up to axis y.)
            f32 f[3];
            f32 room = type == 7    ? param->mAngleA
                       : type == 31 ? param->mAngleB
                       : type == 27 ? param->mAxis.y
                                    : HALF_PI - param->mAngleA * HALF_PI;
            f32 sinB = MR::sin(room);
            f32 cosB = MR::cos(room);

            normalize(out);
            if (type == 31) {
                sub(f, &boss->x, &position.x);
                subScaled(f, -param->mDist, out);  // from the camera's place on the line
            } else {
                copy(f, forward);
                cosB -= 0.02f * sinB;
            }
            subScaled(f, dot(f, a), a);
            if (sinB > 0.01f && normalize(f)) {
                d = dot(f, out);
                if (d >= cosB) {
                    if (type != 31) {
                        return AREA_NONE;
                    }
                    copy(out, f);
                    return AREA_HEADING;
                }
                cosB = MR::cos(room);
                subScaled(f, d, out);
                if (normalize(f)) {
                    out[0] = out[0] * cosB + f[0] * sinB;
                    out[1] = out[1] * cosB + f[1] * sinB;
                    out[2] = out[2] * cosB + f[2] * sinB;
                }
            }
        }
        return AREA_HEADING;
    }
    if (type == 0) {
        // CAM_TYPE_XZ_PARA. CamTranslatorParallel::setParam and
        // CameraParallel::calcIdealPose: the camera is at
        // polarToCross(angleB, angleA - 90 degrees) from the player, turned
        // by its zone's placement.
        TVec3f look;

        MR::polarToCross(reinterpret_cast< const TVec3f& >(gZeroVec), &look, -1.0f, param->mAngleB, param->mAngleA - HALF_PI);
        PSMTXMultVecSR(zone, &look, reinterpret_cast< Vec* >(out));
        return AREA_HEADING;
    }
    if (type == 21) {
        // CAM_TYPE_TRUNDLE. CameraTrundle::calc: over a roller (its axis
        // through the point, both placed by the zone), looking down at the
        // player by angle A from the way round it (a right angle in most:
        // straight down), the axis across the picture; near its ends the
        // camera turns by up to angle B (up x: how far along the axis).
        f32 a[3];
        f32 r[3];
        f32 look[3];
        f32 camUp[3];
        f32 along;
        f32 sinA = MR::sin(param->mAngleA);
        f32 cosA = MR::cos(param->mAngleA);
        f32 turn = 0.0f;

        PSMTXMultVecSR(zone, &param->mAxis, reinterpret_cast< Vec* >(a));
        PSMTXMultVec(zone, &param->mWPoint, reinterpret_cast< Vec* >(r));
        sub(r, &position.x, r);
        if (!normalize(a)) {
            return AREA_NONE;
        }
        along = dot(r, a);
        subScaled(r, along, a);
        if (!normalize(r)) {
            return AREA_NONE;
        }
        cross(out, r, a);  // the way round
        look[0] = out[0] * cosA - r[0] * sinA;
        look[1] = out[1] * cosA - r[1] * sinA;
        look[2] = out[2] * cosA - r[2] * sinA;
        cross(camUp, a, look);
        if (param->mUp.x != 0.0f) {
            turn = param->mAngleB * clamp(along / param->mUp.x, -1.0f, 1.0f);
        }
        cross(out, camUp, look);
        look[0] = look[0] * MR::cos(turn) + out[0] * MR::sin(turn);
        look[1] = look[1] * MR::cos(turn) + out[1] * MR::sin(turn);
        look[2] = look[2] * MR::cos(turn) + out[2] * MR::sin(turn);
        return headingOf(out, look, camUp, up);
    }
    if (type == 19) {
        // CAM_TYPE_CHARMED_FIX. CameraCharmedFix::calc: on the line from the
        // base point (the axis parameter: a planet's middle, or a point
        // beside a disc) through the player, ahead of the player and looking
        // back (the point's z above 0: down at a planet), or behind and
        // looking on; the up parameter to the picture's top.
        TVec3f top(param->mUp);
        f32 look[3];
        f32 camUp[3];
        f32 d;

        if (MR::isNearZero(top)) {
            top.set(0.0f, 1.0f, 0.0f);
        }
        PSMTXMultVecSR(zone, &top, reinterpret_cast< Vec* >(camUp));
        PSMTXMultVec(zone, &param->mAxis, reinterpret_cast< Vec* >(look));
        if (param->mWPoint.z < 0.0f) {
            sub(look, &position.x, look);
        } else {
            sub(look, look, &position.x);
        }
        if (!normalize(look) || !normalize(camUp)) {
            return AREA_NONE;
        }
        d = dot(camUp, look);
        subScaled(camUp, d, look);
        if (!normalize(camUp)) {
            return AREA_NONE;
        }
        return headingOf(out, look, camUp, up);
    }
    if (type == 34) {
        // CAM_TYPE_2D_SLIDE. CamTranslatorSlide::setParam and
        // CameraSlide::calc: the camera stands its distance along
        // axis x up (turned by its zone) from a point that slides along the
        // axis, and looks back along that. (An axis along "up": the game
        // turns "up" round first; no area of the game's is so, none here.)
        f32 way[3];

        cross(way, &param->mUp.x, &param->mAxis.x);  // up x axis: -(axis x up)
        PSMTXMultVecSR(zone, reinterpret_cast< const Vec* >(way), reinterpret_cast< Vec* >(out));
        return dot(out, out) > 1e-4f ? AREA_HEADING : AREA_NONE;
    }
    return AREA_NONE;
}

#ifdef MP_DEBUG
// debug_camera.cpp (MP_DEBUG_CAMERA_AREA): the same for any spot.
s32 mpDebugCameraArea(f32* out, const TVec3f& position, const MarioActor* player) {
    const TVec3f& gravity = player->getAirGravityVec();
    f32 up[3] = { -gravity.x, -gravity.y, -gravity.z };

    return cameraArea(out, position, cameraCategory(player->getMario()), up);
}
#endif

// The camera's direction turns round player 2 by 2.5 degrees (sine: left).
static void turnForward(MpSplit* split, const f32* up, f32 sine) {
    f32 side[3];

    cross(side, up, split->p2Forward);
    split->p2Forward[0] = split->p2Forward[0] * P2_TURN_COS + side[0] * sine;
    split->p2Forward[1] = split->p2Forward[1] * P2_TURN_COS + side[1] * sine;
    split->p2Forward[2] = split->p2Forward[2] * P2_TURN_COS + side[2] * sine;
    normalize(split->p2Forward);
}

// The camera's "up" is a camera area's from here on (eased there, but at
// once from the other way up: easing would pass through nothing).
static void takeUp(MpSplit* split, f32* up, const f32* areaUp) {
    copy(up, areaUp);
    if (dot(up, split->p2Up) < -0.5f) {
        copy(split->p2Up, up);
    }
}

// Player 1 has stood still for a while, free and on the ground, beside
// player 2: the game's camera is at rest and shows the framing of the place
// both are in (not a swing behind a running player, not a cutscene's or a
// ride's camera, not another place's). Floating still in water counts as
// standing: a swimmer never touches the ground, and in a pool player 2's
// camera kept the distance of a cut (3000) for good.
static bool player1Steady(MpSplit* split, const MarioActor* player2) {
    const MarioActor* player1 = MR::getMarioHolder()->getMarioActor();
    f32 dx = player1->mPosition.x - split->p1Last[0];
    f32 dy = player1->mPosition.y - split->p1Last[1];
    f32 dz = player1->mPosition.z - split->p1Last[2];

    split->p1Last[0] = player1->mPosition.x;
    split->p1Last[1] = player1->mPosition.y;
    split->p1Last[2] = player1->mPosition.z;
    if (dx * dx + dy * dy + dz * dz > P2_STEADY_SPEED * P2_STEADY_SPEED ||
        !(player1->getMovementStates()._1 || player1->getMario()->isStatusActive(MarioStatus_Swim)) || player1->_934 ||
        MR::isDemoActive() || player1->mPosition.squared(player2->mPosition) > P2_STEADY_NEAR * P2_STEADY_NEAR) {
        split->p1Still = 0;
    } else if (split->p1Still < P2_STEADY_FRAMES) {
        split->p1Still++;
    }
    return split->p1Still >= P2_STEADY_FRAMES;
}

// How far behind and how high above player 1 (the point the camera looks
// at) player 1's camera is: the CameraContext holds player 1's view here.
static void player1CameraOffset(f32* back, f32* height, const CameraContext* context) {
    const MarioActor* player1 = MR::getMarioHolder()->getMarioActor();
    const TVec3f& gravity = player1->getAirGravityVec();
    f32 up[3] = { -gravity.x, -gravity.y, -gravity.z };
    f32 offset[3];
    f32 h;

    if (!normalize(up)) {
        up[0] = 0.0f;
        up[1] = 1.0f;
        up[2] = 0.0f;
    }
    offset[0] = context->mViewInv.mMtx[0][3] - (player1->mPosition.x + up[0] * P2_LOOK_HEIGHT);
    offset[1] = context->mViewInv.mMtx[1][3] - (player1->mPosition.y + up[1] * P2_LOOK_HEIGHT);
    offset[2] = context->mViewInv.mMtx[2][3] - (player1->mPosition.z + up[2] * P2_LOOK_HEIGHT);
    h = dot(offset, up);
    subScaled(offset, h, up);
    *back = clamp(length(dot(offset, offset)), P2_CAMERA_BACK_MIN, P2_CAMERA_BACK_MAX);
    *height = clamp(h, P2_CAMERA_HEIGHT_MIN, P2_CAMERA_HEIGHT_MAX);
}

/* Player 2's first-person view. Wii Remote 2's D-pad up puts player 2 in
 * the game's own first-person state (MarioFpView: they stand still and
 * look; D-pad down or A leaves it, by the state's own rule, read from Wii
 * Remote 2 in player 2's update). The state's subjective camera is the
 * game's camera, player 1's: it is not started for player 2 (below). Player
 * 2's half looks from their head instead, turned by Nunchuk 2's stick as
 * CameraSubjective turns player 1's: a dead zone of 0.3, a turning speed
 * that eases (x0.9 a frame), up to 45 degrees up, 80 down and 80 to each
 * side of the way player 2 faced.
 */
#define FP_HEIGHT 120.0f  // CameraSubjective: the eye above the feet
#define FP_DEAD 0.3f

static f32 lookStick(f32 x) {
    if (x > FP_DEAD) {
        return (x - FP_DEAD) * (1.0f / (1.0f - FP_DEAD));
    }
    if (x < -FP_DEAD) {
        return (x + FP_DEAD) * (1.0f / (1.0f - FP_DEAD));
    }
    return 0.0f;
}

static void firstPersonView(MpSplit* split, const MarioActor* player2, const f32* up) {
    MpState* state = mpState();
    f32* angle = state->p2LookAngle;
    f32* speed = state->p2LookSpeed;
    f32 side[3], eye[3], target[3];
    f32 cosUp, sinUp, cosLeft, sinLeft;

    if (!state->p2FirstPerson) {
        // Looking the way player 2 faces (the chase camera comes back from
        // behind player 2 afterwards).
        state->p2FirstPerson = true;
        copy(split->p2Forward, &player2->getMario()->mFrontVec.x);
        levelForward(split->p2Forward, up);
        angle[0] = angle[1] = speed[0] = speed[1] = 0.0f;
    }
    // (The speeds stay within 1 degree a frame: eased by 0.9, pushed by at
    // most 0.1.)
    angle[0] = clamp(angle[0] + speed[0] * 3.0f, -80.0f, 45.0f);
    angle[1] = clamp(angle[1] + speed[1] * 3.0f, -80.0f, 80.0f);
    speed[0] = speed[0] * 0.9f + lookStick(MR::getSubPadStickY(1)) * 0.1f;
    speed[1] = speed[1] * 0.9f - lookStick(MR::getSubPadStickX(1)) * 0.1f;
    cross(side, up, split->p2Forward);  // player 2's left
    cosUp = MR::cosDegree(angle[0]) * 200.0f;
    sinUp = MR::sinDegree(angle[0]) * 200.0f;
    cosLeft = MR::cosDegree(angle[1]) * cosUp;
    sinLeft = MR::sinDegree(angle[1]) * cosUp;
    for (s32 i = 0; i < 3; i++) {
        eye[i] = (&player2->mPosition.x)[i] + up[i] * FP_HEIGHT;
        target[i] = eye[i] + split->p2Forward[i] * cosLeft + side[i] * sinLeft + up[i] * sinUp;
    }
    split->p2CameraValid = true;
    C_MTXLookAt(split->p2View, eye, up, target);
}

// MarioFpView's calls of MR::startSubjectiveCamera / endSubjectiveCamera
// (the state is in r31): the game's camera follows player 1's first-person
// view only.
static void startSubjectiveCamera(s32 frames, const MarioModule* view) {
    if (view->getActor() != mpState()->player2) {
        MR::startSubjectiveCamera(frames);
    }
}

static void endSubjectiveCamera(s32 frames, const MarioModule* view) {
    if (view->getActor() != mpState()->player2) {
        MR::endSubjectiveCamera(frames);
    }
}

static asm void startSubjectiveCameraFromState(register s32) {
    nofralloc
    mr r4, r31
    b startSubjectiveCamera
}

static asm void endSubjectiveCameraFromState(register s32) {
    nofralloc
    mr r4, r31
    b endSubjectiveCamera
}

kmCall(0x8031181C, startSubjectiveCameraFromState);  // MarioFpView::start's MR::startSubjectiveCamera
kmCall(0x80311904, endSubjectiveCameraFromState);    // MarioFpView::update's MR::endSubjectiveCamera (D-pad down, A)

// Replaces Mario::mainMove's call of MR::isPossibleToShiftToFirstPersonCamera
// (D-pad up: may the first-person view start?). The game asks its camera
// (player 1's): for player 2 that says no. Player 2's own camera can always
// do it outside cutscenes, 2D sections and a cannon's aim view.
static bool canShiftToFirstPerson() {
    const MpState* state = mpState();

    if (!state->p2Context) {
        return MR::isPossibleToShiftToFirstPersonCamera();
    }
    return state->split.active && !state->split.p2Plane && !state->cannonAiming && !MR::isDemoActive();
}

kmCall(0x802AD10C, canShiftToFirstPerson);
kmCall(0x80311978, endSubjectiveCameraFromState);    // MarioFpView::close's
kmCall(0x803119C8, endSubjectiveCameraFromState);    // MarioFpView::forceClose's

// Player 2 steers by their own front and not by the picture: on a manta ray
// (its remote rolled) or swimming (the stick turns the swimmer); or rolls
// along a course on a Star Ball. The game's cameras for these are pulled
// along behind the player (CameraRaceFollow, CameraWaterFollow,
// CameraFollow: the camera stays where it is and only keeps its distance),
// so player 2's is too. With its heading kept, as it is on foot, the first
// bend of Loopdeeloop had player 2 ride towards the camera.
static bool steersByFront(const MarioActor* player2) {
    const MpState* state = mpState();

    return player2->getMario()->isStatusActive(MarioStatus_Swim) || mpIsBindHost(player2, state->ray[1]) ||
           mpIsBindHost(player2, state->ball[1]);
}

// The camera pulled along by the look-at point's move from `was`, as the end
// of a line behind it. While player 2 comes towards the camera it swings
// round at the full rate (a line would only do so slowly, the slower the
// straighter they come).
static void pullBehind(MpSplit* split, const f32* up, const f32* was) {
    f32 move[3], left[3];
    f32 aside;
    f32 line = split->p2Back < P2_LINE_MAX ? split->p2Back : P2_LINE_MAX;

    sub(move, split->p2Target, was);
    cross(left, up, split->p2Forward);
    aside = dot(move, left);
    if (dot(move, split->p2Forward) < 0.0f) {
        f32 all = length(dot(move, move));

        aside = aside < 0.0f ? -all : all;
    }
    subScaled(split->p2Forward, -aside / line, left);
    levelForward(split->p2Forward, up);
}

static void updatePlayer2Camera(MpSplit* split, MarioActor* player2, const CameraContext* context) {
    const f32 position[3] = { player2->mPosition.x, player2->mPosition.y, player2->mPosition.z };
    f32 up[3], target[3], goal[3], eye[3];
    f32 delta[3];
    f32 d;
    u32 buttons = mpPadHold(1);
    bool cut = !split->p2CameraValid;
    // A 2D section (PlaneModeCube: the player moves in a plane, the stick
    // mapped from the camera's axes): the camera views the plane head-on,
    // as the game's does there.
    const Mario* mario = player2->getMario();
    bool plane = mario->mMovementStates._37;
    f32 normal[3] = { mario->_6A0.x, mario->_6A0.y, mario->_6A0.z };  // the plane's (either way round)
    bool sameView = false;  // ... and player 1's camera views that plane head-on too
    bool fixed = plane;
    bool atPoint = false;  // a camera area's fixed point: the camera stands there
    bool pulled;           // the camera is pulled along behind player 2 (steersByFront)
    f32 point[3];

    gravityUp(up, split, player2);
    // Player 2 from the look-at point (a cut, a camera area that keeps the
    // camera where it is).
    sub(delta, position, split->p2Target);
    // A camera area (cameraArea; not in the first-person view, which looks
    // where player 2 turns), as the game's camera does for player 1 there.
    // One whose camera looks a fixed way: the camera turns to its heading
    // (the way in normal: unused outside a 2D section; levelled, so that a
    // camera looking steeply down turns this one as fast). One whose camera
    // stands at a fixed point: the camera goes there and looks at player 2
    // (not from straight above or below: this camera needs a level heading).
    // In both, as in a 2D section, the D-pad and C do not turn it. (A tower
    // area that leaves the camera room counts only at the room's edge.)
    if (!fixed && !mpState()->p2FirstPerson) {
        f32 areaUp[3] = { 0.0f, 0.0f, 0.0f };
        s32 kind = cameraArea(normal, player2->mPosition, cameraCategory(mario), up, split->p2Forward, areaUp);

        if (normalize(areaUp)) {
            // (One that looks a fixed way has a fixed "up" too: a Bee who
            // climbs a honey wall is seen from in front of it, not from
            // behind with the wall as the floor.)
            takeUp(split, up, areaUp);
        }
        if (kind == AREA_THERE) {
            // Where the camera is now: it stays there (not on a cut: that
            // place is the old one's).
            kind = AREA_NONE;
            if (split->p2CameraValid && dot(delta, delta) < P2_CUT_DISTANCE * P2_CUT_DISTANCE) {
                copy(normal, split->p2Eye);
                kind = AREA_POINT;
            }
        }
        if (kind == AREA_POINT) {
            f32 len2;

            copy(point, normal);
            sub(normal, position, point);
            d = dot(normal, up);
            len2 = dot(normal, normal);
            atPoint = len2 - d * d > 0.04f * len2;
            if (!atPoint) {
                kind = AREA_NONE;
            }
        }
        if (kind != AREA_NONE) {
            fixed = true;
            levelForward(normal, up);
        }
    }
    if (!cut) {
        cut = dot(delta, delta) > P2_CUT_DISTANCE * P2_CUT_DISTANCE;
    }
    pulled = !fixed && steersByFront(player2);
    if (cut) {
        split->p2SinceCut = 0;
    } else if (split->p2SinceCut < 255) {
        split->p2SinceCut++;
    }
    if (plane) {
        // From the side player 1's camera is on, with its "up", if that
        // looks along the normal too (the game's 2D camera: the two
        // pictures match); else from the side this camera is on already,
        // and "up" does not turn over when gravity flips (walking on the
        // ceiling: the game's camera does not turn with it either). Not
        // on coming into the section, nor in the first frames after a cut
        // (a respawn or a put into it: gravity follows a frame later): the
        // old "up" is another place's, and kept it showed player 2 upside
        // down (Melty Molten's round 2D planet).
        f32 p1Forward[3];
        f32 side;
        // ... and only with player 1 in the same 2D section: in a plane
        // too, and that plane (a player 1 far away whose camera happens to
        // look that way gave player 2 a picture from where player 1 is,
        // and everything around player 2 was clipped: a Life Mushroom in
        // one of Dreadnought's 2D sections did nothing for player 2).
        const MarioActor* player1 = mpState()->player1;
        f32 apart = (position[0] - player1->mPosition.x) * normal[0] + (position[1] - player1->mPosition.y) * normal[1] +
                    (position[2] - player1->mPosition.z) * normal[2];

        player1Forward(p1Forward, context);
        side = dot(p1Forward, normal);
        if ((side <= -0.5f || side >= 0.5f) && player1->getMario()->mMovementStates._37 && apart > -P2_PLANE_SAME &&
            apart < P2_PLANE_SAME) {
            sameView = true;
            up[0] = context->mViewInv.mMtx[0][1];
            up[1] = context->mViewInv.mMtx[1][1];
            up[2] = context->mViewInv.mMtx[2][1];
        } else {
            // Else the side the stage's camera area there looks from (a
            // fixed heading or point: Matter Splatter's dark room is seen
            // from -z, and its reveal volumes show only from there); else
            // the side this camera is on already.
            f32 way[3];
            f32 areaUp[3] = { 0.0f, 0.0f, 0.0f };
            s32 kind = cameraArea(way, player2->mPosition, cameraCategory(mario), up, nullptr, areaUp);
            if (kind == AREA_POINT) {
                sub(way, position, way);
            }
            side = dot(split->p2Forward, normal);
            if (kind == AREA_HEADING || kind == AREA_POINT) {
                d = dot(way, normal);
                if (d * d >= 0.25f * dot(way, way)) {  // (within 60 degrees of the normal)
                    side = d;
                }
            }
            if (normalize(areaUp) && dot(areaUp, normal) < 0.5f && dot(areaUp, normal) > -0.5f) {
                // The area's camera has an "up" of its own: walking round a
                // disc, or on a wall once gravity has turned, player 2 goes
                // round in the picture and the picture stays, as player 1's
                // does there (Dusty Dune's rolling discs, Dreadnought's
                // turning room).
                takeUp(split, up, areaUp);
            } else if (dot(up, split->p2Up) < -0.5f) {
                if (split->p2Plane && split->p2SinceCut > P2_SETTLE_FRAMES) {
                    copy(up, split->p2Up);  // gravity flipped in the section: keep
                } else {
                    copy(split->p2Up, up);  // just in it: its "up" at once (easing, the rule above would hold the old)
                }
            }
        }
        if (side < 0.0f) {
            normal[0] = -normal[0];
            normal[1] = -normal[1];
            normal[2] = -normal[2];
        }
    }
    if (cut) {
        copy(split->p2Up, up);
        if (!split->p2CameraValid) {
            // Start looking the way player 1's camera looks.
            player1Forward(split->p2Forward, context);
        }
    } else {
        ease(split->p2Up, up, P2_UP_FOLLOW);
        if (!normalize(split->p2Up)) {
            copy(split->p2Up, up);
        }
    }
    copy(up, split->p2Up);
    if (fixed) {
        f32 goal[3];

        copy(goal, normal);
        if (!cut && dot(split->p2Forward, normal) < -0.999f) {
            // Turned the other way exactly: eased, the camera only shrank
            // and normalised back to its old heading. Towards a side first.
            cross(goal, up, split->p2Forward);
        }
        ease(split->p2Forward, goal, cut ? 1.0f : P2_PLANE_TURN);  // along the normal (the area's way)
    } else if (split->p2Blocked >= P2_BLOCKED_FRAMES && split->p2Blocked < P2_BLOCKED_FRAMES + P2_BLOCKED_TURNS &&
               !(pulled && dot(delta, delta) - dot(delta, up) * dot(delta, up) > 100.0f)) {
        // Held close by a wall for a while (and not on the way round behind
        // a moving swimmer or rider): turn round player 2 until the wall
        // lets go; after a full circle the camera stays as it is. (It
        // used to turn to where player 1's camera looked from, so player
        // 1's camera turned player 2's.)
        turnForward(split, up, P2_TURN_SIN);
    }
    split->p2Plane = plane;
    levelForward(split->p2Forward, up);
    if (mario->isStatusActive(MarioStatus_FpView)) {
        firstPersonView(split, player2, up);
        return;
    }
    mpState()->p2FirstPerson = false;

    // Wii Remote 2's D-pad left/right turns the camera around player 2, the
    // way the game's camera goes for Wii Remote 1's: D-pad left moves the
    // camera to the left, so the view turns right (CameraFollow's
    // checkShiftStateToRound; until 2026-12-22 player 2's went the other way).
    if (!fixed && (buttons & (KPAD_LEFT | KPAD_RIGHT))) {
        turnForward(split, up, (buttons & KPAD_LEFT) ? -P2_TURN_SIN : P2_TURN_SIN);
    }
    // Nunchuk 2's C puts the camera behind player 2, as C does for the
    // game's camera (which only reads Wii Remote 1).
    if (!fixed && (mpPadTrigger(1) & KPAD_C)) {
        split->p2Forward[0] = mario->mFrontVec.x;
        split->p2Forward[1] = mario->mFrontVec.y;
        split->p2Forward[2] = mario->mFrontVec.z;
        levelForward(split->p2Forward, up);
    }

    // The look-at point, above player 2's feet, follows quickly sideways
    // and slowly up and down.
    target[0] = position[0] + up[0] * P2_LOOK_HEIGHT;
    target[1] = position[1] + up[1] * P2_LOOK_HEIGHT;
    target[2] = position[2] + up[2] * P2_LOOK_HEIGHT;
    if (cut) {
        copy(split->p2Target, target);
    } else {
        f32 was[3];

        copy(was, split->p2Target);
        sub(delta, target, split->p2Target);
        d = dot(delta, up);
        split->p2Target[0] += (delta[0] - d * up[0]) * P2_TARGET_FOLLOW_H + d * up[0] * P2_TARGET_FOLLOW_V;
        split->p2Target[1] += (delta[1] - d * up[1]) * P2_TARGET_FOLLOW_H + d * up[1] * P2_TARGET_FOLLOW_V;
        split->p2Target[2] += (delta[2] - d * up[2]) * P2_TARGET_FOLLOW_H + d * up[2] * P2_TARGET_FOLLOW_V;
        if (pulled) {
            pullBehind(split, up, was);
        }
    }

    // How far back and up: as player 1's camera is while player 1 stands
    // still beside player 2; kept otherwise.
    {
        f32 back, height;
        bool steady = player1Steady(split, player2);

        player1CameraOffset(&back, &height, context);
        if (plane) {
            // A 2D section: level with player 2, far enough back.
            height = 0.0f;
            if (!steady) {
                back = split->p2Back;
            }
            if (back < P2_PLANE_BACK_MIN) {
                back = P2_PLANE_BACK_MIN;
            }
        }
        if (cut) {
            split->p2Back = back;
            split->p2Height = height;
        } else if (steady || plane) {
            f32 rate = plane ? P2_CAMERA_ZOOM_PLANE : P2_CAMERA_ZOOM_FOLLOW;

            split->p2Back += (back - split->p2Back) * rate;
            split->p2Height += (height - split->p2Height) * rate;
        }
    }

    // The camera: behind and above the look-at point, easing there.
    goal[0] = split->p2Target[0] - split->p2Forward[0] * split->p2Back + up[0] * split->p2Height;
    goal[1] = split->p2Target[1] - split->p2Forward[1] * split->p2Back + up[1] * split->p2Height;
    goal[2] = split->p2Target[2] - split->p2Forward[2] * split->p2Back + up[2] * split->p2Height;
    if (atPoint) {
        copy(goal, point);
    }
    if (cut) {
        copy(split->p2Eye, goal);
    } else {
        ease(split->p2Eye, goal, P2_EYE_FOLLOW);
    }
    if (plane) {
        split->p2Pull = 1.0f;  // (the invisible walls that keep players in the plane are no reason to come closer)
    } else {
        pullInFrontOfWalls(split, cut);
    }
    split->p2CameraValid = true;

    eye[0] = split->p2Target[0] + (split->p2Eye[0] - split->p2Target[0]) * split->p2Pull;
    eye[1] = split->p2Target[1] + (split->p2Eye[1] - split->p2Target[1]) * split->p2Pull;
    eye[2] = split->p2Target[2] + (split->p2Eye[2] - split->p2Target[2]) * split->p2Pull;
    if (sameView) {
        // Both players in one 2D section: player 2's picture is player 1's
        // (the game's 2D camera: its place, distance and framing), moved
        // along the plane by where player 2 is from player 1. Side by side
        // the two halves show the same; apart, each follows its player.
        const MarioActor* player1 = mpState()->player1;
        f32 d;

        delta[0] = split->p2Target[0] - up[0] * P2_LOOK_HEIGHT - player1->mPosition.x;
        delta[1] = split->p2Target[1] - up[1] * P2_LOOK_HEIGHT - player1->mPosition.y;
        delta[2] = split->p2Target[2] - up[2] * P2_LOOK_HEIGHT - player1->mPosition.z;
        d = dot(delta, normal);
        memcpy(split->p2View, &context->mView, sizeof(split->p2View));
        subScaled(delta, d, normal);
        for (s32 i = 0; i < 3; i++) {
            split->p2View[i][3] -= dot(split->p2View[i], delta);  // view * (x - delta)
        }
        return;
    }
    if (!plane) {  // (a 2D section's invisible walls are no reason to move)
        keepNearPlaneClear(eye, split->p2Target, up);
    }
    C_MTXLookAt(split->p2View, eye, up, split->p2Target);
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
        state->p2FirstPerson) {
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
    CameraContext* context = cameraContext();
    bool wasActive = split->active;

    split->fbWidth = MR::getFrameBufferWidth();
    // (Not CameraDirector::isEventCameraActive: bosses fight under event
    // cameras, and player 2 must keep their half there.)
    // Full screen in cutscenes (not player 2's conversations: talk.cpp) and
    // for the star-get, whoever took the star. Setting "Off": split while
    // player 2 is in a cannon (cannon.cpp: the aim view, the flight), as Auto.
    split->active = (state->settings.splitScreen != SPLIT_OFF || mpInCannon(player2)) && player2 != nullptr &&
                    context != nullptr && (!MR::isDemoActive() || mpSplitInCutscene()) &&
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
        split->p2GlowFade = 0.0f;
        return;
    }
    // Screen blur or depth of field still on when the screen splits would
    // fade out over the next frames, drawn over half a picture at a time.
    // Off at once, before the first split frame is drawn (glow.cpp; bloom
    // works per half).
    mpGlowSplitFrame();
    updatePlayer2Camera(split, player2, context);
    mpCannonView(split, player2);  // cannon.cpp: player 2 aims a cannon: its aim view instead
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
