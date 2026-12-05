/* More hazards whose hit sensors only followed player 1 (areas.cpp has the
 * long hazards placed by their updateHitSensor).
 *
 * Electric rails (ElectricRail, ElectricRailMoving: the electric wires and
 * fences of Battlerock, Dreadnought, Good Egg's fortress, Ghostly's nest,
 * Toy Time's space station, Bubble Blast...) put their sensors, every frame
 * of their Wait nerve, at the point of the wire nearest player 1
 * (updateHitSensorPos reads MR::getPlayerCenterPos), stacked upwards on
 * tall fences: player 2 walked through them. Their updateHitSensorPos now
 * runs for both players and the sensors stay at the chosen player's point.
 *
 * mpHazardFollowsPlayer2 (areas.cpp uses it too) chooses that player: the
 * nearer one, but when both are close enough to touch the hazard, each in
 * turn (every other frame). With "the nearer one" only, two players
 * crossing a hazard together (Bowser's shock wave passing both, a fire bar
 * sweeping over both) left the farther one untouched for as long as the
 * nearer one stayed closer.
 */
#include "kamek.h"
#include "mp.hpp"
#include "Game/LiveActor/HitSensor.hpp"
#include "Game/LiveActor/LiveActor.hpp"
#include "Game/LiveActor/Spine.hpp"
#include "Game/MapObj/ElectricRail.hpp"
#include "Game/MapObj/ElectricRailMoving.hpp"
#include "Game/Util/ActorSensorUtil.hpp"
#include "Game/Util/PlayerUtil.hpp"

// How far a player's body sensor (radius 100) reaches, with a margin.
#define PLAYER_BODY_REACH 150.0f

// distance1/2: squared distances from each player's centre to where the
// hazard would put its sensor (of the given radius) for that player.
bool mpHazardFollowsPlayer2(const LiveActor* host, f32 radius, f32 distance1, f32 distance2) {
    f32 reach = radius + PLAYER_BODY_REACH;

    reach *= reach;
    if (distance1 < reach && distance2 < reach && host->mSpine != nullptr) {
        // The host's nerve step goes up by one a frame.
        return (host->mSpine->mStep & 1) != 0;
    }
    return distance2 < distance1;
}

// The squared distance from the current player's centre to the nearest of
// a rail's sensor points (one per fence height).
static f32 nearestSquared(const TVec3f* points, s32 count) {
    const TVec3f* center = MR::getPlayerCenterPos();
    f32 best = points[0].squared(*center);

    for (s32 i = 1; i < count; i++) {
        f32 distance = points[i].squared(*center);
        if (distance < best) {
            best = distance;
        }
    }
    return best;
}

// Replaces ElectricRail::exeWait's call of updateHitSensorPos. Runs it as
// player 2, then for player 1, and again as player 2 if player 2 is the one
// (cheaper than saving the points: rails are few).
static void placeElectricRail(ElectricRail* rail) {
    MpPlayerScope saved;
    f32 distance1;
    f32 distance2;

    if (mpActivePlayer2() == nullptr) {
        rail->updateHitSensorPos();
        return;
    }
    mpEnterPlayer2(&saved);
    rail->updateHitSensorPos();
    distance2 = nearestSquared(rail->_94, rail->mRailHeight);
    mpLeavePlayer2(&saved);

    rail->updateHitSensorPos();
    distance1 = nearestSquared(rail->_94, rail->mRailHeight);

    if (mpHazardFollowsPlayer2(rail, MR::getSensorWithIndex(rail, 0)->mRadius, distance1, distance2)) {
        mpEnterPlayer2(&saved);
        rail->updateHitSensorPos();
        mpLeavePlayer2(&saved);
    }
}

kmCall(0x801D5200, placeElectricRail);

// Replaces ElectricRailMoving::exeWait's call of updateHitSensorPos. Its
// sensors are on only while the player's nearest point of the wire is
// electrified (the electric segments run along it).
static void placeElectricRailMoving(ElectricRailMoving* rail) {
    MpPlayerScope saved;
    HitSensor* sensor = MR::getSensorWithIndex(rail, 0);
    bool on1;
    bool on2;
    f32 distance1;
    f32 distance2;

    if (mpActivePlayer2() == nullptr) {
        rail->updateHitSensorPos();
        return;
    }
    mpEnterPlayer2(&saved);
    rail->updateHitSensorPos();
    on2 = sensor->mValidByHost;
    distance2 = nearestSquared(rail->mSensorOffsets, rail->mStackHeight);
    mpLeavePlayer2(&saved);

    rail->updateHitSensorPos();
    on1 = sensor->mValidByHost;
    distance1 = nearestSquared(rail->mSensorOffsets, rail->mStackHeight);

    if (on2 && (!on1 || mpHazardFollowsPlayer2(rail, sensor->mRadius, distance1, distance2))) {
        mpEnterPlayer2(&saved);
        rail->updateHitSensorPos();
        mpLeavePlayer2(&saved);
    }
}

kmCall(0x801D786C, placeElectricRailMoving);
