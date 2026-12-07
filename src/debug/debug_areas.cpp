/* Scripted tests for areas.cpp and the air meter (debug builds only):
 *   -D MP_DEBUG -D MP_DEBUG_STAGE=... -D MP_DEBUG_AREAS=N
 *   1  death floor: player 2's floor check on a "Death" floor kills player
 *      2 (respawn), not player 1                        (EggStarGalaxy)
 *   2  a switch area turns on with only player 2 inside (EggStarGalaxy)
 *   3  a black hole swallows player 2, then player 1, and stays active
 *      after each respawn                               (EggStarGalaxy)
 *   4  a flip panel and a collapsing tile react to player 2 standing on
 *      them                                             (EggStarGalaxy)
 *   5  an invisible wall (CollisionArea) pushes player 2 out
 *                                                       (HellProminenceGalaxy)
 *   6  a fire bar hurts player 2 standing in it away from player 1
 *                                    (HellProminenceGalaxy, KoopaBattleVs1Galaxy)
 *   7  player 2's air meter shows and drains under water (HeavenlyBeachGalaxy)
 *      (-D MP_DEBUG_AREAS_BOTH: player 1 goes under water too)
 * Each logs "[mp] areas ..." lines saying what to expect.
 */
#include "kamek.h"
#include "mp.hpp"

#if defined(MP_DEBUG) && defined(MP_DEBUG_AREAS)
#include "Game/AreaObj/AreaForm.hpp"
#include "Game/AreaObj/AreaObj.hpp"
#include "Game/AreaObj/CollisionArea.hpp"
#include "Game/LiveActor/LiveActor.hpp"
#include "Game/LiveActor/Spine.hpp"
#include "Game/MapObj/FireBar.hpp"
#include "Game/Player/Mario.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Player/MarioHolder.hpp"
#include "Game/Player/MarioSwim.hpp"
#include "Game/Screen/MarioSubMeter.hpp"
#include "Game/Screen/SubMeterLayout.hpp"
#include "Game/Util/AreaObjUtil.hpp"
#include "Game/Util/GravityUtil.hpp"
#include "Game/Util/LayoutUtil.hpp"
#include "Game/Util/LiveActorUtil.hpp"
#include "Game/Util/PlayerUtil.hpp"
#include <revolution/os.h>

#define AREAS_TEST_START 1000
#define BLACK_HOLE_WAIT 0x806A0500  // NrvBlackHole::BlackHoleNrvWait::sInstance
#define BLACK_HOLE_DEMO 0x806A0504  // NrvBlackHole::BlackHoleNrvDemo::sInstance
#define FLOOR_CODE_DEATH 1

static MpAreasDebug* areasDebug() {
    return &mpState()->debug.areas;
}

typedef void (*InitFunction)(void* object, const JMapInfoIter& iter);

static void record(void* object, bool second) {
    MpAreasDebug* debug = areasDebug();

    if (!second && debug->count < MP_DEBUG_AREAS_MAX) {
        debug->objects[debug->count++] = object;
    } else if (second && debug->count2 < MP_DEBUG_AREAS_MAX) {
        debug->objects2[debug->count2++] = object;
    }
}

// The objects' vtable entries for init: the original init (US address),
// then remember the object if this test looks at its kind.
#if MP_DEBUG_AREAS == 2
static void initSwitchArea(void* area, const JMapInfoIter& iter) {
    reinterpret_cast< InitFunction >(0x80025718)(area, iter);
    record(area, false);
}

kmWritePointer(0x80551558, initSwitchArea);
#endif
#if MP_DEBUG_AREAS == 3
static void initBlackHole(void* hole, const JMapInfoIter& iter) {
    reinterpret_cast< InitFunction >(0x801B7D14)(hole, iter);
    record(hole, false);
}

kmWritePointer(0x8057BDD0, initBlackHole);
#endif
#if MP_DEBUG_AREAS == 4
static void initFlipPanel(void* panel, const JMapInfoIter& iter) {
    reinterpret_cast< InitFunction >(0x801DCD04)(panel, iter);
    record(panel, false);
}

