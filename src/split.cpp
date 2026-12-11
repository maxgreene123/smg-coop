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
#include "Game/Util/AreaObjUtil.hpp"
#include "Game/Scene/GameSceneFunction.hpp"
#include "Game/LiveActor/MirrorCamera.hpp"
#include "Game/Player/MarioHolder.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Player/Mario.hpp"
#include "Game/Player/MarioState.hpp"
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
    return MR::getSceneObj< CameraContext >(SceneObj_CameraContext);
}

static inline void setView(CameraContext* context, f32 m[3][4]) {
    TVec3f zero(0.0f, 0.0f, 0.0f);
    context->setViewMtx(*reinterpret_cast< TPos3f* >(m), false, false, zero);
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

    forward[0] -= d * up[0];
    forward[1] -= d * up[1];
    forward[2] -= d * up[2];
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
    f32 forward[3] = { target[0] - eye[0], target[1] - eye[1], target[2] - eye[2] };
    f32 right[3];
    f32 above[3];
    s32 i;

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
            eye[0] -= axis[0] * inside;
            eye[1] -= axis[1] * inside;
            eye[2] -= axis[2] * inside;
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

// A camera area (CubeCamera) at that spot whose camera looks one fixed way
// (CAM_TYPE_XZ_PARA, CameraParallel: the most common camera of the areas):
// the way it looks, from the camera to the player, goes in forward. The
// areas for walking (category Normal), whatever the game's camera follows
// now for player 1 (under water: Swim). CameraManGame::setCubeChunk finds
// the area's camera so: chunk "c:%04x" of its ID in its zone.
static bool cameraAreaForward(f32* forward, const TVec3f& position) {
    s32 category = CubeCameraArea::sCubeCategory;
    CubeCameraArea* area;
    CameraParamChunk* chunk;
    // A CameraParamChunkID as getChunk reads it (its zone and name only).
    struct {
        void* vtable;
        s8 zone;
        const char* name;
    } id;
    char name[8];

    CubeCameraArea::sCubeCategory = 1 << CubeCameraArea::ECategory_Normal;
    area = static_cast< CubeCameraArea* >(MR::getAreaObj("CubeCamera", position));
    CubeCameraArea::sCubeCategory = category;
    if (area == nullptr) {
        return false;
    }
    sprintf(name, "c:%04x", static_cast< u16 >(area->mObjArg0));
    id.zone = area->mZoneID;
    id.name = name;
    chunk = MR::getCameraDirector()->mChunkHolder->getChunk(reinterpret_cast< const CameraParamChunkID& >(id));
    // (Type 0: CAM_TYPE_XZ_PARA, the first of CameraHolder's table.)
    if (chunk == nullptr || chunk->mCameraTypeIndex != 0) {
        return false;
    }
    // CamTranslatorParallel::setParam and CameraParallel::calcIdealPose:
    // the camera is at polarToCross(angleB, angleA - 90 degrees) from the
    // player, turned by its zone's placement.
    {
        const CameraGeneralParam* param = chunk->mGeneralParam;
        TVec3f look;

        MR::polarToCross(reinterpret_cast< const TVec3f& >(gZeroVec), &look, -1.0f, param->mAngleB, param->mAngleA - HALF_PI);
        PSMTXMultVecSR(MR::getZonePlacementMtx(area->mZoneID)->mMtx, &look, reinterpret_cast< Vec* >(forward));
    }
    return true;
}

#ifdef MP_DEBUG
// debug_camera.cpp (MP_DEBUG_CAMERA_AREA): the same for any spot.
bool mpDebugCameraAreaForward(f32* forward, const TVec3f& position) {
    return cameraAreaForward(forward, position);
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

// Player 1 has stood still for a while, free and on the ground, beside
// player 2: the game's camera is at rest and shows the framing of the place
// both are in (not a swing behind a running player, not a cutscene's or a
// ride's camera, not another place's).
static bool player1Steady(MpSplit* split, const MarioActor* player2) {
    const MarioActor* player1 = MR::getMarioHolder()->getMarioActor();
    f32 dx = player1->mPosition.x - split->p1Last[0];
    f32 dy = player1->mPosition.y - split->p1Last[1];
    f32 dz = player1->mPosition.z - split->p1Last[2];

    split->p1Last[0] = player1->mPosition.x;
    split->p1Last[1] = player1->mPosition.y;
    split->p1Last[2] = player1->mPosition.z;
    if (dx * dx + dy * dy + dz * dz > P2_STEADY_SPEED * P2_STEADY_SPEED || !player1->getMovementStates()._1 || player1->_934 ||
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
    offset[0] -= h * up[0];
    offset[1] -= h * up[1];
    offset[2] -= h * up[2];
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

    gravityUp(up, split, player2);
    // A camera area whose camera looks one fixed way (cameraAreaForward;
    // not in the first-person view, which looks where player 2 turns): the
    // camera turns to its heading, as the game's does for player 1 there
    // (the way in normal: unused outside a 2D section; levelled, so that a
    // camera looking steeply down turns this one as fast). In both, the
    // D-pad and C do not turn it.
    if (!fixed && !mpState()->p2FirstPerson && cameraAreaForward(normal, player2->mPosition)) {
        fixed = true;
        levelForward(normal, up);
    }
    if (plane) {
        // From the side player 1's camera is on, with its "up", if that
        // looks along the normal too (the game's 2D camera: the two
        // pictures match); else from the side this camera is on already,
        // and "up" does not turn over when gravity flips (walking on the
        // ceiling: the game's camera does not turn with it either).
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
            side = dot(split->p2Forward, normal);
            if (split->p2CameraValid && dot(up, split->p2Up) < -0.5f) {
                copy(up, split->p2Up);
            }
        }
        if (side < 0.0f) {
            normal[0] = -normal[0];
            normal[1] = -normal[1];
            normal[2] = -normal[2];
        }
    }
    if (!cut) {
        delta[0] = position[0] - split->p2Target[0];
        delta[1] = position[1] - split->p2Target[1];
        delta[2] = position[2] - split->p2Target[2];
        cut = dot(delta, delta) > P2_CUT_DISTANCE * P2_CUT_DISTANCE;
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
        ease(split->p2Forward, normal, cut ? 1.0f : P2_PLANE_TURN);  // along the normal (the area's way)
    } else if (split->p2Blocked >= P2_BLOCKED_FRAMES && split->p2Blocked < P2_BLOCKED_FRAMES + P2_BLOCKED_TURNS) {
        // Held close by a wall for a while: turn round player 2 until the
        // wall lets go; after a full circle the camera stays as it is. (It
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

    // Wii Remote 2's D-pad left/right turns the camera around player 2.
    if (!fixed && (buttons & (KPAD_LEFT | KPAD_RIGHT))) {
        turnForward(split, up, (buttons & KPAD_LEFT) ? P2_TURN_SIN : -P2_TURN_SIN);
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
        delta[0] = target[0] - split->p2Target[0];
        delta[1] = target[1] - split->p2Target[1];
        delta[2] = target[2] - split->p2Target[2];
        d = dot(delta, up);
        split->p2Target[0] += (delta[0] - d * up[0]) * P2_TARGET_FOLLOW_H + d * up[0] * P2_TARGET_FOLLOW_V;
        split->p2Target[1] += (delta[1] - d * up[1]) * P2_TARGET_FOLLOW_H + d * up[1] * P2_TARGET_FOLLOW_V;
        split->p2Target[2] += (delta[2] - d * up[2]) * P2_TARGET_FOLLOW_H + d * up[2] * P2_TARGET_FOLLOW_V;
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
        for (s32 i = 0; i < 3; i++) {
            delta[i] -= d * normal[i];
        }
        for (s32 i = 0; i < 3; i++) {
            split->p2View[i][3] -= dot(split->p2View[i], delta);  // view * (x - delta)
        }
        return;
    }
#ifndef MP_DEBUG_CAMERA_WALL_OFF  // A/B tests: the camera's line only
    if (!plane) {  // (a 2D section's invisible walls are no reason to move)
        keepNearPlaneClear(eye, split->p2Target, up);
    }
#endif
    C_MTXLookAt(split->p2View, eye, up, split->p2Target);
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
    f32 offset = half - 0.5f;

    if (!MR::isExistMirrorCamera() || !MR::isPlayerInAreaObj("MirrorArea")) {
        return;
    }
    mirror = MR::getMirrorCamera();
    mirror->updateViewMtx();
    mirror->updateModelTexMtx();
    for (s32 i = 0; i < 4; i++) {
        mirror->mModelTexMtx.mMtx[0][i] = 0.5f * mirror->mModelTexMtx.mMtx[0][i] + offset * mirror->mModelTexMtx.mMtx[2][i];
    }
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
    // Screen blur or depth of field still on when the screen splits would
    // fade out over the next frames, drawn over half a picture at a time.
    // Off at once, before the first split frame is drawn (glow.cpp; bloom
    // works per half).
    if (split->active) {
        mpGlowSplitFrame();
    }
    if (!split->active) {
        split->half = 0;
        split->drawHalf = -1;
        split->p2CameraValid = false;
        split->p2GlowFade = 0.0f;
        return;
    }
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
#ifndef MP_DEBUG_WATER_OFF
    MR::loadViewMtx();
    memcpy(split->bakedView, j3dSys.mViewMtx, sizeof(split->bakedView));
    if (MR::isExistMirrorCamera()) {
        memcpy(split->bakedMirror, &MR::getMirrorCamera()->mModelTexMtx, sizeof(split->bakedMirror));
    }
#endif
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

// Replaces CameraContext::getAspect (the projection, culling, effects): each
// half is half as wide.
static f32 splitAspect(const CameraContext*) {
    f32 aspect;

    if (MR::isScreen16Per9()) {
        aspect = 16.0f / 9.0f;
    } else {
        aspect = static_cast< f32 >(MR::getScreenWidth()) / MR::getScreenHeight();
    }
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
    f32 offset;

    if (!split->active || split->drawHalf < 0) {
        GXLoadTexMtxImm(mtx, id, type);
        return;
    }
    memcpy(m, mtx, sizeof(m));
    offset = split->drawHalf ? 0.5f : 0.0f;
    for (s32 i = 0; i < 4; i++) {
        m[0][i] = 0.5f * m[0][i] + offset * m[2][i];
    }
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
#ifndef MP_DEBUG_WATER_OFF
    if (split->active && split->drawHalf >= 0) {
        f32 offset = split->drawHalf ? 0.5f : 0.0f;
        for (s32 i = 0; i < 4; i++) {
            m[0][i] = 0.5f * m[0][i] + offset * m[2][i];
        }
    }
#endif
}

kmCall(0x800C9470, splitParticleProjection);

#ifdef MP_DEBUG_WATER_LOG
// Log the first 16 baked texture matrices changed for a split half (one line
// per packet in a row): where each comes from, how its texture coordinate
// is generated, and whether the scene draws mirror reflections.
static void logReload(J3DShapePacket* packet, u32 address, u32 count, u32 index, s32 half, const f32 baked[3][4]) {
    MpDebug* debug = &mpState()->debug;
    J3DTexGenBlock* block = packet->getShape()->getMaterial()->getTexGenBlock();
    J3DTexCoord* coord = block->getTexCoord(index);

    if (debug->waterReloads >= 16 || debug->waterPacket == packet) {
        return;
    }
    debug->waterReloads++;
    debug->waterPacket = packet;
    OSReport("[mp] water: packet %p model data %p half %d diff %x texMtxObj %p xf %x count %u matrix %u gen (type %u src %u "
             "mtx %u) j3d flags %x row0 %d %d %d %d /1000 mirror %d in area %d\n",
             packet, packet->getModel()->getModelData(), half, packet->mDiffFlag, packet->getTexMtxObj(), address, count, index,
             coord->getTexGenType(), coord->getTexGenSrc(), coord->getTexGenMtx(), j3dSys.mFlags, (int)(baked[0][0] * 1000.0f),
             (int)(baked[0][1] * 1000.0f), (int)(baked[0][2] * 1000.0f), (int)(baked[0][3] * 1000.0f), MR::isExistMirrorCamera(),
             MR::isExistMirrorCamera() && MR::isPlayerInAreaObj("MirrorArea"));
}

#define WATER_LOG_RELOAD logReload(packet, address, count, index, split->drawHalf, baked);
#else
#define WATER_LOG_RELOAD
#endif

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
                WATER_LOG_RELOAD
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
#ifndef MP_DEBUG_WATER_OFF
    const MpSplit* split = &mpState()->split;

    if (split->active && split->drawHalf >= 0 && (packet->mDiffFlag & 0xF00) != 0) {
        prepareAndReload(packet);
        return;
    }
#endif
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
