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
 *        (MP_DEBUG_BOSS_ROUND=R with _LEAD=N: a target that rolls round a
 *        planet, the boss: over where it is N frames later, R from the
 *        planet's middle)
 *     3  the attack's message (MP_DEBUG_BOSS_MSG, default 1: the spin's
 *        ACTMES_PLAYER_PUNCH) from the attacker's body sensor to the
 *        target's sensor MP_DEBUG_BOSS_SENSOR (default "body"): what the
 *        attack sends, for attacks that need aiming the script cannot do
 *        (interaction.cpp makes player 2 "the player" for it, as for the
 *        real hit)
 *     4  (MP_DEBUG_BOSS_TARANTOX) a sling pod's hit message on Tarantox: his
 *        hip while he walks or attacks (he falls open), a vital spot while
 *        he lies open (ChanceWait), in turn; nothing in other nerves
 *     5  (MP_DEBUG_BOSS_TARANTOX) the same spots hit for real: the attacker
 *        gets into the free sling pod (SlingShooter) nearest the spot
 *        (MP_DEBUG_BOSS_POD_MIN to _POD_MAX from it), the attacker's
 *        pointer goes on it and A is pressed, the pointer pulls it back
 *        from where the spot will be, A is let go; the game's collision
 *        does the hit ("player P's sling pod hits Tarantox, aimed at his S
 *        (the game's collision)": the pod's AttackSuccess). Without
 *        MP_DEBUG_BOSS_COCOON his cocoon is shot open the same way
 *   MP_DEBUG_BOSS_LURE=VTABLE (Megaleg: TripodBossShell, the dome; the
 *   target: his core): Bullet Bills led into the dome, then the core
 *   (lureKiller; MP_DEBUG_BOSS_LURE_NEAR, _TOP, _LEAD, _UP, _DIST): "player P's
 *   Bullet Bill breaks Megaleg's dome/core (the game's collision)"
 *   MP_DEBUG_BOSS_SHELL (Bowser Jr.'s airship, the target its ship): a Koopa
 *   is spun into its shell, the shell taken, the attacker turned to the
 *   ship and the shell thrown (a shake): "player P's shell hits Bowser
 *   Jr.'s ship (the game's collision)"
 *   Only while the target's nerve is MP_DEBUG_BOSS_TNRV or _TNRV2 (when
 *   given), and only while the target is within MP_DEBUG_BOSS_NEAR of
 *   player 1 (when given; then checked every frame, not every N frames;
 *   MP_DEBUG_BOSS_NEAR2: another reach while its nerve is _TNRV2),
 *   and only while the target's byte at offset MP_DEBUG_BOSS_TBYTE (when
 *   given) is MP_DEBUG_BOSS_TBYTE_VALUE (default 0): Fiery Dino Piranha's
 *   tail ball can be hit only while it does not burn
 *   (MP_DEBUG_BOSS_TBYTE=0x125, DinoPackunBall::_125). With
 *   MP_DEBUG_BOSS_GATE=OFFSET: only while the actor the target's pointer at
 *   OFFSET points to has the nerve MP_DEBUG_BOSS_GATE_NRV or _GATE_NRV2
 *   (Topmaniac: his head, BossBegoman::mHead at 0x118, OnWait 0x8069e5d0 or
 *   SwitchOn 0x8069e5d8: spikes in, a spin blows him away). With
 *   MP_DEBUG_BOSS_GATE_HOW=H as well: while the part is in neither nerve, the
 *   attack is H instead, from MP_DEBUG_BOSS_GATE_UP (default 400) above
 *   (Topmaniac: H=2, a ground pound on his head switches it on).
 *   With HOW=1 and MP_DEBUG_BOSS_BEHIND, the attacker stands on the far
 *   side of the target from the boss (a spin sends it at the boss).
 * Logs:
 *   "fight t=N player P attacks <target> (how) nrv X, D from it"
 *   "fight t=N | demo D | p1 life L lives X | p2 life M lives Y parked P out
 *    O | split S" whenever one of them changes, and every 5 seconds
 *   "fight t=N star appears: <star> grand G at (x y z)" once the boss's
 *   Power Star or Grand Star is out; once it waits (no cutscene), the taker
 *   (MP_DEBUG_BOSS_STAR_WHO: 1 or 2, default the attacker; 2 for WHO=3) is
 *   put on it every 10 frames (MP_DEBUG_BOSS_STAR_NEAR=D: only a star
 *   within D of the boss counts)
 *   "fight t=N: star get started", then "fight: next scene <stage>"
 *   "fight t=N a star <star> nrv X hidden H at (x y z) | demo D": the first
 *   live Power Star's nerve (hidden or not), on change, every 10 frames until
 *   the star-get (its appear cutscene: WaitStartAppear 0x806a0be0, Rise
 *   0x806a0be4, Move 0x806a0be8, Koopa 0x806a0bec, then Wait 0x806a0bf0).
 *   A Grand Star has no "body" sensor (body1 to body6): it counts too.
 *   "fight t=N safe spots: ..." and "fight t=N movement states: ..." every 5
 *   seconds (respawn.cpp's safe spots, each player's ground flag and raw
 *   movement state words: where a player down would come back)
 *   "fight t=N story cutscene in <stage>: started S, name (Shift JIS) ...":
 *   the Observatory's story cutscenes after a star (StorySequenceExecutor,
 *   hooked at 0x803BB7F0, debug builds with MP_DEBUG_BOSS_FIGHT only), and
 *   "... no DemoExecutor for it" when the stage lacks it (debug runs have no
 *   save: after some Grand Stars AstroGalaxy scenario 1 lacks their return
 *   cutscene, and the game writes through a null DemoExecutor).
 * MP_DEBUG_BOSS_KOOPA in Bowser 3 also plays his first two battles
 * (KoopaSequencerVs3::mBattleLv1/Lv2) with real attacks (koopaRoll): a spin
 * at his face as he rolls at the attacker (battle 1), a punching
 * mushroom's head spun at him as he rolls by (battle 2): "player P's
 * spin/punching mushroom hits Bowser in battle B (the game's collision)";
 * then his tail and body as in the other fights. With
 * MP_DEBUG_BOSS_KOOPA_MSG: the attacks' messages instead (the old script).
 * MP_DEBUG_BOSS_FOLLOW: the last attack's target is logged every 4 frames
 * for 40 frames after the attack ("fight t=N +S target nrv X step ..."),
 * and whether cutscenes may start (MR::canStartDemo) and why not, on change
 * ("fight t=N cutscenes may start C | demo D, p1 not free F, p1 confronts
 * death X (damaging H, life L)").
 * MP_DEBUG_BOSS_LIVES=N: both players' lives are kept at N at least while
 * the fight runs (scripted players stand in harm's way; a long fight would
 * end in a game over).
 * MP_DEBUG_BOSS_BURROWS (Major Burrows): a ground pound while his back is
 * out of the ground, then spins while he lies there or runs (fightBurrows).
 * MP_DEBUG_BOSS_POLTA (Bouldergeist), without MP_DEBUG_BINDS: player 2
 * (MP_DEBUG_BOSS_WHO=1: player 1) wins the fight as a player does: catches a free Bomb Boo (150 beside it and a
 * spin), stands MP_DEBUG_BOSS_POLTA_RING (default 550) from what may be hit
 * (his body while it has health, then his core) so the Boo swinging round
 * player 2 runs into it, and swings it at him once it may be let go. Logs
 * "player 2 goes for the Bomb Boo", "boo nrv ... from his Body1/Core",
 * "Bouldergeist: battle B ... body hp H" (battle 1, then 2 after his
 * power-up cutscene), "no Bomb Boo to catch" (every 300 frames).
 * The test ends ("test done: fight") MP_DEBUG_BOSS_AFTER frames (default
 * 120) into the scene after the star-get (with player 2 in it, frames since
 * player 2 appeared).
 * MP_DEBUG_BOSS_STORY_JOIN (with MP_DEBUG_PROGRESS, after Bowser Jr.'s
 * airship: the Observatory's return cutscene and Rosalina's talk): in the
 * scene after the star-get the test ends once at least two story cutscenes
 * have started and player 2 has then been in play for 300 frames in a row
 * (no cutscene, not parked, free to act): "fight: player 2 in play after
 * the story (N story cutscenes), t=T, D from p1, split S". The talks' pages
 * turn by Wii Remote 1's A (debug.cpp, MP_DEBUG_BOSS_X). The story's last
 * step asks "Save your progress?" (a debug run has no save; it waits for an
 * answer): Wii Remote 1's pointer on No ("fight t=N: the save window: ...").
 * MP_DEBUG_BOSS_AFTER is then the latest end ("fight: next scene ..., p2
 * parked P").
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
#include "Game/Util/PlayerUtil.hpp"
#include "Game/Util/SceneUtil.hpp"
#include <revolution/os.h>
#ifdef MP_DEBUG_BOSS_STORY_JOIN
#include "Game/Screen/SysInfoWindow.hpp"
#include "Game/System/GameSequenceDirector.hpp"
#include "Game/System/GameSystem.hpp"
#include "Game/System/SaveDataHandleSequence.hpp"
#include "Game/Util/LayoutUtil.hpp"
#define GAME_SYSTEM_INSTANCE 0x806A1228  // SingletonHolder<GameSystem>::sInstance
#endif
#ifdef MP_DEBUG_BOSS_TARANTOX
#include "Game/Ride/SlingShooter.hpp"
#include "Game/Screen/StarPointerController.hpp"
#include "Game/Screen/StarPointerDirector.hpp"
#include "Game/System/NerveExecutor.hpp"
#include "Game/Util/CameraUtil.hpp"
#include "Game/Util/StarPointerUtil.hpp"
#endif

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
#if defined(MP_DEBUG_BOSS_GATE) && !defined(MP_DEBUG_BOSS_GATE_NRV2)
#define MP_DEBUG_BOSS_GATE_NRV2 MP_DEBUG_BOSS_GATE_NRV
#endif
#ifndef MP_DEBUG_BOSS_GATE_UP
#define MP_DEBUG_BOSS_GATE_UP 400.0f
#endif
#if defined(MP_DEBUG_BOSS_TBYTE) && !defined(MP_DEBUG_BOSS_TBYTE_VALUE)
#define MP_DEBUG_BOSS_TBYTE_VALUE 0
#endif
#ifndef MP_DEBUG_BOSS_AFTER
#define MP_DEBUG_BOSS_AFTER 120  // frames of the scene after the star-get before the test ends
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
static bool isTargetReady(MpState* state, LiveActor* target, s32* how) {
    *how = MP_DEBUG_BOSS_HOW;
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
    f32 reach = MP_DEBUG_BOSS_NEAR;
#ifdef MP_DEBUG_BOSS_NEAR2
    if (nerve == reinterpret_cast< const void* >(MP_DEBUG_BOSS_TNRV2)) {
        reach = MP_DEBUG_BOSS_NEAR2;
    }
#endif
    if (target->mPosition.squared(state->player1->mPosition) > reach * reach) {
        return false;
    }
#endif
#ifdef MP_DEBUG_BOSS_TBYTE
    if (*(reinterpret_cast< const u8* >(target) + MP_DEBUG_BOSS_TBYTE) != MP_DEBUG_BOSS_TBYTE_VALUE) {
        return false;
    }
#endif
#ifdef MP_DEBUG_BOSS_GATE
    {
        // A part of the target (the actor its pointer at offset GATE points
        // to) in nerve GATE_NRV or GATE_NRV2.
        const LiveActor* part = *reinterpret_cast< LiveActor* const* >(reinterpret_cast< const char* >(target) + MP_DEBUG_BOSS_GATE);
        const void* nerve = part != nullptr && part->mSpine != nullptr ? part->mSpine->mCurrNerve : nullptr;
        if (reinterpret_cast< u32 >(nerve) != state->debug.fightStepFrame) {
            state->debug.fightStepFrame = reinterpret_cast< u32 >(nerve);  // (logged on change)
            OSReport("[mp] fight t=%u gate: the target's part %p nrv %p\n", state->debug.stageFrames, part, nerve);
        }
        if (nerve != reinterpret_cast< const void* >(MP_DEBUG_BOSS_GATE_NRV) && nerve != reinterpret_cast< const void* >(MP_DEBUG_BOSS_GATE_NRV2)) {
#ifdef MP_DEBUG_BOSS_GATE_HOW
            *how = MP_DEBUG_BOSS_GATE_HOW;  // the attack that opens the gate (Topmaniac: a ground pound on his head)
#else
            return false;
#endif
        }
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

#ifdef MP_DEBUG_BOSS_TARANTOX
#define SLING_POD_VTABLE 0x805BB810  // __vt__12SlingShooter (the sling pods on Tarantox's web)
#define SLING_NRV_FREE 0x806A1A28    // NrvSlingShooter: Free, FreeInvalid +4, Land +8, Wait +12, Aim +16, Attack +20, AttackSuccess +24
#define SLING_NRV_LAND 0x806A1A30
#define SLING_NRV_WAIT 0x806A1A34
#define SLING_NRV_AIM 0x806A1A38
#define SLING_NRV_ATTACK 0x806A1A3C
#define SLING_NRV_ATTACK_SUCCESS 0x806A1A40
#define SLING_DRAG 280.0f            // how far the pod is pulled back (the pod's most: 300)
#define SLING_SPEED 45.0f            // the pod's speed once let go (SlingShooter's sBindAttackSpeed)
#ifndef MP_DEBUG_BOSS_POD_MIN
#define MP_DEBUG_BOSS_POD_MIN 700.0f   // the nearest a pod may be to the spot
#endif
#ifndef MP_DEBUG_BOSS_POD_MAX
#define MP_DEBUG_BOSS_POD_MAX 3500.0f  // the farthest
#endif
#define KPAD_A 0x0800

// The spot of Tarantox to hit now, or none: his hip while he walks or
// attacks, his vital spots while he lies open (ChanceWait), in turn. His
// action: TombSpider::mAction1st (+0x9C) or mAction2nd (+0xA0), by his
// nerve (logged on change, in fightStepFrame).
static const char* tarantoxSpot(LiveActor* target, MpDebug* debug) {
    static const char* const cSpots[] = { "hip", "hip", "hip", "hip", "vital_spot_c", "vital_spot_l", "vital_spot_r" };
    u32 bossNerve = reinterpret_cast< u32 >(target->mSpine->mCurrNerve);
    const NerveExecutor* action =
        *reinterpret_cast< NerveExecutor* const* >(reinterpret_cast< const char* >(target) + (bossNerve == 0x8069EE44 ? 0xA0 : 0x9C));
    u32 actionNerve = action != nullptr && action->mSpine != nullptr ? reinterpret_cast< u32 >(action->mSpine->mCurrNerve) : 0;
    bool chance = actionNerve == 0x8069EE74 || actionNerve == 0x8069EEAC;  // Action1st's, Action2nd's ChanceWait
    bool walks = (actionNerve >= 0x8069EE50 && actionNerve <= 0x8069EE5C) ||  // Action1st's Wait, AttackStart, -Loop, -End
                 (actionNerve >= 0x8069EE88 && actionNerve <= 0x8069EE94);    // Action2nd's

    if (actionNerve != debug->fightStepFrame) {
        debug->fightStepFrame = actionNerve;
        OSReport("[mp] fight t=%u Tarantox: nrv %p, action nrv %p\n", debug->stageFrames, reinterpret_cast< void* >(bossNerve),
                 reinterpret_cast< void* >(actionNerve));
    }
#ifndef MP_DEBUG_BOSS_COCOON
    if (bossNerve == 0x8069EE28) {
        return "cocoon";  // (ActionCocoon: he waits in his cocoon, a pod's hit breaks it)
    }
#endif
    if (!chance && !walks) {
        return nullptr;
    }
    return chance ? cSpots[4 + debug->fightStep2 % 3] : cSpots[debug->fightStep2 % 4];
}

// The free sling pod nearest the spot, between POD_MIN and POD_MAX from it.
static LiveActor* findSlingPod(const HitSensor* spot) {
    AllLiveActorGroup* group = MR::getAllLiveActorGroup();
    LiveActor* best = nullptr;
    f32 bestDistance = 0.0f;

    if (spot == nullptr) {
        return nullptr;
    }
    for (s32 i = 0; i < group->getObjNum(); i++) {
        LiveActor* actor = group->getActor(i);
        f32 distance = actor->mPosition.squared(spot->mPosition);
        if (*reinterpret_cast< u32* >(actor) == SLING_POD_VTABLE && !MR::isDead(actor) &&
            actor->mSpine->mCurrNerve == reinterpret_cast< const Nerve* >(SLING_NRV_FREE) &&
            distance > MP_DEBUG_BOSS_POD_MIN * MP_DEBUG_BOSS_POD_MIN && distance < MP_DEBUG_BOSS_POD_MAX * MP_DEBUG_BOSS_POD_MAX &&
            (best == nullptr || distance < bestDistance)) {
            best = actor;
            bestDistance = distance;
        }
    }
    return best;
}

// Where a world point shows in the attacker's half (screen units).
static void slingPointer(MpDebug* debug, s32 index, const TVec3f& pos) {
    TVec2f screen;

    if (index == 1) {
        mpUsePlayer2View();
    }
    MR::calcScreenPosition(&screen, pos);
    if (index == 1) {
        mpUsePlayer1View();
    }
    debug->pointerAim[0] = screen.x;
    debug->pointerAim[1] = screen.y;
    debug->pointerAimSet = true;
}

// The real sling pod shot, one step a frame: the attacker is held in the
// pod until it holds them (Land, Wait), the pointer goes on the pod and A
// is pressed (Aim), the pointer pulls the pod back from the spot (where the
// spot will be when the pod gets there), A is let go (Attack). The game's
// own collision does the rest (SlingShooter::attackSensor): the pod's
// AttackSuccess is a hit on a weak spot.
static void slingPod(MpState* state) {
    MpDebug* debug = &state->debug;
    SlingShooter* pod = static_cast< SlingShooter* >(debug->fightPod);
    LiveActor* boss = debug->fightTarget;
    s32 index = debug->fightChannel;
    MarioActor* attacker = playerByIndex(state, index);
    u32 t = debug->stageFrames;
    u32 since = t - debug->fightPodFrame;
    u32 nerve = reinterpret_cast< u32 >(pod->mSpine->mCurrNerve);
    HitSensor* spot = boss != nullptr ? boss->getSensor(debug->fightPodSpot) : nullptr;
    TVec3f spotPos = spot != nullptr ? spot->mPosition : pod->mPosition;
    TVec3f spotSpeed(spotPos.x - debug->fightPodLast[0], spotPos.y - debug->fightPodLast[1], 0.0f);

    debug->fightPodLast[0] = spotPos.x;
    debug->fightPodLast[1] = spotPos.y;
    debug->fightPodLast[2] = spotPos.z;
    debug->pointerAimSet = false;
    if (reinterpret_cast< const void* >(nerve) != debug->fightPodNerve) {
        debug->fightPodNerve = reinterpret_cast< const void* >(nerve);
        OSReport("[mp] fight t=%u sling pod %p nrv %p (phase %d) at (%d %d %d), %d from rest | p%d bound %d at (%d %d %d) | %s %d from it\n", t,
                 pod, reinterpret_cast< void* >(nerve), debug->fightPodPhase, (int)pod->mPosition.x, (int)pod->mPosition.y,
                 (int)pod->mPosition.z, (int)pod->mPosition.distance(*pod->mNeutralPos), index + 1, attacker->_934,
                 (int)attacker->mPosition.x, (int)attacker->mPosition.y, (int)attacker->mPosition.z, debug->fightPodSpot,
                 (int)spotPos.distance(pod->mPosition));
        if (nerve == SLING_NRV_ATTACK_SUCCESS && debug->fightPodPhase == 4) {
            OSReport("[mp] fight t=%u player %d's sling pod hits Tarantox, aimed at his %s (the game's collision)\n", t, index + 1,
                     debug->fightPodSpot);
        }
    }
    if (MR::isDemoActive() || (debug->fightPodPhase < 4 && since > 300) || (debug->fightPodPhase == 4 && since > 180)) {
        if (debug->fightPodPhase < 4) {
            OSReport("[mp] fight t=%u sling pod given up in phase %d, nrv %p\n", t, debug->fightPodPhase, reinterpret_cast< void* >(nerve));
        }
        debug->fightPodPhase = 0;
        debug->fightPodA = 0;
        return;
    }
    if (debug->fightPodPhase == 1) {
        // Into the pod: held at its bind sensor until it holds the attacker.
        HitSensor* bind = pod->getSensor("bind");
        if (since % 30 == 29) {
            OSReport("[mp] fight t=%u sling pod: p%d not in yet: nrv %p bound %d at (%d %d %d) states %08x %08x | bind sensor (%d %d %d)\n", t,
                     index + 1, attacker->mSpine->mCurrNerve, attacker->_934, (int)attacker->mPosition.x, (int)attacker->mPosition.y,
                     (int)attacker->mPosition.z, reinterpret_cast< const u32* >(&attacker->getMovementStates())[0],
                     reinterpret_cast< const u32* >(&attacker->getMovementStates())[1], bind != nullptr ? (int)bind->mPosition.x : 0,
                     bind != nullptr ? (int)bind->mPosition.y : 0, bind != nullptr ? (int)bind->mPosition.z : 0);
        }
        if (nerve == SLING_NRV_WAIT) {
            debug->fightPodPhase = 2;
            debug->fightPodFrame = t;
        } else if (nerve == SLING_NRV_FREE && !attacker->_934) {
            mpWarpPlayer(attacker, bind != nullptr ? bind->mPosition : pod->mPosition);
            attacker->getMario()->invalidateRelativePosition();
        }
        return;
    }
    if (debug->fightPodPhase == 2) {
        // The pointer on the pod, A pressed 10 frames later (again every 60
        // frames: let go for 10 frames).
        slingPointer(debug, index, pod->mPosition);
        debug->fightPodA = since % 60 == 10 ? 2 : since % 60 > 10 && since % 60 < 50 ? 1 : 0;
        if (nerve == SLING_NRV_AIM) {
            debug->fightPodPhase = 3;
            debug->fightPodFrame = t;
        }
        return;
    }
    if (debug->fightPodPhase == 3) {
        // Pulled back from where the spot will be when the pod gets there.
        TVec3f rest = *pod->mNeutralPos;
        TVec3f lead = spotPos + spotSpeed * (spotPos.distance(rest) / SLING_SPEED);
        TVec3f dir = lead - rest;
        dir.z = 0.0f;
        if (dir.squared() < 1.0f) {
            dir.set(0.0f, 1.0f, 0.0f);
        }
        dir.setLength(SLING_DRAG);
        slingPointer(debug, index, rest - dir);
        debug->fightPodA = 1;
        if (since >= 50 && nerve == SLING_NRV_AIM) {
            debug->fightPodA = 0;
            debug->fightPodPhase = 4;
            debug->fightPodFrame = t;
            OSReport("[mp] fight t=%u player %d lets go of the sling pod: %d from rest, at Tarantox's %s %d away (aimed %d ahead)\n", t, index + 1,
                     (int)pod->mPosition.distance(rest), debug->fightPodSpot, (int)spotPos.distance(pod->mPosition),
                     (int)lead.distance(spotPos));
        } else if (nerve != SLING_NRV_AIM) {
            debug->fightPodPhase = 0;
            debug->fightPodA = 0;
            OSReport("[mp] fight t=%u sling pod let go of the attacker while aimed: nrv %p\n", t, reinterpret_cast< void* >(nerve));
        }
        return;
    }
    // Flight: until the pod is free again.
    if (nerve == SLING_NRV_FREE || nerve == SLING_NRV_FREE + 4) {
        OSReport("[mp] fight t=%u sling pod done after %u frames\n", t, since);
        debug->fightPodPhase = 0;
    }
}

#ifdef MP_DEBUG_BOSS_PARTNER_POD
// MP_DEBUG_BOSS_PARTNER_POD: player 1 sits in a sling pod of their own all
// fight long (the free pod nearest them, held at its bind sensor until it
// holds them; again after a hit throws them out), never pulled. Every 120
// frames: whether player 1 sits in it and how many pods are Free and
// FreeInvalid (all pods went FreeInvalid while player 1 sat in one:
// SlingShooter::exeFree asked only player 1).
static void partnerPod(MpState* state) {
    MpDebug* debug = &state->debug;
    MarioActor* player1 = state->player1;
    AllLiveActorGroup* group = MR::getAllLiveActorGroup();
    LiveActor* pod = debug->fightPartnerPod;
    s32 counts[2] = { 0, 0 };
    f32 best = 0.0f;

    for (s32 i = 0; i < group->getObjNum(); i++) {
        LiveActor* actor = group->getActor(i);
        u32 nerve;
        if (*reinterpret_cast< u32* >(actor) != SLING_POD_VTABLE || MR::isDead(actor)) {
            continue;
        }
        nerve = reinterpret_cast< u32 >(actor->mSpine->mCurrNerve);
        if (nerve == SLING_NRV_FREE || nerve == SLING_NRV_FREE + 4) {
            counts[nerve - SLING_NRV_FREE >> 2]++;
        }
        if (debug->fightPartnerPod == nullptr && nerve == SLING_NRV_FREE && actor != debug->fightPod &&
            (pod == nullptr || actor->mPosition.squared(player1->mPosition) < best)) {
            pod = actor;
            best = actor->mPosition.squared(player1->mPosition);
        }
    }
    if (debug->stageFrames % 120 == 0) {
        OSReport("[mp] fight t=%u partner pod %p nrv %p | p1 bound %d | pods free %d, shut %d\n", debug->stageFrames, pod,
                 pod != nullptr ? pod->mSpine->mCurrNerve : nullptr, player1->_934, counts[0], counts[1]);
    }
    if (pod == nullptr || MR::isDemoActive() || state->player1Parked || player1->mHealth == 0) {
        return;
    }
    debug->fightPartnerPod = pod;
    if (player1->_934 || (state->standFrames[0] >= 10 && !player1->getMario()->isDamaging())) {
        debug->fightPartnerTries = 0;
    }
    // (No pod takes a hurt player, and the hurt state ends only on the
    // ground, once they have got up: held at the pod, it would never end.)
    if (!player1->_934 && !player1->getMario()->isDamaging() && debug->fightPartnerTries < 60 &&
        pod->mSpine->mCurrNerve == reinterpret_cast< const Nerve* >(SLING_NRV_FREE)) {
        HitSensor* bind = pod->getSensor("bind");
        debug->fightPartnerTries++;
        mpWarpPlayer(player1, bind != nullptr ? bind->mPosition : pod->mPosition);
        player1->getMario()->invalidateRelativePosition();
    }
}
#endif
#endif

#ifdef MP_DEBUG_BOSS_LURE
#define LURE_KILLER_VTABLE 0x80568B60   // __vt__12HomingKiller (Bullet Bills, Torpedo Teds)
#define LURE_KILLER_CHASE 0x8069F5F0    // NrvHomingKiller: Chase (GoToTarget +12, Break +8)
#define LURE_KILLER_MOVE_START 0x8069F5E4  // ... MoveStart, Move +4, ChaseStart +8
#define LURE_CANNON_VTABLE 0x8055F18C      // __vt__25TripodBossKillerGenerater (Megaleg's Bullet Bill cannons)
#define LURE_CANNON_READY 0x8069EFBC       // NrvTripodBossKillerGenerater::Ready
#ifndef MP_DEBUG_BOSS_LURE_LEAD
#define MP_DEBUG_BOSS_LURE_LEAD 1500.0f  // the attacker this far ahead of a Bill far from the part
#endif
#ifndef MP_DEBUG_BOSS_LURE_NEAR
#define MP_DEBUG_BOSS_LURE_NEAR 3500.0f  // only Bills this near the part (the cannons on Megaleg's top)
#endif
#ifndef MP_DEBUG_BOSS_LURE_TOP
#define MP_DEBUG_BOSS_LURE_TOP 1700.0f  // with no Bill, the attacker this far beside the part, towards a cannon
#endif
#ifndef MP_DEBUG_BOSS_LURE_UP
#define MP_DEBUG_BOSS_LURE_UP 250.0f    // a Bill more than this below the part is led up first
#endif
#ifndef MP_DEBUG_BOSS_LURE_DIST
#define MP_DEBUG_BOSS_LURE_DIST 450.0f  // the attacker this far beyond the target from the Bill
#endif
#endif

#if defined(MP_DEBUG_BOSS_LURE) || defined(MP_DEBUG_BOSS_SHELL)
// The live actor with this vtable nearest a place (with a nerve from lo to
// hi, when lo is given), or none.
static LiveActor* nearestActor(u32 vtable, const TVec3f& spot, f32 range, u32 lo = 0, u32 hi = 0) {
    AllLiveActorGroup* group = MR::getAllLiveActorGroup();
    LiveActor* best = nullptr;
    f32 bestDistance = range * range;

    for (s32 i = 0; i < group->getObjNum(); i++) {
        LiveActor* actor = group->getActor(i);
        f32 distance = actor->mPosition.squared(spot);
        u32 nerve = reinterpret_cast< u32 >(actor->mSpine != nullptr ? actor->mSpine->mCurrNerve : nullptr);
        if (*reinterpret_cast< u32* >(actor) == vtable && !MR::isDead(actor) && !MR::isHiddenModel(actor) && distance < bestDistance &&
            (lo == 0 || (nerve >= lo && nerve <= hi))) {
            best = actor;
            bestDistance = distance;
        }
    }
    return best;
}
#endif

#ifdef MP_DEBUG_BOSS_LURE
// Megaleg's dome and core, every frame (also in cutscenes and stopped
// scenes): the first frame each is broken (its Break nerve, or dead) is
// logged. Only a Bill's explosion breaks them in this script (no message
// is sent).
static void lureWatch(MpState* state) {
    MpDebug* debug = &state->debug;

    for (s32 i = 0; i < 2; i++) {
        LiveActor* part = i == 0 ? debug->fightPod : debug->fightTarget;
        if (part == nullptr || debug->fightLureNerve[i] != nullptr ||
            (!MR::isDead(part) && part->mSpine->mCurrNerve != reinterpret_cast< const Nerve* >(i == 0 ? 0x8069F030 : 0x8069EF70))) {
            continue;
        }
        debug->fightLureNerve[i] = part;
        OSReport("[mp] fight t=%u player %d's Bullet Bill breaks Megaleg's %s (the game's collision)\n", debug->stageFrames,
                 attackerIndex(debug) + 1, i == 0 ? "dome" : "core");
    }
}

// Megaleg as he is beaten: a Bullet Bill led into his dome (TripodBossShell,
// MP_DEBUG_BOSS_LURE vtable), then into his core (the target). Each frame:
// with a Bill flying or chasing within LURE_NEAR (a chasing one first), the
// attacker stands on the line from the Bill through the part (every 10
// frames): 900 above a Bill more than LURE_UP below the part (led up over
// Megaleg's rim first), LURE_LEAD ahead of a Bill far from the part, else
// LURE_DIST beyond the part: the Bill homes in on the attacker, its eye (radius 750)
// catches the part on the way (HomingKiller's GoToTarget) and it explodes
// there. With no Bill, the attacker stands on Megaleg's top, LURE_TOP
// beside the part towards the nearest cannon that may fire (Ready). The part's break is the game's own collision: logged on its
// nerve change.
static void lureKiller(MpState* state, LiveActor* core) {
    MpDebug* debug = &state->debug;
    s32 index = attackerIndex(debug);
    MarioActor* attacker = playerByIndex(state, index);
    u32 t = debug->stageFrames;
    LiveActor* shell = nearestActor(MP_DEBUG_BOSS_LURE, core->mPosition, 3000.0f);

    if (debug->fightPod == nullptr) {
        debug->fightPod = shell;  // (for lureWatch)
        debug->fightTarget = core;
    }
    LiveActor* part = shell != nullptr && shell->mSpine->mCurrNerve == reinterpret_cast< const Nerve* >(0x8069F02C) ? shell : core;
    LiveActor* bill = nearestActor(LURE_KILLER_VTABLE, part->mPosition, MP_DEBUG_BOSS_LURE_NEAR, LURE_KILLER_CHASE - 4, LURE_KILLER_CHASE);  // (one that chases, first)
    if (bill == nullptr) {
        bill = nearestActor(LURE_KILLER_VTABLE, part->mPosition, MP_DEBUG_BOSS_LURE_NEAR, LURE_KILLER_MOVE_START, LURE_KILLER_MOVE_START + 4);  // (then one that flies)
    }
    u32 billNerve = bill != nullptr ? reinterpret_cast< u32 >(bill->mSpine->mCurrNerve) : 0;
    u32 watch = reinterpret_cast< u32 >(part) ^ reinterpret_cast< u32 >(part->mSpine->mCurrNerve) ^ billNerve << 4;
    TVec3f up = -attacker->getAirGravityVec();
    TVec3f away;

    if (watch != debug->fightWatch2) {
        debug->fightWatch2 = watch;
        OSReport("[mp] fight t=%u lure: %s %p nrv %p at (%d %d %d) | bill %p nrv %p at (%d %d %d), %d from it | p%d %d from it\n", t,
                 part == shell ? "dome" : "core", part, part->mSpine->mCurrNerve, (int)part->mPosition.x, (int)part->mPosition.y,
                 (int)part->mPosition.z, bill, reinterpret_cast< void* >(billNerve), bill != nullptr ? (int)bill->mPosition.x : 0,
                 bill != nullptr ? (int)bill->mPosition.y : 0, bill != nullptr ? (int)bill->mPosition.z : 0,
                 bill != nullptr ? (int)bill->mPosition.distance(part->mPosition) : -1, index + 1,
                 (int)attacker->mPosition.distance(part->mPosition));
        OSReport("[mp] fight t=%u lure: core at (%d %d %d) | p%d at (%d %d %d) up (%d %d %d)/100\n", t, (int)core->mPosition.x,
                 (int)core->mPosition.y, (int)core->mPosition.z, index + 1, (int)attacker->mPosition.x, (int)attacker->mPosition.y,
                 (int)attacker->mPosition.z, (int)(up.x * 100.0f), (int)(up.y * 100.0f), (int)(up.z * 100.0f));
    }
    if (t % 600 == 0) {
        // Megaleg's Bullet Bill cannons (TripodBossKillerGenerater): where,
        // their nerve (Hide 0x8069EFB4, Ready +8, ShootSetting +12, Shoot +16,
        // CoolDown +20), how far from each player.
        AllLiveActorGroup* group = MR::getAllLiveActorGroup();
        for (s32 i = 0; i < group->getObjNum(); i++) {
            LiveActor* actor = group->getActor(i);
            if (*reinterpret_cast< u32* >(actor) == LURE_CANNON_VTABLE && !MR::isDead(actor) &&
                actor->mPosition.distance(part->mPosition) < MP_DEBUG_BOSS_LURE_NEAR) {
                OSReport("[mp] fight t=%u lure: cannon %p nrv %p at (%d %d %d) | p1 %d p2 %d away\n", t, actor, actor->mSpine->mCurrNerve,
                         (int)actor->mPosition.x, (int)actor->mPosition.y, (int)actor->mPosition.z,
                         (int)actor->mPosition.distance(state->player1->mPosition), (int)actor->mPosition.distance(state->player2->mPosition));
            }
        }
        OSReport("[mp] fight t=%u lure: p%d at (%d %d %d) ground %d\n", t, index + 1, (int)attacker->mPosition.x, (int)attacker->mPosition.y,
                 (int)attacker->mPosition.z, attacker->getMovementStates()._1);
    }
    // (Open to a hit: the dome in Wait; the core in Wait or, after the dome's
    // damage cutscene, Warning.)
    u32 partNerve = reinterpret_cast< u32 >(part->mSpine->mCurrNerve);
    if ((part == shell ? partNerve != 0x8069F02C : partNerve != 0x8069EF64 && partNerve != 0x8069EF6C) || !isInPlay(state, index)) {
        return;  // (not open to a hit, or the attacker is not free)
    }
    if (bill != nullptr && billNerve >= LURE_KILLER_MOVE_START && billNerve <= LURE_KILLER_CHASE) {
        // On the line from the Bill through the part: LURE_LEAD ahead of the
        // Bill while it is far from the part (it starts its chase within
        // 2000 of a player and ends it past 3000), else LURE_DIST beyond.
        if (t % 10 != 0) {
            return;
        }
        // (A Bill from a cannon under Megaleg's rim is first led up, above
        // itself: straight at the part it ran into the rim.)
        TVec3f partUp = -part->mGravity;
        f32 below = (part->mPosition - bill->mPosition).dot(partUp);
        away = part->mPosition - bill->mPosition;
        away -= partUp * away.dot(partUp);
        if (below > MP_DEBUG_BOSS_LURE_UP) {
            away.setLength(300.0f);
            mpWarpPlayer(attacker, bill->mPosition + partUp * 900.0f + away);
        } else if (away.length() > MP_DEBUG_BOSS_LURE_LEAD + MP_DEBUG_BOSS_LURE_DIST) {
            away.setLength(MP_DEBUG_BOSS_LURE_LEAD);
            mpWarpPlayer(attacker, bill->mPosition + away);
        } else {
            away.setLength(MP_DEBUG_BOSS_LURE_DIST);
            mpWarpPlayer(attacker, part->mPosition + away);
        }
        attacker->getMario()->invalidateRelativePosition();
        debug->fightHitFrame = t;
        debug->fightHow = 0;
        debug->fightChannel = index;
        return;
    }
    // No Bill near: the attacker stands on Megaleg's top, LURE_TOP beside
    // the part (the cannons there fire at a player within their range),
    // put again when off the top.
    if (t % 60 != 0 || (attacker->getMovementStates()._1 && attacker->mPosition.distance(part->mPosition) > MP_DEBUG_BOSS_LURE_TOP - 300.0f &&
                        attacker->mPosition.distance(part->mPosition) < MP_DEBUG_BOSS_LURE_TOP + 800.0f)) {
        return;
    }
    {
        // (Towards the nearest cannon that may fire: its Bill comes up over
        // the rim within the cannon's range.)
        LiveActor* cannon = nearestActor(LURE_CANNON_VTABLE, part->mPosition, MP_DEBUG_BOSS_LURE_NEAR, LURE_CANNON_READY, LURE_CANNON_READY);
        away = (cannon != nullptr ? cannon->mPosition : attacker->mPosition) - part->mPosition;
    }
    away -= up * away.dot(up);
    if (away.squared() < 1.0f) {
        away.set(up.y, -up.x, 0.0f);
    }
    away.setLength(MP_DEBUG_BOSS_LURE_TOP);
    mpWarpPlayer(attacker, part->mPosition + away + up * 300.0f);
    attacker->getMario()->invalidateRelativePosition();
    debug->fightHitFrame = t;
    debug->fightHow = 0;
    debug->fightChannel = index;
}
#endif

#ifdef MP_DEBUG_BOSS_SHELL
#define SHELL_JET_TURTLE_VTABLE 0x80582464  // __vt__9JetTurtle (a Koopa's shell)
#define SHELL_KOOPA_VTABLE 0x8056E35C       // __vt__12NokonokoLand (the Koopas on the airship's deck)
#define SHELL_SHIP_DAMAGE 0x8069F920        // NrvKoopaJrShip::HostTypeDamage
#define SHELL_TURTLE_THROW_WAIT 0x806A0908  // NrvJetTurtle: ThrowWait (Throwing +4, TakenReserve +8, TakenReserveD +12, TakenStart +16)
#ifndef MP_DEBUG_BOSS_SHELL_WAIT
#define MP_DEBUG_BOSS_SHELL_WAIT 20         // frames from taking the shell to the throw
#endif

// Bowser Jr.'s airship as it is beaten: a Koopa's shell thrown at it
// (KoopaJrShip::receiveMsgJetTurtleAttack: the shell's own collision). With
// no shell in hand, the attacker stands beside the nearest Koopa and spins
// (every 60 frames): its shell goes into the hands of the nearer player
// (aiming.cpp). With a shell in hand (a JetTurtle near being taken or
// held), the attacker goes level with the ship along the deck (its x),
// faces the ship and, MP_DEBUG_BOSS_SHELL_WAIT frames later, shakes: the
// throw. The ship's Damage nerve within 300 frames of a throw is logged as
// the hit.
static void throwShell(MpState* state, LiveActor* ship) {
    MpDebug* debug = &state->debug;
    s32 index = attackerIndex(debug);
    MarioActor* attacker = playerByIndex(state, index);
    u32 t = debug->stageFrames;
    // The shell in the attacker's hands: one within 400 being taken or
    // held (JetTurtle's ThrowWait, TakenReserve, TakenReserveD, TakenStart).
    LiveActor* shell = nearestActor(SHELL_JET_TURTLE_VTABLE, attacker->mPosition, 400.0f, SHELL_TURTLE_THROW_WAIT, SHELL_TURTLE_THROW_WAIT + 16);
    TVec3f up = -attacker->getAirGravityVec();
    const void* shipNerve = ship->mSpine->mCurrNerve;

    if (shipNerve != debug->fightPodNerve) {
        debug->fightPodNerve = shipNerve;
        OSReport("[mp] fight t=%u ship nrv %p at (%d %d %d), %d from p%d\n", t, shipNerve, (int)ship->mPosition.x, (int)ship->mPosition.y,
                 (int)ship->mPosition.z, (int)ship->mPosition.distance(attacker->mPosition), index + 1);
        if ((shipNerve == reinterpret_cast< const void* >(SHELL_SHIP_DAMAGE) || shipNerve == reinterpret_cast< const void* >(SHELL_SHIP_DAMAGE + 4)) &&
            debug->fightPodPhase == 3 && t < debug->fightPodFrame + 300) {  // (Damage, or BreakStart: the last hit)
            OSReport("[mp] fight t=%u player %d's shell hits Bowser Jr.'s ship (the game's collision)\n", t, index + 1);
            debug->fightPodPhase = 0;
        }
    }
    if (debug->fightPodPhase == 3 && t >= debug->fightPodFrame + 300) {
        debug->fightPodPhase = 0;  // (the throw missed)
    }
    if (shell != nullptr && shell->mSpine->mCurrNerve != reinterpret_cast< const Nerve* >(SHELL_TURTLE_THROW_WAIT + 4) &&
        !(debug->fightPodPhase == 3 && t < debug->fightPodFrame + 30)) {
        TVec3f to = ship->mPosition - attacker->mPosition;
        if (debug->fightPodPhase != 2) {
            debug->fightPodPhase = 2;
            debug->fightPodFrame = t;
            OSReport("[mp] fight t=%u player %d holds a shell %p (nrv %p), the ship %d away\n", t, index + 1, shell, shell->mSpine->mCurrNerve,
                     (int)to.length());
            // (Level with the ship along the deck, which runs along x, the
            // ship off its side: a throw from far along the deck missed.)
            mpWarpPlayer(attacker, TVec3f(ship->mPosition.x, attacker->mPosition.y + 50.0f, attacker->mPosition.z));
            attacker->getMario()->invalidateRelativePosition();
            to = ship->mPosition - attacker->mPosition;
        }
        to -= up * to.dot(up);
        if (to.squared() > 1.0f) {
            to.setLength(1.0f);
            attacker->getMario()->setFrontVecKeepUp(to);
        }
        if (t >= debug->fightPodFrame + MP_DEBUG_BOSS_SHELL_WAIT && isInPlay(state, index) &&
            shell->mSpine->mCurrNerve == reinterpret_cast< const Nerve* >(SHELL_TURTLE_THROW_WAIT)) {  // (in hand: ThrowWait)
            OSReport("[mp] fight t=%u player %d throws the shell at the ship, %d away\n", t, index + 1,
                     (int)ship->mPosition.distance(attacker->mPosition));
            debug->fightHow = 1;  // (a shake)
            debug->fightChannel = index;
            debug->fightHitFrame = t;
            debug->fightHits++;
            debug->fightPodPhase = 3;
            debug->fightPodFrame = t;
        }
        return;
    }
    if (debug->fightPodPhase == 2) {
        debug->fightPodPhase = 0;  // (dropped)
    }
    if (debug->fightPodPhase == 3 || !isInPlay(state, index) || t < debug->fightHitFrame + 60) {
        return;
    }
    {
        // (A Koopa that took four spins and gave no shell is left alone for
        // 900 frames: one on the deck's raised edge was never hit.)
        LiveActor* koopa = nearestActor(SHELL_KOOPA_VTABLE, attacker->mPosition, 8000.0f);
        if (koopa != nullptr && koopa == debug->fightBoo && debug->fightStep >= 4 && t < debug->fightBooFrame + 900) {
            AllLiveActorGroup* group = MR::getAllLiveActorGroup();
            LiveActor* other = nullptr;
            for (s32 i = 0; i < group->getObjNum(); i++) {
                LiveActor* actor = group->getActor(i);
                if (*reinterpret_cast< u32* >(actor) == SHELL_KOOPA_VTABLE && actor != koopa && !MR::isDead(actor) && !MR::isHiddenModel(actor) &&
                    (other == nullptr || actor->mPosition.squared(attacker->mPosition) < other->mPosition.squared(attacker->mPosition))) {
                    other = actor;
                }
            }
            if (other != nullptr) {
                koopa = other;
            }
        }
        if (koopa != debug->fightBoo) {
            debug->fightBoo = koopa;
            debug->fightStep = 0;
        }
        if (++debug->fightStep % 4 == 0) {
            debug->fightBooFrame = t;
        }
        if (koopa == nullptr) {
            if (t % 300 == 0) {
                OSReport("[mp] fight t=%u no Koopa within 8000\n", t);
            }
            return;
        }
        // (In its way when it walks: it walks into the spin; a spin from
        // its side often missed one walking along the deck's rail.)
        TVec3f side = koopa->mVelocity;
        side -= up * side.dot(up);
        if (side.squared() < 0.25f) {
            side = attacker->mPosition - koopa->mPosition;
            side -= up * side.dot(up);
        }
        if (side.squared() < 1.0f) {
            side.set(up.y, -up.x, 0.0f);
        }
        side.setLength(debug->fightHits % 2 == 0 ? 120.0f : 80.0f);
        debug->fightHits++;
        OSReport("[mp] fight t=%u player %d spins at the Koopa %p (nrv %p), %d from the ship\n", t, index + 1, koopa, koopa->mSpine->mCurrNerve,
                 (int)koopa->mPosition.distance(ship->mPosition));
        mpWarpPlayer(attacker, koopa->mPosition + side + up * 40.0f);
        attacker->getMario()->invalidateRelativePosition();
        debug->fightHow = 1;
        debug->fightChannel = index;
        debug->fightHitFrame = t;
    }
}
#endif

static void attack(MpState* state, LiveActor* target, s32 how, f32 up_) {
    MpDebug* debug = &state->debug;
    s32 index = attackerIndex(debug);
    MarioActor* attacker = playerByIndex(state, index);
    TVec3f up = -attacker->getAirGravityVec();
    TVec3f pos = target->mPosition;

#ifdef MP_DEBUG_BOSS_TARANTOX
    if (how >= 4) {
        // As the fight is won: his hip while he walks or attacks (DamageHip:
        // he falls open, ChanceStart), his vital spots while he lies open
        // (ChanceWait), in turn; not his glands or eye (they only make him
        // swoon or flinch, and back to walking).
        const char* name = tarantoxSpot(target, debug);
        if (name == nullptr) {
            return;
        }
        if (how == 5 && (state->standFrames[index] < 10 || attacker->getMario()->isDamaging())) {
            // Not before they stand and have got up from a needle of his:
            // no pod takes a hurt player, and held at the pod every frame
            // they would stay hurt.
            if (++debug->fightPodFall == 900) {
                OSReport("[mp] fight t=%u player %d has not stood for 900 frames: states %08x %08x\n", debug->stageFrames, index + 1,
                         reinterpret_cast< const u32* >(&attacker->getMovementStates())[0],
                         reinterpret_cast< const u32* >(&attacker->getMovementStates())[1]);
            }
            return;
        }
        debug->fightPodFall = 0;
        debug->fightStep2++;
        if (how == 5) {
            // The real attack: the attacker gets into a sling pod, pulls it
            // back with the pointer and lets go (slingPod, every frame).
            LiveActor* pod = findSlingPod(target->getSensor(name));
            if (pod == nullptr) {
                return;
            }
            debug->fightPod = pod;
            debug->fightPodPhase = 1;
            debug->fightPodFrame = debug->stageFrames;
            debug->fightPodSpot = name;
            debug->fightPodNerve = nullptr;
            OSReport("[mp] fight t=%u player %d gets into the sling pod %p at (%d %d %d), %d from Tarantox's %s\n", debug->stageFrames,
                     index + 1, pod, (int)pod->mPosition.x, (int)pod->mPosition.y, (int)pod->mPosition.z,
                     (int)pod->mPosition.distance(target->getSensor(name)->mPosition), name);
            debug->fightHow = 0;
            debug->fightChannel = index;
            debug->fightHitFrame = debug->stageFrames;
            debug->fightHits++;
            debug->fightTarget = target;
            return;
        }
        // HOW=4: a sling pod's hit message (ACTMES_SLING_SHOOT_ATTACK); a pod
        // hits only flying at the spot (TombSpiderFunction::isAttackDirection):
        // the attacker's velocity is turned towards it.
        HitSensor* sensor = target->getSensor(name);
        HitSensor* from = attacker->getSensor("body");
        bool taken = false;
        if (sensor != nullptr) {
            attacker->mVelocity = sensor->mPosition - from->mPosition;
            taken = MR::sendArbitraryMsg(0x9E, sensor, from);
        }
        OSReport("[mp] fight t=%u player %d hits Tarantox's %s (sling pod message): taken %d, %d from it | action nrv %p\n",
                 debug->stageFrames, index + 1, name, taken, sensor != nullptr ? (int)sensor->mPosition.distance(from->mPosition) : -1,
                 reinterpret_cast< void* >(debug->fightStepFrame));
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
            // Beside the target, on the attacker's side of it (across "up");
            // MP_DEBUG_BOSS_BEHIND: on its far side from the boss.
#ifdef MP_DEBUG_BOSS_BEHIND
            TVec3f side = state->debug.bossActor != nullptr ? target->mPosition - state->debug.bossActor->mPosition
                                                            : attacker->mPosition - target->mPosition;
#else
            TVec3f side = attacker->mPosition - target->mPosition;
#endif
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
#ifdef MP_DEBUG_BOSS_ROUND
        // Round the boss (a planet): where the target will be, seen from the
        // boss's middle, MP_DEBUG_BOSS_ROUND from it.
        pos += target->mVelocity * MP_DEBUG_BOSS_LEAD - debug->bossActor->mPosition;
        pos.setLength(MP_DEBUG_BOSS_ROUND);
        pos += debug->bossActor->mPosition;
#else
        pos += up * up_;
#ifdef MP_DEBUG_BOSS_LEAD
        // Where a moving target will be when the attack lands.
        pos += target->mVelocity * MP_DEBUG_BOSS_LEAD;
#endif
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
    debug->fightTarget = target;
}

#ifdef MP_DEBUG_BOSS_FOLLOW
// The last attack's target, every 4 frames for 40 frames after it: what the
// attack did to it.
static void followTarget(MpState* state) {
    MpDebug* debug = &state->debug;
    // Whether a cutscene may start now (MR::canStartDemo), and why not: on
    // change.
    {
        MarioActor* p1 = state->player1;
        u32 why = MR::canStartDemo() | MR::isDemoActive() << 1 | !p1->isEnableNerveChange() << 2 | MR::isPlayerConfrontDeath() << 3 |
                  p1->getMario()->isDamaging() << 4 | (p1->mHealth & 0xF) << 8;
        if (why != debug->fightCanDemo) {
            debug->fightCanDemo = why;
            OSReport("[mp] fight t=%u cutscenes may start %d | demo %d, p1 not free %d, p1 confronts death %d (damaging %d, life %u)\n",
                     debug->stageFrames, why & 1, (why >> 1) & 1, (why >> 2) & 1, (why >> 3) & 1, (why >> 4) & 1, p1->mHealth);
        }
    }
    LiveActor* target = debug->fightTarget;
    u32 since = debug->stageFrames - debug->fightHitFrame;
    MarioActor* attacker = playerByIndex(state, debug->fightChannel);

    if (target == nullptr || debug->fightHitFrame == 0 || since > 40 || since % 4 != 0) {
        return;
    }
    OSReport("[mp] fight t=%u +%u target nrv %p step %ld dead %d at (%d %d %d), %d from p%d (p%d nrv %p)\n", debug->stageFrames, since,
             target->mSpine != nullptr ? target->mSpine->mCurrNerve : nullptr, target->mSpine != nullptr ? target->mSpine->mStep : -1,
             MR::isDead(target), (int)target->mPosition.x, (int)target->mPosition.y, (int)target->mPosition.z,
             (int)target->mPosition.distance(attacker->mPosition), debug->fightChannel + 1, debug->fightChannel + 1,
             attacker->mSpine->mCurrNerve);
}
#endif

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
        // respawn.cpp's safe spots (where a player down comes back: above
        // the partner's).
        OSReport("[mp] fight t=%u safe spots: p1 ground %d stood %u set %d (%d %d %d) | p2 ground %d stood %u set %d (%d %d %d)\n",
                 debug->stageFrames, p1->getMovementStates()._1, state->standFrames[0], state->safeSpotSet[0], (int)state->safeSpot[0][0],
                 (int)state->safeSpot[0][1], (int)state->safeSpot[0][2], p2->getMovementStates()._1, state->standFrames[1],
                 state->safeSpotSet[1], (int)state->safeSpot[1][0], (int)state->safeSpot[1][1], (int)state->safeSpot[1][2]);
        OSReport("[mp] fight t=%u movement states: p1 %08x %08x speed %d status %d hurt %d | p2 %08x %08x speed %d status %d hurt %d\n", debug->stageFrames,
                 reinterpret_cast< const u32* >(&p1->getMovementStates())[0], reinterpret_cast< const u32* >(&p1->getMovementStates())[1],
                 (int)p1->mVelocity.length(), p1->getMario()->getCurrentStatus(), p1->getMario()->isDamaging(),
                 reinterpret_cast< const u32* >(&p2->getMovementStates())[0], reinterpret_cast< const u32* >(&p2->getMovementStates())[1],
                 (int)p2->mVelocity.length(), p2->getMario()->getCurrentStatus(), p2->getMario()->isDamaging());
    }
}

// A star of the stage's that is not the fight's (Freezeflame's first scenario
// has a hidden one out from the start).
static bool isOtherStar(const MpDebug* debug, const LiveActor* star) {
#ifdef MP_DEBUG_BOSS_STAR_NEAR
    return debug->bossActor == nullptr || star->mPosition.distance(debug->bossActor->mPosition) > MP_DEBUG_BOSS_STAR_NEAR;
#else
    return false;
#endif
}

// The boss's star: logged once it is out; the taker goes to it once it waits.
static void watchStar(MpState* state) {
    MpDebug* debug = &state->debug;
    u32 t = debug->stageFrames;
    LiveActor* star = debug->fightStar;

    if (t % 10 == 0 && debug->bossStep != 0 && !debug->fightStarGet) {
        // Every live Power Star's nerve, hidden or not (its appear cutscene
        // may wait), logged on change.
        AllLiveActorGroup* group = MR::getAllLiveActorGroup();
        for (s32 i = 0; i < group->getObjNum(); i++) {
            LiveActor* actor = group->getActor(i);
            if (*reinterpret_cast< u32* >(actor) != FIGHT_POWER_STAR_VTABLE || MR::isDead(actor) || actor->mSpine == nullptr ||
                isOtherStar(debug, actor)) {
                continue;
            }
            // (The first live one only.)
            if (actor != debug->fightStarSeen || actor->mSpine->mCurrNerve != debug->fightStarNerve) {
                debug->fightStarSeen = actor;
                debug->fightStarNerve = actor->mSpine->mCurrNerve;
                OSReport("[mp] fight t=%u a star %p nrv %p hidden %d at (%d %d %d) | demo %d\n", t, actor, actor->mSpine->mCurrNerve,
                         MR::isHiddenModel(actor), (int)actor->mPosition.x, (int)actor->mPosition.y, (int)actor->mPosition.z,
                         MR::isDemoActive());
            }
            break;
        }
    }
    if (star == nullptr && t % 10 == 0 && debug->bossStep != 0 && !debug->fightStarGet) {
        AllLiveActorGroup* group = MR::getAllLiveActorGroup();
        for (s32 i = 0; i < group->getObjNum(); i++) {
            LiveActor* actor = group->getActor(i);
            // (A Grand Star's sensors are "body1" to "body6": no "body".)
            if (*reinterpret_cast< u32* >(actor) == FIGHT_POWER_STAR_VTABLE && !MR::isDead(actor) && !isOtherStar(debug, actor) &&
                !MR::isHiddenModel(actor) && (actor->getSensor("body") != nullptr || actor->getSensor("body6") != nullptr)) {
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
            mpWarpPlayer(taker, star->mPosition);  // (its body sensor's place)
            taker->getMario()->invalidateRelativePosition();
        }
    }
#ifdef MP_DEBUG_BOSS_STAR_X
    // A scenario star placed elsewhere (the Undergrunt Gunner's, on another
    // planet): once the boss is dead and no star has come out, the taker
    // goes to MP_DEBUG_BOSS_STAR_X/Y/Z every 120 frames; logged with the
    // Power Star nearest the spot (dead or alive, hidden or not).
    if (star == nullptr && !debug->fightStarGet && t % 120 == 0 && debug->bossActor != nullptr && MR::isDead(debug->bossActor) &&
        !MR::isDemoActive() && isInPlay(state, MP_DEBUG_BOSS_STAR_WHO - 1)) {
        TVec3f spot(MP_DEBUG_BOSS_STAR_X, MP_DEBUG_BOSS_STAR_Y, MP_DEBUG_BOSS_STAR_Z);
        AllLiveActorGroup* group = MR::getAllLiveActorGroup();
        LiveActor* near = nullptr;
        for (s32 i = 0; i < group->getObjNum(); i++) {
            LiveActor* actor = group->getActor(i);
            if (*reinterpret_cast< u32* >(actor) == FIGHT_POWER_STAR_VTABLE &&
                (near == nullptr || actor->mPosition.squared(spot) < near->mPosition.squared(spot))) {
                near = actor;
            }
        }
        MarioActor* taker = playerByIndex(state, MP_DEBUG_BOSS_STAR_WHO - 1);
        OSReport("[mp] fight t=%u player %d goes to the star's place | nearest star %p dead %d hidden %d nrv %p, %d from it\n", t,
                 MP_DEBUG_BOSS_STAR_WHO, near, near != nullptr ? MR::isDead(near) : -1, near != nullptr ? MR::isHiddenModel(near) : -1,
                 near != nullptr ? near->mSpine->mCurrNerve : nullptr, near != nullptr ? (int)near->mPosition.distance(spot) : -1);
        mpWarpPlayer(taker, spot);
        taker->getMario()->invalidateRelativePosition();
    }
#endif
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
#define KOOPA_MAIN_JUMP_AWAY KOOPA_NRV(0x8069E9C0)
#define KOOPA_MAIN_ROLL KOOPA_NRV(0x8069E9DC)
#define KOOPA_MAIN_DAMAGE_ESCAPE KOOPA_NRV(0x8069E9E0)
#define KOOPA_HIP_RUN 0x8069EB60          // ... JumpStart, JumpUp: the next two words
#define KOOPA_HIP_JUMP_WAIT_AIR KOOPA_NRV(0x8069EB6C)
#define KOOPA_ESCAPE_RUN 0x8069EBE4       // ... EscapeFind, EscapeEnd: the next two words
#define KOOPA_TAIL_RUN_START 0x8069EBF0   // ... StartFinal, TailRun, TailRunFinal, TailRunEnd, TailRunEndFinal
#define KOOPA_TAIL_RUN_END_FINAL 0x8069EC04
#define KOOPA_VS3_BATTLE_LV1 0x8069EB18       // KoopaSequencerVs3's BattleVs3Lv1
#define KOOPA_VS3_BATTLE_LV2 0x8069EB20       // ... BattleVs3Lv2
#define KOOPA_VS3_LV1_CHASE_ROLL KOOPA_NRV(0x8069EA18)  // KoopaBattleVs3Lv1's ChaseRoll
#define KOOPA_VS3_LV1_DAMAGE KOOPA_NRV(0x8069EA24)      // ... DamageReverse (mStateDamageEscape runs)
#define KOOPA_VS3_LV1_SHOCK_WAVE KOOPA_NRV(0x8069EA20)  // ... AttackShockWave
#define KOOPA_VS3_LV2_ATTACK_ROLL KOOPA_NRV(0x8069EA38) // KoopaBattleVs3Lv2's AttackRoll
#define KOOPA_VS3_LV2_DAMAGE KOOPA_NRV(0x8069EA40)      // ... DamageReverse
#define KOOPA_VS3_CHASE_ROLL_WAIT 0x8069EBC0  // KoopaStateChaseRoll's WaitToStart (EndAir +16, EndLand +20: he guards)
#define KOOPA_VS3_ATTACK_ROLL_WAIT 0x8069EB80 // KoopaStateAttackRoll's (the same order)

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

#ifndef MP_DEBUG_BOSS_KOOPA_MSG
#define KOOPA_PUNCHING_KINOKO_VTABLE 0x80587D7C  // __vt__14PunchingKinoko (the punching mushrooms of Bowser 3's second planet)
#define KOOPA_ROLL_AHEAD 650.0f   // battle 1: the attacker this far ahead of his face
#define KOOPA_ROLL_SPIN 380.0f    // ... spins once his face is this near
#define KOOPA_PUNCH_BEHIND 140.0f // battle 2: the attacker this far behind a mushroom's head, from him
#define KOOPA_PUNCH_SPIN 700.0f   // ... spins once he is this near the head

// Bowser 3 rolling, the real attacks (every frame while he rolls):
//   battle 1 (KoopaStateChaseRoll): the attacker stands in his way,
//   KOOPA_ROLL_AHEAD ahead of his face along his motion, and spins when the
//   face comes near (KoopaStateChaseRoll::tryDamage takes a spin at
//   "ChaseRollFace" while he rolls on the ground: his rock breaks);
//   battle 2 (KoopaStateAttackRoll): he is hit by a blow
//   (ACTMES_TO_ENEMY_ATTACK_BLOW at "AttackRollReceiver"), which only a
//   punching mushroom sends: the attacker stands behind the mushroom
//   nearest him, seen from him, and spins at its head when he comes near
//   (the head flies at him: PunchingKinoko::requestPunch, attackSensor).
// Logged: each put, each spin, and his battle's nerve going to
// DamageReverse after it ("... hits Bowser ... (the game's collision)").
static void koopaRoll(MpState* state, MarioActor* attacker, LiveActor* koopa, u32 level3, u32 n) {
    MpDebug* debug = &state->debug;
    u32 t = debug->stageFrames;
    s32 index = attackerIndex(debug);
    TVec3f up = -attacker->getAirGravityVec();
    HitSensor* face = koopa->getSensor(level3 == 1 ? "ChaseRollFace" : "AttackRollReceiver");
    TVec3f facePos = face != nullptr ? face->mPosition : koopa->mPosition;
    TVec3f motion(facePos.x - debug->fightPodLast[0], facePos.y - debug->fightPodLast[1], facePos.z - debug->fightPodLast[2]);
    u32 guard = level3 == 1 ? KOOPA_VS3_CHASE_ROLL_WAIT : KOOPA_VS3_ATTACK_ROLL_WAIT;

    debug->fightPodLast[0] = facePos.x;
    debug->fightPodLast[1] = facePos.y;
    debug->fightPodLast[2] = facePos.z;
    motion -= up * motion.dot(up);
    if ((level3 == 1 ? n != guard + 12 : (n != guard + 8 && n != guard + 12)) || t < debug->fightHitFrame + 45) {
        return;  // (battle 1: only rolling on the ground; battle 2: rolling)
    }
    if (level3 == 1) {
        if (debug->fightHow != 5 && motion.squared() > 4.0f) {
            // In his way.
            TVec3f ahead = motion;
            ahead.setLength(KOOPA_ROLL_AHEAD);
            mpWarpPlayer(attacker, facePos + ahead);
            attacker->getMario()->invalidateRelativePosition();
            debug->fightHow = 5;  // (waits for him: no input)
            debug->fightPodFrame = t;
            OSReport("[mp] fight t=%u player %d stands in Bowser's way, %d ahead of his face (speed %d)\n", t, index + 1, (int)KOOPA_ROLL_AHEAD,
                     (int)motion.length());
        } else if (debug->fightHow == 5 && facePos.distance(attacker->mPosition) < KOOPA_ROLL_SPIN) {
            OSReport("[mp] fight t=%u player %d spins at Bowser's ChaseRollFace, %d away (roll nrv %p)\n", t, index + 1,
                     (int)facePos.distance(attacker->mPosition), reinterpret_cast< void* >(n));
            debug->fightHow = 1;
            debug->fightChannel = index;
            debug->fightHitFrame = t;
            debug->fightHits++;
        } else if (debug->fightHow == 5 && t > debug->fightPodFrame + 60) {
            debug->fightHow = 0;  // (he went by: again)
        }
        return;
    }
    {
        LiveActor* mushroom = nullptr;
        AllLiveActorGroup* group = MR::getAllLiveActorGroup();
        f32 best = 3000.0f * 3000.0f;
        for (s32 i = 0; i < group->getObjNum(); i++) {
            LiveActor* actor = group->getActor(i);
            f32 d = actor->mPosition.squared(facePos);
            if (*reinterpret_cast< u32* >(actor) == KOOPA_PUNCHING_KINOKO_VTABLE && !MR::isDead(actor) && d < best) {
                mushroom = actor;
                best = d;
            }
        }
        HitSensor* head = mushroom != nullptr ? mushroom->getSensor("Head") : nullptr;
        if (head == nullptr) {
            if (t % 300 == 0) {
                OSReport("[mp] fight t=%u no punching mushroom within 3000 of Bowser\n", t);
            }
            return;
        }
        f32 near = facePos.distance(head->mPosition);
        if (debug->fightHow != 5 || t % 20 == 0) {
            // Behind the head, seen from him.
            TVec3f behind = head->mPosition - facePos;
            behind -= up * behind.dot(up);
            behind.setLength(KOOPA_PUNCH_BEHIND);
            mpWarpPlayer(attacker, head->mPosition + behind);
            attacker->getMario()->invalidateRelativePosition();
            if (debug->fightHow != 5) {
                OSReport("[mp] fight t=%u player %d stands behind the punching mushroom %p, Bowser %d from its head\n", t, index + 1, mushroom,
                         (int)near);
            }
            debug->fightHow = 5;
            debug->fightPodFrame = t;
        }
        if (near < KOOPA_PUNCH_SPIN) {
            OSReport("[mp] fight t=%u player %d spins at the punching mushroom's head, Bowser %d from it (roll nrv %p)\n", t, index + 1, (int)near,
                     reinterpret_cast< void* >(n));
            debug->fightHow = 1;
            debug->fightChannel = index;
            debug->fightHitFrame = t;
            debug->fightHits++;
        }
    }
}
#endif

static void fightKoopa(MpState* state, LiveActor* koopa) {
    MpDebug* debug = &state->debug;
    u32 t = debug->stageFrames;
    const KoopaSequencer* sequencer = static_cast< Koopa* >(koopa)->mSequencer;
    u32 sequencerNerve = reinterpret_cast< u32 >(sequencer->mSpine->mCurrNerve);
    // KoopaSequencerVs1/Vs2::mBattleMain (0x28), KoopaSequencerVs3's (0x2C);
    // Bowser 3's first two battles are their own: mBattleLv1 (0x24) while
    // the sequencer is in BattleVs3Lv1, mBattleLv2 (0x28) in BattleVs3Lv2.
    u32 level3 = sequencer->mVs != 3 ? 0 : sequencerNerve == KOOPA_VS3_BATTLE_LV1 ? 1 : sequencerNerve == KOOPA_VS3_BATTLE_LV2 ? 2 : 0;
    const NerveExecutor* main = koopaState(sequencer, level3 == 1 ? 0x24 : sequencer->mVs == 3 ? (level3 == 2 ? 0x28 : 0x2C) : 0x28);
    const NerveExecutor* hipDrop = koopaState(main, 0x1C);  // KoopaBattleMain::mStateAttackHipDrop (Vs3Lv1: mStateChaseRoll; Vs3Lv2: mStateAttackRoll)
    const NerveExecutor* escape = koopaState(main, 0x10);   // KoopaBattleBase::mStateDamageEscape
    const Nerve* mainNerve = main->mSpine->mCurrNerve;
    bool escaping = level3 == 1 ? mainNerve == KOOPA_VS3_LV1_DAMAGE : level3 == 2 ? mainNerve == KOOPA_VS3_LV2_DAMAGE
                                                                                  : mainNerve == KOOPA_MAIN_DAMAGE_ESCAPE;
    bool rolling = level3 == 1 ? mainNerve == KOOPA_VS3_LV1_CHASE_ROLL : level3 == 2 && mainNerve == KOOPA_VS3_LV2_ATTACK_ROLL;
    const Nerve* nerve = mainNerve == KOOPA_MAIN_HIP_DROP || rolling ? hipDrop->mSpine->mCurrNerve
                         : escaping ? escape->mSpine->mCurrNerve : nullptr;
    u32 step = mainNerve == KOOPA_MAIN_HIP_DROP || rolling ? hipDrop->mSpine->mStep : escaping ? escape->mSpine->mStep : 0;
    MarioActor* attacker = playerByIndex(state, attackerIndex(debug));
    u32 n = reinterpret_cast< u32 >(nerve);

    // (fightStepFrame, fightStep: the pair last logged.)
    if (reinterpret_cast< u32 >(mainNerve) != debug->fightStepFrame || n != debug->fightStep) {
#ifndef MP_DEBUG_BOSS_KOOPA_MSG
        if (level3 != 0 && escaping && reinterpret_cast< u32 >(mainNerve) != debug->fightStepFrame && debug->fightHow == 1 &&
            t < debug->fightHitFrame + 120) {
            OSReport("[mp] fight t=%u player %d's %s hits Bowser in battle %lu (the game's collision)\n", t, attackerIndex(debug) + 1,
                     level3 == 1 ? "spin" : "punching mushroom", level3);
        }
#endif
        debug->fightStepFrame = reinterpret_cast< u32 >(mainNerve);
        debug->fightStep = n;
        OSReport("[mp] fight t=%u Bowser vs%lu lv%lu: battle nrv %p state nrv %p | p1 %d away life %u | p2 %d away life %u\n", t,
                 sequencer->mVs, sequencer->mLv, mainNerve, nerve, (int)koopa->mPosition.distance(state->player1->mPosition),
                 state->player1->mHealth, (int)koopa->mPosition.distance(state->player2->mPosition), state->player2->mHealth);
    }
    if (!isInPlay(state, attackerIndex(debug))) {
        return;
    }
#ifndef MP_DEBUG_BOSS_KOOPA_MSG
    if (level3 == 1 && (mainNerve == KOOPA_VS3_LV1_SHOCK_WAVE || (rolling && n < KOOPA_VS3_CHASE_ROLL_WAIT + 12)) && t % 15 == 0) {
        // Battle 1: his shock waves hurt a player on the ground, and a hurt
        // player stops his roll before it starts (KoopaStateChaseRoll::exeStart,
        // MR::isPlayerDamaging): the attacker keeps off the ground, 1800
        // from him, until he rolls on the ground (a player jumps them).
        TVec3f up = -attacker->getAirGravityVec();
        TVec3f away = attacker->mPosition - koopa->mPosition;
        away -= up * away.dot(up);
        if (away.squared() > 1.0f) {
            away.setLength(1800.0f);
            mpWarpPlayer(attacker, koopa->mPosition + away + up * 300.0f);
            attacker->getMario()->invalidateRelativePosition();
        }
    }
    if (rolling) {
        koopaRoll(state, attacker, koopa, level3, n);
        return;
    }
#endif
    if (rolling) {
        // (MP_DEBUG_BOSS_KOOPA_MSG: the attack's message instead.)
        // Bowser 3 rolls in his shell: battle 1, a spin at his face
        // (KoopaStateChaseRoll::tryDamage, "ChaseRollFace"); battle 2, a
        // blow at him (KoopaStateAttackRoll::isDamage, "AttackRollReceiver":
        // ACTMES_TO_ENEMY_ATTACK_BLOW). The message the hit sends, every 30
        // frames while he may be hit (not starting or ending a roll: then he
        // guards).
        // (Battle 1: only while he rolls, RollAir +8 or RollGround +12; a
        // spin at him starting the roll did nothing.)
        u32 guard = level3 == 1 ? KOOPA_VS3_CHASE_ROLL_WAIT : KOOPA_VS3_ATTACK_ROLL_WAIT;
        if (n != guard && n != guard + 16 && n != guard + 20 && t >= debug->fightHitFrame + 30 &&
            (level3 == 2 || n == guard + 8 || n == guard + 12)) {
            const char* name = level3 == 1 ? "ChaseRollFace" : "AttackRollReceiver";
            HitSensor* sensor = koopa->getSensor(name);
            bool taken = sensor != nullptr && MR::sendArbitraryMsg(level3 == 1 ? ACTMES_PLAYER_PUNCH : ACTMES_TO_ENEMY_ATTACK_BLOW, sensor,
                                                                   attacker->getSensor("body"));
            OSReport("[mp] fight t=%u player %d: %s message to Bowser's %s (roll nrv %p), taken %d\n", t, attackerIndex(debug) + 1,
                     level3 == 1 ? "the spin's" : "a blow's", name, nerve, taken);
            debug->fightHitFrame = t;
            debug->fightHow = 0;
        }
        return;
    }
    if (escaping) {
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
    if (level3 != 0) {
        return;  // (Bowser 3's first two battles: nothing else to do)
    }
    if (sequencer->mVs == 3 && (mainNerve == KOOPA_MAIN_ROLL || mainNerve == KOOPA_MAIN_JUMP_AWAY)) {
        // Battle 3: a roll that hits a player is followed by another one
        // (KoopaBattleMain::exeAttackRoll), without end while both stand
        // still. Both keep off the ground and away from him, as players
        // who jump his roll.
        for (s32 i = 0; i < 2 && t % 15 == 0; i++) {
            MarioActor* player = playerByIndex(state, i);
            TVec3f up = -player->getAirGravityVec();
            TVec3f away = player->mPosition - koopa->mPosition;
            away -= up * away.dot(up);
            if (isInPlay(state, i) && away.squared() > 1.0f) {
                away.setLength(1800.0f);
                mpWarpPlayer(player, koopa->mPosition + away + up * 300.0f);
                player->getMario()->invalidateRelativePosition();
            }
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

// Bouldergeist's body health in the current battle (PoltaActionSequencer
// at Polta+0x98, its mCurrentAction at +0x10; mActionPoltaBattleLv1 at
// +0x18, its mPoltaHP at +0x20; mActionPoltaBattleLv2 at +0x1C, its
// mPoltaHP at +0x28); -1: no battle runs.
static s32 poltaHP(LiveActor* boss, s32* level) {
    const char* sequencer = *reinterpret_cast< char* const* >(reinterpret_cast< const char* >(boss) + 0x98);
    const char* action = *reinterpret_cast< char* const* >(sequencer + 0x10);
    const char* lv1 = *reinterpret_cast< char* const* >(sequencer + 0x18);
    const char* lv2 = *reinterpret_cast< char* const* >(sequencer + 0x1C);

    *level = action == lv1 ? 1 : action == lv2 ? 2 : 0;
    if (action != nullptr && action == lv1) {
        return *reinterpret_cast< const s32* >(lv1 + 0x20);
    }
    if (action != nullptr && action == lv2) {
        return *reinterpret_cast< const s32* >(lv2 + 0x28);
    }
    return -1;
}

// Bouldergeist's state: the battle's current action and nerve, its body's
// health.
static void logPolta(MpState* state, LiveActor* boss) {
    const char* sequencer = *reinterpret_cast< char* const* >(reinterpret_cast< const char* >(boss) + 0x98);
    const NerveExecutor* action = *reinterpret_cast< NerveExecutor* const* >(sequencer + 0x10);
    const Nerve* nerve = action != nullptr && action->mSpine != nullptr ? action->mSpine->mCurrNerve : nullptr;
    s32 level;
    s32 hp = poltaHP(boss, &level);
    u32 watch = reinterpret_cast< u32 >(nerve) ^ (hp << 24) ^ (level << 28);

    if (watch != state->debug.fightStepFrame) {
        state->debug.fightStepFrame = watch;
        OSReport("[mp] fight t=%u Bouldergeist: battle %ld action %p nrv %p body hp %ld\n", state->debug.stageFrames, level, action,
                 nerve, hp);
    }
}

#ifndef MP_DEBUG_BINDS
#define BOO_VTABLE 0x80566BB4          // __vt__10BombTeresa
#define BOO_NRV_APPEAR 0x8069F3A0      // ... Appear
#define BOO_NRV_WAIT 0x8069F3AC        // ... Wait, Wander, Chase, AttackTongueFailed, DirectTackleSign, DirectTackle: the next five words
#define BOO_NRV_CHASE 0x8069F3C0
// A Bomb Boo a spin catches (BombTeresa::isEnableDrift).
#define BOO_CATCHABLE(n) ((n) == BOO_NRV_APPEAR || ((n) >= BOO_NRV_WAIT && (n) <= BOO_NRV_CHASE))
#define BOO_NRV_EXPLOSION 0x8069F3D0
#ifndef MP_DEBUG_BOSS_POLTA_RING
#define MP_DEBUG_BOSS_POLTA_RING 550.0f  // player 2 this far from Bouldergeist's target sensor while the Boo swings
#endif

// The fight as it is won, with player 2: catch one of his Bomb Boos (stand
// beside it, spin), stand MP_DEBUG_BOSS_POLTA_RING from what may be hit
// (his body while it has health, then his core) so the Boo swinging round
// player 2 runs into it (a Boo explodes on an enemy while it swings or
// flies: BombTeresa::isEnableHitExplosionToEnemy); a swing once it may be
// let go and flies towards him (step 190 on) throws it.
static void swingBoo(MpState* state, LiveActor* boss) {
    MpDebug* debug = &state->debug;
    s32 me = MP_DEBUG_BOSS_WHO == 1 ? 0 : 1;  // the attacker (player 2; MP_DEBUG_BOSS_WHO=1: player 1)
    MarioActor* p2 = playerByIndex(state, me);
    LiveActor* boo = debug->fightBoo;
    u32 t = debug->stageFrames;
    s32 level;
    s32 hp = poltaHP(boss, &level);
    HitSensor* aim = boss->getSensor(hp > 0 ? "Body1" : "Core");
    u32 nerve = boo != nullptr && boo->mSpine != nullptr ? reinterpret_cast< u32 >(boo->mSpine->mCurrNerve) : 0;
    TVec3f up = -p2->getAirGravityVec();

    if (level == 0 || aim == nullptr || MR::isDemoActive() || !isInPlay(state, me) || p2->_934) {
        return;
    }
    if (boo != nullptr && nerve >= BOO_NRV_DRIFT && nerve <= BOO_NRV_DRIFT + 4) {
        // Caught (Drift), or thrown (DriftRelease).
        TVec3f to = aim->mPosition - boo->mPosition;
        if (t % 10 == 0) {
            OSReport("[mp] fight t=%u boo nrv %p step %ld, %d from his %s, %d from p2, speed %d | p2 %d from it\n", t,
                     boo->mSpine->mCurrNerve, boo->mSpine->mStep, (int)to.length(), hp > 0 ? "Body1" : "Core",
                     (int)boo->mPosition.distance(p2->mPosition), (int)boo->mVelocity.length(),
                     (int)p2->mPosition.distance(aim->mPosition));
        }
        if (nerve == BOO_NRV_DRIFT && boo->mSpine->mStep >= 20 && boo->mSpine->mStep < BOO_THROW_STEP && boo->mSpine->mStep % 50 == 20) {
            // On the ring round the target, on the attacker's side of it; again
            // every 50 frames of the swing (his core drifts off once his body
            // is broken: with player 1 attacking the Boo missed it for 49500
            // frames from one put).
            TVec3f side = p2->mPosition - aim->mPosition;
            side -= up * side.dot(up);
            if (side.squared() < 1.0f) {
                side.set(up.y, -up.x, 0.0f);
            }
            side.setLength(MP_DEBUG_BOSS_POLTA_RING);
            TVec3f pos = aim->mPosition + side;
            pos -= up * (aim->mPosition - p2->mPosition).dot(up);  // (at player 2's height)
            OSReport("[mp] fight t=%u player %ld stands %d from Bouldergeist's %s with the Boo\n", t, me + 1, (int)MP_DEBUG_BOSS_POLTA_RING,
                     hp > 0 ? "Body1" : "Core");
            mpWarpPlayer(p2, pos);
            p2->getMario()->invalidateRelativePosition();
        }
        if (nerve == BOO_NRV_DRIFT && boo->mSpine->mStep >= BOO_THROW_STEP && t >= debug->fightHitFrame + 40 &&
            boo->mVelocity.squared() > 1.0f) {
            TVec3f velocity = boo->mVelocity;
            velocity.setLength(1.0f);
            to.setLength(1.0f);
            if (velocity.dot(to) >= BOO_THROW_COS) {
                OSReport("[mp] fight t=%u player %ld swings: the Bomb Boo goes towards Bouldergeist (cos %d/100)\n", t, me + 1,
                         (int)(velocity.dot(to) * 100.0f));
                debug->fightHow = 1;
                debug->fightChannel = me;
                debug->fightHitFrame = t;
                debug->fightHits++;
            }
        }
        return;
    }
    if (boo != nullptr && (!BOO_CATCHABLE(nerve) || MR::isDead(boo) || t >= debug->fightBooFrame + 300)) {
        OSReport("[mp] fight t=%u boo %p done: nrv %p dead %d\n", t, boo, reinterpret_cast< void* >(nerve), MR::isDead(boo));
        boo = nullptr;
        debug->fightBoo = nullptr;
    }
    if (boo == nullptr && t % 5 == 0) {
        // The nearest free Bomb Boo within 4000 of him.
        AllLiveActorGroup* group = MR::getAllLiveActorGroup();
        f32 best = 4000.0f * 4000.0f;
        for (s32 i = 0; i < group->getObjNum(); i++) {
            LiveActor* actor = group->getActor(i);
            u32 n;
            if (*reinterpret_cast< u32* >(actor) != BOO_VTABLE || MR::isDead(actor) || actor->mSpine == nullptr ||
                MR::isHiddenModel(actor)) {
                continue;
            }
            n = reinterpret_cast< u32 >(actor->mSpine->mCurrNerve);
            if (BOO_CATCHABLE(n) && actor->mPosition.squared(boss->mPosition) < best) {
                best = actor->mPosition.squared(boss->mPosition);
                boo = actor;
            }
        }
        if (boo == nullptr && t % 300 == 0) {
            // None to catch: what the live ones do (up to 6 nerves).
            u32 nerves[6];
            s32 n = 0;
            s32 dead = 0;
            for (s32 i = 0; i < group->getObjNum(); i++) {
                LiveActor* actor = group->getActor(i);
                if (*reinterpret_cast< u32* >(actor) != BOO_VTABLE || actor->mSpine == nullptr) {
                    continue;
                }
                if (MR::isDead(actor)) {
                    dead++;
                } else if (n < 6) {
                    nerves[n++] = reinterpret_cast< u32 >(actor->mSpine->mCurrNerve);
                }
            }
            OSReport("[mp] fight t=%u no Bomb Boo to catch: %ld dead, %ld live, nerves %08x %08x %08x %08x %08x %08x\n", t, dead, n,
                     n > 0 ? nerves[0] : 0, n > 1 ? nerves[1] : 0, n > 2 ? nerves[2] : 0, n > 3 ? nerves[3] : 0,
                     n > 4 ? nerves[4] : 0, n > 5 ? nerves[5] : 0);
        }
        if (boo != nullptr) {
            debug->fightBoo = boo;
            debug->fightBooFrame = t;
            OSReport("[mp] fight t=%u player %ld goes for the Bomb Boo %p, %d from Bouldergeist (battle %ld, body hp %ld)\n", t, me + 1, boo,
                     (int)boo->mPosition.distance(boss->mPosition), level, hp);
        }
    }
    if (boo != nullptr && (t - debug->fightBooFrame) % 20 == 0) {
        // Beside it, then a spin (it is caught: Drift).
        TVec3f side = p2->mPosition - boo->mPosition;
        side -= up * side.dot(up);
        if (side.squared() < 1.0f) {
            side.set(up.y, -up.x, 0.0f);
        }
        side.setLength(150.0f);
        mpWarpPlayer(p2, boo->mPosition + side);
        p2->getMario()->invalidateRelativePosition();
        debug->fightHow = 1;
        debug->fightChannel = me;
        debug->fightHitFrame = t;
    }
}
#endif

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

// Major Burrows's state's nerve.
static u32 burrowsNerve(LiveActor* boss) {
    Dodoryu* burrows = static_cast< Dodoryu* >(boss);
    DodoryuStateBase* bossState = burrows->mState[burrows->_CC];

    return bossState->mSpine != nullptr ? reinterpret_cast< u32 >(bossState->mSpine->mCurrNerve) : 0;
}

// The fight as it is won, once a frame. While his back is out of the ground
// (DodoryuStateLv1's AppearStart, Appear and AppearEnd; DodoryuStateLv2's
// ChaseAppearStart, ChaseAppear and ChaseAppearEnd) the attacker pounds the
// ground where they stand: he jumps out. While he lies there or runs
// (JumpOut, Damage; JumpOut, Escape, EscapeJump, Recover) a spin beside him.
// A ground pound while he is under the ground only makes him jump there, and
// he stays under (Hide starts again). In his second state he comes up when
// the player he chases gets behind him (DodoryuStateLv2::
// tryToShiftAppearSign) and rams one who stands in his way: as he gets
// ready to come up (ReadyAppear) both players are put 450 behind him.
static void fightBurrows(MpState* state, LiveActor* boss) {
    MpDebug* debug = &state->debug;
    u32 nerve = burrowsNerve(boss);
    u32 since = debug->stageFrames - debug->fightHitFrame;

    if (nerve != debug->fightStepFrame) {
        debug->fightStepFrame = nerve;
        OSReport("[mp] fight t=%u Major Burrows state %d nrv %08x, %d from p1, %d from p2\n", debug->stageFrames,
                 static_cast< Dodoryu* >(boss)->_CC, nerve, (int)boss->mPosition.distance(state->player1->mPosition),
                 (int)boss->mPosition.distance(state->player2->mPosition));
    }
    if (nerve == 0x8069E93C || nerve == 0x8069E940 || (nerve >= 0x8069E970 && nerve <= 0x8069E97C)) {
        if (since >= 20) {
            attack(state, boss, 1, 40.0f);
        }
    } else if (nerve == 0x8069E95C && since >= 20) {
        TVec3f behind;

        static_cast< Dodoryu* >(boss)->mBaseMtx.getZDir(behind);
        for (s32 i = 0; i < 2; i++) {
            MarioActor* player = playerByIndex(state, i);

            mpWarpPlayer(player, boss->mPosition - behind * (450.0f + i * 80.0f) - player->getAirGravityVec() * 150.0f);
            player->getMario()->invalidateRelativePosition();
        }
        debug->fightHow = 0;
        debug->fightHitFrame = debug->stageFrames;
    } else if (((nerve >= 0x8069E930 && nerve <= 0x8069E938) || (nerve >= 0x8069E964 && nerve <= 0x8069E96C) ||
                (nerve >= 0x8069E998 && nerve <= 0x8069E9A0)) && since >= 60) {
        s32 index = attackerIndex(debug);
        MarioActor* attacker = playerByIndex(state, index);

        OSReport("[mp] fight t=%u player %d attacks %p (ground pound beside him) state nrv %08x, %d from it\n", debug->stageFrames,
                 index + 1, boss, nerve, (int)boss->mPosition.distance(attacker->mPosition));
        mpWarpPlayer(attacker, attacker->mPosition - attacker->getAirGravityVec() * 250.0f);
        attacker->getMario()->invalidateRelativePosition();
        debug->fightHow = 2;
        debug->fightChannel = index;
        debug->fightHitFrame = debug->stageFrames;
        debug->fightHits++;
        debug->fightTarget = boss;
    }
}
#endif

#include "Game/Demo/DemoFunction.hpp"

// The Observatory's story cutscenes after a star-get (StorySequenceExecutor),
// logged with whether the game has the cutscene (a missing one is a null
// DemoExecutor: MR::tryStartTimeKeepDemoMarioPuppetable writes through it).
static bool logStoryDemo(NameObj* obj, const char* name, const char* part) {
    bool started;

    if (DemoFunction::findDemoExecutor(name) == nullptr) {
        OSReport("[mp] fight t=%u story cutscene: no DemoExecutor for it in %s (scenario %ld)\n", mpState()->debug.stageFrames,
                 MR::getCurrentStageName(), MR::getCurrentScenarioNo());
    }
    started = MR::tryStartTimeKeepDemoMarioPuppetable(obj, name, part);
    OSReport("[mp] fight t=%u story cutscene in %s: started %d, name (Shift JIS) %s\n", mpState()->debug.stageFrames,
             MR::getCurrentStageName(), started, name);
    if (started && mpState()->debug.fightStoryDemos < 0xFF) {
        mpState()->debug.fightStoryDemos++;  // MP_DEBUG_BOSS_STORY_JOIN: the test's end waits for two
    }
    return started;
}

kmBranch(0x803BB7F0, logStoryDemo);  // StorySequenceExecutor::tryStartDemo's tail call to MR::tryStartTimeKeepDemoMarioPuppetable

void mpDebugBossesFrame(MpState* state) {
    MpDebug* debug = &state->debug;
    LiveActor* target;
    s32 how;

    if (state->player2 == nullptr || debug->stageFrames <= 1) {
        // A new scene (or none yet): this file's own pointers into the last
        // one are gone (mpDebugSceneEnd resets the rest).
        debug->fightBoo = nullptr;
        debug->fightTarget = nullptr;
        debug->fightPod = nullptr;
        debug->fightStarSeen = nullptr;
        debug->fightPartnerPod = nullptr;
    }
    if (state->player2 == nullptr) {
        // The scene after the star-get (no player 2: the dome, the
        // Observatory's result): MP_DEBUG_BOSS_AFTER frames end the test.
        if (debug->fightStarGet == 1 && ++debug->fightAfterFrames == MP_DEBUG_BOSS_AFTER) {
            OSReport("[mp] fight: next scene %s, no player 2\n", MR::getCurrentStageName());
            debug->fightStarGet = 2;
            mpDebugTestDone("fight");
        }
        return;
    }
    if (debug->fightStarGet == 1 && debug->stageFrames <= 1) {
        // The scene after the star-get, with player 2 (the Observatory):
        // no boss spots here (debug.cpp's debugBoss puts the players at
        // them while bossStep is below their count).
        debug->fightStarGet = 3;
        debug->bossStep = 0xFF;
        debug->fightAfterFrames = 0;  // (MP_DEBUG_BOSS_STORY_JOIN: frames player 2 has been in play in a row)
        OSReport("[mp] fight: next scene %s, player 2 in it\n", MR::getCurrentStageName());
    }
#ifdef MP_DEBUG_BOSS_STORY_JOIN
    // The Observatory's story after the star (its cutscenes park player 2):
    // player 2 back in play after them?
    if (debug->fightStarGet == 3) {
        bool inPlay = debug->fightStoryDemos >= 2 && !MR::isDemoActive() && !state->player2Parked &&
                      state->player2->isEnableNerveChange();

        debug->fightAfterFrames = inPlay ? debug->fightAfterFrames + 1 : 0;
        if (debug->fightAfterFrames == 300) {
            OSReport("[mp] fight: player 2 in play after the story (%u story cutscenes), t=%u, %d from p1, split %d\n",
                     debug->fightStoryDemos, debug->stageFrames,
                     state->player1 != nullptr ? (int)state->player2->mPosition.distance(state->player1->mPosition) : -1,
                     state->split.active);
            debug->fightStarGet = 2;
            mpDebugTestDone("fight");
        }
    }
#endif
    if (debug->fightStarGet == 3 && debug->stageFrames == MP_DEBUG_BOSS_AFTER) {
        OSReport("[mp] fight: next scene %s, t=%u, p2 parked %d\n", MR::getCurrentStageName(), debug->stageFrames, state->player2Parked);
        debug->fightStarGet = 2;
        mpDebugTestDone("fight");
    }
    if (debug->bossStep == 0 || state->player1 == nullptr) {
        return;
    }
    logFight(state);
    watchStar(state);
#ifdef MP_DEBUG_BOSS_LURE
    lureWatch(state);
#endif
#ifdef MP_DEBUG_BOSS_FOLLOW
    followTarget(state);
#endif
#ifdef MP_DEBUG_BOSS_LIVES
    // Lives topped up to MP_DEBUG_BOSS_LIVES (the script's players stand in
    // harm's way; a long fight would end in a game over).
    if (GameDataFunction::getPlayerLeft() < MP_DEBUG_BOSS_LIVES) {
        GameDataFunction::addPlayerLeft(MP_DEBUG_BOSS_LIVES - GameDataFunction::getPlayerLeft());
    }
    if (state->player2Lives < MP_DEBUG_BOSS_LIVES && !state->player2Out) {
        state->player2Lives = MP_DEBUG_BOSS_LIVES;
    }
#endif
#ifdef MP_DEBUG_BOSS_POLTA
    if (debug->bossActor != nullptr) {
        logPolta(state, debug->bossActor);
#ifdef MP_DEBUG_BINDS
        throwBoo(state, debug->bossActor);
#else
        if (!debug->fightStarGet && debug->fightStar == nullptr && !state->player2Parked &&
            debug->stageFrames >= debug->bossFrame + MP_DEBUG_BOSS_START) {
            swingBoo(state, debug->bossActor);
        }
#endif
        return;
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
#ifdef MP_DEBUG_BOSS_TARANTOX
#ifdef MP_DEBUG_BOSS_PARTNER_POD
    if (!debug->fightStarGet && debug->stageFrames >= debug->bossFrame + MP_DEBUG_BOSS_START) {
        partnerPod(state);
    }
#endif
    if (debug->fightPodPhase != 0 && debug->fightPod != nullptr) {
        slingPod(state);  // (a sling pod shot under way)
        return;
    }
#endif
#ifdef MP_DEBUG_BOSS_LURE
    // (Also while player 2 waits for player 1 to stand: player 1 as the
    // attacker, left in the air inside Megaleg by his dome's cutscene, is put
    // back on his top; isInPlay is checked in lureKiller.)
    if (!debug->fightStarGet && debug->fightStar == nullptr && !MR::isDemoActive() &&
        debug->stageFrames >= debug->bossFrame + MP_DEBUG_BOSS_START) {
        target = findFightTarget(state);
        if (target != nullptr) {
            lureKiller(state, target);
        }
    }
    return;
#endif
    if (debug->fightStarGet || debug->fightStar != nullptr || MR::isDemoActive() || state->player2Parked ||
        debug->stageFrames < debug->bossFrame + MP_DEBUG_BOSS_START || !isInPlay(state, attackerIndex(debug))) {
        return;
    }
#ifdef MP_DEBUG_BOSS_SHELL
    target = findFightTarget(state);
    if (target != nullptr) {
        throwShell(state, target);
    }
    return;
#endif
#ifdef MP_DEBUG_BOSS_BURROWS
    if (debug->bossActor != nullptr) {
        fightBurrows(state, debug->bossActor);
    }
    return;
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
    if (target != nullptr && isTargetReady(state, target, &how)) {
        attack(state, target, how, how == MP_DEBUG_BOSS_HOW ? MP_DEBUG_BOSS_UP : MP_DEBUG_BOSS_GATE_UP);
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

#ifdef MP_DEBUG_BOSS_STORY_JOIN
    // The story's last step in the Observatory: "Save your progress?"
    // (StorySequenceExecutor::tryStartSave: the save's cutscene and the save
    // sequence's confirm window; nothing ends it but an answer). Wii Remote
    // 1's pointer on No (the window's BoxLeft); its A is pressed through
    // cutscenes (debug.cpp, MP_DEBUG_BOSS_X). No save is written into the
    // test profile.
    if (state->player2 != nullptr && debug->fightStarGet == 3) {
        const GameSystem* system = *reinterpret_cast< GameSystem** >(GAME_SYSTEM_INSTANCE);
        const SaveDataHandleSequence* save = system->mSequenceDirector->mSaveDataHandleSequence;

        if (save != nullptr && save->mSysInfoWindowConfirm != nullptr && !MR::isDead(save->mSysInfoWindowConfirm)) {
            bool found = mpDebugPointAt(save->mSysInfoWindowConfirm, "BoxLeft", 0);

            if (debug->stageFrames % 30 == 0) {
                OSReport("[mp] fight t=%u: the save window: Wii Remote 1's pointer on No (found %d)\n", debug->stageFrames, found);
            }
        }
    }
#endif
    if (state->player2 == nullptr || debug->fightHitFrame == 0) {
        return;
    }
    channel = debug->fightChannel;
#ifdef MP_DEBUG_BOSS_TARANTOX
    if (debug->fightPodPhase != 0) {
        // The sling pod shot: the attacker's pointer at the aim (the other
        // one off screen), A as slingPod says.
        StarPointerDirector* director = StarPointerFunction::getStarPointerDirector();
        if (debug->pointerAimSet) {
            for (s32 i = 0; i < 2; i++) {
                StarPointerController* c = &director->mControllers[i];
                c->mInfo.mPos.x = i == channel ? debug->pointerAim[0] : 4.0f;
                c->mInfo.mPos.y = i == channel ? debug->pointerAim[1] : 4.0f;
                c->mInfo.mInScreen = i == channel;
            }
        }
        if (debug->fightPodA != 0) {
            pressFightPad(channel, KPAD_A, debug->fightPodA == 2);
        }
        return;
    }
#endif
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