static void initCollapsePlane(void* tile, const JMapInfoIter& iter) {
    reinterpret_cast< InitFunction >(0x801C9E88)(tile, iter);
    record(tile, true);
}

kmWritePointer(0x805803F4, initFlipPanel);
kmWritePointer(0x8057DDE8, initCollapsePlane);
#endif
#if MP_DEBUG_AREAS == 5
static void initCollisionArea(void* area, const JMapInfoIter& iter) {
    reinterpret_cast< InitFunction >(0x80020628)(area, iter);
    record(area, false);
}

kmWritePointer(0x80550E30, initCollisionArea);
#endif
#if MP_DEBUG_AREAS == 6
static void initFireBar(void* bar, const JMapInfoIter& iter) {
    reinterpret_cast< InitFunction >(0x801D98C8)(bar, iter);
    record(bar, false);
}

kmWritePointer(0x8057FB38, initFireBar);
#endif
#if MP_DEBUG_AREAS == 7
static void initWaterArea(void* area, const JMapInfoIter& iter) {
    reinterpret_cast< InitFunction >(0x80025D5C)(area, iter);
    record(area, false);
}

kmWritePointer(0x805515E8, initWaterArea);
#endif

void mpDebugAreasSceneEnd() {
    MpAreasDebug* debug = areasDebug();

    debug->count = 0;
    debug->count2 = 0;
    debug->target = nullptr;
}

// A point inside an area: its form's position, or a little above or below
// it (0, +100, -100, +200, -200 ... units).
static bool insidePoint(const AreaObj* area, TVec3f* pos) {
    TVec3f base;

    if (area->mFormType == AreaForm::Type_Sphere) {
        MR::calcSpherePos(&base, area);
    } else if (area->mFormType == AreaForm::Type_Cylinder) {
        MR::calcCylinderCenterPos(&base, area);
    } else {
        MR::calcCubePos(area, &base);
    }
    for (s32 i = 0; i < 9; i++) {
        *pos = base;
        pos->y += 100.0f * ((i + 1) / 2) * ((i & 1) ? 1.0f : -1.0f);
        if (area->isInVolume(*pos)) {
            return true;
        }
    }
    return false;
}

static void logPlayers(u32 t, const char* what) {
    MpState* state = mpState();
    MarioActor* p1 = MR::getMarioHolder()->getMarioActor();
    MarioActor* p2 = state->player2;

    OSReport("[mp] areas t=%u %s | p1 (%d %d %d) life %u pending %d | p2 (%d %d %d) life %u pending %d\n", t, what,
             (int)p1->mPosition.x, (int)p1->mPosition.y, (int)p1->mPosition.z, p1->mHealth, state->respawnPending[0],
             (int)p2->mPosition.x, (int)p2->mPosition.y, (int)p2->mPosition.z, p2->mHealth, state->respawnPending[1]);
}

#if MP_DEBUG_AREAS == 1
// 1: player 2's Mario runs its floor check on a Death floor.
static void testDeathFloor(u32 t, MarioActor* p2) {
    if (t == AREAS_TEST_START) {
        Mario* mario = p2->getMario();
        bool killed;

        mario->_960 = FLOOR_CODE_DEATH;
        killed = mario->damageFloorCheck();
        OSReport("[mp] areas: player 2 on a Death floor: check says %d\n", killed);
    }
    if (t >= AREAS_TEST_START && t < AREAS_TEST_START + 120 && t % 20 == 0) {
        logPlayers(t, "death floor (expect: p2 respawned, p1 untouched)");
    }
}

