/* Clipping with split screen: an actor is clipped only if neither camera
 * sees it.
 *
 * The game's ClippingDirector (MovementType_ClippingDirector, during the
 * update, with player 1's camera) asks the ClippingJudge whether each
 * actor's sphere is inside the camera's viewing volume, out to the actor's
 * far-clip distance (60 m ... 5 m levels, or the far plane). A clipped actor
 * stops moving and is not drawn, so things near player 2 but outside player
 * 1's view froze and vanished from player 2's half. Objects also ask the
 * judge directly (MR::isJudgedToClipFrustum: "am I on screen?").
 *
 * While split, the judge also builds player 2's viewing volume (the game's
 * own calcViewingVolume, with player 2's view in the CameraContext for a
 * moment; same projection, so the same aspect and field of view), and both
 * of its tests count a sphere as visible if either volume holds it. Every
 * clip test in the game goes through those two functions.
 *
 * Model detail (LodCtrl) by distance to the camera uses the nearer camera,
 * so models near player 2 are not shown in their low-detail version.
 *
 * View groups (ViewGroupCtrlCube areas, in most stages): while player 1 is
 * inside a cube, that cube's group of objects is seen from any distance
 * (far clipping off), is forced to a detail level, or is hidden. While
 * split, player 2's cubes count too: far clipping is off and detail forced
 * if either player is in such a cube (more detail wins), and a group is
 * hidden only if both players are in cubes that hide it.
 */
#include "kamek.h"
#include "mp.hpp"
#include "Game/AreaObj/AreaObj.hpp"
#include "Game/LiveActor/ClippingJudge.hpp"
#include "Game/LiveActor/LiveActor.hpp"
#include "Game/LiveActor/LodCtrl.hpp"
#include "Game/LiveActor/ViewGroupCtrl.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Util/ActorMovementUtil.hpp"
#include "Game/Util/CameraUtil.hpp"

#define CLIP_LEVELS 8  // ClippingJudge's volumes: 0 = far plane, 1..7 = 60 m .. 5 m
// ViewGroupCtrlCube's second argument: what being inside does to the group.
#define VIEW_GROUP_HIGH 1    // the high-detail model
#define VIEW_GROUP_MIDDLE 2
#define VIEW_GROUP_LOW 3
#define VIEW_GROUP_HIDE 4    // no model

// Does player 2's camera see the sphere, out to farDistance? The stored
// volume's far plane goes through the camera (normal: backwards, so its
// dot moves by -distance when the plane moves out).
static bool player2Sees(const TVec3f& center, f32 radius, f32 farDistance) {
    const MpSplit* split = &mpState()->split;
    const JGeometry::TPartition3< f32 >* plane = split->p2Volume.mPlanes;
    s32 i;

    if (!split->active || !split->p2VolumeValid) {
        return false;
    }
    for (i = 0; i < 5; i++, plane++) {
        if (plane->mNormal.dot(center) - plane->mDot < -radius) {
            return false;
        }
    }
    return plane->mNormal.dot(center) - (plane->mDot - farDistance) >= -radius;
}

// Replaces ClippingJudge::isJudgedToClipFrustum(center, radius, level): the
// test out to a far-clip level's distance (level 0: the far plane).
static bool isJudgedToClipLevel(const ClippingJudge* judge, const TVec3f& center, f32 radius, s32 level) {
    const THex3f* volume = level == 0 ? &judge->mFrustum : &judge->mClipFrustums[level];
    const f32* farDistance = level == 0 ? &mpState()->split.p2FarZ : &judge->mClipDistances[level];

    if (volume->mayIntersectBall3(center, radius)) {
        return false;
    }
    return !player2Sees(center, radius, *farDistance);
}

kmBranch(0x8015FDA0, isJudgedToClipLevel);

// Replaces ClippingJudge::isJudgedToClipFrustum(center, radius): the game's
// test with the far plane (level 0 above).
static bool isJudgedToClip(const ClippingJudge* judge, const TVec3f& center, f32 radius) {
    return isJudgedToClipLevel(judge, center, radius, 0);
}

kmBranch(0x8015FD74, isJudgedToClip);

// ClippingJudge::movement's first instruction (overwritten below), then the
// rest of it: the game's volumes (CLIP_LEVELS) from the camera in the
// CameraContext.
static asm void judgeMovementOriginal(register ClippingJudge* judge) {
    nofralloc
    stwu r1, -32(r1)
    lis r12, 0x8015
    ori r12, r12, 0xFD00  // ClippingJudge::movement + 4
    mtctr r12
    bctr
}

