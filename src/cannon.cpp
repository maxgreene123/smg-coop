/* Player 2 in a cannon (MarioLauncher).
 *
 * A player walking into a cannon is bound to it (binds.cpp lets player 2
 * in; one player in a cannon at a time). The cannon then runs as player
 * 2's like any bind: its logic and messages with player 2 as "the player"
 * (A and B read Wii Remote 2), its event cameras (the aim camera, the
 * flight camera) and camera resets and shakes kept off the game's camera
 * (binds.cpp). What is left is the cannon's own use of Wii Remote 1's
 * pointer and of the game's camera, here:
 *   - the cannon asks where pointer 1 is (the sight, whether it may fire,
 *     the shot's direction): pointer 2 for player 2;
 *   - Wii Remote 1's "point at the screen" guidance and its cursor mode:
 *     not for player 2;
 *   - the shot goes along the ray under the pointer through player 2's view
 *     (screenpos.cpp maps the pointer to the half of the view that is set);
 *   - player 2's half shows the cannon's aim view while player 2 aims
 *     (from split.cpp, after the chase camera): computed from the cannon as
 *     its own camera does it (CameraDPD, "UpdateWithTarget": the cannon's
 *     camera target matrix, the eye 120 above it, turned towards where
 *     Wii Remote 2 points in player 2's half, smoothed the same way);
 *   - the cannon's telescope frame (a full-screen layout that darkens the
 *     screen's edges while aiming) is drawn in player 2's half only,
 *     centred there.
 * Player 1 in a cannon: as before, player 2 goes along, parked
 * (player2.cpp).
 */
#include "kamek.h"
#include "mp.hpp"
#include "Game/LiveActor/HitSensor.hpp"
#include "Game/LiveActor/Spine.hpp"
#include "Game/MapObj/MarioLauncher.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Screen/StarPointerController.hpp"
#include "Game/Screen/StarPointerDirector.hpp"
#include "Game/Util/ActorSensorUtil.hpp"
#include "Game/Util/CameraUtil.hpp"
#include "Game/Util/MathUtil.hpp"
#include "Game/Util/ScreenUtil.hpp"
#include "Game/Util/StarPointerUtil.hpp"
#include "Game/Screen/LayoutManager.hpp"
#include <nw4r/lyt/drawInfo.h>
#include <nw4r/lyt/layout.h>
#include <revolution/gx/GXTransform.h>
#include <revolution/os.h>

extern "C" void C_MTXLookAt(f32 m[3][4], const f32* eye, const f32* up, const f32* target);

#define AIM_NERVE 0x806A0A58  // NrvMarioLauncher::MarioLauncherNrvAim::sInstance
// The cannon's aim camera (MR::declareLauncherCamera, MarioLauncher::doAim,
// CameraDPD::calc).
#define AIM_EYE_HEIGHT 120.0f      // the eye above the camera target
#define AIM_RANGE_Y 0.3f           // how far the pointer turns the view up and down...
#define AIM_RANGE_X_FRONT 0.8f     // ... and sideways (a cannon facing forward)
#define AIM_RANGE_X_UP 0.3f        // ... (a cannon facing up)
#define AIM_ELEVATION_FRONT 0.62f  // the view's tilt up from the cannon's front
#define AIM_ELEVATION_UP 1.5707964f
#define AIM_POINT_FOLLOW 0.1f      // the pointer's smoothing
#define AIM_BLEND_SPEED 0.05f      // ... and blending
#define AIM_BLEND_FRICTION 0.99f

/* --- the cannon's pointer and camera calls ------------------------------- */

// Replaces the "li r3,0" that passes Wii Remote 1's channel to the star
// pointer reads of the cannon: Wii Remote 2's in player 2's scope.
static s32 pointerChannel() {
    return mpState()->p2Context ? 1 : 0;
}

kmCall(0x801F9ED0, pointerChannel);  // MarioLauncher::exeAim: MR::isStarPointerInScreen's channel
kmCall(0x801F9EE0, pointerChannel);  // ... MR::getStarPointerScreenPositionOrEdge's (the sight)
kmCall(0x801FA854, pointerChannel);  // MarioLauncher::doAim: MR::getStarPointerScreenPositionOrEdge's
kmCall(0x801FAA98, pointerChannel);  // MarioLauncher::doEject: MR::isStarPointerInScreen's
kmCall(0x801FAAE0, pointerChannel);  // ... MR::getStarPointerScreenPosition's (the shot)

