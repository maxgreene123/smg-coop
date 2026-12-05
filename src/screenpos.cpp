/* Screen positions of 3D things with split screen.
 *
 * The game converts between the world and the screen (2D) as if its camera
 * filled the screen: where a 3D thing shows (MR::calcScreenPosition: talk
 * balloons, markers, the screen box of Mario's see-through forms), what is
 * under a screen position (MR::calcWorldPositionFromScreen: where Wii Remote
 * 1's pointer points, where star bits fly), and which object the pointer is
 * on (star pointer targets). Split, each camera fills its half: the
 * conversions use the half of the camera they use, player 2's while the
 * CameraContext holds player 2's view, player 1's otherwise. The pointer's
 * own camera (taken during the update) is always player 1's, and the depth
 * under the pointer (read back from the drawn picture) is read only on
 * frames that draw player 1's half.
 */
#include "kamek.h"
#include "mp.hpp"
#include "Game/Screen/StarPointerTarget.hpp"
#include "Game/Util/CameraUtil.hpp"
#include "Game/Util/ScreenUtil.hpp"
#include "Game/Util/StarPointerUtil.hpp"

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

// Replaces StarPointerTarget::calcScreenPositionFromView: a target's place
// on screen, seen by the pointer's camera (player 1's).
static bool calcPointerTargetScreenPosition(const StarPointerTarget*, TVec2f* screenPos, const TVec3f& viewPos) {
    const Mtx44Ptr proj = MR::getStarPointerProjMtx();
    f32 inverseW = 1.0f / -viewPos.z;
    f32 x = (viewPos.x * proj[0][0] + viewPos.z * proj[0][2]) * inverseW;
    f32 y = -(viewPos.y * proj[1][1] + viewPos.z * proj[1][2]) * inverseW;
    f32 z = (viewPos.z * proj[2][2] + proj[2][3]) * inverseW;

    if (x > 1.0f || x < -1.0f || y > 1.0f || y < -1.0f || z > 0.0f) {
        return false;
    }
    toScreen(&screenPos->x, &screenPos->y, x, y, false);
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

// Replaces MR::setStarPointerDrawSyncToken (the depth under the pointers is
// read back once the picture is drawn): not on frames drawing player 2's
// half, whose depth is not seen by player 1's camera.
static void setStarPointerDrawSyncToken() {
    const MpSplit* split = &mpState()->split;

    if (split->active && split->drawHalf == 1) {
        return;
    }
    setStarPointerDrawSyncTokenOriginal();
}

kmBranch(0x803FCC94, setStarPointerDrawSyncToken);
