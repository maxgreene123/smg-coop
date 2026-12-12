/* Scripted tests of the long hazards whose hit sensor follows a player
 * (hazards.cpp), debug builds only:
 *   python scripts/build.py -D MP_DEBUG -D MP_DEBUG_STAGE=Galaxy [-D MP_DEBUG_SCENARIO=N]
 *       -D MP_DEBUG_HAZARD [-D MP_DEBUG_HAZARD_WHO=1] [-D MP_DEBUG_HAZARD_ONLY=kind]
 * From t=1000 (t = frames since player 2 appeared), each kind of hazard the
 * stage has gets a 12-second turn: the one of that kind nearest player 1
 * but at least 1500 units from them is picked, and the test player (player
 * 2, or player 1 with MP_DEBUG_HAZARD_WHO=1) is held in its path for 10
 * seconds while the other player stays where they stand. Every 10 frames:
 * both players' life and whether the hazard's sensors touch each; then a
 * result line per hazard:
 *   [mp] hazard RESULT FireBar: held p2 touched 37 frames, hit 2 (life 3->1) | other touched 0, hit 0
 * Kinds (MP_DEBUG_HAZARD_ONLY): see enum HazardKind.
 *
 * MP_DEBUG_HAZARD_BOTH: the other player is held in the same hazard too,
 * 110 units beside the test player (two players in one hazard take turns:
 * both should be touched and hit). Back where they stood after each turn.
 * A turn's "down" counts the lives spent (deaths respawn.cpp caught).
 *
 * MP_DEBUG_HAZARD_SHOCK: Bowser's shock waves instead, in
 * KoopaBattleVs1Galaxy with MP_DEBUG_BOSS_X/Y/Z putting player 1 into the
 * fight. Once Bowser's first wave rolls, the test player is put on Bowser's
 * planet a quarter of the way round from Bowser, on the far side from the
 * other player, who is held in the air above the planet (a shock wave only
 * hits players on the ground); a new wave every 7 seconds while none rolls.
 */
#include "kamek.h"
#include "mp.hpp"

#ifdef MP_DEBUG
#ifdef MP_DEBUG_HAZARD
#include "Game/Boss/KoopaFunction.hpp"
#include "Game/LiveActor/AllLiveActorGroup.hpp"
#include "Game/LiveActor/HitSensor.hpp"
#include "Game/LiveActor/HitSensorInfo.hpp"
#include "Game/LiveActor/HitSensorKeeper.hpp"
#include "Game/Util/ActorSensorUtil.hpp"
#include "Game/LiveActor/LiveActor.hpp"
#include "Game/MapObj/FireBar.hpp"
#include "Game/MapObj/FirePressureRadiate.hpp"
#include "Game/MapObj/LavaGeyser.hpp"
#include "Game/MapObj/RainCloud.hpp"
#include "Game/Player/Mario.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Player/MarioHolder.hpp"
#include "Game/Util/ActorMovementUtil.hpp"
#include "Game/Util/DemoUtil.hpp"
#include "Game/Util/LiveActorUtil.hpp"
#include "Game/Util/MathUtil.hpp"
#include "Game/Util/RailUtil.hpp"
#include "Game/System/GameDataFunction.hpp"
#include <revolution/os.h>

#ifndef MP_DEBUG_HAZARD_WHO
#define MP_DEBUG_HAZARD_WHO 2
#endif
#define TEST_START 1000      // frames after player 2 appeared (past the intro)
#define TEST_WINDOW 720      // frames per hazard
#define TEST_HOLD 600        // ... of which the test player is held in its path
#define TEST_APART 1500.0f   // the hazard is at least this far from the other player
#define SHOCK_TEST_FRAMES 2400
#define SHOCK_WAVE_EVERY 420
#define VTABLE_UPDATE_HIT_SENSOR 20  // LiveActor's vtable entry (offset 0x50)

// Kinds of hazard, told apart by their updateHitSensor (US addresses) or,
// for the electric rails (no updateHitSensor of their own), their vtable.
enum HazardKind {
    HazardFireBar,
    HazardFireJet,  // FirePressureRadiate
    HazardLavaGeyser,
    HazardLavaProminence,  // LavaProminenceTriple / LavaProminenceEnvironment
    HazardSearchBeamer,
    HazardBeamGoRound,
    HazardSandstorm,
    HazardRainCloud,
    HazardFountain,
    HazardMechaKoopaMini,
    HazardElectricRail,
    HazardElectricRailMoving,
    HazardShockWave,
    HazardCrystalCage,  // CrystalCageMoving
    HazardFlameGun,
    HazardKindCount
};

