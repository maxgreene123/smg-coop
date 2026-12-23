/* MP_DEBUG_WALK (debug builds): a player walks where only gravity of its own
 * kind lets them (player 2; player 1 with MP_DEBUG_WALK_WHO=1). The stick is
 * worked out each frame from the player's own camera and the way to go.
 * t = frames since player 2 appeared. Ends with "test done: walk".
 *
 * MP_DEBUG_WALK=1 [MP_DEBUG_WALK_X/_Y/_Z]: a Bee on a honey wall (the wall
 * code "Fur": MarioActor::checkBeeWallStick). Default: HoneyBeeExGalaxy's
 * first climbing planet.
 *   t=1100  the player becomes a Bee (its explanation counted as seen)
 *   t=1150  the honey wall nearest the spot is looked for with level lines
 *           towards the spot from 32 sides at 9 heights
 *   t=1200  the player is put 120 in front of it, the stick into the wall
 *   then, once they stick to it, the stick up the wall for 240 frames
 * Lines "walk t=N bee wall W up H ground G" every 10 frames: W is
 * MarioActor::mBeeWallWalk (0: not on a wall), H the height above the spot
 * the wall was met at. A pass: "sticks to the wall", W stays above 0, H
 * grows by 200 or more.
 *
 * MP_DEBUG_WALK=2 [MP_DEBUG_WALK_LEG=0, 1 or 2], with MP_DEBUG_BOSS_X/_Y/_Z
 * at Megaleg: up his leg on foot. 300 frames after his start cutscene the
 * player is put beside the leg above the foot; the leg's own gravity takes
 * them; the stick goes to the knee, round it onto the thigh, over the hip
 * onto the body and up to the glass dome. The turning rocks on the thigh
 * throw a plain walker off: 240 frames there, then the player is put on the
 * plate over the hip.
 * Lines "walk t=N leg: stage S to go D | on him O ground G ...": S 0 knee,
 * 1 the knee's far side, 2 hip, 3 body; O whether the gravity they stand in
 * is Megaleg's (MR::isTripoddBossParts). A pass: "reaches the knee", "the
 * knee's far side", "the hip", "the top".
 *
 * MP_DEBUG_WALK=3, with MP_DEBUG_BOSS_X/_Y/_Z at Megaleg: under his foot.
 * The player is held where a foot is about to come down, once: "walk t=N
 * under the foot: height H squashed S lives L", S the squash timer
 * (MarioActor::_390), every 20 frames. A pass: "squashed under foot", a
 * respawn 60 frames later with S 0, then "walked M in 60 frames", M 300 or
 * more.
 */
#include "kamek.h"
#include "mp.hpp"

#ifdef MP_DEBUG
#ifndef MP_DEBUG_WALK
void mpDebugWalkFrame(MpState*) {
}

void mpDebugWalkInput() {
}
#else
#include "Game/Boss/TripodBossAccesser.hpp"
#include "Game/Boss/TripodBossLeg.hpp"
#include "Game/Boss/TripodBossMovableArea.hpp"
#include "Game/Scene/SceneObjHolder.hpp"
#include "Game/Gravity/GravityInfo.hpp"
#include "Game/LiveActor/LiveActor.hpp"
#include "Game/LiveActor/Spine.hpp"
#include "Game/Map/HitInfo.hpp"
#include "Game/Player/MarioAccess.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/System/WPad.hpp"
#include "Game/System/WPadHolder.hpp"
#include "Game/System/WPadStick.hpp"
#include "Game/Util/CameraUtil.hpp"
#include "Game/Util/DemoUtil.hpp"
#include "Game/Util/EventUtil.hpp"
#include "Game/Util/GravityUtil.hpp"
#include "Game/Util/MapUtil.hpp"
#include "Game/Util/MathUtil.hpp"
#include <cstring>
#include <revolution/kpad.h>
#include <revolution/os.h>

#ifndef MP_DEBUG_WALK_WHO
#define MP_DEBUG_WALK_WHO 2
#endif
#ifndef MP_DEBUG_WALK_LEG
#define MP_DEBUG_WALK_LEG 0
#endif

static MarioActor* walker(MpState* state) {
    return MP_DEBUG_WALK_WHO == 1 ? state->player1 : state->player2;
}

