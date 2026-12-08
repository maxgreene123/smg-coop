/* MP_DEBUG_BOSS_FIGHT (debug builds): a boss fight driven to its end, with
 * MP_DEBUG_BOSS_X/Y/Z (the spots that start the fight) and
 * MP_DEBUG_BOSS_ACTOR=VTABLE (the boss, its nerve logged: debug.cpp).
 * t = frames since player 2 appeared.
 *   From MP_DEBUG_BOSS_START frames (default 240) after the last spot, every
 *   MP_DEBUG_BOSS_EVERY frames (default 150), while no cutscene runs and
 *   both players are in play, the attacker (player 2; MP_DEBUG_BOSS_WHO=1
 *   player 1; =3 the two take turns) attacks the target: the live actor with
 *   the vtable MP_DEBUG_BOSS_TARGET nearest the boss (default: the boss).
 *   MP_DEBUG_BOSS_HOW says how:
 *     1  (default) put MP_DEBUG_BOSS_SIDE units (default 120) beside the
 *        target, MP_DEBUG_BOSS_UP (default 40) above it, then spins: Wii
 *        Remote shaken for 3 frames (the real spin)
 *     2  put MP_DEBUG_BOSS_UP units (default 500) above the target, Nunchuk
 *        Z 12 frames later: a real ground pound
 *     3  the attack's message (MP_DEBUG_BOSS_MSG, default 1: the spin's
 *        ACTMES_PLAYER_PUNCH) from the attacker's body sensor to the
 *        target's sensor MP_DEBUG_BOSS_SENSOR (default "body"): what the
 *        attack sends, for attacks that need aiming the script cannot do
 *        (interaction.cpp makes player 2 "the player" for it, as for the
 *        real hit)
 *   Only while the target's nerve is MP_DEBUG_BOSS_TNRV or _TNRV2 (when
 *   given), and only while the target is within MP_DEBUG_BOSS_NEAR of
 *   player 1 (when given; then checked every frame, not every N frames).
 * Logs:
 *   "fight t=N player P attacks <target> (how) nrv X, D from it"
 *   "fight t=N | demo D | p1 life L lives X | p2 life M lives Y parked P out
 *    O | split S" whenever one of them changes, and every 5 seconds
 *   "fight t=N star appears: <star> grand G at (x y z)" once the boss's
 *   Power Star or Grand Star is out; once it waits (no cutscene), the taker
 *   (MP_DEBUG_BOSS_STAR_WHO: 1 or 2, default the attacker; 2 for WHO=3) is
 *   put on it every 10 frames
 *   "fight t=N: star get started", then "fight: next scene <stage>"
 * The test ends ("test done: fight") 120 frames into the scene after the
 * star-get.
 * MP_DEBUG_BOSS_LOSE (with the above, no attacks): the fight lost and won
 * back. Once the fight runs (the last spot, then 300 frames with no
 * cutscene): both players are killed in the same frame; 400 frames later
 * player 1's lives are set to 0 and player 1 is killed (a life of player
 * 2's is used); 400 frames later player 2's lives are set to 0 and player 2
 * is killed (out: sits out the rest of the stage); the test ends 600
 * frames later ("test done: lose").
 */
#include "kamek.h"
#include "mp.hpp"

#ifdef MP_DEBUG
#ifndef MP_DEBUG_BOSS_FIGHT
void mpDebugBossesFrame(MpState* state) {
}

void mpDebugBossesInput() {
}
#else
#include "Game/LiveActor/AllLiveActorGroup.hpp"
#include "Game/LiveActor/HitSensor.hpp"
#include "Game/LiveActor/LiveActor.hpp"
#include "Game/LiveActor/Spine.hpp"
#include "Game/MapObj/PowerStar.hpp"
#include "Game/Player/Mario.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Player/MarioHolder.hpp"
#include "Game/Scene/GameSceneFunction.hpp"
#include "Game/System/GameDataFunction.hpp"
#include "Game/System/WPad.hpp"
#include "Game/System/WPadHVSwing.hpp"
#include "Game/System/WPadHolder.hpp"
#include "Game/Util/ActorSensorUtil.hpp"
#include "Game/Util/DemoUtil.hpp"
#include "Game/Util/LiveActorUtil.hpp"
#include "Game/Util/SceneUtil.hpp"
#include <revolution/os.h>

