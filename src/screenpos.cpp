/* Screen positions of 3D things with split screen.
 *
 * The game converts between the world and the screen (2D) as if its camera
 * filled the screen: where a 3D thing shows (MR::calcScreenPosition: talk
 * balloons, markers, the screen box of Mario's see-through forms), what is
 * under a screen position (MR::calcWorldPositionFromScreen: where Wii Remote
 * 1's pointer points, where star bits fly), and which object the pointer is
 * on (star pointer targets). Split, each camera fills its half: the
 * conversions use the half of the camera they use, player 2's while the
 * CameraContext holds player 2's view, player 1's otherwise.
 * Wii Remote 1's pointer aims through the camera of the half it is in: the
 * pointer's own camera (StarPointerDirector's copy, taken once a frame:
 * what its targets are tested against and its depth turned into a world
 * position with) is that half's, its targets' screen positions are that
 * half's, and the depth under the pointer (read back from the drawn
 * picture) is read when that half is drawn. Left as player 1's: the
 * pointer's plane and ray helpers (bubbles), which use the game's camera.
 * Wii Remote 2's pointer, where player 2 uses it (pull stars: binds.cpp,
 * costar.cpp), is tested the same way: the pointer's camera is the camera
 * of the half it is in for that one test. Its depth is not read on its own:
 * every read takes both pointers' depths, after the half Wii Remote 1's
 * pointer is in. With both pointers in one half that is Wii Remote 2's
 * depth too; with Wii Remote 2's alone in player 2's half it reads "far"
 * (60 fps mode: that half is not drawn yet, its depth just cleared), so
 * nothing in front hides a target from Wii Remote 2. (Measured: a second
 * read after player 2's half gives Wii Remote 2 its depth but reads "far"
 * for Wii Remote 1's in the other half. Each pointer needs its own read,
 * and its own projection and viewport for the world position.)
 */
#include "kamek.h"
#include "mp.hpp"
#include "Game/Screen/StarPointerController.hpp"
#include "Game/Screen/StarPointerDirector.hpp"
#include "Game/Screen/StarPointerTarget.hpp"
#include "Game/Util/CameraUtil.hpp"
#include "Game/Util/ScreenUtil.hpp"
#include "Game/Util/StarPointerUtil.hpp"
#include <mem.h>
#ifdef MP_DEBUG
#include "Game/Scene/SceneObjHolder.hpp"
#include <revolution/os.h>
#endif

// The horizontal span of a camera's picture on screen (screen units): the
// whole screen, or its half with split screen.
static void screenSpan(f32* left, f32* width, bool player2View) {
    const MpSplit* split = &mpState()->split;

    *width = MR::getScreenWidth();
    *left = 0.0f;
    if (split->active) {
        *width *= 0.5f;
        if (player2View) {
            *left = *width;
        }
    }
}

// Normalised (-1..1) to screen position, in a camera's span.
static void toScreen(f32* x, f32* y, f32 normalizedX, f32 normalizedY, bool player2View) {
    f32 left, width;
    f32 height = MR::getScreenHeight();

    screenSpan(&left, &width, player2View);
    *x = left + width * 0.5f + normalizedX * width * 0.5f;
    *y = height * 0.5f + normalizedY * height * 0.5f;
}

// Replaces MR::calcScreenPosition (both overloads).
static bool calcScreenPosition3(TVec3f* screenPos, const TVec3f& pos) {
    TVec3f normalized;
    bool visible = MR::calcNormalizedScreenPosition(&normalized, pos);

    toScreen(&screenPos->x, &screenPos->y, normalized.x, normalized.y, mpState()->split.p2ViewSet);
    screenPos->z = normalized.z;
    return visible;
}

static bool calcScreenPosition2(TVec2f* screenPos, const TVec3f& pos) {
    TVec3f screen;
    bool visible = calcScreenPosition3(&screen, pos);

    screenPos->x = screen.x;
    screenPos->y = screen.y;
    return visible;
}

kmBranch(0x803C6E04, calcScreenPosition2);
kmBranch(0x803C6E84, calcScreenPosition3);

// Replaces MR::calcWorldPositionFromScreen: the position is taken from the
// centre of the camera's span.
static bool calcWorldPositionFromScreen(TVec3f* worldPos, const TVec2f& screenPos, f32 distZ) {
    f32 left, width;

    screenSpan(&left, &width, mpState()->split.p2ViewSet);
    TVec2f fromCenter(screenPos.x - (left + width * 0.5f), screenPos.y - MR::getScreenHeight() * 0.5f);
    return MR::calcWorldPositionFromCenterScreen(worldPos, fromCenter, distZ);
}

kmBranch(0x803C708C, calcWorldPositionFromScreen);

