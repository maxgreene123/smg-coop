/* MP_DEBUG_MAPOBJ=N (debug builds): map objects a player stands on or walks
 * in, with player 2 on them and player 1 far away (mapobjects.cpp), and the
 * rabbits player 2 catches (interaction.cpp). t = frames since player 2
 * appeared; the object is the live actor nearest MP_DEBUG_MAPOBJ_X/_Y/_Z.
 *
 *   1  a seesaw: player 2 is put on its one end (t=1000), its other end
 *      (t=1300); then (t=1600) player 1 on the one, player 2 on the other.
 *      A player who slid off is put back. "seesaw" lines every 20 frames:
 *      the tilt (x1000, 0 level, below 0: the one end is down), who is on
 *      it; at the end
 *        [mp] seesaw: tilt A with player 2 on the one end, B on the other, C with one on each
 *      Pass: A clearly below 0, B clearly above 0.
 *      (_OFF: how far from the centre, default 250; _UP: how far above it,
 *      default 150.)
 *   2  a palm (CoconutTreeLeafGroup): player 2 is put on a leaf while player
 *      1, at the start, jumps every 40 frames; at t=1300 player 2 is put
 *      150 under the leaf and thrown up through it. At the end
 *        [mp] leaf: player 2 on it N of 240 frames, player 1 in the air M of them
 *        [mp] leaf: thrown from below, player 2 came H above it
 *      Pass: N above 200 with M above 100, H above 200.
 *      (_LEAF: which leaf, default 0.)
 *   3  the snow (SnowFloor _N, default 0): player 2 is put on it, stands,
 *      walks (t=1060-1159), spins (t=1200), is put on untouched snow and
 *      ground-pounds (t=1300). "snow" lines every 10 frames: the snow's
 *      depth around player 2 (the mean of 5 x 5 cells); at the end
 *        [mp] snow: depth A before, B in the walk's trench, C after the spin, D before and E after the pound
 *      Pass: B, C and E well below A and D.
 *   4  a strange rock that pushes: player 2 is put in it, 60 from its axis,
 *      every second frame; the frame after it tells whether they were moved
 *      away from the axis
 *        [mp] rock: player 2 pushed N of 40 times, D on average
 *      Pass: N above 30.
 *   5  Snow Cap's rabbits (SnowCapsuleGalaxy): player 2 goes to where their
 *      game starts, then to each rabbit in turn (brought out of the snow
 *      for it), until all are caught and the star is out.
 *        [mp] rabbits: caught N of 3, player 1 D away from it, player 2 parked P
 *      Each ends with "test done: mapobj N".
 */
#include "kamek.h"
#include "mp.hpp"

#ifdef MP_DEBUG
#ifndef MP_DEBUG_MAPOBJ
void mpDebugMapObjFrame(MpState*) {
}

void mpDebugMapObjInput() {
}
#else
#include "Game/LiveActor/AllLiveActorGroup.hpp"
#include "Game/LiveActor/HitSensor.hpp"
#include "Game/LiveActor/LiveActor.hpp"
#include "Game/LiveActor/Spine.hpp"
#include "Game/Map/HitInfo.hpp"
#include "Game/MapObj/CoconutTreeLeaf.hpp"
#include "Game/MapObj/SnowFloor.hpp"
#include "Game/NPC/TrickRabbitSnow.hpp"
#include "Game/NPC/TrickRabbitSnowCollect.hpp"
#include "Game/Player/Mario.hpp"
#include "Game/Player/MarioAccess.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/System/WPad.hpp"
#include "Game/System/WPadHVSwing.hpp"
#include "Game/System/WPadHolder.hpp"
#include "Game/System/WPadStick.hpp"
#include "Game/Util/ActorMovementUtil.hpp"
#include "Game/Util/DemoUtil.hpp"
#include "Game/Util/GamePadUtil.hpp"
#include "Game/Util/GravityUtil.hpp"
#include "Game/Util/LiveActorUtil.hpp"
#include "Game/Util/MathUtil.hpp"
#include "Game/Util/ObjUtil.hpp"
#include "Game/Util/PlayerUtil.hpp"
#include <revolution/os.h>