// The walker's goal for the stick (mpDebugWalkInput): MpDebug::spot, while
// MpDebug::spotFrame is not 0.
static void walkTo(MpDebug* debug, const TVec3f& goal, u32 t) {
    debug->spot[0] = goal.x;
    debug->spot[1] = goal.y;
    debug->spot[2] = goal.z;
    debug->spotFrame = t;
}

static void putWalker(MpState* state, const TVec3f& spot) {
    MarioActor* who = walker(state);

    mpWarpPlayer(who, spot);
    who->getMario()->invalidateRelativePosition();
    state->landingFrames = 0;  // (flyin.cpp's landing guard would take a player 2 far below player 1 back)
}

#if MP_DEBUG_WALK == 1
#ifndef MP_DEBUG_WALK_X
#define MP_DEBUG_WALK_X (-15900.0f)  // (scripts/collision.py BeeWallClimbPlanetA --wall Fur)
#define MP_DEBUG_WALK_Y 13300.0f
#define MP_DEBUG_WALK_Z (-1250.0f)
#endif

static bool findHoney(const TVec3f& spot, TVec3f* place, TVec3f* normal) {
    f32 best = -1.0f;

    for (s32 h = -4; h <= 4; h++) {
        for (s32 i = 0; i < 32; i++) {
            f32 angle = i * 0.19634954f;
            TVec3f side(MR::cos(angle), 0.0f, MR::sin(angle));
            TVec3f from = spot + side * 3000.0f;
            TVec3f hit;
            Triangle wall;

            from.y += h * 300.0f;
            if (!MR::getFirstPolyOnLineToMap(&hit, &wall, from, side * -6000.0f) ||
                strcmp(MR::getWallCodeString(&wall), "Fur") != 0) {
                continue;
            }
            if (best < 0.0f || hit.distance(spot) < best) {
                best = hit.distance(spot);
                *place = hit;
                *normal = *wall.getFaceNormal();
            }
        }
    }
    return best >= 0.0f;
}

void mpDebugWalkFrame(MpState* state) {
    MpDebug* debug = &state->debug;
    MarioActor* who = walker(state);
    u32 t = debug->stageFrames;
    TVec3f* wall = reinterpret_cast< TVec3f* >(debug->spotUp);  // the wall's normal
    TVec3f* met = reinterpret_cast< TVec3f* >(debug->camWalkLast);  // where they were put

    if (state->player1 == nullptr || state->player2 == nullptr) {
        return;
    }
    if (t == 1) {
        debug->bindFrame = 0;  // since when they stick to the wall
    }
    if (t == 1100) {
        MR::onGameEventFlagBeeMarioAtFirst();
        if (MP_DEBUG_WALK_WHO == 2) {
            mpActAsPlayer2(MarioAccess::changeItemStatus, 2);
        } else {
            MarioAccess::changeItemStatus(2);
        }
        OSReport("[mp] walk t=%u: player %d a Bee\n", t, MP_DEBUG_WALK_WHO);
    }
    if (t == 1150) {
        TVec3f spot(MP_DEBUG_WALK_X, MP_DEBUG_WALK_Y, MP_DEBUG_WALK_Z);
        TVec3f place;

        if (!findHoney(spot, &place, wall)) {
            OSReport("[mp] walk t=%u: no honey wall near the spot\n", t);
            return;
        }
        *met = place;
        OSReport("[mp] walk t=%u: honey wall at (%d %d %d), normal (%d %d %d)/100\n", t, (int)place.x, (int)place.y,
                 (int)place.z, (int)(wall->x * 100.0f), (int)(wall->y * 100.0f), (int)(wall->z * 100.0f));
    }
    if (met->squared() < 1.0f || t < 1200 || t > 1600) {
        return;
    }
    if (t == 1200) {
        putWalker(state, *met + *wall * 120.0f);
        walkTo(debug, *met - *wall * 500.0f, t);
    }
    if (debug->bindFrame == 0 && who->mBeeWallWalk != 0) {
        debug->bindFrame = t;
        OSReport("[mp] walk t=%u: player %d sticks to the wall\n", t, MP_DEBUG_WALK_WHO);
    }
    if (debug->bindFrame != 0) {
        if (t < debug->bindFrame + 90) {
            walkTo(debug, who->mPosition + TVec3f(0.0f, 1000.0f, 0.0f), t);
        } else {
            debug->spotFrame = 0;  // (stop below the panel's top, stay there)
        }
    }
    if (t % 10 == 0) {
        const TVec3f& gravity = who->getAirGravityVec();

        OSReport("[mp] walk t=%u bee wall %u up %d ground %d mode %u at (%d %d %d) gravity (%d %d %d)/100\n", t,
                 who->mBeeWallWalk, (int)(who->mPosition.y - met->y), who->getMovementStates()._1, who->mPlayerMode,
                 (int)who->mPosition.x, (int)who->mPosition.y, (int)who->mPosition.z, (int)(gravity.x * 100.0f),
                 (int)(gravity.y * 100.0f), (int)(gravity.z * 100.0f));
    }
    if (t == 1600 || (debug->bindFrame != 0 && t == debug->bindFrame + 240)) {
        debug->spotFrame = 0;
        met->zero();
        mpDebugTestDone("walk");
    }
}
#else
// Megaleg's joints (TripodBoss::initBoneInfo): seven a leg (0 the hip, 1 the
// knee, 2 the foot), 21 the body.
static void joint(TPos3f* mtx, s32 index) {
    MR::getTripodBossJointMatrix(mtx, index);
}