#ifndef MP_DEBUG_BOSS_WHO
#define MP_DEBUG_BOSS_WHO 2
#endif
#ifndef MP_DEBUG_BOSS_HOW
#define MP_DEBUG_BOSS_HOW 1
#endif
#ifndef MP_DEBUG_BOSS_START
#define MP_DEBUG_BOSS_START 240
#endif
#ifndef MP_DEBUG_BOSS_EVERY
#define MP_DEBUG_BOSS_EVERY 150
#endif
#ifndef MP_DEBUG_BOSS_SIDE
#define MP_DEBUG_BOSS_SIDE 120.0f
#endif
#ifndef MP_DEBUG_BOSS_UP
#if MP_DEBUG_BOSS_HOW == 2
#define MP_DEBUG_BOSS_UP 500.0f
#else
#define MP_DEBUG_BOSS_UP 40.0f
#endif
#endif
#ifndef MP_DEBUG_BOSS_MSG
#define MP_DEBUG_BOSS_MSG 1  // ACTMES_PLAYER_PUNCH: the spin attack
#endif
#ifndef MP_DEBUG_BOSS_SENSOR
#define MP_DEBUG_BOSS_SENSOR "body"
#endif
#ifndef MP_DEBUG_BOSS_STAR_WHO
#if MP_DEBUG_BOSS_WHO == 1
#define MP_DEBUG_BOSS_STAR_WHO 1
#else
#define MP_DEBUG_BOSS_STAR_WHO 2
#endif
#endif

#define FIGHT_POWER_STAR_VTABLE 0x80587430    // __vt__9PowerStar (Power Stars and Grand Stars)
#define FIGHT_POWER_STAR_NRV_WAIT 0x806A0BF0  // NrvPowerStar::PowerStarNrvWait::sInstance
#define FIGHT_NUNCHUK_Z 0x2000
#ifndef MP_DEBUG_BOSS_PRESS
#define MP_DEBUG_BOSS_PRESS 12                // frames after the put: Z
#endif
#define FIGHT_POUND_PRESS MP_DEBUG_BOSS_PRESS
#define FIGHT_SPIN_FRAMES 3

static const char* const cFightHow[] = { "", "spin", "ground pound", "message" };

// Who attacks next (WHO=3: player 2 on even attacks, player 1 on odd).
static s32 attackerIndex(const MpDebug* debug) {
#if MP_DEBUG_BOSS_WHO == 3
    return debug->fightHits % 2 == 0 ? 1 : 0;
#else
    return MP_DEBUG_BOSS_WHO - 1;
#endif
}

static MarioActor* playerByIndex(MpState* state, s32 index) {
    return index == 0 ? state->player1 : state->player2;
}

// The live actor with the target's vtable nearest the boss.
static LiveActor* findFightTarget(MpState* state) {
    LiveActor* boss = state->debug.bossActor;
#ifdef MP_DEBUG_BOSS_TARGET
    AllLiveActorGroup* group = MR::getAllLiveActorGroup();
    LiveActor* best = nullptr;
    f32 bestDistance = 0.0f;
#ifdef MP_DEBUG_BOSS_NEAR
    const TVec3f& spot = state->player1->mPosition;  // (what flies at player 1: the one nearest them)
#else
    const TVec3f& spot = boss != nullptr ? boss->mPosition : state->player1->mPosition;
#endif

    for (s32 i = 0; i < group->getObjNum(); i++) {
        LiveActor* actor = group->getActor(i);
        f32 distance = actor->mPosition.squared(spot);
        if (*reinterpret_cast< u32* >(actor) == MP_DEBUG_BOSS_TARGET && !MR::isDead(actor) &&
            (best == nullptr || distance < bestDistance)) {
            best = actor;
            bestDistance = distance;
        }
    }
    return best;
#else
    return boss != nullptr && !MR::isDead(boss) ? boss : nullptr;
#endif
}