#elif MP_DEBUG_AREAS == 2
// 2: player 2 inside a one-shot switch area, player 1 elsewhere.
static void testSwitchArea(u32 t, MarioActor* p2) {
    MpAreasDebug* debug = areasDebug();
    AreaObj* area = static_cast< AreaObj* >(debug->target);
    TVec3f pos;

    if (t == AREAS_TEST_START) {
        for (u32 i = 0; i < debug->count && debug->target == nullptr; i++) {
            AreaObj* candidate = static_cast< AreaObj* >(debug->objects[i]);
            bool oneShot = candidate->mObjArg0 == -1 && candidate->mObjArg1 == -1 && candidate->mObjArg2 == -1;

            OSReport("[mp] areas: switch area %u %p arg0 %ld arg1 %ld arg2 %ld valid A %d on %d B %d\n", i, candidate,
                     candidate->mObjArg0, candidate->mObjArg1, candidate->mObjArg2, candidate->isValidSwitchA(),
                     candidate->isValidSwitchA() && candidate->isOnSwitchA(), candidate->isValidSwitchB());
            if (oneShot && candidate->isValidSwitchA() && !candidate->isOnSwitchA() && !candidate->isValidSwitchB() &&
                insidePoint(candidate, &pos) && !candidate->isInVolume(*MR::getPlayerPos())) {
                debug->target = candidate;
            }
        }
        OSReport("[mp] areas: chose switch area %p\n", debug->target);
    }
    if (area == nullptr) {
        return;
    }
    if (t >= AREAS_TEST_START && t < AREAS_TEST_START + 30 && insidePoint(area, &pos)) {
        mpWarpPlayer(p2, pos);
    }
    if (t >= AREAS_TEST_START && t < AREAS_TEST_START + 90 && t % 10 == 0) {
        OSReport("[mp] areas t=%u switch area %p: p2 inside %d, p1 inside %d, switch A on %d (expect 1)\n", t, area,
                 area->isInVolume(p2->mPosition), area->isInVolume(*MR::getPlayerPos()), area->isOnSwitchA());
    }
}

#elif MP_DEBUG_AREAS == 3
// 3: player 2, then player 1, into a black hole.
static void testBlackHole(u32 t, MarioActor* p2) {
    MpAreasDebug* debug = areasDebug();
    LiveActor* hole = static_cast< LiveActor* >(debug->target);

    if (t == AREAS_TEST_START) {
        for (u32 i = 0; i < debug->count && debug->target == nullptr; i++) {
            LiveActor* candidate = static_cast< LiveActor* >(debug->objects[i]);
            if (!MR::isDead(candidate)) {
                debug->target = candidate;
            }
        }
        OSReport("[mp] areas: %u black holes, chose %p\n", debug->count, debug->target);
        hole = static_cast< LiveActor* >(debug->target);
    }
    if (hole == nullptr) {
        return;
    }
    if (t >= AREAS_TEST_START && t < AREAS_TEST_START + 5) {
        mpWarpPlayer(p2, hole->mPosition);
    }
    if (t >= AREAS_TEST_START + 300 && t < AREAS_TEST_START + 305) {
        mpWarpPlayer(MR::getMarioHolder()->getMarioActor(), hole->mPosition);
    }
    if (t >= AREAS_TEST_START && t < AREAS_TEST_START + 600 && t % 30 == 0) {
        u32 nerve = reinterpret_cast< u32 >(hole->mSpine->mCurrNerve);
        OSReport("[mp] areas t=%u black hole nerve %s (expect wait)\n", t,
                 nerve == BLACK_HOLE_WAIT ? "wait" : nerve == BLACK_HOLE_DEMO ? "demo" : "other");
        logPlayers(t, "black hole");
    }
}

#elif MP_DEBUG_AREAS == 4
// 4: player 2 dropped onto a flip panel (t+0) then onto a collapsing tile (t+300).
// Above it by the gravity field there (a map object's mGravity is not the
// planet's: the drop used to land beside the panel).
static void dropOnto(MarioActor* p2, LiveActor* actor) {
    TVec3f pos = actor->mPosition;
    TVec3f gravity(0.0f, -1.0f, 0.0f);

    MR::calcGravityVectorOrZero(actor, pos, &gravity, nullptr, 0);
    pos -= gravity * 80.0f;
    mpWarpPlayer(p2, pos);
    OSReport("[mp] areas: player 2 dropped at (%d %d %d), up (%d %d %d)/100\n", (int)pos.x, (int)pos.y, (int)pos.z,
             (int)(-gravity.x * 100.0f), (int)(-gravity.y * 100.0f), (int)(-gravity.z * 100.0f));
}