static s32 hazardKind(const LiveActor* actor) {
    u32 vtable = *reinterpret_cast< const u32* >(actor);
    u32 update = reinterpret_cast< const u32* >(vtable)[VTABLE_UPDATE_HIT_SENSOR];

    switch (update) {
    case 0x801D9D18: return HazardFireBar;
    case 0x801DB4BC: return HazardFireJet;
    case 0x801F0E3C: return HazardLavaGeyser;
    case 0x801F3878: return HazardLavaProminence;
    case 0x8013C818: return HazardSearchBeamer;
    case 0x801B23AC: return HazardBeamGoRound;
    case 0x80220050: return HazardSandstorm;
    case 0x80219AFC: return HazardRainCloud;
    case 0x801DE9F4: return HazardFountain;
    case 0x8011E0C0: return HazardMechaKoopaMini;
    case 0x80063DEC: return HazardShockWave;
    case 0x801CC384: return HazardCrystalCage;
    case 0x801DC0C4: return HazardFlameGun;
    }
    if (vtable == 0x8057F338) {
        return HazardElectricRail;
    }
    if (vtable == 0x8057F68C) {
        return HazardElectricRailMoving;
    }
    return -1;
}

static const char* hazardName(s32 kind) {
    switch (kind) {
    case HazardFireBar: return "FireBar";
    case HazardFireJet: return "FirePressureRadiate";
    case HazardLavaGeyser: return "LavaGeyser";
    case HazardLavaProminence: return "LavaProminenceTriple";
    case HazardSearchBeamer: return "SearchBeamer";
    case HazardBeamGoRound: return "BeamGoRoundBeam";
    case HazardSandstorm: return "Sandstorm";
    case HazardRainCloud: return "RainCloud";
    case HazardFountain: return "FountainBig";
    case HazardMechaKoopaMini: return "MechanicKoopaMini";
    case HazardElectricRail: return "ElectricRail";
    case HazardElectricRailMoving: return "ElectricRailMoving";
    case HazardShockWave: return "KoopaShockWave";
    case HazardCrystalCage: return "CrystalCageMoving";
    case HazardFlameGun: return "FlameGun";
    }
    return "?";
}

// The test's state, in MpDebug::hazardTest.
struct HazardTest {
    LiveActor* chosen[HazardKindCount];  // the hazard picked per kind (shock test: the waves)
    u32 start;      // t of the first turn (0: not started)
    s32 kind;       // the kind having its turn, -1 none
    u16 touch[2];   // frames the hazard touched player 1 / 2 this turn
    u8 hits[2];     // life lost by player 1 / 2 this turn
    u8 life[2];     // life last frame
    u8 lifeStart[2];
    u8 downs[2];    // deaths caught by respawn.cpp this turn (a life spent)
    s32 lives[2];   // lives last frame (a respawn's pending flag can be set and
                    // cleared between two of the test's frames: counted by lives)
    TVec3f spot;    // the test player's feet (hazards that stay put)
    TVec3f hold;    // shock test: where the other player is held
    u32 waveFrame;  // shock test: t of the last wave started
};

// Fails to compile if the state outgrows MpDebug::hazardTest.
typedef char HazardTestFits[sizeof(HazardTest) <= sizeof(((MpDebug*)0)->hazardTest) ? 1 : -1];

static HazardTest* hazardTest() {
    return reinterpret_cast< HazardTest* >(mpState()->debug.hazardTest);
}

static MarioActor* player(s32 index) {
    return index == 0 ? MR::getMarioHolder()->getMarioActor() : mpState()->player2;
}

