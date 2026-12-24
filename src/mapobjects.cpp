/* Map objects that act by how "the player" stands on them or moves at them.
 *
 * Their own logic reads player 1 directly, whoever is on them:
 *   - seesaws tilted by player 1's place and distance, also with only
 *     player 2 on them (player 1 far away: full speed, often the wrong way);
 *   - a coconut palm's leaves are solid only while the player is on the
 *     ground or on the way down (one can jump up through them): player 2
 *     fell through a leaf whenever player 1 jumped somewhere;
 *   - the snow on Snow Cap was cleared only by player 1's walk, spin and
 *     ground pound;
 *   - the strange rocks of Melty Molten that push the player away (and those
 *     a flying player breaks) let player 2 walk through.
 * areas.cpp has the "is a player on me" checks, hazards.cpp what hurts,
 * targeting.cpp what turns to or runs from a player.
 */
#include "kamek.h"
#include "mp.hpp"
#include "Game/LiveActor/HitSensor.hpp"
#include "Game/LiveActor/LiveActor.hpp"
#include "Game/LiveActor/Spine.hpp"
#include "Game/Map/HitInfo.hpp"
#include "Game/MapObj/CoconutTreeLeaf.hpp"
#include "Game/MapObj/LavaStrangeRock.hpp"
#include "Game/MapObj/SnowFloor.hpp"
#include "Game/Player/MarioAccess.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Util/ActorMovementUtil.hpp"
#include "Game/Util/GravityUtil.hpp"
#include "Game/Util/LiveActorUtil.hpp"
#include "Game/Util/MapPartsUtil.hpp"
#include "Game/Util/MathUtil.hpp"
#include "Game/Util/ActorSensorUtil.hpp"
#include "Game/Util/PlayerUtil.hpp"
#include "Game/Util/SoundUtil.hpp"

/* --- seesaws ---------------------------------------------------------------- */

#define ON_SEESAW 1
#define ON_SEESAW_POUND 2  // ... and landing there from a ground pound

// How "the player" stands on the seesaw with that body sensor.
static s32 standsOn(const HitSensor* body) {
    const Triangle* polygon = MarioAccess::getGroundingPolygon(0);

    if (polygon == nullptr || polygon->mSensor != body) {
        return 0;
    }
    return MarioAccess::isHipDropLand() ? ON_SEESAW_POUND : ON_SEESAW;
}

// Where the weight on a seesaw (or on a nut on its screw) is, for the code
// that asked MR::getPlayerPos: the place of the player on it; with both on
// it, the place whose lever is the sum of the two (the tilt grows with the
// distance from the axis, so that is both pushing, and two players at
// opposite ends keep it level); a player landing on it from a ground pound
// counts alone; with nobody on it (a pound's push, one frame later), the
// nearer player's.
static const TVec3f* weightPos(LiveActor* host) {
    MpState* state = mpState();
    const TVec3f* pos1 = MR::getPlayerPos();
    MarioActor* player2 = mpActivePlayer2();
    const HitSensor* body;
    MpPlayerScope saved;
    s32 on1;
    s32 on2;

    if (player2 == nullptr) {
        return pos1;
    }
    body = MR::getBodySensor(host);
    on1 = standsOn(body);
    mpEnterPlayer2(&saved);
    on2 = standsOn(body);
    mpLeavePlayer2(&saved);
    if (on1 == on2) {
        if (on1 == 0) {
            return mpNearerPlayer2(host->mPosition) != nullptr ? &player2->mPosition : pos1;
        }
        TVec3f lever = (*pos1 - host->mPosition) + (player2->mPosition - host->mPosition);
        TVec3f gravity;
        TVec3f flat;
        // (Exactly at opposite ends: both levers cancel, but for the height.
        // The kind that tilts every way makes a direction of what is left
        // across gravity: none, and none is no number. Its angle, its
        // collision and then the places of both players were none either.
        // One unit to a side is level.)
        MR::calcGravityVector(host, &gravity, nullptr, 0);
        MR::vecKillElement(lever, gravity, &flat);
        if (flat.squared() < 1.0f) {
            MtxPtr base = host->getBaseMtx();
            lever.x += base[0][0];
            lever.y += base[1][0];
            lever.z += base[2][0];
        }
        state->standPos[0] = host->mPosition.x + lever.x;
        state->standPos[1] = host->mPosition.y + lever.y;
        state->standPos[2] = host->mPosition.z + lever.z;
        return reinterpret_cast< const TVec3f* >(state->standPos);
    }
    return on2 > on1 ? &player2->mPosition : pos1;
}