// The half a pointer at screen x is in: 1 player 2's (right), else 0.
static inline s32 halfAt(const MpSplit* split, f32 x) {
    return split->active && split->p2CameraValid && x >= MR::getScreenWidth() * 0.5f;
}

s32 mpPointerHalf(s32 channel) {
    return halfAt(&mpState()->split, StarPointerFunction::getStarPointerDirector()->mControllers[channel].mInfo.mPos.x);
}

// The pointer's copy of the camera (with the CameraContext holding player
// 1's view): the camera of the half that Wii Remote's pointer is in. Wii
// Remote 1's is the rule; Wii Remote 2's is set for one test at a time
// (costar.cpp), then Wii Remote 1's again.
bool mpPointerCamera(s32 channel) {
    MpSplit* split = &mpState()->split;
    StarPointerDirector* director = StarPointerFunction::getStarPointerDirector();
    StarPointerTransformHolder* holder = director->mTransHolder;

    split->pointerHalf = 0;
    if (!director->mIsUpdateTransHolder) {
        return false;
    }
    split->pointerHalf = mpPointerHalf(channel);
    if (split->pointerHalf == 1) {
        holder->mViewMtx.setInline(split->p2View);
    } else {
        holder->mViewMtx.setInline(MR::getCameraViewMtx());
    }
    holder->mProjMtx.setInline(MR::getCameraProjectionMtx());
    holder->mFovy = MR::getFovy();
    return split->pointerHalf == 1;
}

// Replaces StarPointerDirector::setGameSceneCameraMtx (the pointer's copy
// of the camera, taken once a frame).
static void setPointerCamera(StarPointerDirector*) {
    mpPointerCamera(0);
}

kmBranch(0x8038585C, setPointerCamera);

// Replaces StarPointerTarget::calcScreenPositionFromView: a target's place
// on screen, seen by the pointer's camera.
static bool calcPointerTargetScreenPosition(const StarPointerTarget*, TVec2f* screenPos, const TVec3f& viewPos) {
    const Mtx44Ptr proj = MR::getStarPointerProjMtx();
    f32 inverseW = 1.0f / -viewPos.z;
    f32 x = (viewPos.x * proj[0][0] + viewPos.z * proj[0][2]) * inverseW;
    f32 y = -(viewPos.y * proj[1][1] + viewPos.z * proj[1][2]) * inverseW;
    f32 z = (viewPos.z * proj[2][2] + proj[2][3]) * inverseW;

    if (x > 1.0f || x < -1.0f || y > 1.0f || y < -1.0f || z > 0.0f) {
        return false;
    }
    toScreen(&screenPos->x, &screenPos->y, x, y, mpState()->split.pointerHalf == 1);
    return true;
}

kmBranch(0x803899A4, calcPointerTargetScreenPosition);

// MR::setStarPointerDrawSyncToken's first instruction (overwritten below),
// then the rest of it.
static asm void setStarPointerDrawSyncTokenOriginal() {
    nofralloc
    stwu r1, -16(r1)
    lis r12, 0x803F
    ori r12, r12, 0xCC98  // MR::setStarPointerDrawSyncToken + 4
    mtctr r12
    bctr
}

// The star pointer's draw-sync tokens (DrawSyncManager's range 2, its
// only low range: one token, widened here to three): the first after the
// whole picture (both pointers' depths), the next two after half 0 and
// after half 1 (the depth under the pointers in that half only).
#define PEEK_RANGE 2

static inline DrawSyncManager::TDrawSyncTokenRange* peekTokens() {
    return &DrawSyncManager::sInstance->mTokenRanges[PEEK_RANGE];
}

// Replaces MR::setStarPointerDrawSyncToken (the depth under the pointers is
// read back once the picture is drawn: the GPU raises an interrupt at the
// token, StarPointerPeekZ::drawSyncCallback reads the depth there). Split:
// after each half that holds a pointer (in the screen), with that half's
// token; the projection and viewport the half was drawn with are kept for
// turning its pointers' depth into world positions.
static void setStarPointerDrawSyncToken() {
    MpState* state = mpState();
    const MpSplit* split = &state->split;
    StarPointerDirector* director;
    StarPointerPeekZ* peek;
    s32 half = split->drawHalf;
    u16 token;

    if (!split->active || half < 0) {
        setStarPointerDrawSyncTokenOriginal();
        return;
    }
    director = StarPointerFunction::getStarPointerDirector();
    for (s32 channel = 0;; channel++) {
        if (channel == 2) {
            return;  // no pointer in this half
        }
        const DpdInfo* info = &director->mControllers[channel].mInfo;
        if (info->mInScreen && halfAt(split, info->mPos.x) == half) {
            break;
        }
    }
    peek = director->mPeekZ;
    peekTokens()->mEnd = peekTokens()->mStart + 2;
    token = peek->mToken;
    peek->mToken = token + 1 + half;
    setStarPointerDrawSyncTokenOriginal();
    peek->mToken = token;
    memcpy(state->pointerProj[half], peek->mProjectionParameters, sizeof(state->pointerProj[half]));
    memcpy(state->pointerViewport[half], peek->mViewportParameters, sizeof(state->pointerViewport[half]));
}