#ifndef MP_DEBUG_MAPOBJ_X
#define MP_DEBUG_MAPOBJ_X 0.0f
#define MP_DEBUG_MAPOBJ_Y 0.0f
#define MP_DEBUG_MAPOBJ_Z 0.0f
#endif
#ifndef MP_DEBUG_MAPOBJ_OFF
#define MP_DEBUG_MAPOBJ_OFF 250.0f
#endif
#ifndef MP_DEBUG_MAPOBJ_UP
#define MP_DEBUG_MAPOBJ_UP 150.0f
#endif
#ifndef MP_DEBUG_MAPOBJ_LEAF
#define MP_DEBUG_MAPOBJ_LEAF 0
#endif
#ifndef MP_DEBUG_MAPOBJ_N
#define MP_DEBUG_MAPOBJ_N 0
#endif
#define KPAD_NUNCHUK_Z 0x2000
#define START 1000

#define VTABLE_LEAF_GROUP 0x8057D6E4      // CoconutTreeLeafGroup
#define VTABLE_SNOW_FLOOR 0x8058B9AC      // SnowFloor
#define VTABLE_SNOW_COLLECT 0x805A1610    // TrickRabbitSnowCollect
#define NERVE_SNOW_HIDE 0x806A182C        // TrickRabbitSnowNrvHideSnow
#define NERVE_SNOW_APPEAR 0x806A1830      // TrickRabbitSnowNrvAppearFromSnow
#define NERVE_SNOW_RUNAWAY 0x806A1834     // TrickRabbitSnowNrvRunaway
#define NERVE_SNOW_END 0x806A181C         // TrickRabbitSnowCollectNrvEnd

// The live actor nearest the spot (vtable 0: any class), the n-th found.
static LiveActor* findObject(u32 vtable, s32 n) {
    AllLiveActorGroup* group = MR::getAllLiveActorGroup();
    TVec3f spot(MP_DEBUG_MAPOBJ_X, MP_DEBUG_MAPOBJ_Y, MP_DEBUG_MAPOBJ_Z);
    LiveActor* best = nullptr;

    for (s32 i = 0; i < group->getObjNum(); i++) {
        LiveActor* actor = group->getActor(i);

        if (vtable != 0) {
            if (*reinterpret_cast< u32* >(actor) == vtable && n-- == 0) {
                return actor;
            }
        } else if (!MR::isDead(actor) && actor != mpState()->player1 && actor != mpState()->player2 &&
                   (best == nullptr || actor->mPosition.squared(spot) < best->mPosition.squared(spot))) {
            best = actor;
        }
    }
    return best;
}

static TVec3f upAt(const LiveActor* actor, const TVec3f& pos) {
    TVec3f gravity(0.0f, -1.0f, 0.0f);

    MR::calcGravityVectorOrZero(actor, pos, &gravity, nullptr, 0);
    return -gravity;
}

static void put(MarioActor* who, const TVec3f& spot) {
    mpWarpPlayer(who, spot);
    who->mVelocity.zero();
    mpState()->landingFrames = 0;  // (flyin.cpp's landing guard would take a player 2 far below player 1 back)
}

static bool standsOn(MarioActor* who, const LiveActor* object) {
    MpPlayerScope saved;
    bool on;

    if (who == mpState()->player1) {
        const Triangle* polygon = MarioAccess::getGroundingPolygon(0);
        return polygon != nullptr && polygon->mSensor != nullptr && polygon->mSensor->mHost == object;
    }
    mpEnterPlayer2(&saved);
    on = MR::isOnPlayer(object);
    mpLeavePlayer2(&saved);
    return on;
}