// Replaces ClippingJudge::movement: the game's volumes from the camera in
// the CameraContext (player 1's during the update), then player 2's.
static void updateJudge(ClippingJudge* judge) {
    MpSplit* split = &mpState()->split;

    judgeMovementOriginal(judge);

    split->p2VolumeValid = false;
    // Not while player 2's view is already set (it would be built twice and
    // player 1's view lost).
    if (!split->active || !split->p2CameraValid || split->p2ViewSet) {
        return;
    }
    mpUsePlayer2View();
    if (!split->p2ViewSet) {
        return;
    }
    split->p2FarZ = MR::getFarZ();
    judge->calcViewingVolume(&split->p2Volume, 0.0f);
    mpUsePlayer1View();
    split->p2VolumeValid = true;
}

kmBranch(0x8015FCFC, updateJudge);

// Distance along a view's Z axis (MR::calcCameraDistanceZ with any view).
static f32 viewDistanceZ(const f32 view[3][4], const TVec3f& pos) {
    f32 z = view[2][0] * pos.x + view[2][1] * pos.y + view[2][2] * pos.z + view[2][3];
    return z < 0.0f ? -z : z;
}

// Replaces LodCtrl::calcDistanceToCamera. By camera: the nearer of the two
// cameras while split (whichever view the CameraContext holds now, the
// other one from split.cpp's copy). By player: MR::calcDistanceToPlayer
// already takes the nearer player (targeting.cpp).
static f32 lodDistance(const LodCtrl* lod) {
    const MpSplit* split = &mpState()->split;
    const TVec3f& pos = lod->mActor->mPosition;
    f32 distance;
    f32 other;

    if (!lod->_1B) {
        return MR::calcDistanceToPlayer(lod->mActor);
    }
    distance = MR::calcCameraDistanceZ(pos);
    if (split->active && split->p2CameraValid) {
        other = viewDistanceZ(split->p2ViewSet ? split->p1View : split->p2View, pos);
        if (other < distance) {
            distance = other;
        }
    }
    return distance;
}

kmBranch(0x80166C6C, lodDistance);

// Is pos inside one of group's cubes that hide it?
static bool isHiddenFrom(const AreaObjMgr* cubes, s32 group, const TVec3f& pos) {
    AreaObjMgr* list = const_cast< AreaObjMgr* >(cubes);
    s32 i;

    for (i = 0; i < list->getNumAreaObj(); i++) {
        AreaObj* cube = list->getAreaObj(i);
        if (cube->mObjArg0 == group && cube->mObjArg1 == VIEW_GROUP_HIDE && cube->isInVolume(pos)) {
            return true;
        }
    }
    return false;
}

// Replaces ClippingActorHolder::movement's call to ViewGroupCtrl::update
// (the groups' flags from player 1's position): then player 2's cubes.
static void updateViewGroups(ViewGroupCtrl* ctrl) {
    MarioActor* player2 = mpActivePlayer2();
    AreaObjMgr* cubes = ctrl->mViewCubeMgr;
    s32 i;

    ctrl->update();
    if (cubes == nullptr || player2 == nullptr || !mpState()->split.active) {
        return;
    }
    const TVec3f& pos = player2->mPosition;
    for (i = 0; i < ctrl->mMaxViewGroupId; i++) {
        ViewGroupCtrlDataEntry* entry = &ctrl->mViewGroupData[i];
        if (entry->_4 && !isHiddenFrom(cubes, i, pos)) {
            entry->_4 = false;
        }
    }
    for (i = 0; i < cubes->getNumAreaObj(); i++) {
        AreaObj* cube = cubes->getAreaObj(i);
        ViewGroupCtrlDataEntry* entry;
        if (cube->mObjArg1 == VIEW_GROUP_HIDE || !cube->isInVolume(pos)) {
            continue;
        }
        entry = &ctrl->mViewGroupData[cube->mObjArg0];
        entry->_0 = true;
        if (cube->mObjArg1 == VIEW_GROUP_HIGH) {
            entry->_1 = true;
        } else if (cube->mObjArg1 == VIEW_GROUP_MIDDLE) {
            entry->_2 = true;
        } else if (cube->mObjArg1 == VIEW_GROUP_LOW) {
            entry->_3 = true;
        }
    }
}

kmCall(0x8015E8C0, updateViewGroups);