kmBranch(0x803FCC94, setStarPointerDrawSyncToken);

// Replaces StarPointerPeekZ::drawSyncCallback (vtable; called from the
// GPU's draw-sync interrupt): after a half's token, only the pointers in
// that half are read (the other's info is swapped for one off screen for
// the call). The half comes from the token: by the time the GPU gets
// there, the CPU may be drawing the next half.
static void peekPointerDepth(StarPointerPeekZ* peek, u16 token) {
    MpState* state = mpState();
    s32 half = token - peekTokens()->mStart - 1;  // -1: the whole picture
    DpdInfo* infos[2];
    DpdInfo* away = reinterpret_cast< DpdInfo* >(state->pointerAway);

    away->mPos.x = -1.0f;
    for (s32 channel = 0; channel < 2; channel++) {
        infos[channel] = peek->mInfos[channel];
        if (half >= 0 && halfAt(&state->split, infos[channel]->mPos.x) != half) {
            peek->mInfos[channel] = away;
        } else {
            state->pointerReadHalf[channel] = half;
        }
    }
    peek->StarPointerPeekZ::drawSyncCallback(token);
    peek->mInfos[0] = infos[0];
    peek->mInfos[1] = infos[1];
}

kmWritePointer(0x805C5364, peekPointerDepth);

// Replaces StarPointerDirector::update's call of StarPointerController::
// movement (the depth read last frame becomes the pointer's world position
// and view distance): a pointer read after a half is worked out with that
// half's view, projection and viewport.
static void movePointer(StarPointerController* controller, const f32* projection, const f32* viewport) {
    MpState* state = mpState();
    const MpSplit* split = &state->split;
    s32 half = state->pointerReadHalf[controller->mPadChannel];
    StarPointerTransformHolder* holder = StarPointerFunction::getStarPointerDirector()->mTransHolder;
    f32 saved[3][4];

    // Wii Remote 2's pointer: how long it has been on screen in one half.
    // Its depth is read back from the picture a frame or two later: on its
    // first frames there the depth is the cleared picture's ("far"), and a
    // pull star behind the ground could be grabbed in that moment
    // (costar.cpp waits POINTER2_SETTLE frames).
    if (controller->mPadChannel == 1) {
        s32 now = controller->mInfo.mInScreen ? mpPointerHalf(1) : -1;
        if (now < 0 || now != state->pointer2Half) {
            state->pointer2Frames = 0;
        } else if (state->pointer2Frames < 255) {
            state->pointer2Frames++;
        }
        state->pointer2Half = now;
    }
#ifdef MP_DEBUG
    // Debug: a half-0 depth taken with no scene (no CameraContext) or no
    // split: the view path would read the camera of a stage that is gone.
    if (half == 0 && controller->mInfo.mDrawReady && state->debug.pointerOldLogs < 40 &&
        (!split->active || !MR::isExistSceneObj(SceneObj_CameraContext))) {
        state->debug.pointerOldLogs++;
        OSReport("[mp] pointer half 0 read at frame %u: Wii Remote %d, read half %d, draw ready %d, p2ViewSet %d, split %d, "
                 "camera %d\n",
                 state->debug.frame, controller->mPadChannel + 1, half, controller->mInfo.mDrawReady, split->p2ViewSet,
                 split->active, MR::isExistSceneObj(SceneObj_CameraContext));
    }
#endif
#ifdef MP_DEBUG_POINTER_OLD
    // Debug: the code before the fix (A/B only).
    if (half < 0 || !controller->mInfo.mDrawReady) {
#else
    // (Half 0 outside player 2's scope takes the CameraContext's view: only
    // while the split runs, so with a scene and its camera.)
    if (half < 0 || !controller->mInfo.mDrawReady || (half == 0 && !split->p2ViewSet && !split->active)) {
#endif
        controller->movement(projection, viewport);
        return;
    }
    memcpy(saved, holder->mViewMtx.mMtx, sizeof(saved));
    memcpy(holder->mViewMtx.mMtx,
           half == 1 ? split->p2View : (split->p2ViewSet ? split->p1View : MR::getCameraViewMtx().mMtx), sizeof(saved));
    controller->movement(state->pointerProj[half], state->pointerViewport[half]);
    memcpy(holder->mViewMtx.mMtx, saved, sizeof(saved));
}

kmCall(0x803856C0, movePointer);