#if MP_DEBUG_MAPOBJ == 1
static void seesaw(MpState* state, u32 t) {
    MpDebug* debug = &state->debug;
    LiveActor* object = debug->mapobjTarget;
    TVec3f* up = reinterpret_cast< TVec3f* >(&debug->mapobjValue[4]);
    MtxPtr mtx;
    TVec3f lever;
    f32 tilt;
    u32 step = (t - START) / 300;

    if (t == START) {
        object = findObject(0, 0);
        debug->mapobjTarget = object;
        *up = upAt(object, object->mPosition);
        OSReport("[mp] seesaw: %s, vtable %p, at (%d %d %d)\n", object->mName, *reinterpret_cast< void** >(object),
                 (int)object->mPosition.x, (int)object->mPosition.y, (int)object->mPosition.z);
    }
    if (object == nullptr || step > 2) {
        return;
    }
    mtx = object->getBaseMtx();
    lever.set(mtx[0][0], mtx[1][0], mtx[2][0]);
    tilt = lever.dot(*up) * 1000.0f;
    if ((t - START) % 60 == 0) {
        TVec3f one = object->mPosition + lever * MP_DEBUG_MAPOBJ_OFF + *up * MP_DEBUG_MAPOBJ_UP;
        TVec3f other = object->mPosition - lever * MP_DEBUG_MAPOBJ_OFF + *up * MP_DEBUG_MAPOBJ_UP;

        if ((t - START) % 300 == 0 || !standsOn(state->player2, object)) {
            put(state->player2, step == 0 ? one : other);
        }
        if (step == 2 && (t == START + 600 || !standsOn(state->player1, object))) {
            put(state->player1, one);
        }
    }
    if (t % 20 == 0) {
        TVec3f from = state->player2->mPosition - object->mPosition;
        OSReport("[mp] seesaw t=%u step %u: tilt %d | on it: player 1 %d player 2 %d, player 1 %d away | player 2 %d along, %d above | "
                 "at (%d %d %d)\n",
                 t, step, (int)tilt, standsOn(state->player1, object), standsOn(state->player2, object),
                 (int)state->player1->mPosition.distance(object->mPosition), (int)from.dot(lever), (int)from.dot(*up),
                 (int)object->mPosition.x, (int)object->mPosition.y, (int)object->mPosition.z);
    }
    if ((t - START) % 300 == 299) {
        debug->mapobjValue[step] = tilt;
    }
    if (t == START + 899) {
        OSReport("[mp] seesaw: tilt %d with player 2 on the one end, %d on the other, %d with one on each\n",
                 (int)debug->mapobjValue[0], (int)debug->mapobjValue[1], (int)debug->mapobjValue[2]);
        mpDebugTestDone("mapobj 1");
    }
}

#elif MP_DEBUG_MAPOBJ == 2
static void leaf(MpState* state, u32 t) {
    MpDebug* debug = &state->debug;
    MarioActor* player2 = state->player2;
    LiveActor* object = debug->mapobjTarget;
    CoconutTreeLeafGroup* palm;
    CoconutTreeLeaf* target;
    TVec3f middle;
    f32 height;

    if (t == START) {
        object = findObject(VTABLE_LEAF_GROUP, MP_DEBUG_MAPOBJ_N);
        debug->mapobjTarget = object;
        if (object != nullptr) {
            OSReport("[mp] leaf: a palm with %d leaves at (%d %d %d)\n", (int)static_cast< CoconutTreeLeafGroup* >(object)->mNumLeaves,
                     (int)object->mPosition.x, (int)object->mPosition.y, (int)object->mPosition.z);
        }
    }
    if (object == nullptr || t > START + 400) {
        return;
    }
    palm = static_cast< CoconutTreeLeafGroup* >(object);
    target = palm->mLeaves[MP_DEBUG_MAPOBJ_LEAF];
    middle = (target->mPosition + target->mTipPosition) * 0.5f;
    height = (player2->mPosition - middle).dot(target->mRestUp);
    if (t == START) {
        put(player2, middle + target->mRestUp * 120.0f);
    }
    if (t >= START + 60 && t < START + 300) {
        debug->mapobjCount[0] += player2->getMovementStates()._1 && height > -60.0f && height < 60.0f;
        debug->mapobjCount[1] += !state->player1->getMovementStates()._1;
    }
    if (t == START + 300) {
        MpPlayerScope saved;

        put(player2, middle - target->mRestUp * 150.0f);
        mpEnterPlayer2(&saved);
        MarioAccess::forceJump(target->mRestUp * 35.0f, 0);
        mpLeavePlayer2(&saved);
        debug->mapobjValue[0] = -1000.0f;
    }
    if (t > START + 300 && height > debug->mapobjValue[0]) {
        debug->mapobjValue[0] = height;
    }
    if (t % 10 == 0) {
        OSReport("[mp] leaf t=%u: player 2 %d above it, ground %d | player 1 ground %d, %d away | solid %d\n", t, (int)height, player2->getMovementStates()._1, state->player1->getMovementStates()._1,
                 (int)state->player1->mPosition.distance(object->mPosition), MR::isValidCollisionParts(target));
    }
    if (t == START + 400) {
        OSReport("[mp] leaf: player 2 on it %u of 240 frames, player 1 in the air %u of them\n", debug->mapobjCount[0],
                 debug->mapobjCount[1]);
        OSReport("[mp] leaf: thrown from below, player 2 came %d above it\n", (int)debug->mapobjValue[0]);
        mpDebugTestDone("mapobj 2");
    }
}