// Whether one of the hazard's sensors touched the player at the last
// sensor check (the sensors' contact lists last until the next check),
// with their body (their wide "eye" sensors touch everything nearby).
static bool touches(const LiveActor* hazard, const LiveActor* who) {
    HitSensorKeeper* keeper = hazard->mSensorKeeper;

    if (keeper == nullptr) {
        return false;
    }
    for (s32 i = 0; i < keeper->mSensorInfosSize; i++) {  // (mSensorCount is the room)
        HitSensor* sensor = keeper->mSensorInfos[i]->mSensor;
        for (s32 j = 0; j < sensor->mSensorCount; j++) {
            if (sensor->mSensors[j]->mHost == who && MR::isSensorPlayer(sensor->mSensors[j])) {
                return true;
            }
        }
    }
    return false;
}

// The distance from a player's centre to the nearest of the hazard's sensors.
static s32 sensorDistance(const LiveActor* hazard, const MarioActor* who) {
    HitSensorKeeper* keeper = hazard->mSensorKeeper;
    f32 best = 1.0e9f;

    if (keeper == nullptr) {
        return -1;
    }
    for (s32 i = 0; i < keeper->mSensorInfosSize; i++) {  // (mSensorCount is the room)
        f32 distance = keeper->mSensorInfos[i]->mSensor->mPosition.distance(who->_2A0);
        if (distance < best) {
            best = distance;
        }
    }
    return (s32)best;
}

// Put a player so that their centre (not their feet) is at a point.
static void holdCenterAt(MarioActor* who, const TVec3f& center) {
    TVec3f feet = center;
    feet -= who->_2A0;
    feet += who->mPosition;
    mpWarpPlayer(who, feet);
    // (A player on moving ground is carried back to it otherwise: the
    // BeamGoRound planet turns, and player 2 stayed 1000 off the beam.)
    who->getMario()->invalidateRelativePosition();
}

// MR::calcUpVec reads the model's base matrix: actors without a model (the
// electric rails) use their gravity instead.
static void upOf(const LiveActor* actor, TVec3f* up) {
    if (actor->getBaseMtx() != nullptr) {
        MR::calcUpVec(up, actor);
    } else {
        up->set(-actor->mGravity.x, -actor->mGravity.y, -actor->mGravity.z);
    }
}

// Where the test player goes for a hazard: true if it stays put (spot set
// once, at the start of the turn: the hazard sweeps over it), false if it
// follows the hazard (spot recomputed every frame). Spots are the player's
// centre.
static bool hazardSpot(s32 kind, LiveActor* hazard, TVec3f* spot) {
    TVec3f up;

    upOf(hazard, &up);
    switch (kind) {
    case HazardFireBar: {
        // Halfway along a stick of flames, at the flames' height, on the
        // side of the pivot away from the other player (the bar's point
        // nearest the other player is then never near the spot).
        FireBar* bar = static_cast< FireBar* >(hazard);
        s32 balls = bar->mFireBallCount / bar->mStickCount;
        TVec3f away = bar->mPosition;
        away -= player(2 - MP_DEBUG_HAZARD_WHO)->mPosition;
        away -= up * up.dot(away);
        if (MR::normalizeOrZero(&away)) {  // true: it was zero
            away = bar->_94;
        }
        *spot = bar->mPosition;
        *spot += away * (bar->mStickDistance + 50.0f * (balls - 1));
        *spot += up * 50.0f;
        return true;
    }
    case HazardFireJet: {
        // Halfway along the jet (500 long when fully out).
        FirePressureRadiate* jet = static_cast< FirePressureRadiate* >(hazard);
        TVec3f direction(jet->mRadiateMtx.mMtx[0][0], jet->mRadiateMtx.mMtx[1][0], jet->mRadiateMtx.mMtx[2][0]);
        spot->set(jet->mRadiateMtx.mMtx[0][3], jet->mRadiateMtx.mMtx[1][3], jet->mRadiateMtx.mMtx[2][3]);
        *spot += direction * 275.0f;
        return false;
    }
    case HazardLavaGeyser: {
        // In the column, 400 above its base.
        LavaGeyser* geyser = static_cast< LavaGeyser* >(hazard);
        *spot = geyser->mPosition;
        *spot += geyser->_A0 * 400.0f;
        return true;
    }
    case HazardLavaProminence:
        // Its sensor runs round a ring of falling lava, in the parts that
        // hurt: follow where it is (put there for the nearer player).
        *spot = hazard->getSensor("attack")->mPosition;
        return false;
    case HazardSearchBeamer:
        // In front of its "up" (it hangs from walls and ceilings and beams
        // out at players within 700-2000, its territory).
        *spot = hazard->mPosition;
        *spot += up * 500.0f;
        return true;
    case HazardBeamGoRound:
        // On the beam where its sensor is (placed at the beam's point
        // nearest the nearer player): then it is the held player's point.
        // (Its middle, up * 1350 from its base, missed the beam by 1100.)
        *spot = hazard->getSensor("beam")->mPosition;
        return false;
    case HazardSandstorm:
        *spot = hazard->mPosition;
        *spot += up * 150.0f;
        return false;
    case HazardRainCloud: {
        RainCloud* cloud = static_cast< RainCloud* >(hazard);
        *spot = cloud->mPosition;
        *spot += cloud->mGravity * (cloud->mRainLength * 0.5f);
        return false;
    }
    case HazardFountain:
        *spot = hazard->mPosition;
        *spot += up * 300.0f;
        return true;
    case HazardMechaKoopaMini: {
        TVec3f front;
        MR::calcFrontVec(&front, hazard);
        *spot = hazard->mPosition;
        *spot += up * 100.0f;
        *spot += front * 150.0f;
        return false;
    }
    case HazardCrystalCage:
        // In the cage as it moves along its rail.
        *spot = hazard->mPosition;
        *spot += up * 100.0f;
        return false;
    case HazardFlameGun: {
        // In its flame: in front of it, along its front.
        TVec3f front;
        MR::calcFrontVec(&front, hazard);
        *spot = hazard->mPosition;
        *spot += front * 300.0f;
        return false;
    }
    case HazardElectricRail:
    case HazardElectricRailMoving:
        // The middle of the wire.
        MR::calcRailPosAtCoord(spot, hazard, MR::getRailTotalLength(hazard) * 0.5f);
        return true;
    }
    *spot = hazard->mPosition;
    return true;
}

