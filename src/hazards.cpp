/* Hazards that only looked at player 1.
 *
 * Long hazards and electric rails keep one hit sensor (or one stack of
 * them) and move it, every frame, to the point nearest "the player": player
 * 2 touching them anywhere else was never hit. Their own placement code now
 * runs for each player (player 2 as "the player": interaction.cpp's scope)
 * and one result stays: the nearer player's, or each player's in turn
 * (every other frame) when both are close enough to touch. With "the
 * nearer one" alone, two players crossing a hazard together (Bowser's
 * shock wave passing both, a fire bar sweeping over both) left the farther
 * one untouched for as long as the nearer one stayed closer.
 *
 * Black holes stopped swallowing after a respawn.
 */
#include "kamek.h"
#include "mp.hpp"
#include "Game/LiveActor/HitSensor.hpp"
#include "Game/LiveActor/LiveActor.hpp"
#include "Game/LiveActor/Spine.hpp"
#include "Game/MapObj/ElectricRail.hpp"
#include "Game/MapObj/ElectricRailMoving.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Player/MarioHolder.hpp"
#include "Game/Util/ActorSensorUtil.hpp"
#include "Game/Util/PlayerUtil.hpp"

/* --- which player a hazard follows --------------------------------------- */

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

/* --- long hazards ---------------------------------------------------------- */

/* Long hazards (fire bars, flame guns, lava geysers and prominences, fire
 * jets, rotating and searching beams, Bowser's shock waves, sandstorms,
 * fountains, rain clouds, Mecha-Bowser minis' fire, moving crystal cages)
 * move their one hit sensor, every frame, to the point of the hazard
 * nearest player 1 (their updateHitSensor reads MR::getPlayerPos): player 2
 * touching them anywhere else was never hit. The game's updateHitSensor now
 * runs for player 1, then as player 2, and the nearer result stays, or
 * each in turn when both touch (mpHazardFollowsPlayer2 above).
 * They only place the sensor, and FlameGun/Sandstorm its radius.
 */
#define VTABLE_UPDATE_HIT_SENSOR 20  // LiveActor's vtable entry (offset 0x50)

static void updateHitSensor(LiveActor* host, HitSensor* sensor);

// Replaces HitSensorInfo::update's (virtual) call of the host's
// updateHitSensor, for sensors placed by their host: every such sensor,
// every frame. All but the hazards whose updateHitSensor follows player 1
// (US addresses), while player 2 plays, go straight on to the game's
// function (no stack frame; updateHitSensor is defined after this so that
// it is called, not inlined).
static void updateHitSensorQuick(LiveActor* host, HitSensor* sensor) {
    const MpState* state = mpState();

    if (state->player2 != nullptr && !state->player2Parked) {
        switch ((*reinterpret_cast< u32* const* >(host))[VTABLE_UPDATE_HIT_SENSOR]) {
        case 0x80063DEC:  // KoopaShockWave
        case 0x8007F468:  // TombSpider (Tarantox: every sensor at the player's depth)
        case 0x8011E0C0:  // MechanicKoopaMini (fire)
        case 0x8013C818:  // SearchBeamer
        case 0x801B23AC:  // BeamGoRoundBeam
        case 0x801CC384:  // CrystalCageMoving
        case 0x801D9D18:  // FireBar
        case 0x801DB4BC:  // FirePressureRadiate
        case 0x801DC0C4:  // FlameGun
        case 0x801DE9F4:  // FountainBig
        case 0x801E2D0C:  // GravityLightRoad (the light a player falls through on Bowser's last planets)
        case 0x801F0E3C:  // LavaGeyser
        case 0x801F3878:  // LavaProminenceTriple
        case 0x80219AFC:  // RainCloud
        case 0x80220050:  // Sandstorm
            updateHitSensor(host, sensor);
            return;
        }
    }
    host->updateHitSensor(sensor);
}

kmCall(0x80163A5C, updateHitSensorQuick);

// Such a hazard's sensor, while player 2 plays: where the game puts it for
// player 1, then for player 2.
static void updateHitSensor(LiveActor* host, HitSensor* sensor) {
    MpPlayerScope saved;
    TVec3f position1;
    f32 radius1;
    f32 distance1;
    f32 distance2;

    host->updateHitSensor(sensor);
    position1 = sensor->mPosition;
    radius1 = sensor->mRadius;
    distance1 = position1.squared(*MR::getPlayerCenterPos());

    mpEnterPlayer2(&saved);
    host->updateHitSensor(sensor);
    distance2 = sensor->mPosition.squared(*MR::getPlayerCenterPos());
    mpLeavePlayer2(&saved);

    if (!mpHazardFollowsPlayer2(host, radius1 > sensor->mRadius ? radius1 : sensor->mRadius, distance1, distance2)) {
        sensor->mPosition = position1;
        sensor->mRadius = radius1;
    }
}

/* --- electric rails ------------------------------------------------------- */

/* Electric rails (ElectricRail, ElectricRailMoving: the electric wires and
 * fences of Battlerock, Dreadnought, Good Egg's fortress, Ghostly's nest,
 * Toy Time's space station, Bubble Blast...) put their sensors, every frame
 * of their Wait nerve, at the point of the wire nearest player 1
 * (updateHitSensorPos reads MR::getPlayerCenterPos), stacked upwards on
 * tall fences: player 2 walked through them. Their updateHitSensorPos now
 * runs for both players and the sensors stay at the chosen player's point.
 */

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

/* --- black holes ----------------------------------------------------------- */

// Black holes: one that swallows a player switches to its "demo" state
// (only a sound) and never swallows anything again, which in one player is
// the end (the miss restarts the stage). With a respawn (respawn.cpp) the
// stage goes on, so it does so only when the swallowed player really
// entered the game's black hole miss. Replaces BlackHole::attackSensor's
// MR::isSensorPlayer, asked once a sensor was swallowed.
static bool isSwallowedForGood(const HitSensor* sensor) {
    MpState* state = mpState();
    LiveActor* host;

    if (!MR::isSensorPlayer(sensor)) {
        return false;
    }
    host = sensor->mHost;
    if (state->player2 == nullptr || (host != state->player2 && host != MR::getMarioHolder()->getMarioActor())) {
        return true;
    }
    return host->isNerve(&NrvMarioActor::MarioActorNrvGameOverBlackHole::sInstance);
}

kmCall(0x801B8150, isSwallowedForGood);