#elif MP_DEBUG_MAPOBJ == 3
#define SNOW_CELLS 128  // SnowFloor.cpp: sTextureSize

static f32 snowDepth(SnowFloor* snow, const TVec3f& pos) {
    TVec3f point;
    f32 sum = 0.0f;
    s32 x0;
    s32 y0;

    if (!snow->calcLocalPoint(pos, &point)) {
        return -1.0f;
    }
    x0 = (s32)((point.x + 1.0f) * 0.5f * SNOW_CELLS);
    y0 = (s32)((1.0f - (point.y + 1.0f) * 0.5f) * SNOW_CELLS);
    for (s32 y = y0 - 2; y <= y0 + 2; y++) {
        for (s32 x = x0 - 2; x <= x0 + 2; x++) {
            if (x >= 0 && x < SNOW_CELLS && y >= 0 && y < SNOW_CELLS) {
                sum += snow->mSnowDepth[y * SNOW_CELLS + x];
            }
        }
    }
    return sum / 25.0f;
}

// A spot on the snow, `along` its axis (-1..1).
static TVec3f snowSpot(const SnowFloor* snow, f32 along) {
    return snow->mPosition + snow->mUp * (snow->mRadius + 60.0f) + snow->mAxis * (snow->mHalfLength * along);
}

static void snow(MpState* state, u32 t) {
    MpDebug* debug = &state->debug;
    MarioActor* player2 = state->player2;
    SnowFloor* floor = static_cast< SnowFloor* >(debug->mapobjTarget);
    f32 depth;

    if (t == START) {
        floor = static_cast< SnowFloor* >(findObject(VTABLE_SNOW_FLOOR, MP_DEBUG_MAPOBJ_N));
        debug->mapobjTarget = floor;
        if (floor != nullptr) {
            debug->mapobjValue[0] = snowDepth(floor, snowSpot(floor, 0.0f));
            put(player2, snowSpot(floor, 0.0f));
        }
    }
    if (floor == nullptr || t > START + 400) {
        return;
    }
    if (t == START + 290) {
        debug->mapobjValue[3] = snowDepth(floor, snowSpot(floor, -0.5f));
        put(player2, snowSpot(floor, -0.5f));
    }
    depth = snowDepth(floor, player2->mPosition);
    if (t == START + 150) {
        debug->mapobjValue[1] = depth;
    } else if (t == START + 240) {
        debug->mapobjValue[2] = depth;
    } else if (t == START + 400) {
        debug->mapobjValue[4] = depth;
    }
    if (t % 10 == 0) {
        OSReport("[mp] snow t=%u: depth %d around player 2 at (%d %d %d), ground %d, spin %d pound %d, player 1 %d away\n", t, (int)depth,
                 (int)player2->mPosition.x, (int)player2->mPosition.y, (int)player2->mPosition.z, player2->getMovementStates()._1,
                 player2->getMovementStates()._F, player2->getDrawStates()._14,
                 (int)state->player1->mPosition.distance(player2->mPosition));
    }
    if (t == START + 400) {
        OSReport("[mp] snow: depth %d before, %d in the walk's trench, %d after the spin, %d before and %d after the pound\n",
                 (int)debug->mapobjValue[0], (int)debug->mapobjValue[1], (int)debug->mapobjValue[2], (int)debug->mapobjValue[3],
                 (int)debug->mapobjValue[4]);
        mpDebugTestDone("mapobj 3");
    }
}