// Per kind, the hazard nearest the other player but at least
// TEST_APART from them (else the farthest).
static void chooseHazards(HazardTest* test, const MarioActor* other) {
    AllLiveActorGroup* group = MR::getAllLiveActorGroup();
    f32 best[HazardKindCount];
    bool apart[HazardKindCount];

    for (s32 k = 0; k < HazardKindCount; k++) {
        test->chosen[k] = nullptr;
        best[k] = 0.0f;
        apart[k] = false;
    }
    for (s32 i = 0; i < group->getObjNum(); i++) {
        LiveActor* actor = group->getActor(i);
        s32 kind = hazardKind(actor);
        f32 distance;
        bool far;

        if (kind < 0 || kind == HazardShockWave) {  // dead ones too: prominences wait dead
            continue;
        }
        // No hit sensor: scenery, not a hazard. LavaProminenceEnvironment is
        // LavaProminenceTriple's class (same vtable) without its "attack"
        // sensor: hazardSpot read that sensor's position through null.
        if (actor->mSensorKeeper == nullptr) {
            continue;
        }
        distance = actor->mPosition.distance(other->mPosition);
        far = distance >= TEST_APART;
        if (test->chosen[kind] == nullptr || (far && (!apart[kind] || distance < best[kind])) ||
            (!far && !apart[kind] && distance > best[kind])) {
            test->chosen[kind] = actor;
            best[kind] = distance;
            apart[kind] = far;
        }
    }
    for (s32 k = 0; k < HazardKindCount; k++) {
        if (test->chosen[k] != nullptr) {
            OSReport("[mp] hazard: %s %p at (%d %d %d), %d from the other player\n", hazardName(k), test->chosen[k],
                     (int)test->chosen[k]->mPosition.x, (int)test->chosen[k]->mPosition.y,
                     (int)test->chosen[k]->mPosition.z, (int)best[k]);
        }
    }
}

// The n-th kind the stage has (in enum order), or -1.
static s32 nthKind(const HazardTest* test, u32 n) {
    for (s32 k = 0; k < HazardKindCount; k++) {
#ifdef MP_DEBUG_HAZARD_ONLY
        if (k != MP_DEBUG_HAZARD_ONLY) {
            continue;
        }
#endif
        if (test->chosen[k] != nullptr) {
            if (n == 0) {
                return k;
            }
            n--;
        }
    }
    return -1;
}

