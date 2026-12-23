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
 *      (-D MP_DEBUG_AREAS_WALL_P1: player 1 put there instead, the control)
 *                                                       (HellProminenceGalaxy)
 *   6  a fire bar hurts player 2 standing in it away from player 1
 *                                    (HellProminenceGalaxy, KoopaBattleVs1Galaxy)
 *   7  player 2's air meter shows and drains under water (HeavenlyBeachGalaxy)
 *      (-D MP_DEBUG_AREAS_BOTH: player 1 goes under water too;
 *      -D MP_DEBUG_AREAS_WATER=n: the stage's n-th water area, default 0.
 *      HeavenlyBeachGalaxy's 0 is the beach pool, whose swimming camera
 *      area puts both players' cameras above the water: no screen box; 4
 *      the pool (300 1209 -10250), 300 deep: the players float to its
 *      surface, where both cameras are above the water (player 2's took
 *      player 1's distance once a still swimmer counted as steady, split.cpp
 *      player1Steady, 2026-12-21: no screen box after t=1140);
 *      -D MP_DEBUG_AREAS_SWIM_X/_Y/_Z: instead, both players held at that
 *      spot, player 1 150 along x, put back every frame (held still, player
 *      1 counts as steady). Tests t-swimbox60/30: (11097 7325 43443), 600
 *      under the surface of the 940-deep lake of the twin falls (water area
 *      1): player 2's camera under water, his swimming screen box in both
 *      halves. Player 1's camera there is its camera area's, looking down
 *      from far above the water (no box of player 1's). In none of the
 *      stage's waters tried (the pool, this lake, the sea's bowl at (2680
 *      -1380 2847): no box for either) is the game's camera under water
 *      with a player near the surface. Each 30 frames, per player:
 *        [mp] areas t=N box pK: mode M alpha A/B camera in water W,
 *             surface distance D, camera z.up Z/100
 *      (MarioActor::decideShadowMode: mode 3 or 7 uses the box; drawn once
 *      its alpha, A for 3, B for 7, is 2 or more);
 *      -D MP_DEBUG_AREAS_CAMERA, with _BOTH: player 2's camera distance
 *      beside a swimming player 1 (split.cpp, player1Steady). At t=1010
 *      player 2's camera is put 3000 back, as a cut left it in the pool;
 *      every 30 frames
 *        [mp] pool camera t=N: p1 swim S ground G still K | p1 camera back
 *             B height H | p2 camera back B2 height H2
 *      (still: frames player 1 has floated or stood still, 90 the most;
 *      p1 camera: how far behind and above the point 120 over player 1's
 *      feet the game's camera is, as split.cpp reads it); at t=1890
 *        [mp] pool camera t=1890: p2 back B2, p1 camera back B, eased E
 *      E 1: player 2's distance has come within 15% of player 1's camera's
 *      (B clamped to 600..3000 as split.cpp clamps it). A pass: "still 90"
 *      with "swim 1 ground 0", and "eased 1". Before 2026-12-21 "still"
 *      stayed 0 and "p2 camera back" 3000 while player 1 swam)
 *      -D MP_DEBUG_AREAS_SWIM_RUN, with _SWIM_X/_Y/_Z and _BOTH: put there
 *      once, then both swim with a stroke of A every 40 frames (r = frames
 *      since), both sticks to the right from r=200 to 329 (the swimmers
 *      turn round): does each player's camera come round behind them? Every 30
 *      frames, per player:
 *        [mp] swim run r=N pK (x y z) swim S moved M behind B
 *      (M: how far since the last line, level; B: the cosine x1000 between
 *      the way the camera looks and the way the player moved, levelled)
 *   8  a spot: one player put somewhere (lava, cold water, quicksand, a
 *      black hole's reach, deep water, a 2D section...), the other where
 *      they stand or elsewhere; both players' state every 10 frames:
 *        [mp] spot t=N pK (x y z) life L st S floor F sink K swim W air A
 *             under U ground G plane P up (x y z)/100 | pending D lives N camwater C
 *      (st: Mario's status, MarioState.hpp: 6 swim, 8 fire damage (burn
 *      hop), 9 fire dance; floor: the floor code under them, 10 fire, 25
 *      sink death; sink: the sinking timer). Options:
 *        MP_DEBUG_AREAS_X/Y/Z      the spot (feet); with _FIND the centre of
 *                                  the search (default: the other player)
 *        MP_DEBUG_AREAS_FIND=code  the nearest floor with that floor code,
 *                                  at least _APART (1500) from the other
 *                                  player, within _RANGE (8000): rays along
 *                                  "up" there, every _STEP (250) units
 *        MP_DEBUG_AREAS_UP=h       put h above the spot (default 200)
 *        MP_DEBUG_AREAS_WHO=1      player 1 is the one put there (default 2)
 *        MP_DEBUG_AREAS_LIFE=n     the put player's life set to n first
 *        MP_DEBUG_AREAS_AGAIN=n    put there again every n frames
 *        MP_DEBUG_AREAS_OTHER_X/Y/Z  the other player put there too
 *        MP_DEBUG_AREAS_BESIDE     the other player put beside them
 *        MP_DEBUG_AREAS_SWIM       the put player's Wii Remote: stick up
 *                                  (+30..+330), A every 30 frames
 *                                  (+30..+200), Nunchuk Z (+200..+300),
 *                                  shakes (+320, +360), A held (+400..+560)
 *        MP_DEBUG_AREAS_SPIN       the put player shakes every 30 frames
 *                                  (+30..+300)
 *        MP_DEBUG_AREAS_LEAVE=n    +n: the put player is put beside the other
 *        MP_DEBUG_AREAS_FRAMES=n   log window (default 900)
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
#include "Game/Util/ObjUtil.hpp"
#include "Game/Util/PlayerUtil.hpp"
#include <revolution/os.h>
#if MP_DEBUG_AREAS == 7 && defined(MP_DEBUG_AREAS_SWIM_RUN)
#include "Game/System/WPad.hpp"
#include "Game/System/WPadHolder.hpp"
#include "Game/System/WPadStick.hpp"
#include "Game/Util/GamePadUtil.hpp"
#include "Game/Util/MathUtil.hpp"
#endif
#if MP_DEBUG_AREAS == 7 && defined(MP_DEBUG_AREAS_CAMERA)
#include "Game/Camera/CameraContext.hpp"
#include "Game/Player/MarioState.hpp"
#include "Game/Scene/SceneObjHolder.hpp"
#include "Game/Util/MathUtil.hpp"
#endif
#if MP_DEBUG_AREAS == 8
#include "Game/Map/HitInfo.hpp"
#include "Game/Map/WaterAreaHolder.hpp"
#include "Game/Player/MarioMapCode.hpp"
#include "Game/System/GameDataFunction.hpp"
#include "Game/System/WPad.hpp"
#include "Game/System/WPadHVSwing.hpp"
#include "Game/System/WPadHolder.hpp"
#include "Game/System/WPadStick.hpp"
#include "Game/Util/GamePadUtil.hpp"
#include "Game/Util/MapUtil.hpp"
#include "Game/Util/MathUtil.hpp"
#define KPAD_NUNCHUK_Z 0x2000
#endif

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
    mpState()->debug.spotFrame = 0;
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
#ifdef MP_DEBUG_AREAS_WALL_P1
    p2 = mpState()->player1;  // the control: player 1 put in the same box
#endif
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
        OSReport("[mp] areas t=%u wall %p: p%d inside %d (expect 0 after a few frames) at (%d %d %d)\n", t, area,
                 p2 == mpState()->player1 ? 1 : 2, area->isInVolume(p2->mPosition), (int)p2->mPosition.x, (int)p2->mPosition.y, (int)p2->mPosition.z);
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
#ifndef MP_DEBUG_AREAS_WATER
#define MP_DEBUG_AREAS_WATER 0
#endif
#ifdef MP_DEBUG_AREAS_CAMERA
// Player 1's camera (the game's: player 1's view, also while player 2's is
// set) from the point 120 above player 1's feet, along player 1's "up" and
// across it, as split.cpp's player1CameraOffset takes it; and player 2's
// camera's distance and height. verdict: whether player 2's has come to
// player 1's.
static void logPoolCamera(u32 t, bool verdict) {
    MpState* state = mpState();
    MarioActor* p1 = state->player1;
    Mario* mario = p1->getMario();
    CameraContext* context = MR::getSceneObj< CameraContext >(SceneObj_CameraContext);
    const f32(*view)[4] = state->split.p2ViewSet ? state->split.p1View : context->mView.mMtx;
    TVec3f eye(-(view[0][0] * view[0][3] + view[1][0] * view[1][3] + view[2][0] * view[2][3]),
               -(view[0][1] * view[0][3] + view[1][1] * view[1][3] + view[2][1] * view[2][3]),
               -(view[0][2] * view[0][3] + view[1][2] * view[1][3] + view[2][2] * view[2][3]));
    TVec3f up = -p1->getAirGravityVec();
    TVec3f offset;
    f32 height;
    f32 back;

    MR::normalize(&up);
    offset = eye - (p1->mPosition + up * 120.0f);
    height = offset.dot(up);
    offset -= up * height;
    back = offset.length();
    if (!verdict) {
        OSReport("[mp] pool camera t=%u: p1 swim %d ground %d still %u | p1 camera back %d height %d | p2 camera back %d height %d\n",
                 t, mario->isStatusActive(MarioStatus_Swim), p1->getMovementStates()._1, state->split.p1Still, (int)back,
                 (int)height, (int)state->split.p2Back, (int)state->split.p2Height);
        return;
    }
    back = back < 600.0f ? 600.0f : (back > 3000.0f ? 3000.0f : back);
    OSReport("[mp] pool camera t=%u: p2 back %d, p1 camera back %d, eased %d\n", t, (int)state->split.p2Back, (int)back,
             __fabs(state->split.p2Back - back) < 0.15f * back);
}
#endif

#ifdef MP_DEBUG_AREAS_SWIM_X
// MP_DEBUG_AREAS_SWIM_X/_Y/_Z: a player held at that spot (the second
// player `beside` along x), put back every frame (a swimmer floats up to the
// surface, where the game's camera, and player 2's with it, rises above the
// water; held still, player 1 counts as steady for player 2's camera).
static void holdUnder(MarioActor* player, f32 beside) {
    TVec3f spot(MP_DEBUG_AREAS_SWIM_X + beside, MP_DEBUG_AREAS_SWIM_Y, MP_DEBUG_AREAS_SWIM_Z);

    if (player->mPosition.squared(spot) > 1.0f) {
        mpWarpPlayer(player, spot);
    }
}
#endif

static void testAirMeter(u32 t, MarioActor* p2) {
    MpAreasDebug* debug = areasDebug();
    MpHud* areas = &mpState()->hud;
    AreaObj* water = debug->count > MP_DEBUG_AREAS_WATER ? static_cast< AreaObj* >(debug->objects[MP_DEBUG_AREAS_WATER]) : nullptr;
    TVec3f pos;

    if (t == AREAS_TEST_START) {
        OSReport("[mp] areas: %u water areas, using %p\n", debug->count, water);
        for (u32 i = 0; i < debug->count; i++) {
            AreaObj* area = static_cast< AreaObj* >(debug->objects[i]);
            bool inside = insidePoint(area, &pos);
            OSReport("[mp] areas: water area %u: form %d, a point inside %d (%d %d %d)\n", i, area->mFormType, inside, (int)pos.x,
                     (int)pos.y, (int)pos.z);
        }
    }
#ifdef MP_DEBUG_AREAS_SWIM_X
    // Held at a spot in the water (a water area's or the sea's), for the
    // whole test.
    if (t == AREAS_TEST_START) {
        TVec3f spot(MP_DEBUG_AREAS_SWIM_X, MP_DEBUG_AREAS_SWIM_Y, MP_DEBUG_AREAS_SWIM_Z);
        OSReport("[mp] areas: both held at (%d %d %d), in the water %d\n", (int)spot.x, (int)spot.y, (int)spot.z,
                 MR::isInWater(spot));
    }
#ifdef MP_DEBUG_AREAS_SWIM_RUN
    if (t > AREAS_TEST_START + 10 && (t - AREAS_TEST_START) % 30 == 0) {
        for (s32 i = 0; i < 2; i++) {
            const MarioActor* who = i == 0 ? mpState()->player1 : p2;
            TVec3f up = -who->getAirGravityVec();
            TVec3f look = who->mCamDirZ;
            f32* last = &mpState()->debug.camWalkLast[i * 3];
            TVec3f way(who->mPosition.x - last[0], who->mPosition.y - last[1], who->mPosition.z - last[2]);

            look -= up * up.dot(look);
            way -= up * up.dot(way);
            f32 moved = way.length();
            MR::normalize(&look);
            MR::normalize(&way);
            OSReport("[mp] swim run r=%u p%d (%d %d %d) swim %d moved %d behind %d\n", t - AREAS_TEST_START, i + 1,
                     (int)who->mPosition.x, (int)who->mPosition.y, (int)who->mPosition.z, who->getMario()->isSwimming(), (int)moved,
                     (int)(look.dot(way) * 1000.0f));
            last[0] = who->mPosition.x;
            last[1] = who->mPosition.y;
            last[2] = who->mPosition.z;
        }
    }
    if (t >= AREAS_TEST_START && t < AREAS_TEST_START + 10) {
#else
    if (t >= AREAS_TEST_START && t < AREAS_TEST_START + 900) {
#endif
        holdUnder(p2, 0.0f);
#ifdef MP_DEBUG_AREAS_BOTH
        holdUnder(mpState()->player1, 150.0f);
#endif
    }
#else
    if (water != nullptr && t >= AREAS_TEST_START && t < AREAS_TEST_START + 10 && insidePoint(water, &pos)) {
        mpWarpPlayer(p2, pos);
#ifdef MP_DEBUG_AREAS_BOTH  // player 1 too: both cameras under water (to compare the halves)
        pos.x += 150.0f;
        mpWarpPlayer(mpState()->player1, pos);
#endif
    }
#endif
    if (t >= AREAS_TEST_START && t < AREAS_TEST_START + 900 && t % 30 == 0) {
        Mario* mario = p2->getMario();
        MarioSubMeter* meter = areas->subMeter2;
        OSReport("[mp] areas t=%u p2 swimming %d air %u | meter2 %p mode %u air shown %d (expect 1 while swimming)\n", t,
                 mario->isSwimming(), mario->mSwim->mOxygen, meter, areas->subMode2,
                 meter != nullptr && !MR::isHiddenLayout(meter->mAirMeter));
        // Each player's swimming screen box (MarioActor::decideShadowMode):
        // mode 3 or 7 uses it (swimming, the player's camera in the water;
        // 7: within 1000 of the surface), drawn once its alpha (3: _A25, 7:
        // _A24) is 2 or more, which goes by the camera's direction.
        for (s32 i = 0; i < 2; i++) {
            const MarioActor* who = i == 0 ? mpState()->player1 : p2;
            OSReport("[mp] areas t=%u box p%d: mode %u alpha %u/%u camera in water %d, surface distance %d, camera z.up %d/100\n", t,
                     i + 1, who->_A08, who->_A25, who->_A24, MR::isInWater(who->mCamPos),
                     (int)who->getMario()->mSwim->mDistanceToWaterSurface, (int)(who->mCamDirZ.y * 100.0f));
        }
    }
#ifdef MP_DEBUG_AREAS_CAMERA
    if (t == AREAS_TEST_START + 10) {
        mpState()->split.p2Back = 3000.0f;
        OSReport("[mp] pool camera t=%u: player 2's camera put 3000 back\n", t);
    }
    if (t > AREAS_TEST_START + 10 && t < AREAS_TEST_START + 890 && t % 30 == 0) {
        logPoolCamera(t, false);
    }
    if (t == AREAS_TEST_START + 890) {
        logPoolCamera(t, true);
    }
#endif
}

#elif MP_DEBUG_AREAS == 8
// 8: a spot (lava, cold water, quicksand, deep water, a 2D section...).
#ifndef MP_DEBUG_AREAS_WHO
#define MP_DEBUG_AREAS_WHO 2
#endif
#ifndef MP_DEBUG_AREAS_UP
#define MP_DEBUG_AREAS_UP 200.0f
#endif
#ifndef MP_DEBUG_AREAS_FRAMES
#define MP_DEBUG_AREAS_FRAMES 900
#endif
#ifndef MP_DEBUG_AREAS_APART
#define MP_DEBUG_AREAS_APART 1500.0f
#endif
#ifndef MP_DEBUG_AREAS_RANGE
#define MP_DEBUG_AREAS_RANGE 8000
#endif
#ifndef MP_DEBUG_AREAS_STEP
#define MP_DEBUG_AREAS_STEP 250
#endif
// The spot test starts later than the others: flyin.cpp puts a player 2 who
// is far below a standing player 1 back above them for 180 frames after the
// fly-in (player 2 joins at about t=900).
#define SPOT_START 1200
#define SPOT_RAY_FROM 2500.0f  // the rays start this far above the centre's plane...
#define SPOT_RAY_LENGTH 6000.0f  // ... and go this far down

static MarioActor* spotPlayer(s32 index) {
    return index == 0 ? mpState()->player1 : mpState()->player2;
}

// "Up" at a point: against the gravity there.
static void upAt(const TVec3f& pos, TVec3f* up) {
    TVec3f gravity(0.0f, -1.0f, 0.0f);

    MR::calcGravityVectorOrZero(mpState()->player1, pos, &gravity, nullptr, 0);
    up->set(-gravity.x, -gravity.y, -gravity.z);
    if (MR::normalizeOrZero(up)) {
        up->set(0.0f, 1.0f, 0.0f);
    }
}

// The floor code of the map's first polygon down a line, or -1.
static s32 floorDown(const TVec3f& from, const TVec3f& down, TVec3f* hit) {
    Triangle triangle;

    if (!MR::getFirstPolyOnLineToMap(hit, &triangle, from, down)) {
        return -1;
    }
    return mpState()->player1->getMario()->_95C->getCode(&triangle);
}

#ifdef MP_DEBUG_AREAS_FIND
// The nearest floor with the floor code: a grid of rays along "up" at the
// centre, the hit nearest the centre at least _APART from the other player.
static bool findFloor(const TVec3f& center, const TVec3f& up, const MarioActor* other, TVec3f* spot) {
    TVec3f a;
    TVec3f b;
    TVec3f down = up * -SPOT_RAY_LENGTH;
    f32 best = -1.0f;
    s32 n = MP_DEBUG_AREAS_RANGE / MP_DEBUG_AREAS_STEP;
    s32 rays = 0;

    a.set(up.y, -up.x, 0.0f);
    if (a.squared() < 0.01f) {
        a.set(0.0f, up.z, -up.y);
    }
    MR::normalizeOrZero(&a);
    b.set(up.y * a.z - up.z * a.y, up.z * a.x - up.x * a.z, up.x * a.y - up.y * a.x);
    for (s32 i = -n; i <= n; i++) {
        for (s32 j = -n; j <= n; j++) {
            TVec3f from = center + a * (f32)(i * MP_DEBUG_AREAS_STEP) + b * (f32)(j * MP_DEBUG_AREAS_STEP) + up * SPOT_RAY_FROM;
            TVec3f hit;
            f32 distance;

            rays++;
            if (floorDown(from, down, &hit) != MP_DEBUG_AREAS_FIND || hit.distance(other->mPosition) < MP_DEBUG_AREAS_APART) {
                continue;
            }
            distance = hit.distance(center);
            if (best < 0.0f || distance < best) {
                best = distance;
                *spot = hit;
            }
        }
    }
    OSReport("[mp] spot: %d rays, floor code %d %s\n", rays, MP_DEBUG_AREAS_FIND, best < 0.0f ? "not found" : "found");
    return best >= 0.0f;
}
#endif

// Put the test player at the spot (and the other one, if asked).
static void putAtSpot(u32 t) {
    MpDebug* debug = &mpState()->debug;
    MarioActor* who = spotPlayer(MP_DEBUG_AREAS_WHO - 1);
    MarioActor* other = spotPlayer(2 - MP_DEBUG_AREAS_WHO);
    TVec3f spot(debug->spot[0], debug->spot[1], debug->spot[2]);
    TVec3f up(debug->spotUp[0], debug->spotUp[1], debug->spotUp[2]);

#ifdef MP_DEBUG_AREAS_LIFE
    who->mHealth = MP_DEBUG_AREAS_LIFE;
#endif
    mpWarpPlayer(who, spot + up * MP_DEBUG_AREAS_UP);
    who->getMario()->invalidateRelativePosition();
#ifdef MP_DEBUG_AREAS_OTHER_X
    {
        TVec3f there(MP_DEBUG_AREAS_OTHER_X, MP_DEBUG_AREAS_OTHER_Y, MP_DEBUG_AREAS_OTHER_Z);
        mpWarpPlayer(other, there);
        other->getMario()->invalidateRelativePosition();
    }
#endif
#ifdef MP_DEBUG_AREAS_BESIDE
    mpWarpBeside(other, who);
    other->getMario()->invalidateRelativePosition();
#endif
    OSReport("[mp] spot t=%u: p%d put at (%d %d %d), up (%d %d %d)/100, p%d at (%d %d %d), %d away\n", t,
             MP_DEBUG_AREAS_WHO, (int)who->mPosition.x, (int)who->mPosition.y, (int)who->mPosition.z, (int)(up.x * 100.0f),
             (int)(up.y * 100.0f), (int)(up.z * 100.0f), 3 - MP_DEBUG_AREAS_WHO, (int)other->mPosition.x,
             (int)other->mPosition.y, (int)other->mPosition.z, (int)who->mPosition.distance(other->mPosition));
}

static void logSpotPlayer(u32 t, s32 index) {
    MpState* state = mpState();
    MarioActor* actor = spotPlayer(index);
    Mario* mario = actor->getMario();
    const TVec3f& gravity = actor->getAirGravityVec();

    OSReport("[mp] spot t=%u p%d (%d %d %d) life %u st %u floor %u sink %u swim %d air %u under %d ground %d plane %d up "
             "(%d %d %d)/100 | pending %d lives %ld camwater %d\n",
             t, index + 1, (int)actor->mPosition.x, (int)actor->mPosition.y, (int)actor->mPosition.z, actor->mHealth,
             mario->getCurrentStatus(), mario->_960, mario->mSinkTimer, mario->isSwimming(), mario->mSwim->mOxygen,
             mario->mDrawStates.mIsUnderwater, actor->getMovementStates()._1, mario->mMovementStates._37,
             (int)(-gravity.x * 100.0f), (int)(-gravity.y * 100.0f), (int)(-gravity.z * 100.0f),
             state->respawnPending[index], index == 0 ? GameDataFunction::getPlayerLeft() : state->player2Lives,
             index == 0 ? WaterAreaFunction::isCameraInWaterForCameraUtil() : state->split.p2CameraInWater);
}

static void testSpot(u32 t) {
    MpDebug* debug = &mpState()->debug;
    u32 since = t - SPOT_START;

    if (t == SPOT_START) {
        MarioActor* other = spotPlayer(2 - MP_DEBUG_AREAS_WHO);
#ifdef MP_DEBUG_AREAS_X
        TVec3f center(MP_DEBUG_AREAS_X, MP_DEBUG_AREAS_Y, MP_DEBUG_AREAS_Z);
#else
        TVec3f center = other->mPosition;
#endif
        TVec3f spot = center;
        TVec3f up;
        TVec3f hit;

        upAt(center, &up);
#ifdef MP_DEBUG_AREAS_FIND
        if (!findFloor(center, up, other, &spot)) {
            return;
        }
        upAt(spot, &up);
#endif
        debug->spot[0] = spot.x;
        debug->spot[1] = spot.y;
        debug->spot[2] = spot.z;
        debug->spotUp[0] = up.x;
        debug->spotUp[1] = up.y;
        debug->spotUp[2] = up.z;
        debug->spotFrame = t;
        OSReport("[mp] spot: (%d %d %d), floor code %d below it\n", (int)spot.x, (int)spot.y, (int)spot.z,
                 floorDown(spot + up * 300.0f, up * -1000.0f, &hit));
        putAtSpot(t);
    }
    if (debug->spotFrame == 0 || t < SPOT_START || since > MP_DEBUG_AREAS_FRAMES) {
        return;
    }
#ifdef MP_DEBUG_AREAS_AGAIN
    if (since != 0 && since % MP_DEBUG_AREAS_AGAIN == 0) {
        putAtSpot(t);
    }
#endif
#ifdef MP_DEBUG_AREAS_LEAVE
    if (since == MP_DEBUG_AREAS_LEAVE) {
        mpWarpBeside(spotPlayer(MP_DEBUG_AREAS_WHO - 1), spotPlayer(2 - MP_DEBUG_AREAS_WHO));
        OSReport("[mp] spot t=%u: p%d put beside the other\n", t, MP_DEBUG_AREAS_WHO);
    }
#endif
    if (since % 10 == 0) {
        logSpotPlayer(t, 0);
        logSpotPlayer(t, 1);
        // Where player 2's camera looks (its view's -z; a 2D section: the
        // side of the plane it views from).
        if (mpState()->split.p2CameraValid) {
            const f32(*view)[4] = mpState()->split.p2View;

            OSReport("[mp] spot t=%u p2 camera looks (%d %d %d)/100\n", t, (int)(-view[2][0] * 100.0f),
                     (int)(-view[2][1] * 100.0f), (int)(-view[2][2] * 100.0f));
        }
    }
}
#endif

// After the Wii Remotes are read (debug.cpp's debugInput): the spot test's
// scripted Wii Remote.
void mpDebugAreasInput() {
#if MP_DEBUG_AREAS == 7 && defined(MP_DEBUG_AREAS_SWIM_RUN)
    MpState* state = mpState();
    u32 since = state->debug.stageFrames - AREAS_TEST_START;

    if (state->player2 == nullptr || state->debug.stageFrames < AREAS_TEST_START + 10) {
        return;
    }
    for (s32 i = 0; i < 2; i++) {
        WPad* pad = MR::getWPad(i);
        u32* buttons = mpPadButtons(i);
        bool right = since >= 200 && since < 330;

        pad->mStick->mStick.x = right ? 0.6f : 0.0f;
        pad->mStick->mStick.y = 0.0f;
        pad->mStick->mSpeed = right ? 0.6f : 0.0f;
        if (since % 40 < 6) {
            buttons[1] |= KPAD_A;
            if (since % 40 == 0) {
                buttons[2] |= KPAD_A;
            }
        }
    }
#endif
#if MP_DEBUG_AREAS == 8 && (defined(MP_DEBUG_AREAS_SWIM) || defined(MP_DEBUG_AREAS_SPIN))
    MpState* state = mpState();
    u32 since = state->debug.stageFrames - SPOT_START;
    s32 channel = MP_DEBUG_AREAS_WHO - 1;
    WPad* pad = MR::getWPad(channel);
    u32* buttons = mpPadButtons(channel);  // [1] held, [2] just pressed
    bool shake = false;

    if (state->player2 == nullptr || state->debug.spotFrame == 0 || state->debug.stageFrames < SPOT_START ||
        pad == nullptr || buttons == nullptr) {
        return;
    }
#ifdef MP_DEBUG_AREAS_SWIM
    if (since >= 30 && since < 330) {
        pad->mStick->mStick.x = 0.0f;
        pad->mStick->mStick.y = 1.0f;
        pad->mStick->mSpeed = 1.0f;
    }
    if (since >= 30 && since < 200 && since % 30 < 6) {
        buttons[1] |= KPAD_A;
        if (since % 30 == 0) {
            buttons[2] |= KPAD_A;
        }
    }
    if (since >= 200 && since < 300) {
        buttons[1] |= KPAD_NUNCHUK_Z;
        if (since == 200) {
            buttons[2] |= KPAD_NUNCHUK_Z;
        }
    }
    shake = (since >= 320 && since < 323) || (since >= 360 && since < 363);
    if (since >= 400 && since < 560) {
        buttons[1] |= KPAD_A;
        if (since == 400) {
            buttons[2] |= KPAD_A;
        }
    }
#endif
#ifdef MP_DEBUG_AREAS_SPIN
    shake = since >= 30 && since < 300 && since % 30 < 3;
#endif
    if (shake) {
        pad->mCorePadSwing->mIsSwing = true;
        pad->mCorePadSwing->mIsTriggerSwing = since % 10 == 0 || since % 30 == 0 || since == 320 || since == 360;
    }
#endif
}

// Frames after AREAS_TEST_START at which tests 1 to 8 are over (their last
// log window).
#ifndef MP_DEBUG_AREAS_FRAMES
#define MP_DEBUG_AREAS_FRAMES 900
#endif
static const u16 cTestFrames[] = { 120, 90, 600, 540, 120, 150, 900, 200 + MP_DEBUG_AREAS_FRAMES + 10 };  // (8: SPOT_START is 1200)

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
#elif MP_DEBUG_AREAS == 8
    testSpot(t);
#endif
}
#endif