// Replaces the cannon's calls of MR::requestMarioLauncherGuidance (Wii
// Remote 1 is asked to point at the screen): not for player 2.
static bool requestGuidance() {
    return !mpState()->p2Context && MR::requestMarioLauncherGuidance();
}

kmCall(0x801F9F14, requestGuidance);  // MarioLauncher::exeAim, pointer on screen
kmCall(0x801F9F34, requestGuidance);  // ... off screen
kmCall(0x801FA888, requestGuidance);  // MarioLauncher::doAim

// Replaces MarioLauncher::doAim's call of MR::startStarPointerModeMarioLauncher
// (Wii Remote 1's cursor while aiming): not for player 2. (The cannon's
// MR::endStarPointerMode then finds nothing to end.)
static void startPointerMode(void* cannon) {
    if (!mpState()->p2Context) {
        MR::startStarPointerModeMarioLauncher(cannon);
    }
}

kmCall(0x801FA938, startPointerMode);

// Replaces MarioLauncher::doEject's call of MR::calcWorldRayDirectionFromScreen
// (the shot's direction, under the pointer, through the game's camera):
// through player 2's view for player 2.
static bool shotDirection(TVec3f* direction, const TVec2f& screenPos) {
    MpState* state = mpState();
    bool player2 = state->p2Context && !state->split.p2ViewSet;
    bool result;

    if (player2) {
        mpUsePlayer2View();
    }
    result = MR::calcWorldRayDirectionFromScreen(direction, screenPos);
    if (player2) {
        mpUsePlayer1View();
#ifdef MP_DEBUG
        OSReport("[mp] player 2 fires a cannon at (%d %d)\n", (int)screenPos.x, (int)screenPos.y);
#endif
    }
    return result;
}

kmCall(0x801FAAF0, shotDirection);

/* --- the aim view in player 2's half -------------------------------------- */

// Both vectors turn by angle in the plane of their components a and b (a
// towards b).
static void turn(f32 (*v)[3], s32 a, s32 b, f32 angle) {
    f32 s = MR::sin(angle);
    f32 c = MR::cos(angle);

    for (s32 i = 0; i < 2; i++) {
        f32 va = v[i][a];
        f32 vb = v[i][b];
        v[i][a] = va * c - vb * s;
        v[i][b] = va * s + vb * c;
    }
}

static inline f32 clampUnit(f32 x) {
    return x < -1.0f ? -1.0f : (x > 1.0f ? 1.0f : x);
}