// Both players' touches and life lost, every frame of a turn.
// One player's frame: touched by the hazard or not, life lost, death.
// A player's lives: the game's for player 1, lives.cpp's for player 2.
static s32 livesOf(s32 i) {
    return i == 0 ? GameDataFunction::getPlayerLeft() : mpState()->player2Lives;
}

static void countPlayer(HazardTest* test, s32 i, bool touched) {
    MarioActor* who = player(i);
    s32 lives = livesOf(i);

    if (touched) {
        test->touch[i]++;
    }
    if (who->mHealth < test->life[i]) {
        test->hits[i] += test->life[i] - who->mHealth;
    }
    if (lives < test->lives[i]) {
        test->downs[i] += test->lives[i] - lives;
    }
    test->lives[i] = lives;
    test->life[i] = who->mHealth;
}

static void countHits(HazardTest* test, const LiveActor* hazard) {
    for (s32 i = 0; i < 2; i++) {
        countPlayer(test, i, touches(hazard, player(i)));
    }
}

static void startCounting(HazardTest* test) {
    for (s32 i = 0; i < 2; i++) {
        test->touch[i] = 0;
        test->hits[i] = 0;
        test->downs[i] = 0;
        test->lives[i] = livesOf(i);
        test->life[i] = player(i)->mHealth;
        test->lifeStart[i] = test->life[i];
    }
}

static void logTurn(u32 t, const char* what, const LiveActor* hazard) {
    MarioActor* p1 = player(0);
    MarioActor* p2 = player(1);

    OSReport("[mp] hazard t=%u %s: p1 life %u touch %d sensor %d away (%d %d %d) | p2 life %u touch %d sensor %d away "
             "(%d %d %d) ground %d\n",
             t, what, p1->mHealth, touches(hazard, p1), sensorDistance(hazard, p1), (int)p1->mPosition.x,
             (int)p1->mPosition.y, (int)p1->mPosition.z, p2->mHealth, touches(hazard, p2), sensorDistance(hazard, p2),
             (int)p2->mPosition.x, (int)p2->mPosition.y, (int)p2->mPosition.z, p2->getMovementStates()._1);
}

static void logResult(const HazardTest* test, const char* what) {
    s32 held = MP_DEBUG_HAZARD_WHO - 1;
    s32 other = 1 - held;

    OSReport("[mp] hazard RESULT %s: held p%d touched %u frames, hit %u, down %u (life %u->%u) | other p%d touched %u, "
             "hit %u, down %u (life %u->%u)\n",
             what, held + 1, test->touch[held], test->hits[held], test->downs[held], test->lifeStart[held],
             test->life[held], other + 1, test->touch[other], test->hits[other], test->downs[other],
             test->lifeStart[other], test->life[other]);
}

#ifdef MP_DEBUG_HAZARD_BOTH
#define BOTH_APART 110.0f  // the other player's centre, beside the held one's (the players keep 80 apart)

// MP_DEBUG_HAZARD_BOTH: the other player held in the same hazard, beside the
// held one, across the line from the hazard's centre to the spot (a fire
// bar sweeps over one, then the other).
static void holdBeside(MarioActor* who, const LiveActor* hazard, const TVec3f& spot) {
    TVec3f up;
    TVec3f out = spot;
    TVec3f side;

    upOf(hazard, &up);
    out -= hazard->mPosition;
    side.set(up.y * out.z - up.z * out.y, up.z * out.x - up.x * out.z, up.x * out.y - up.y * out.x);
    if (MR::normalizeOrZero(&side)) {  // true: it was zero (out along up)
        side.set(up.y, -up.x, 0.0f);
        if (MR::normalizeOrZero(&side)) {
            side.set(0.0f, up.z, -up.y);
            MR::normalizeOrZero(&side);
        }
    }
    holdCenterAt(who, spot + side * BOTH_APART);
}
#endif