// Replace the seesaws' calls of MR::getPlayerPos. A rotator keeps itself in
// r31 (r30), its host at 0x10 (MapPartsFunction::mHost); the nut is the
// host.
static asm void rotatorWeightPos31(register const void*) {
    nofralloc
    lwz r3, 0x10(r31)
    b weightPos
}

static asm void rotatorWeightPos30(register const void*) {
    nofralloc
    lwz r3, 0x10(r30)
    b weightPos
}

static asm void nutWeightPos30(register const void*) {
    nofralloc
    mr r3, r30
    b weightPos
}

kmCall(0x8025FC8C, rotatorWeightPos31);  // MapPartsSeesaw1AxisRotator::updateVelocity
kmCall(0x8025FEA4, rotatorWeightPos31);  // ... getDistanceFromRotAxis
kmCall(0x8025FF68, rotatorWeightPos31);  // ... addForceHipDrop
kmCall(0x80259B48, rotatorWeightPos31);  // LavaHomeSeesawRotator::updateVelocity
kmCall(0x80259D28, rotatorWeightPos31);  // ... getDistanceFromRotAxis
kmCall(0x80259DEC, rotatorWeightPos31);  // ... addForceHipDrop
kmCall(0x80260684, rotatorWeightPos30);  // MapPartsSeesaw2AxisRotator::rotate
kmCall(0x802230FC, nutWeightPos30);      // SeesawMoveNut::isEnableStart

/* --- the coconut palm's leaves ----------------------------------------------- */

// CoconutTreeLeaf::update asks whether the player is on the ground, else
// how they move (up through the leaf or not): the player nearer the leaf. A
// leaf somebody stands on stays solid.
static MarioActor* aimAtLeaf(const CoconutTreeLeaf* leaf) {
    MpState* state = mpState();
    MarioActor* outer = state->aimPlayer;

    state->aimPlayer = mpNearerPlayer2(leaf->mTipPosition);
    return outer;
}

static bool isLeafHeld(const CoconutTreeLeaf* leaf) {
    MarioActor* outer;
    bool grounded;

    if (MR::isOnPlayer(leaf)) {
        return true;
    }
    outer = aimAtLeaf(leaf);
    grounded = MR::isOnGroundPlayer();
    mpState()->aimPlayer = outer;
    return grounded;
}

static const TVec3f* leafPlayerVelocity(const CoconutTreeLeaf* leaf) {
    MarioActor* outer = aimAtLeaf(leaf);
    const TVec3f* velocity = MR::getPlayerVelocity();

    mpState()->aimPlayer = outer;
    return velocity;
}

static asm void isLeafHeld31(register const void*) {
    nofralloc
    mr r3, r31
    b isLeafHeld
}

static asm void leafPlayerVelocity31(register const void*) {
    nofralloc
    mr r3, r31
    b leafPlayerVelocity
}

kmCall(0x801C6004, isLeafHeld31);          // CoconutTreeLeaf::update: MR::isOnGroundPlayer
kmCall(0x801C6010, leafPlayerVelocity31);  // ... MR::getPlayerVelocity

/* --- the snow on Snow Cap ------------------------------------------------------ */