// The target may be hit now (its nerve, how near player 1 it is).
static bool isTargetReady(MpState* state, LiveActor* target) {
#ifdef MP_DEBUG_BOSS_TNRV
    const void* nerve = target->mSpine != nullptr ? target->mSpine->mCurrNerve : nullptr;
#ifdef MP_DEBUG_BOSS_TNRV2
    if (nerve != reinterpret_cast< const void* >(MP_DEBUG_BOSS_TNRV) && nerve != reinterpret_cast< const void* >(MP_DEBUG_BOSS_TNRV2)) {
#else
    if (nerve != reinterpret_cast< const void* >(MP_DEBUG_BOSS_TNRV)) {
#endif
        return false;
    }
#endif
#ifdef MP_DEBUG_BOSS_NEAR
    if (target->mPosition.squared(state->player1->mPosition) > MP_DEBUG_BOSS_NEAR * MP_DEBUG_BOSS_NEAR) {
        return false;
    }
#endif
    return true;
}

// A player in play: alive, not respawning, not parked, free to act.
static bool isInPlay(MpState* state, s32 index) {
    MarioActor* player = playerByIndex(state, index);

    if (player == nullptr || player->mHealth == 0 || state->respawnPending[index] || !player->isEnableNerveChange()) {
        return false;
    }
    return index == 0 ? !state->player1Parked : !state->player2Parked;
}

static void attack(MpState* state, LiveActor* target, s32 how, f32 up_) {
    MpDebug* debug = &state->debug;
    s32 index = attackerIndex(debug);
    MarioActor* attacker = playerByIndex(state, index);
    TVec3f up = -attacker->getAirGravityVec();
    TVec3f pos = target->mPosition;

#ifdef MP_DEBUG_BOSS_TARANTOX
    if (how == 4) {
        // A sling pod's hit (ACTMES_SLING_SHOOT_ATTACK) on Tarantox's
        // glands, then his vital spots, in turn; a pod hits only flying at
        // the spot (TombSpiderFunction::isAttackDirection): the attacker's
        // velocity is turned towards it.
        static const char* const cSpots[] = { "gland_front_l", "gland_front_r", "gland_rear_l", "gland_rear_r",
                                              "vital_spot_c", "vital_spot_l", "vital_spot_r", "eye" };
        const char* name = cSpots[debug->fightHits % (sizeof(cSpots) / sizeof(cSpots[0]))];
        HitSensor* sensor = target->getSensor(name);
        HitSensor* from = attacker->getSensor("body");
        bool taken = false;
        if (sensor != nullptr) {
            attacker->mVelocity = sensor->mPosition - from->mPosition;
            taken = MR::sendArbitraryMsg(0x9E, sensor, from);
        }
        OSReport("[mp] fight t=%u player %d hits Tarantox's %s (sling pod message): taken %d, %d from it\n", debug->stageFrames,
                 index + 1, name, taken, sensor != nullptr ? (int)sensor->mPosition.distance(from->mPosition) : -1);
    } else
#endif
    if (how == 3) {
        HitSensor* sensor = target->getSensor(MP_DEBUG_BOSS_SENSOR);
        bool taken = sensor != nullptr && MR::sendArbitraryMsg(MP_DEBUG_BOSS_MSG, sensor, attacker->getSensor("body"));
        OSReport("[mp] fight t=%u player %d attacks %p (message %d to %s: taken %d) nrv %p, %d from it\n", debug->stageFrames,
                 index + 1, target, MP_DEBUG_BOSS_MSG, MP_DEBUG_BOSS_SENSOR, taken,
                 target->mSpine != nullptr ? target->mSpine->mCurrNerve : nullptr, (int)target->mPosition.distance(attacker->mPosition));
    } else {
        if (how == 1) {
            // Beside the target, on the attacker's side of it (across "up").
            TVec3f side = attacker->mPosition - target->mPosition;
            side -= up * side.dot(up);
            if (side.squared() < 1.0f) {
                side.set(up.y, -up.x, 0.0f);
                if (side.squared() < 0.01f) {
                    side.set(0.0f, up.z, -up.y);
                }
            }
            side.setLength(MP_DEBUG_BOSS_SIDE);
            pos += side;
        }
        pos += up * up_;
#ifdef MP_DEBUG_BOSS_LEAD
        // Where a moving target will be when the attack lands.
        pos += target->mVelocity * MP_DEBUG_BOSS_LEAD;
#endif
        OSReport("[mp] fight t=%u player %d attacks %p (%s) nrv %p, %d from it\n", debug->stageFrames, index + 1, target,
                 cFightHow[how], target->mSpine != nullptr ? target->mSpine->mCurrNerve : nullptr,
                 (int)target->mPosition.distance(attacker->mPosition));
        mpWarpPlayer(attacker, pos);
        attacker->getMario()->invalidateRelativePosition();
    }
    debug->fightHow = how;
    debug->fightChannel = index;
    debug->fightHitFrame = debug->stageFrames;
    debug->fightHits++;
}

// Lives, health, parked, split, cutscene: logged on change and every 5 s.
static void logFight(MpState* state) {
    MpDebug* debug = &state->debug;
    MarioActor* p1 = state->player1;
    MarioActor* p2 = state->player2;
    s32 lives1 = GameDataFunction::getPlayerLeft();
    u32 watch = p1->mHealth | p2->mHealth << 4 | state->player2Parked << 8 | state->split.active << 9 |
                MR::isDemoActive() << 10 | state->player2Out << 11 | state->player1Parked << 12 |
                (lives1 & 0xFF) << 16 | (state->player2Lives & 0xFF) << 24;

    if (watch == debug->fightWatch && debug->stageFrames % 300 != 0) {
        return;
    }
    debug->fightWatch = watch;
    OSReport("[mp] fight t=%u | demo %d | p1 life %u lives %ld parked %d | p2 life %u lives %ld parked %d out %d | split %d | p2 %d from p1\n",
             debug->stageFrames, MR::isDemoActive(), p1->mHealth, lives1, state->player1Parked, p2->mHealth,
             state->player2Lives, state->player2Parked, state->player2Out, state->split.active,
             (int)p2->mPosition.distance(p1->mPosition));
    if (debug->stageFrames % 300 == 0) {
        OSReport("[mp] fight t=%u p1 nrv %p step %ld hidden %d bound %d | p2 nrv %p step %ld hidden %d bound %d\n", debug->stageFrames,
                 p1->mSpine->mCurrNerve, p1->mSpine->mStep, p1->_482, p1->_934, p2->mSpine->mCurrNerve, p2->mSpine->mStep,
                 p2->_482, p2->_934);
    }
}

// The boss's star: logged once it is out; the taker goes to it once it waits.
static void watchStar(MpState* state) {
    MpDebug* debug = &state->debug;
    u32 t = debug->stageFrames;
    LiveActor* star = debug->fightStar;

    if (star == nullptr && t % 10 == 0 && debug->bossStep != 0) {
        AllLiveActorGroup* group = MR::getAllLiveActorGroup();
        for (s32 i = 0; i < group->getObjNum(); i++) {
            LiveActor* actor = group->getActor(i);
            if (*reinterpret_cast< u32* >(actor) == FIGHT_POWER_STAR_VTABLE && !MR::isDead(actor) &&
                !MR::isHiddenModel(actor) && actor->getSensor("body") != nullptr) {
                star = actor;
                debug->fightStar = star;
                debug->fightStarFrame = t;
                OSReport("[mp] fight t=%u star appears: %p grand %d at (%d %d %d), %d from p1, nrv %p\n", t, star,
                         static_cast< PowerStar* >(star)->isGrandStar(), (int)star->mPosition.x, (int)star->mPosition.y,
                         (int)star->mPosition.z, (int)star->mPosition.distance(state->player1->mPosition),
                         star->mSpine->mCurrNerve);
                break;
            }
        }
    }
    if (star != nullptr && !debug->fightStarGet && t % 10 == 0 && !MR::isDemoActive() &&
        star->mSpine->mCurrNerve == reinterpret_cast< const Nerve* >(FIGHT_POWER_STAR_NRV_WAIT)) {
        MarioActor* taker = playerByIndex(state, MP_DEBUG_BOSS_STAR_WHO - 1);
        if (isInPlay(state, MP_DEBUG_BOSS_STAR_WHO - 1) && !taker->_934) {
            mpWarpPlayer(taker, star->getSensor("body")->mPosition);
            taker->getMario()->invalidateRelativePosition();
        }
    }
    if (!debug->fightStarGet && GameSceneFunction::isExecStageClearDemo()) {
        debug->fightStarGet = 1;
        debug->fightAfterFrames = 0;
        OSReport("[mp] fight t=%u: star get started\n", t);
    }
}

#ifdef MP_DEBUG_BOSS_LOSE
#define LOSE_START 300
#define LOSE_STEP 400

static void loseFight(MpState* state) {
    MpDebug* debug = &state->debug;
    u32 t = debug->stageFrames;

    if (debug->fightStep == 0) {
        // The fight has run LOSE_START frames with no cutscene.
        if (MR::isDemoActive() || state->player2Parked) {
            debug->fightStepFrame = t;
            return;
        }
        if (t < debug->fightStepFrame + LOSE_START || !isInPlay(state, 0) || !isInPlay(state, 1)) {
            return;
        }
        OSReport("[mp] fight t=%u lose: both players killed in the same frame\n", t);
        state->player1->forceKill(0);
        state->player2->forceKill(0);
    } else if (debug->fightStep == 1) {
        if (t < debug->fightStepFrame + LOSE_STEP || !isInPlay(state, 0) || !isInPlay(state, 1)) {
            return;
        }
        GameDataFunction::addPlayerLeft(-GameDataFunction::getPlayerLeft());
        OSReport("[mp] fight t=%u lose: player 1 at %ld lives killed (player 2 has %ld)\n", t,
                 GameDataFunction::getPlayerLeft(), state->player2Lives);
        state->player1->forceKill(0);
    } else if (debug->fightStep == 2) {
        if (t < debug->fightStepFrame + LOSE_STEP || !isInPlay(state, 0) || !isInPlay(state, 1)) {
            return;
        }
        state->player2Lives = 0;
        OSReport("[mp] fight t=%u lose: player 2 at 0 lives killed\n", t);
        state->player2->forceKill(0);
    } else {
        if (debug->fightStep == 3 && t == debug->fightStepFrame + 600) {
            mpDebugTestDone("lose");
        }
        return;
    }
    debug->fightStep++;
    debug->fightStepFrame = t;
}
#endif

#ifdef MP_DEBUG_BOSS_KOOPA
#include "Game/Boss/Koopa.hpp"
#include "Game/Boss/KoopaSequencer.hpp"
#include "Game/System/NerveExecutor.hpp"

// Bowser's fight as it is won: he hip-drops at the player (where they
// stand when he hangs in the air) and lands on a damage plate (it breaks:
// lava); he runs, burnt: a spin on his tail; he flies off spinning: a spin
// on his body. The attacker stands on the damage plate nearest him until
// he hangs in the air, then steps 700 aside; then spins at his tail, then
// at his body.
#define KOOPA_PLATE_VTABLE 0x80575F44  // __vt__25KoopaBattleMapDamagePlate
#define KOOPA_NRV(a) reinterpret_cast< const Nerve* >(a)
#define KOOPA_PLATE_WAIT KOOPA_NRV(0x806A01E0)
#define KOOPA_MAIN_HIP_DROP KOOPA_NRV(0x8069E9D4)
#define KOOPA_MAIN_CHASE 0x8069E9B0       // ... Wander, Search, Find: the next three words
#define KOOPA_MAIN_DAMAGE_ESCAPE KOOPA_NRV(0x8069E9E0)
#define KOOPA_HIP_RUN 0x8069EB60          // ... JumpStart, JumpUp: the next two words
#define KOOPA_HIP_JUMP_WAIT_AIR KOOPA_NRV(0x8069EB6C)
#define KOOPA_ESCAPE_RUN 0x8069EBE4       // ... EscapeFind, EscapeEnd: the next two words
#define KOOPA_TAIL_RUN_START 0x8069EBF0   // ... StartFinal, TailRun, TailRunFinal, TailRunEnd, TailRunEndFinal
#define KOOPA_TAIL_RUN_END_FINAL 0x8069EC04

static const NerveExecutor* koopaState(const void* base, u32 offset) {
    return *reinterpret_cast< NerveExecutor* const* >(reinterpret_cast< const char* >(base) + offset);
}

static void koopaSpinAt(MpState* state, MarioActor* attacker, LiveActor* koopa, const char* sensorName) {
    HitSensor* sensor = koopa->getSensor(sensorName);
    TVec3f up = -attacker->getAirGravityVec();
    TVec3f pos = sensor != nullptr ? sensor->mPosition : koopa->mPosition;
    TVec3f side = attacker->mPosition - pos;

    side -= up * side.dot(up);
    if (side.squared() < 1.0f) {
        side.set(up.y, -up.x, 0.0f);
    }
    side.setLength(MP_DEBUG_BOSS_SIDE);
    pos += side;
    pos += up * MP_DEBUG_BOSS_UP;
    OSReport("[mp] fight t=%u player %d spins at Bowser's %s\n", state->debug.stageFrames, attackerIndex(&state->debug) + 1,
             sensorName);
    mpWarpPlayer(attacker, pos);
    attacker->getMario()->invalidateRelativePosition();
    state->debug.fightHow = 1;
    state->debug.fightChannel = attackerIndex(&state->debug);
    state->debug.fightHitFrame = state->debug.stageFrames;
    state->debug.fightHits++;
}

static void fightKoopa(MpState* state, LiveActor* koopa) {
    MpDebug* debug = &state->debug;
    u32 t = debug->stageFrames;
    const KoopaSequencer* sequencer = static_cast< Koopa* >(koopa)->mSequencer;
    // KoopaSequencerVs1/Vs2::mBattleMain (0x28), KoopaSequencerVs3's (0x2C)
    const NerveExecutor* main = koopaState(sequencer, sequencer->mVs == 3 ? 0x2C : 0x28);
    const NerveExecutor* hipDrop = koopaState(main, 0x1C);  // KoopaBattleMain::mStateAttackHipDrop
    const NerveExecutor* escape = koopaState(main, 0x10);   // KoopaBattleBase::mStateDamageEscape
    const Nerve* mainNerve = main->mSpine->mCurrNerve;
    const Nerve* nerve = mainNerve == KOOPA_MAIN_HIP_DROP ? hipDrop->mSpine->mCurrNerve
                         : mainNerve == KOOPA_MAIN_DAMAGE_ESCAPE ? escape->mSpine->mCurrNerve : nullptr;
    u32 step = mainNerve == KOOPA_MAIN_HIP_DROP ? hipDrop->mSpine->mStep : mainNerve == KOOPA_MAIN_DAMAGE_ESCAPE ? escape->mSpine->mStep : 0;
    MarioActor* attacker = playerByIndex(state, attackerIndex(debug));
    u32 n = reinterpret_cast< u32 >(nerve);

    // (fightStepFrame, fightStep: the pair last logged.)
    if (reinterpret_cast< u32 >(mainNerve) != debug->fightStepFrame || n != debug->fightStep) {
        debug->fightStepFrame = reinterpret_cast< u32 >(mainNerve);
        debug->fightStep = n;
        OSReport("[mp] fight t=%u Bowser vs%lu lv%lu: battle nrv %p state nrv %p | p1 %d away life %u | p2 %d away life %u\n", t,
                 sequencer->mVs, sequencer->mLv, mainNerve, nerve, (int)koopa->mPosition.distance(state->player1->mPosition),
                 state->player1->mHealth, (int)koopa->mPosition.distance(state->player2->mPosition), state->player2->mHealth);
    }
    if (!isInPlay(state, attackerIndex(debug))) {
        return;
    }
    if (mainNerve == KOOPA_MAIN_DAMAGE_ESCAPE) {
        if (n >= KOOPA_ESCAPE_RUN && n <= KOOPA_ESCAPE_RUN + 8 && t >= debug->fightHitFrame + 40) {
            koopaSpinAt(state, attacker, koopa, "Tail");
        } else if (n >= KOOPA_TAIL_RUN_START && n <= KOOPA_TAIL_RUN_END_FINAL && t >= debug->fightHitFrame + 30 &&
                   (n < KOOPA_TAIL_RUN_START + 8 ? step > 60 : n < KOOPA_TAIL_RUN_START + 16 || step < 60)) {
            if (debug->fightStep2 % 2 == 0) {
                koopaSpinAt(state, attacker, koopa, "DamageEscapeBody");
            } else {
                // His spinning body pushes a player aside (DamageEscapePush,
                // from his second round on) and real spins at it often
                // miss: every other try sends what the spin sends.
                HitSensor* body = koopa->getSensor("DamageEscapeBody");
                bool taken = body != nullptr && MR::sendArbitraryMsg(ACTMES_PLAYER_PUNCH, body, attacker->getSensor("body"));
                OSReport("[mp] fight t=%u player %d: the spin's message to Bowser's DamageEscapeBody, taken %d\n", t,
                         attackerIndex(debug) + 1, taken);
                debug->fightHitFrame = t;
                debug->fightHow = 0;
            }
            debug->fightStep2++;
        }
        return;
    }
    if (mainNerve == KOOPA_MAIN_HIP_DROP && nerve == KOOPA_HIP_JUMP_WAIT_AIR && step >= 1) {
        if (debug->fightHitFrame != 0xFFFFFFFF) {
            // He has taken the attacker's place as his target: step aside.
            TVec3f side(attacker->getAirGravityVec().y, -attacker->getAirGravityVec().x, 0.0f);
            if (side.squared() < 0.01f) {
                side.set(0.0f, attacker->getAirGravityVec().z, -attacker->getAirGravityVec().y);
            }
            side.setLength(700.0f);
            mpWarpPlayer(attacker, attacker->mPosition + side);
            attacker->getMario()->invalidateRelativePosition();
#ifdef MP_DEBUG_BOSS_KOOPA_BAIT
            {
                MarioActor* partner = playerByIndex(state, 1 - attackerIndex(debug));
                if (isInPlay(state, 1 - attackerIndex(debug))) {
                    mpWarpPlayer(partner, partner->mPosition - side);
                    partner->getMario()->invalidateRelativePosition();
                }
            }
#endif
            OSReport("[mp] fight t=%u player %d steps off the plate\n", t, attackerIndex(debug) + 1);
            debug->fightHitFrame = 0xFFFFFFFF;  // (until the next hip drop)
        }
        return;
    }
    if (mainNerve == KOOPA_MAIN_HIP_DROP && n > KOOPA_HIP_RUN + 8) {
        return;  // landing
    }
    if (mainNerve != KOOPA_MAIN_HIP_DROP) {
        // He chases, searches, wanders: the attacker stands 400 in front of
        // him (he hip-drops at a player within 500 while chasing).
        u32 m = reinterpret_cast< u32 >(mainNerve);
        if (m >= KOOPA_MAIN_CHASE && m <= KOOPA_MAIN_CHASE + 12 && t % 5 == 0) {
            TVec3f up = -koopa->mGravity;
            TVec3f front = static_cast< Koopa* >(koopa)->mFront;
            front -= up * front.dot(up);
            if (front.squared() > 0.01f) {
                front.setLength(400.0f);
                mpWarpPlayer(attacker, koopa->mPosition + front + up * 100.0f);
                attacker->getMario()->invalidateRelativePosition();
            }
        }
        return;
    }
    // Anything else: on the damage plate nearest him (every frame while he
    // jumps, else every 30 frames when off it).
    {
        AllLiveActorGroup* group = MR::getAllLiveActorGroup();
        LiveActor* plate = nullptr;
        f32 best = 0.0f;
        for (s32 i = 0; i < group->getObjNum(); i++) {
            LiveActor* actor = group->getActor(i);
            f32 d = actor->mPosition.squared(koopa->mPosition);
            if (*reinterpret_cast< u32* >(actor) == KOOPA_PLATE_VTABLE && !MR::isDead(actor) &&
                actor->mSpine->mCurrNerve == KOOPA_PLATE_WAIT && (plate == nullptr || d < best)) {
                plate = actor;
                best = d;
            }
        }
        if (plate == nullptr) {
            return;
        }
        // (Once: he lands where the player last stood on the ground, so the
        // attacker must land on the plate before he hangs in the air.)
        if (attacker->mPosition.squared(plate->mPosition) > 150.0f * 150.0f) {
            if (debug->fightHitFrame == 0xFFFFFFFF || debug->fightHitFrame == 0) {
                OSReport("[mp] fight t=%u player %d stands on the damage plate %p at (%d %d %d), %d from Bowser\n", t,
                         attackerIndex(debug) + 1, plate, (int)plate->mPosition.x, (int)plate->mPosition.y,
                         (int)plate->mPosition.z, (int)plate->mPosition.distance(koopa->mPosition));
                debug->fightHitFrame = t;
                debug->fightHow = 0;  // (no input)
            }
            mpWarpPlayer(attacker, plate->mPosition - attacker->getAirGravityVec() * 30.0f);
            attacker->getMario()->invalidateRelativePosition();
#ifdef MP_DEBUG_BOSS_KOOPA_BAIT
            // (Where he lands is read from player 1 (MR::getPlayerGroundPos):
            // the partner stands on the plate too, and steps off the other way.)
            if (mainNerve == KOOPA_MAIN_HIP_DROP && isInPlay(state, 1 - attackerIndex(debug))) {
                MarioActor* partner = playerByIndex(state, 1 - attackerIndex(debug));
                mpWarpPlayer(partner, plate->mPosition - partner->getAirGravityVec() * 30.0f);
                partner->getMario()->invalidateRelativePosition();
            }
#endif
        }
    }
}
#endif

#ifdef MP_DEBUG_BOSS_POLTA
#include "Game/System/NerveExecutor.hpp"
#define BOO_NRV_DRIFT 0x8069F3C4          // NrvBombTeresa::BombTeresaNrvDrift (DriftRelease, then Explosion: +4, +12)
#define BOO_THROW_STEP 195                // a swing lets go from Drift's step 190 (BombTeresa::exeDrift)
#define BOO_THROW_COS 0.7f                // the Boo flies within about 45 degrees of Bouldergeist

// Bouldergeist's state: the battle's current action (PoltaActionSequencer
// at Polta+0x98, its mCurrentAction at +0x10) and the first battle's
// health (mActionPoltaBattleLv1 at +0x18, its mPoltaHP at +0x20).
static void logPolta(MpState* state, LiveActor* boss) {
    const char* sequencer = *reinterpret_cast< char* const* >(reinterpret_cast< const char* >(boss) + 0x98);
    const NerveExecutor* action = *reinterpret_cast< NerveExecutor* const* >(sequencer + 0x10);
    const char* lv1 = *reinterpret_cast< char* const* >(sequencer + 0x18);
    const Nerve* nerve = action != nullptr ? action->mSpine->mCurrNerve : nullptr;
    s32 hp = lv1 != nullptr ? *reinterpret_cast< const s32* >(lv1 + 0x20) : -1;
    u32 watch = reinterpret_cast< u32 >(nerve) ^ (hp << 24);

    if (watch != state->debug.fightStepFrame) {
        state->debug.fightStepFrame = watch;
        OSReport("[mp] fight t=%u Bouldergeist: action %p nrv %p body hp %ld\n", state->debug.stageFrames, action, nerve, hp);
    }
}

// Item: player 2 throws a Bomb Boo they caught (MP_DEBUG_BINDS's target)
// at Bouldergeist: Wii Remote 2 is shaken once the Boo may be let go
// (Drift's step 190) and moves towards him (it flies off along its swing).
static void throwBoo(MpState* state, LiveActor* boss) {
    MpDebug* debug = &state->debug;
    LiveActor* boo = debug->bindTarget;
    u32 t = debug->stageFrames;
    u32 nerve;
    TVec3f to;
    TVec3f velocity;
    f32 cosine;

    if (boo == nullptr || boo->mSpine == nullptr) {
        return;
    }
    nerve = reinterpret_cast< u32 >(boo->mSpine->mCurrNerve);
    to = boss->mPosition - boo->mPosition;
    velocity = boo->mVelocity;
    if (nerve >= BOO_NRV_DRIFT && nerve <= BOO_NRV_DRIFT + 12 && t % 10 == 0) {
        OSReport("[mp] fight t=%u boo nrv %p step %ld, %d from Bouldergeist, %d from p2, speed %d\n", t, boo->mSpine->mCurrNerve,
                 boo->mSpine->mStep, (int)to.length(), (int)boo->mPosition.distance(state->player2->mPosition),
                 (int)velocity.length());
    }
    if (nerve != BOO_NRV_DRIFT || boo->mSpine->mStep < BOO_THROW_STEP || debug->fightHits != 0 || velocity.squared() < 1.0f) {
        return;
    }
    velocity.setLength(1.0f);
    to.setLength(1.0f);
    cosine = velocity.dot(to);
    if (cosine < BOO_THROW_COS) {
        return;
    }
    OSReport("[mp] fight t=%u player 2 swings: the Bomb Boo goes towards Bouldergeist (cos %d/100), %d from him\n", t,
             (int)(cosine * 100.0f), (int)boss->mPosition.distance(boo->mPosition));
    debug->fightHow = 1;
    debug->fightChannel = 1;
    debug->fightHitFrame = t;
    debug->fightHits++;
}
#endif

#ifdef MP_DEBUG_BOSS_BURROWS
#include "Game/Boss/Dodoryu.hpp"
#include "Game/Boss/DodoryuStateBase.hpp"

// Major Burrows is out of the ground, open to a spin: his state's nerve
// (DodoryuStateLv1's JumpOut or Damage; DodoryuStateLv2's JumpOut,
// Escape, EscapeJump or Recover).
static bool isBurrowsDown(LiveActor* boss) {
    Dodoryu* burrows = static_cast< Dodoryu* >(boss);
    DodoryuStateBase* bossState = burrows->mState[burrows->_CC];
    u32 nerve = bossState->mSpine != nullptr ? reinterpret_cast< u32 >(bossState->mSpine->mCurrNerve) : 0;

    return nerve == 0x8069E93C || nerve == 0x8069E940 || (nerve >= 0x8069E970 && nerve <= 0x8069E97C);
}
#endif

void mpDebugBossesFrame(MpState* state) {
    MpDebug* debug = &state->debug;
    LiveActor* target;

    if (state->player2 == nullptr) {
        // The scene after the star-get (no player 2: the dome, the
        // Observatory's result): 120 frames end the test.
        if (debug->fightStarGet == 1 && ++debug->fightAfterFrames == 120) {
            OSReport("[mp] fight: next scene %s, no player 2\n", MR::getCurrentStageName());
            debug->fightStarGet = 2;
            mpDebugTestDone("fight");
        }
        return;
    }
    if (debug->fightStarGet == 1 && debug->stageFrames == 120) {
        OSReport("[mp] fight: next scene %s, player 2 in it, p2 parked %d\n", MR::getCurrentStageName(), state->player2Parked);
        debug->fightStarGet = 2;
        mpDebugTestDone("fight");
    }
    if (debug->bossStep == 0 || state->player1 == nullptr) {
        return;
    }
    logFight(state);
    watchStar(state);
#ifdef MP_DEBUG_BOSS_POLTA
    if (debug->bossActor != nullptr) {
        logPolta(state, debug->bossActor);
#ifdef MP_DEBUG_BINDS
        throwBoo(state, debug->bossActor);
        return;
#endif
    }
#endif
#ifdef MP_DEBUG_BOSS_LOSE
    loseFight(state);
#elif defined(MP_DEBUG_BOSS_KOOPA)
    if (!debug->fightStarGet && debug->fightStar == nullptr && !MR::isDemoActive() && !state->player2Parked &&
        debug->bossActor != nullptr && debug->stageFrames >= debug->bossFrame + MP_DEBUG_BOSS_START) {
        fightKoopa(state, debug->bossActor);
    }
#else
    if (debug->fightStarGet || debug->fightStar != nullptr || MR::isDemoActive() || state->player2Parked ||
        debug->stageFrames < debug->bossFrame + MP_DEBUG_BOSS_START || !isInPlay(state, attackerIndex(debug))) {
        return;
    }
#ifdef MP_DEBUG_BOSS_BURROWS
    // Major Burrows: out of the ground (after a ground pound near him), a
    // spin at him; else the ground pounds (below) bring him out.
    if (debug->bossActor != nullptr && isBurrowsDown(debug->bossActor) &&
        (debug->fightHitFrame == 0 || debug->stageFrames >= debug->fightHitFrame + 20)) {
        attack(state, debug->bossActor, 1, 40.0f);
        return;
    }
#endif
#ifndef MP_DEBUG_BOSS_NEAR
    if (debug->fightHitFrame != 0 && debug->stageFrames < debug->fightHitFrame + MP_DEBUG_BOSS_EVERY) {
        return;
    }
#else
    if (debug->fightHitFrame != 0 && debug->stageFrames < debug->fightHitFrame + 30) {
        return;
    }
#endif
    target = findFightTarget(state);
#ifdef MP_DEBUG_BOSS_NEAR
    if (target != nullptr && debug->stageFrames % 30 == 0) {
        OSReport("[mp] fight t=%u target %p nrv %p, %d from p1\n", debug->stageFrames, target,
                 target->mSpine != nullptr ? target->mSpine->mCurrNerve : nullptr,
                 (int)target->mPosition.distance(state->player1->mPosition));
    }
#endif
    if (target != nullptr && isTargetReady(state, target)) {
        attack(state, target, MP_DEBUG_BOSS_HOW, MP_DEBUG_BOSS_UP);
    }
#endif
}

static void pressFightPad(s32 channel, u32 buttons, bool trigger) {
    u32* words = mpPadButtons(channel);

    if (words != nullptr) {
        words[1] |= buttons;
        if (trigger) {
            words[2] |= buttons;
        }
    }
}

// The attack's input, after the Wii Remotes are read: the spin (shake) or
// the ground pound (Nunchuk Z) of the attacker.
void mpDebugBossesInput() {
    MpState* state = mpState();
    MpDebug* debug = &state->debug;
    u32 since = debug->stageFrames - debug->fightHitFrame;
    s32 channel;

    if (state->player2 == nullptr || debug->fightHitFrame == 0) {
        return;
    }
    channel = debug->fightChannel;
    if (debug->fightHow == 1 && since < FIGHT_SPIN_FRAMES) {
        WPad* pad = MR::getWPad(channel);
        pad->mCorePadSwing->mIsSwing = true;
        pad->mCorePadSwing->mIsTriggerSwing = since == 0;
    }
    if (debug->fightHow == 2 && since >= FIGHT_POUND_PRESS && since < FIGHT_POUND_PRESS + 6) {
        pressFightPad(channel, FIGHT_NUNCHUK_Z, since == FIGHT_POUND_PRESS);
    }
}
#endif
#endif