#ifndef MP_DEBUG_HAZARD_SHOCK
static void testHazards(HazardTest* test, u32 t) {
    MarioActor* held = player(MP_DEBUG_HAZARD_WHO - 1);
    MarioActor* other = player(2 - MP_DEBUG_HAZARD_WHO);
    u32 local;
    u32 step;
    LiveActor* hazard;
    TVec3f spot;

    if (test->start == 0) {
        if (t < TEST_START || MR::isDemoActive() || !other->getMovementStates()._1) {
            return;
        }
        chooseHazards(test, other);
        test->hold = other->mPosition;  // MP_DEBUG_HAZARD_BOTH: where the other goes back to
        test->start = t;
        test->kind = -1;
    }
    local = t - test->start;
    step = local % TEST_WINDOW;
    if (step == 0) {
        test->kind = nthKind(test, local / TEST_WINDOW);
        if (test->kind < 0) {
            if (local / TEST_WINDOW > 0 && nthKind(test, local / TEST_WINDOW - 1) >= 0) {
                OSReport("[mp] hazard t=%u: all hazards tested\n", t);
                mpDebugTestDone("hazard");
            } else if (local == 0) {
                mpDebugTestDone("hazard");  // none in this stage
            }
            return;
        }
        startCounting(test);
        hazardSpot(test->kind, test->chosen[test->kind], &test->spot);
        OSReport("[mp] hazard t=%u (frame %u): %s %p, p%d held at (%d %d %d)\n", t, mpState()->debug.frame,
                 hazardName(test->kind), test->chosen[test->kind], MP_DEBUG_HAZARD_WHO, (int)test->spot.x,
                 (int)test->spot.y, (int)test->spot.z);
    }
    if (test->kind < 0) {
        return;
    }
    hazard = test->chosen[test->kind];
    countHits(test, hazard);
    if (step < TEST_HOLD) {
        if (!hazardSpot(test->kind, hazard, &spot)) {
            test->spot = spot;
        }
        holdCenterAt(held, test->spot);
#ifdef MP_DEBUG_HAZARD_BOTH
        holdBeside(other, hazard, test->spot);
#endif
    }
    if (step % 10 == 0 && step < TEST_HOLD + 60) {
        logTurn(t, hazardName(test->kind), hazard);
    }
    if (step == TEST_HOLD + 60) {
        logResult(test, hazardName(test->kind));
#ifdef MP_DEBUG_HAZARD_BOTH
        mpWarpPlayer(other, test->hold);
#endif
        mpWarpBeside(held, other);
    }
}
#else
#define KOOPA_SHOCK_WAVE_KOOPA 0x8C  // KoopaShockWave::mKoopa
#define KOOPA_SHOCK_WAVE_ANGLE 0x90  // KoopaShockWave::mAngle

static const Koopa* waveKoopa(const LiveActor* wave) {
    return *reinterpret_cast< Koopa* const* >(reinterpret_cast< const u8* >(wave) + KOOPA_SHOCK_WAVE_KOOPA);
}

static f32 waveAngle(const LiveActor* wave) {
    return *reinterpret_cast< const f32* >(reinterpret_cast< const u8* >(wave) + KOOPA_SHOCK_WAVE_ANGLE);
}

static void findWaves(HazardTest* test) {
    AllLiveActorGroup* group = MR::getAllLiveActorGroup();
    s32 count = 0;

    for (s32 i = 0; i < group->getObjNum() && count < HazardKindCount; i++) {
        LiveActor* actor = group->getActor(i);
        if (hazardKind(actor) == HazardShockWave) {
            test->chosen[count++] = actor;
        }
    }
    OSReport("[mp] hazard: %d shock waves\n", count);
}

static LiveActor* rollingWave(const HazardTest* test) {
    for (s32 i = 0; i < HazardKindCount && test->chosen[i] != nullptr; i++) {
        if (!MR::isDead(test->chosen[i])) {
            return test->chosen[i];
        }
    }
    return nullptr;
}