// The first flip panel lying face up in the gravity field there (the
// stage's first panels hang on a wall of their planet).
static LiveActor* flatPanel(const MpAreasDebug* debug) {
    for (u32 i = 0; i < debug->count; i++) {
        LiveActor* panel = static_cast< LiveActor* >(debug->objects[i]);
        MtxPtr mtx = panel->getBaseMtx();
        TVec3f gravity(0.0f, -1.0f, 0.0f);

        MR::calcGravityVectorOrZero(panel, panel->mPosition, &gravity, nullptr, 0);
        if (mtx != nullptr && -(mtx[0][1] * gravity.x + mtx[1][1] * gravity.y + mtx[2][1] * gravity.z) > 0.9f) {
            return panel;
        }
    }
    return nullptr;
}

static void testStandOn(u32 t, MarioActor* p2) {
    MpAreasDebug* debug = areasDebug();
    LiveActor* panel = static_cast< LiveActor* >(debug->target);
    LiveActor* tile = debug->count2 > 0 ? static_cast< LiveActor* >(debug->objects2[0]) : nullptr;

    if (t == AREAS_TEST_START) {
        panel = flatPanel(debug);
        debug->target = panel;
        OSReport("[mp] areas: %u flip panels, %u collapsing tiles; panel %p\n", debug->count, debug->count2, panel);
    }
    if (panel != nullptr && t == AREAS_TEST_START) {
        debug->targetNerve = panel->mSpine->mCurrNerve;
        dropOnto(p2, panel);
    }
    if (panel != nullptr && t > AREAS_TEST_START && t < AREAS_TEST_START + 240 && t % 20 == 0) {
        OSReport("[mp] areas t=%u flip panel %p p2 on it %d, nerve changed %d (expect 1); p2 (%d %d %d) ground %d\n", t, panel,
                 MR::isActorOnPlayer(panel), panel->mSpine->mCurrNerve != debug->targetNerve, (int)p2->mPosition.x,
                 (int)p2->mPosition.y, (int)p2->mPosition.z, p2->getMovementStates()._1);
    }
    if (tile != nullptr && t == AREAS_TEST_START + 300) {
        debug->targetNerve = tile->mSpine->mCurrNerve;
        dropOnto(p2, tile);
    }
    if (tile != nullptr && t > AREAS_TEST_START + 300 && t < AREAS_TEST_START + 540 && t % 20 == 0) {
        OSReport("[mp] areas t=%u collapsing tile %p nerve changed %d (expect 1)\n", t, tile,
                 tile->mSpine->mCurrNerve != debug->targetNerve);
    }
}

#elif MP_DEBUG_AREAS == 5
// 5: player 2 inside an invisible wall box (one the game pushes out of).
static void testWalls(u32 t, MarioActor* p2) {
    MpAreasDebug* debug = areasDebug();
    CollisionArea* area = static_cast< CollisionArea* >(debug->target);
    TVec3f pos;

    if (t == AREAS_TEST_START) {
        for (u32 i = 0; i < debug->count && debug->target == nullptr; i++) {
            CollisionArea* candidate = static_cast< CollisionArea* >(debug->objects[i]);
            OSReport("[mp] areas: wall %u %p polygon %p arg0 %ld valid %d\n", i, candidate, candidate->mPolygon,
                     candidate->_50, candidate->isValid());
            if (candidate->_50 == -1 && candidate->isValid() && insidePoint(candidate, &pos) &&
                !candidate->isInVolume(*MR::getPlayerCenterPos())) {
                debug->target = candidate;
            }
        }
        OSReport("[mp] areas: chose wall %p\n", debug->target);
        area = static_cast< CollisionArea* >(debug->target);
        if (area != nullptr && insidePoint(area, &pos)) {
            mpWarpPlayer(p2, pos);
        }
    }
    if (area != nullptr && t >= AREAS_TEST_START && t < AREAS_TEST_START + 120 && t % 10 == 0) {
        OSReport("[mp] areas t=%u wall %p: p2 inside %d (expect 0 after a few frames) at (%d %d %d)\n", t, area,
                 area->isInVolume(p2->mPosition), (int)p2->mPosition.x, (int)p2->mPosition.y, (int)p2->mPosition.z);
    }
}