// SnowFloor.cpp's constants.
#define SNOW_SWING_RADIUS 100.0f
#define SNOW_SWING_AMOUNT 20.0f
#define SNOW_POUND_RADIUS 50.0f
#define SNOW_POUND_AMOUNT 1000.0f

// Replaces SnowFloor's vtable entry for control. The game's own first
// (player 1, both pointers, the snow falling), then what it does for the
// player once more as player 2: the trench of their walk, which slows them
// down, and what their spin or ground pound clears. What the snow keeps
// about its walker (last point, slow-down) is player 1's: player 2's is
// kept in MpState. (The picture of the snow is made at the end of the
// game's part: player 2's digging shows a frame later.)
static void controlSnow(SnowFloor* snow) {
    MpState* state = mpState();
    MarioActor* player2 = mpActivePlayer2();
    MpPlayerScope saved;
    TVec3f point;
    TVec2f lastPoint1;
    f32 resist1;
    u16 frames1;
    f32 radius = 0.0f;
    f32 amount;

    snow->SnowFloor::control();
    if (player2 == nullptr || !snow->calcLocalPoint(player2->mPosition, &point)) {
        if (state->snow2 == snow) {
            state->snow2 = nullptr;
        }
        return;
    }
    lastPoint1 = snow->mLastPlayerPoint;
    resist1 = snow->mWalkingResist;
    frames1 = snow->mResistFrames;
    if (state->snow2 != snow) {
        // First step on this snow: from here (digPlayerWalk's map place).
        state->snow2 = snow;
        state->snowPoint2[0] = (point.x + 1.0f) * 0.5f;
        state->snowPoint2[1] = 1.0f - (point.y + 1.0f) * 0.5f;
        state->snowResistFrames2 = 0;
    }
    snow->mLastPlayerPoint.x = state->snowPoint2[0];
    snow->mLastPlayerPoint.y = state->snowPoint2[1];
    snow->mWalkingResist = state->snowResist2;
    snow->mResistFrames = state->snowResistFrames2;

    mpEnterPlayer2(&saved);
    snow->digPlayerWalk(point);
    if (MR::isPlayerSwingAction()) {
        radius = SNOW_SWING_RADIUS;
        amount = SNOW_SWING_AMOUNT;
    } else if (MR::isPlayerHipDropLand()) {
        radius = SNOW_POUND_RADIUS;
        amount = SNOW_POUND_AMOUNT;
    }
    if (radius != 0.0f && snow->doErase(player2->mPosition, radius, amount)) {
        MR::startLevelSound(snow, "SE_OJ_LV_SNOW_ERASE");
    }
    mpLeavePlayer2(&saved);

    state->snowPoint2[0] = snow->mLastPlayerPoint.x;
    state->snowPoint2[1] = snow->mLastPlayerPoint.y;
    state->snowResist2 = snow->mWalkingResist;
    state->snowResistFrames2 = snow->mResistFrames;
    snow->mLastPlayerPoint = lastPoint1;
    snow->mWalkingResist = resist1;
    snow->mResistFrames = frames1;
}

kmWritePointer(0x8058B9F4, controlSnow);

/* --- strange rocks --------------------------------------------------------------- */

// Replaces LavaStrangeRock's waiting nerve's execute (one call of
// LavaStrangeRock::exeWait): most rocks do nothing in it; those that push
// the player away and those a flying player breaks do it for each player.
static void waitStrangeRock(const Nerve*, const Spine* spine) {
    LavaStrangeRock* rock = static_cast< LavaStrangeRock* >(spine->mExecutor);
    MpPlayerScope saved;

    rock->exeWait();
    if (rock->_90 != 0 && mpActivePlayer2() != nullptr && !MR::isDead(rock)) {
        mpEnterPlayer2(&saved);
        rock->exeWait();
        mpLeavePlayer2(&saved);
    }
}

kmBranch(0x801F4CE0, waitStrangeRock);  // LavaStrangeRockNrvWait::execute