static void testShockWaves(HazardTest* test, u32 t) {
    MarioActor* held = player(MP_DEBUG_HAZARD_WHO - 1);
    MarioActor* other = player(2 - MP_DEBUG_HAZARD_WHO);
    LiveActor* wave;
    u32 local;

    if (test->chosen[0] == nullptr) {
        findWaves(test);
        if (test->chosen[0] == nullptr) {
            test->start = 0xFFFFFFFF;  // none: no test
            return;
        }
    }
    wave = rollingWave(test);
    if (test->start == 0) {
        // Bowser's first wave: the fight is on, Bowser is on his planet.
        if (wave == nullptr || MR::isDemoActive()) {
            return;
        }
        const Koopa* koopa = waveKoopa(wave);
        const TVec3f& center = KoopaFunction::getPlanetCenterPos(koopa);
        f32 radius = KoopaFunction::getPlanetRadius(koopa);
        TVec3f pole = reinterpret_cast< const LiveActor* >(koopa)->mPosition;
        TVec3f away;
        TVec3f side;

        pole -= center;
        MR::normalizeOrZero(&pole);
        // The other player's direction from the centre, then the opposite
        // direction across Bowser's pole: a quarter of the way round from
        // Bowser, far from the other player.
        away = other->mPosition;
        away -= center;
        MR::normalizeOrZero(&away);
        side = away;
        side -= pole * pole.dot(away);
        side *= -1.0f;
        if (side.squared() < 0.01f) {
            side.set(pole.y, -pole.x, 0.0f);
        }
        MR::normalizeOrZero(&side);
        test->spot = center;
        test->spot += side * (radius + 150.0f);
        test->hold = center;
        test->hold += away * (radius + 500.0f);
        test->start = t;
        test->waveFrame = t;
        startCounting(test);
        OSReport("[mp] hazard t=%u: shock wave test: planet (%d %d %d) radius %d, Bowser (%d %d %d); p%d to (%d %d %d), "
                 "the other held at (%d %d %d)\n",
                 t, (int)center.x, (int)center.y, (int)center.z, (int)radius,
                 (int)reinterpret_cast< const LiveActor* >(koopa)->mPosition.x,
                 (int)reinterpret_cast< const LiveActor* >(koopa)->mPosition.y,
                 (int)reinterpret_cast< const LiveActor* >(koopa)->mPosition.z, MP_DEBUG_HAZARD_WHO, (int)test->spot.x,
                 (int)test->spot.y, (int)test->spot.z, (int)test->hold.x, (int)test->hold.y, (int)test->hold.z);
    }
    if (test->start == 0xFFFFFFFF) {
        return;
    }
    local = t - test->start;
    if (local > SHOCK_TEST_FRAMES) {
        return;
    }
    // The test player on the planet (again every 10 seconds, in case a
    // hit knocked them off their spot), the other in the air.
    if (local % 600 == 0) {
        mpWarpPlayer(held, test->spot);
    }
    mpWarpPlayer(other, test->hold);
    if (wave == nullptr && t - test->waveFrame >= SHOCK_WAVE_EVERY && !MR::isDemoActive()) {
        test->chosen[0]->appear();
        test->waveFrame = t;
        OSReport("[mp] hazard t=%u: shock wave %p started\n", t, test->chosen[0]);
    }
    if (wave != nullptr) {
        test->waveFrame = t;  // the next one 7 seconds after this one ends
    }
    for (s32 i = 0; i < 2; i++) {
        bool touched = false;
        for (s32 w = 0; w < HazardKindCount && test->chosen[w] != nullptr; w++) {
            touched = touched || touches(test->chosen[w], player(i));
        }
        countPlayer(test, i, touched);
    }
    if (local % 10 == 0 && wave != nullptr) {
        OSReport("[mp] hazard t=%u wave angle %d:", t, (int)waveAngle(wave));
        logTurn(t, "shock wave", wave);
    }
    if (local % 120 == 0) {
        logTurn(t, "shock test", test->chosen[0]);
    }
    if (local == SHOCK_TEST_FRAMES) {
        logResult(test, "KoopaShockWave");
        mpDebugTestDone("hazard");
    }
}
#endif
#endif

void mpHazardDebugFrame() {
#ifdef MP_DEBUG_HAZARD
    MpState* state = mpState();
    HazardTest* test = hazardTest();
    u32 t = state->debug.stageFrames;

    // A new stage: start again.
    if (t == 1) {
        u32* words = state->debug.hazardTest;
        for (u32 i = 0; i < sizeof(state->debug.hazardTest) / sizeof(u32); i++) {
            words[i] = 0;
        }
        test->kind = -1;
    }
    if (mpActivePlayer2() == nullptr) {
        return;
    }
#ifdef MP_DEBUG_HAZARD_SHOCK
    testShockWaves(test, t);
#else
    testHazards(test, t);
#endif
#endif
}
#endif