#elif MP_DEBUG_AREAS == 6
// 6: player 2 held in a fire bar's first flames.
static void testFireBar(u32 t, MarioActor* p2) {
    MpAreasDebug* debug = areasDebug();
    FireBar* bar = debug->count > 0 ? static_cast< FireBar* >(debug->objects[0]) : nullptr;

    if (t == AREAS_TEST_START) {
        OSReport("[mp] areas: %u fire bars, using %p\n", debug->count, bar);
    }
    if (bar == nullptr) {
        return;
    }
    if (t >= AREAS_TEST_START && t < AREAS_TEST_START + 90) {
        TVec3f pos = bar->mPosition;
        pos += bar->_94 * (bar->mStickDistance + 100.0f);
        mpWarpPlayer(p2, pos);
    }
    if (t >= AREAS_TEST_START && t < AREAS_TEST_START + 150 && t % 10 == 0) {
        logPlayers(t, "fire bar (expect p2's life to drop)");
    }
}

#elif MP_DEBUG_AREAS == 7
// 7: player 2 under water: player 2's air meter.
static void testAirMeter(u32 t, MarioActor* p2) {
    MpAreasDebug* debug = areasDebug();
    MpHud* areas = &mpState()->hud;
    AreaObj* water = debug->count > 0 ? static_cast< AreaObj* >(debug->objects[0]) : nullptr;
    TVec3f pos;

    if (t == AREAS_TEST_START) {
        OSReport("[mp] areas: %u water areas, using %p\n", debug->count, water);
    }
    if (water != nullptr && t >= AREAS_TEST_START && t < AREAS_TEST_START + 10 && insidePoint(water, &pos)) {
        mpWarpPlayer(p2, pos);
#ifdef MP_DEBUG_AREAS_BOTH  // player 1 too: both cameras under water (to compare the halves)
        pos.x += 150.0f;
        mpWarpPlayer(mpState()->player1, pos);
#endif
    }
    if (t >= AREAS_TEST_START && t < AREAS_TEST_START + 900 && t % 30 == 0) {
        Mario* mario = p2->getMario();
        MarioSubMeter* meter = areas->subMeter2;
        OSReport("[mp] areas t=%u p2 swimming %d air %u | meter2 %p mode %u air shown %d (expect 1 while swimming)\n", t,
                 mario->isSwimming(), mario->mSwim->mOxygen, meter, areas->subMode2,
                 meter != nullptr && !MR::isHiddenLayout(meter->mAirMeter));
    }
}

#endif

// Frames after AREAS_TEST_START at which tests 1 to 7 are over (their last
// log window).
static const u16 cTestFrames[] = { 120, 90, 600, 540, 120, 150, 900 };

#define STRINGIFY(x) #x
#define TO_STRING(x) STRINGIFY(x)

void mpDebugAreasFrame(u32 t) {
    MarioActor* p2 = mpActivePlayer2();

    if (t == AREAS_TEST_START + cTestFrames[MP_DEBUG_AREAS - 1]) {
        mpDebugTestDone("areas " TO_STRING(MP_DEBUG_AREAS));
    }
    if (p2 == nullptr) {
        return;
    }
#if MP_DEBUG_AREAS == 1
    testDeathFloor(t, p2);
#elif MP_DEBUG_AREAS == 2
    testSwitchArea(t, p2);
#elif MP_DEBUG_AREAS == 3
    testBlackHole(t, p2);
#elif MP_DEBUG_AREAS == 4
    testStandOn(t, p2);
#elif MP_DEBUG_AREAS == 5
    testWalls(t, p2);
#elif MP_DEBUG_AREAS == 6
    testFireBar(t, p2);
#elif MP_DEBUG_AREAS == 7
    testAirMeter(t, p2);
#endif
}
#endif