#elif MP_DEBUG_MAPOBJ == 4
// (mapobjCount[0]: how often the player was pushed; mapobjValue[0]: the
// sum of those moves.)
static void rock(MpState* state, u32 t) {
    MpDebug* debug = &state->debug;
    MarioActor* player2 = state->player2;
    LiveActor* object = debug->mapobjTarget;
    TVec3f up;
    TVec3f side;
    TVec3f moved;
    f32 away;

    if (t == START) {
        object = findObject(0, 0);
        debug->mapobjTarget = object;
        OSReport("[mp] rock: %s, vtable %p, at (%d %d %d)\n", object->mName, *reinterpret_cast< void** >(object),
                 (int)object->mPosition.x, (int)object->mPosition.y, (int)object->mPosition.z);
    }
    if (object == nullptr || t > START + 80) {
        return;
    }
    MR::calcUpVec(&up, object);
    MR::calcFrontVec(&side, object);
    // One frame put beside its axis, the next frame looked at: moved away
    // from the axis, or only fallen.
    if (t % 2 == 1) {
        moved = player2->mPosition - object->mPosition;
        away = moved.dot(side) - 60.0f;
        if (away > 1.0f) {
            debug->mapobjCount[0]++;
            debug->mapobjValue[0] += away;
        }
        if (t < START + 10) {
            OSReport("[mp] rock t=%u: player 2 moved %d away from its axis, %d up\n", t, (int)away, (int)moved.dot(up) - 100);
        }
    } else {
        put(player2, object->mPosition + side * 60.0f + up * 100.0f);
    }
    if (t == START + 80) {
        OSReport("[mp] rock: player 2 pushed %ld of 40 times, %d on average\n", debug->mapobjCount[0],
                 debug->mapobjCount[0] != 0 ? (int)(debug->mapobjValue[0] / debug->mapobjCount[0]) : 0);
        mpWarpBeside(player2, state->player1);
        mpDebugTestDone("mapobj 4");
    }
}

#elif MP_DEBUG_MAPOBJ == 5
// (TrickRabbitSnowCollect::mRabbit, mRabbitNum: private.)
static TrickRabbitSnow** rabbitList(const TrickRabbitSnowCollect* game) {
    return *reinterpret_cast< TrickRabbitSnow** const* >(reinterpret_cast< const u8* >(game) + 0xCC);
}

static s32 rabbitNum(const TrickRabbitSnowCollect* game) {
    return *reinterpret_cast< const s32* >(reinterpret_cast< const u8* >(game) + 0xD0);
}

static bool isNerveAt(const LiveActor* actor, u32 nerve) {
    return reinterpret_cast< u32 >(actor->mSpine->getCurrentNerve()) == nerve;
}

static void rabbits(MpState* state, u32 t) {
    MpDebug* debug = &state->debug;
    TrickRabbitSnowCollect* game = static_cast< TrickRabbitSnowCollect* >(debug->mapobjTarget);
    MarioActor* player1 = state->player1;
    bool demo = MR::isDemoActive();
    s32 caught = 0;

    if (t == START) {
        game = static_cast< TrickRabbitSnowCollect* >(findObject(VTABLE_SNOW_COLLECT, 0));
        debug->mapobjTarget = game;
        if (game == nullptr) {
            return;
        }
        OSReport("[mp] rabbits: %d, their game starts at (%d %d %d), player 1 %d away\n", (int)rabbitNum(game), (int)game->mPosition.x,
                 (int)game->mPosition.y, (int)game->mPosition.z, (int)player1->mPosition.distance(game->mPosition));
        put(state->player2, game->mPosition + upAt(game, game->mPosition) * 100.0f);
    }
    if (game == nullptr || t < START || debug->mapobjCount[3] != 0) {
        return;
    }
    // (mapobjCount: 0 frames player 1 has been free, 1 caught at the last
    // look, 2 frames of the catch's cutscene, 3 done.)
    debug->mapobjCount[0] = !demo && player1->isEnableNerveChange() && !player1->_482 ? debug->mapobjCount[0] + 1 : 0;
    for (s32 i = 0; i < rabbitNum(game); i++) {
        caught += rabbitList(game)[i]->isGiveUp();
    }
    if (static_cast< u32 >(caught) != debug->mapobjCount[1]) {
        debug->mapobjCount[1] = caught;
        OSReport("[mp] rabbits: t=%u %d of %d have given up, player 2 parked %d\n", t, (int)caught, (int)rabbitNum(game),
                 state->player2Parked);
    }
    debug->mapobjCount[2] = demo ? debug->mapobjCount[2] + 1 : 0;
    if (debug->mapobjCount[2] == 30 && debug->mapobjFrame != 0) {
        const LiveActor* rabbit = rabbitList(game)[debug->mapobjFrame - 1];

        OSReport("[mp] rabbits: in its cutscene, player 1 %d away from it, player 2 parked %d\n",
                 (int)player1->mPosition.distance(rabbit->mPosition), state->player2Parked);
    }
    if (caught == rabbitNum(game) && isNerveAt(game, NERVE_SNOW_END) && debug->mapobjCount[0] > 60) {
        OSReport("[mp] rabbits: all caught, the star is out, player 2 parked %d\n", state->player2Parked);
        debug->mapobjCount[3] = 1;
        mpDebugTestDone("mapobj 5");
    }
    if (t % 60 == 0) {
        OSReport("[mp] rabbits t=%u: demo %d, player 1 free %u frames, player 2 parked %d\n", t, demo, debug->mapobjCount[0],
                 state->player2Parked);
    }
    if (debug->mapobjCount[0] < 90 || state->player2Parked) {
        return;
    }
    for (s32 i = 0; i < rabbitNum(game); i++) {
        TrickRabbitSnow* rabbit = rabbitList(game)[i];

        if (rabbit->isGiveUp()) {
            continue;
        }
        if (isNerveAt(rabbit, NERVE_SNOW_HIDE)) {
            rabbit->setNerve(reinterpret_cast< const Nerve* >(NERVE_SNOW_APPEAR));
        } else if (isNerveAt(rabbit, NERVE_SNOW_RUNAWAY) && t % 10 == 0) {
            debug->mapobjFrame = i + 1;
            put(state->player2, rabbit->mPosition);
        }
        return;
    }
}
#endif