static TVec3f jointPos(s32 index) {
    TPos3f mtx;
    TVec3f pos;

    joint(&mtx, index);
    mtx.getTrans(pos);
    return pos;
}

static bool onMegaleg(const MarioActor* who) {
    GravityInfo info;
    TVec3f gravity;

    MR::calcGravityAndMagnetVector(who, who->mPosition, &gravity, &info, 0);
    return info.mGravityInstance != nullptr && MR::isTripoddBossParts(reinterpret_cast< const NameObj* >(info.mGravityInstance->mHost));
}

void mpDebugWalkFrame(MpState* state) {
    static const char* const cReached[] = { "the knee", "the knee's far side", "the hip", "the top" };
    MpDebug* debug = &state->debug;
    MarioActor* who = walker(state);
    u32 t = debug->stageFrames;
    u32 since;

    if (state->player1 == nullptr || state->player2 == nullptr) {
        return;
    }
    if (t == 1) {
        debug->bindFrame = 0;
        debug->camWalkKind = 0;
        debug->camWalkChanged = 0;
        debug->spotFrame = 0;
    }
    if (debug->bossStep == 0 || debug->camWalkKind == 5 || !MR::isStartedTripodBoss()) {
        return;
    }
    // From 300 frames in a row with both in play after the start cutscene.
    if (debug->bindFrame == 0) {
        if (MR::isDemoActive() || state->player2Parked) {
            debug->camWalkChanged = t;
        } else if (t >= debug->camWalkChanged + 300) {
            debug->bindFrame = t;
            debug->camWalkKind = 0;
        }
        if (debug->bindFrame == 0) {
            return;
        }
    }
    since = t - debug->bindFrame;
#if MP_DEBUG_WALK == 2
    s32 leg = MP_DEBUG_WALK_LEG * 7;
    TVec3f foot = jointPos(leg + 2);
    TVec3f knee = jointPos(leg + 1);
    TVec3f hip = jointPos(leg);
    TVec3f body = jointPos(21);

    if (since == 0) {
        TVec3f limb = knee - foot;
        TVec3f out = foot - body;

        OSReport("[mp] walk t=%u leg %d: foot (%d %d %d) knee (%d %d %d) hip (%d %d %d) body (%d %d %d)\n", t,
                 MP_DEBUG_WALK_LEG, (int)foot.x, (int)foot.y, (int)foot.z, (int)knee.x, (int)knee.y, (int)knee.z, (int)hip.x,
                 (int)hip.y, (int)hip.z, (int)body.x, (int)body.y, (int)body.z);
        MR::normalize(&limb);
        out -= limb * out.dot(limb);
        MR::normalize(&out);
        putWalker(state, foot + limb * 500.0f + out * 500.0f);
    }
    if (who->mHealth == 1) {
        who->mHealth = 3;  // (the Goombas on his legs are not the test)
    }
    if (debug->camWalkKind < 4) {
        TPos3f mtx;
        TVec3f up;
        TVec3f plate;  // the hip's own "up": the round plate's normal
        TVec3f goal;
        TVec3f to;
        s32 stage = debug->camWalkKind;

        joint(&mtx, 21);
        mtx.getYDir(up);
        joint(&mtx, leg);
        mtx.getYDir(plate);
        if (stage == 0) {
            goal = knee;
        } else if (stage == 1) {
            // Round the knee, the side away from the leg's crook.
            TVec3f shin = knee - foot;
            TVec3f thigh = knee - hip;

            MR::normalize(&shin);
            MR::normalize(&thigh);
            goal = shin + thigh;
            MR::normalize(&goal);
            goal = knee + goal * 700.0f;
        } else if (stage == 2) {
            // Along the middle of the thigh (its gravity ends at its sides),
            // onto the round plate over the hip.
            TVec3f thigh = hip - knee;
            TVec3f shin = knee - foot;  // (the leg's crook is square: the thigh's "up")
            f32 length = thigh.length();

            MR::normalize(&thigh);
            MR::normalize(&shin);
            f32 along = (who->mPosition - knee).dot(thigh) + 500.0f;

            goal = knee + thigh * (along < length ? along : length) + shin * 600.0f;
        } else {
            goal = body + up * 2800.0f;
        }
        walkTo(debug, goal, t);
        if (stage == 2) {
            goal = hip + plate * 600.0f;
        }
        to = goal - who->mPosition;
        // No nearer than 20 frames ago: a step in his armour (some of it
        // turns, and carries the player sideways). A jump (mpDebugWalkInput).
        if (since % 20 == 0) {
            debug->camWalkStep = debug->camWalkLast[0] - to.length() < 60.0f ? 1.0f : 0.0f;
            debug->camWalkLast[0] = to.length();
        }
        if (since % 20 == 0) {
            const TVec3f& gravity = who->getAirGravityVec();

            OSReport("[mp] walk t=%u leg: stage %ld to go %d | on him %d ground %d life %u at (%d %d %d) gravity (%d %d %d)/100 | foot %d knee %d hip %d body %d away\n",
                     t, stage, (int)to.length(), onMegaleg(who), who->getMovementStates()._1, who->mHealth,
                     (int)who->mPosition.x, (int)who->mPosition.y, (int)who->mPosition.z, (int)(gravity.x * 100.0f),
                     (int)(gravity.y * 100.0f), (int)(gravity.z * 100.0f), (int)who->mPosition.distance(foot),
                     (int)who->mPosition.distance(knee), (int)who->mPosition.distance(hip), (int)who->mPosition.distance(body));
        }
        // There: beside the joint (its shell keeps them some way off), on
        // him. The top: round the glass dome (which stops them), as high.
        if (onMegaleg(who) && (stage == 3 ? (who->mPosition - body).dot(up) > 1000.0f :
                                            to.length() < (stage == 1 ? 400.0f : 800.0f))) {
            OSReport("[mp] walk t=%u: player %d reaches %s\n", t, MP_DEBUG_WALK_WHO, cReached[stage]);
            debug->camWalkKind = stage + 1;
            debug->camWalkChanged = t;
        } else if (stage == 2 && t == debug->camWalkChanged + 240) {
            // The turning rings on his thigh throw a plain walker off
            // somewhere: the rest of the way from the plate over the hip.
            OSReport("[mp] walk t=%u: player %d put on the plate over the hip\n", t, MP_DEBUG_WALK_WHO);
            putWalker(state, hip + plate * 900.0f);
        }
    }
    if (debug->camWalkKind == 4 || since == 3000) {
        debug->spotFrame = 0;
        debug->camWalkKind = 5;  // (over)
        mpDebugTestDone("walk");
    }
#else
    // (TripodBossAccesser::mBoss, private)
    TripodBoss* boss = *reinterpret_cast< TripodBoss** >(
        reinterpret_cast< u8* >(MR::getSceneObj< TripodBossAccesser >(SceneObj_TripodBossAccesser)) + 0xC);
    TVec3f centre = boss->mMovableArea->mCenter;  // the planet's
    s32 leg = 0;
    f32 height = -10000.0f;

    MR::requestStartTripodBossStepSequence(0);  // (as with player 1 in the first of his step areas)
    // Before the squash: the foot highest up; from then on the one that did it.
    for (s32 i = 0; i < 3; i++) {
        f32 above = boss->mLegs[i]->mForceEndPoint.distance(centre) - 3000.0f;

        if (debug->camWalkKind == 0 ? above > height : i == debug->camWalkStep) {
            height = above;
            leg = i;
        }
    }
    if (debug->camWalkKind == 0) {
        TVec3f under = boss->mLegs[leg]->mForceEndPoint - centre;

        MR::normalize(&under);
        under = centre + under * 3150.0f;
        if (height > 700.0f && since % 10 == 0 && who->mPosition.distance(under) > 250.0f) {
            putWalker(state, under);
        }
        if (who->_390 != 0) {
            debug->camWalkKind = 1;
            debug->camWalkStep = leg;
            debug->camWalkChanged = t;
            OSReport("[mp] walk t=%u: player %d squashed under foot %ld\n", t, MP_DEBUG_WALK_WHO, leg);
        }
    }
    if (since % 20 == 0) {
        OSReport("[mp] walk t=%u under foot %ld: height %d squashed %u held %d%d life %u lives %d at (%d %d %d)\n", t, leg, (int)height,
                 who->_390, who->_B90, !who->_F44, who->mHealth, MR::getPlayerLeft(), (int)who->mPosition.x, (int)who->mPosition.y,
                 (int)who->mPosition.z);
    }
    // 150 frames after the squash (respawned after 60): 60 frames of stick.
    if (debug->camWalkKind != 0 && t == debug->camWalkChanged + 150) {
        TVec3f side;

        side.cross(who->getAirGravityVec(), TVec3f(1.0f, 0.0f, 0.0f));
        MR::normalize(&side);
        debug->camWalkLast[0] = who->mPosition.x;
        debug->camWalkLast[1] = who->mPosition.y;
        debug->camWalkLast[2] = who->mPosition.z;
        walkTo(debug, who->mPosition + side * 2000.0f, t);
    }
    if (debug->camWalkKind != 0 && t == debug->camWalkChanged + 210) {
        debug->spotFrame = 0;
        OSReport("[mp] walk t=%u: player %d walked %d in 60 frames, squashed %u animation %s\n", t, MP_DEBUG_WALK_WHO,
                 (int)who->mPosition.distance(TVec3f(debug->camWalkLast[0], debug->camWalkLast[1], debug->camWalkLast[2])),
                 who->_390, who->getMario()->getCurrentBckName());
    }
    if (since == 3000 || (debug->camWalkKind != 0 && t >= debug->camWalkChanged + 300)) {
        debug->camWalkKind = 5;
        mpDebugTestDone("walk");
    }
#endif
}
#endif