void mpCannonView(MpSplit* split, const MarioActor* player2) {
    MpState* state = mpState();
    const HitSensor* bind = player2->_924;
    const MarioLauncher* cannon;
    const StarPointerController* pointer;
    const f32(*target)[4];
    f32 point[2], speed, keep;
    f32 axes[2][3] = { { 0.0f, 0.0f, 1.0f }, { 0.0f, 1.0f, 0.0f } };  // the view's front and up
    f32 eye[3], look[3], upWorld[3], frontWorld[3];
    f32 rangeX = AIM_RANGE_X_FRONT;
    f32 elevation = AIM_ELEVATION_FRONT;
    s32 i;

    if (!player2->_934 || bind == nullptr || !bind->isType(ATYPE_MARIO_LAUNCHER_BIND) ||
        bind->mHost->mSpine->mCurrNerve != reinterpret_cast< const Nerve* >(AIM_NERVE)) {
        state->cannonAiming = false;
        return;
    }
    cannon = static_cast< const MarioLauncher* >(bind->mHost);
    if (!state->cannonAiming) {
        state->cannonAiming = true;
        state->cannonPoint[0] = state->cannonPoint[1] = 0.0f;
        state->cannonBlend[0] = state->cannonBlend[1] = 0.0f;
#ifdef MP_DEBUG
        OSReport("[mp] player 2 aims a cannon\n");
#endif
    }
    // Wii Remote 2's pointer in player 2's half, -1..1 each way, smoothed.
    pointer = &StarPointerFunction::getStarPointerDirector()->mControllers[1];
    if (pointer->isInScreen()) {
        f32 halfWidth = MR::getScreenWidth() * 0.25f;
        f32 halfHeight = MR::getScreenHeight() * 0.5f;

        point[0] = (pointer->mPastInfo.mPos.x - 3.0f * halfWidth) / halfWidth;
        point[1] = (pointer->mPastInfo.mPos.y - halfHeight) / halfHeight;
        for (i = 0; i < 2; i++) {
            state->cannonPoint[i] += (point[i] - state->cannonPoint[i]) * AIM_POINT_FOLLOW;
        }
    }
    point[0] = clampUnit(state->cannonPoint[0]) - state->cannonBlend[0];
    point[1] = clampUnit(state->cannonPoint[1]) - state->cannonBlend[1];
    speed = MR::sqrt< f32 >((point[0] * point[0] + point[1] * point[1]) * 0.5f);
    if (speed > 1.0f) {
        speed = 1.0f;
    }
    keep = (1.0f - speed * AIM_BLEND_SPEED) * AIM_BLEND_FRICTION;
    for (i = 0; i < 2; i++) {
        state->cannonBlend[i] += point[i] * (1.0f - keep);
    }

    // The view's front and up in the camera target's axes: turned by the
    // pointer (up and down, then sideways), then tilted up.
    if (cannon->mLauncherType == MarioLauncher::LauncherType_Up) {
        rangeX = AIM_RANGE_X_UP;
        elevation = AIM_ELEVATION_UP;
    }
    turn(axes, 1, 2, state->cannonBlend[1] * AIM_RANGE_Y);
    turn(axes, 2, 0, -state->cannonBlend[0] * rangeX);
    turn(axes, 1, 2, -elevation);

    // Into the world: the target matrix's columns are its side, up and
    // front; the eye is above its place.
    target = cannon->mCameraTargetMtx.mMatrix.mMtx;
    for (i = 0; i < 3; i++) {
        frontWorld[i] = target[i][0] * axes[0][0] + target[i][1] * axes[0][1] + target[i][2] * axes[0][2];
        upWorld[i] = target[i][0] * axes[1][0] + target[i][1] * axes[1][1] + target[i][2] * axes[1][2];
        eye[i] = target[i][3] + target[i][1] * AIM_EYE_HEIGHT;
        look[i] = eye[i] + frontWorld[i] * 1000.0f;
    }
    C_MTXLookAt(split->p2View, eye, upWorld, look);
}

/* --- the telescope frame --------------------------------------------------- */

// MarioLauncherLayout's vtable entry for draw (LayoutActor's; every frame,
// shown or not). While player 2 aims with the screen split: moved to the
// centre of player 2's half (layout units: the screen is
// LAYOUT_HALF_WIDTH * 2 wide) and kept inside it by the scissor. In the
// 30 fps split mode not on the frames that draw player 1's half (the frame
// is already in player 2's half: it would darken twice).
static void drawTelescope(const LayoutActor* layout) {
    const MpSplit* split = &mpState()->split;
    LayoutManager* manager = layout->mLayoutManager;
    nw4r::lyt::DrawInfo* info = &manager->mDrawInfo;
    u32 left, top, width, height;

    if (!split->active || !mpState()->cannonAiming) {
        layout->LayoutActor::draw();
        return;
    }
    if (split->drawHalf == 0) {
        return;
    }
    GXGetScissor(&left, &top, &width, &height);
    mpSetScissorUnclipped(split->fbWidth / 2, top, split->fbWidth / 2, height);
    info->mViewMtx.m[0][3] = LAYOUT_HALF_WIDTH * 0.5f;
    manager->mLayout->CalculateMtx(*info);
    layout->LayoutActor::draw();
    info->mViewMtx.m[0][3] = 0.0f;
    manager->mLayout->CalculateMtx(*info);
    mpSetScissorUnclipped(left, top, width, height);
}

kmWritePointer(0x805847D8, drawTelescope);

/* --- letting go while aiming ----------------------------------------------- */

// Replaces MarioLauncher::receiveOtherMsg's call of doLanding on RUSH_CANCEL
// (a player who lets go: player 2 parked for a cutscene or respawning,
// binds.cpp's mpDropBind). The game lets go only in flight; player 2 may be
// aiming: first leave the aim as B does (doReject: the sight and telescope
// frame off, the cannon shown again).
static bool cancelRide(MarioLauncher* cannon, s32 msg) {
    if (mpState()->p2Context && cannon->mSpine->mCurrNerve == reinterpret_cast< const Nerve* >(AIM_NERVE)) {
        cannon->doReject();
    }
    return cannon->doLanding(msg);
}

kmCall(0x801FA664, cancelRide);