void mpDebugMapObjFrame(MpState* state) {
    u32 t = state->debug.stageFrames;

    if (state->player1 == nullptr || state->player2 == nullptr) {
        return;
    }
    if (t == 1) {
        state->debug.mapobjTarget = nullptr;
        state->debug.mapobjFrame = 0;
        for (s32 i = 0; i < 4; i++) {
            state->debug.mapobjCount[i] = 0;
        }
    }
    if (t < START) {
        return;
    }
#if MP_DEBUG_MAPOBJ == 1
    seesaw(state, t);
#elif MP_DEBUG_MAPOBJ == 2
    leaf(state, t);
#elif MP_DEBUG_MAPOBJ == 3
    snow(state, t);
#elif MP_DEBUG_MAPOBJ == 4
    rock(state, t);
#elif MP_DEBUG_MAPOBJ == 5
    rabbits(state, t);
#endif
}

static void press(s32 channel, u32 button, bool first) {
    u32* words = mpPadButtons(channel);

    if (words != nullptr) {
        words[1] |= button;
        if (first) {
            words[2] |= button;
        }
    }
}

void mpDebugMapObjInput() {
    MpState* state = mpState();
    u32 t = state->debug.stageFrames;

    if (state->player2 == nullptr || t < START) {
        return;
    }
#if MP_DEBUG_MAPOBJ == 2
    if (t < START + 300 && t % 40 < 12) {
        press(0, KPAD_A, t % 40 == 0);  // player 1 jumps
    }
#elif MP_DEBUG_MAPOBJ == 3
    WPad* pad = MR::getWPad(1);

    if (t >= START + 60 && t < START + 160) {
        pad->mStick->mStick.x = 0.0f;
        pad->mStick->mStick.y = 0.5f;
        pad->mStick->mSpeed = 0.5f;
    }
    if (t >= START + 200 && t < START + 203) {
        pad->mCorePadSwing->mIsSwing = true;
        pad->mCorePadSwing->mIsTriggerSwing = t == START + 200;
    }
    if (t >= START + 320 && t < START + 326) {
        press(1, KPAD_A, t == START + 320);
    }
    if (t >= START + 334 && t < START + 340) {
        press(1, KPAD_NUNCHUK_Z, t == START + 334);
    }
#elif MP_DEBUG_MAPOBJ == 5
    // Talks: A held for 5 frames in every 40.
    if (MR::isDemoActive() && state->debug.frame % 40 < 5) {
        press(0, KPAD_A, state->debug.frame % 40 == 0);
    }
#endif
}
#endif
#endif