void mpDebugWalkInput() {
    MpState* state = mpState();
    MpDebug* debug = &state->debug;
    s32 channel = MP_DEBUG_WALK_WHO - 1;
    MarioActor* who = state->player2 != nullptr ? walker(state) : nullptr;
    WPad* pad = MR::getWPad(channel);
    u32* buttons = mpPadButtons(channel);

    if (who == nullptr || pad == nullptr || buttons == nullptr || debug->spotFrame == 0) {
        return;
    }
    {
        Mario* mario = who->getMario();
        TVec3f kept = mario->_398;
        TVec3f to(debug->spot[0] - who->mPosition.x, debug->spot[1] - who->mPosition.y, debug->spot[2] - who->mPosition.z);
        TVec3f up = -who->getAirGravityVec();
        TVec3f right;
        TVec3f ahead;
        TVec3f stick;
        f32 both;
        f32 whole;

        // Where the stick's right and its up would take the player, as the
        // game works it out from their own camera: not at right angles to
        // each other on a slope. The mix of the two that points the way.
        mario->calcMoveDir(1.0f, 0.0f, &right, false);
        mario->calcMoveDir(0.0f, 1.0f, &ahead, false);
        mario->_398 = kept;
        to -= up * to.dot(up);
        both = right.dot(ahead);
        whole = right.squared() * ahead.squared() - both * both;
        if (MR::normalizeOrZero(&to) || whole < 0.01f) {
            return;
        }
        stick.set((to.dot(right) * ahead.squared() - to.dot(ahead) * both) / whole,
                  (to.dot(ahead) * right.squared() - to.dot(right) * both) / whole, 0.0f);
        MR::normalizeOrZero(&stick);
        pad->mStick->mStick.x = stick.x;
        pad->mStick->mStick.y = stick.y;
        pad->mStick->mSpeed = 1.0f;
    }
#if MP_DEBUG_WALK == 2
    if (debug->camWalkStep != 0.0f) {
        u32 step = (debug->stageFrames - debug->bindFrame) % 20;

        if (step < 15) {
            buttons[1] |= KPAD_A;
            if (step == 0) {
                buttons[2] |= KPAD_A;
            }
        }
    }
#endif
}
#endif
#endif
