/* Enemies aim at the nearer player, also where they read the player directly.
 *
 * targeting.cpp aims the game's actor movement helpers at the nearer player.
 * Many enemies skip those helpers and read player 1 themselves: they turn,
 * chase, shoot, spit, home in or wake up by MR::getPlayerPos,
 * MR::getPlayerCenterPos, MR::getPlayerFrontVec... (Magikoopas and their
 * spells, Bullet Bills and Torpedo Teds, Octoguys, Octoombas, Boos, piranha
 * plants, Monty Moles, Swoopin' Stus, Bowser's rolls and fire...). So player 2
 * could walk past them unnoticed while they turned towards player 1 far away.
 *
 * The choke point is the actor's own logic: LiveActor::movement runs each
 * actor's nerve (Spine::update) and its control(). While an enemy's or a
 * boss's logic runs and player 2 is nearer to it, the game's "where is the
 * player" answers are player 2's:
 *   - place and facing: MR::getPlayerPos, getPlayerCenterPos, getPlayerRotate,
 *     getPlayerGravity, calcDistanceToPlayer(pos), getPlayerUp/Front/SideVec,
 *     getPlayerGroundPos, getPlayerVelocity, getPlayerLastMove (and so every
 *     game helper built on them: isNearPlayer(pos), isPlayerExistUp...);
 *   - the state an enemy checks before going for its target: dead, hidden,
 *     damaged (blinking), power-up form (Boo, Bee, invincible: Boos and
 *     Mandibugs react to those), squatting, swimming, on the ground, a
 *     ground pound falling or landing and a spin (Poihana is shocked by a
 *     ground pound near it and woken by a spin, Wigglers and Monty Moles
 *     react to one);
 *   - the momentary pushes such logic gives "the player" (jump, forced jump,
 *     forced flight, push): they go to the same player, as interaction.cpp's
 *     scope does for messages.
 * Everything else (binds, cutscenes, animations, hiding, warps) still means
 * player 1 (Major Burrows checks both players' ground pounds: bosses.cpp).
 * A shell a Koopa turns into when touched goes into the hands of the
 * player nearer it (MR::tryPlayerPullActor, below).
 *
 * Rides (poles, swings, vines, ropes: Game/Ride) are in too: free, they
 * keep their grab point beside "the player" (a swing's sensor at the
 * player's height, a pole's along its length: placed in the actor's hit
 * sensor update, the third part of LiveActor::movement) and judge by the
 * player whether they can be grabbed again after a jump off. Seeing only
 * player 1, they could not be caught where player 2 was, and caught a
 * player 2 who had just jumped off again at once.
 *
 * The rabbits one has to catch (the Gateway's Star Bunnies, Gusty Garden's
 * Star Bunny, Snow Cap's rabbits, Gold Leaf's) and Freezeflame's skating
 * penguin are in too: they run from the nearer player (from player 1
 * alone, a rabbit player 2 chased ran into player 2's arms). Catching them:
 * interaction.cpp.
 *
 * Left out:
 *   - actors whose code is none of those (map objects, NPCs, cutscenes:
 *     their reads are mostly about player 1's talks, stood-on platforms and
 *     races; mapobjects.cpp has some of the map objects); told apart by
 *     where the class's init function lies in the game's code (Game/Enemy,
 *     Game/Boss, Game/Ride);
 *   - the actor player 1 is bound to (a grab, a ride): it keeps player 1;
 *     the one player 2 is bound to runs with player 2 as "the player"
 *     altogether (binds.cpp);
 *   - Megaleg (TripodBoss): its "is the player on me" check must stay
 *     player 1's (the battle starts when player 1 climbs on);
 *   - while a cutscene runs, or player 2 is parked, dead or respawning.
 */
#include "kamek.h"
#include "mp.hpp"
#include "Game/LiveActor/HitSensor.hpp"
#include "Game/LiveActor/LiveActor.hpp"
#include "Game/LiveActor/Spine.hpp"
#include "Game/Player/MarioAccess.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Player/MarioHolder.hpp"
#include "Game/Util/DemoUtil.hpp"
#include "Game/Util/ActorSensorUtil.hpp"

// Where the game's Game/Enemy and Game/Boss code lies (US main.dol, from
// Petari's splits): a class whose init function lies there is an enemy's or
// a boss's.
#define BOSS_TEXT_START 0x80033B98
#define BOSS_TEXT_END 0x8009199C
#define ENEMY_TEXT_START 0x800CB8B4
#define ENEMY_TEXT_END 0x80154AC0
#define RIDE_TEXT_START 0x8031DDB4
#define RIDE_TEXT_END 0x8033E418
#define VTABLE_INIT 3                 // NameObj's vtable entry for init (offset 0xC)
#define TRIPOD_BOSS_INIT 0x80085FBC   // TripodBoss::init (Megaleg)
// The characters to catch, by their init functions (and the 64 KB pages of
// those: isNothingToAim below).
#define RUNAWAY_RABBIT_INIT 0x80284B40
#define TRICK_RABBIT_INIT 0x802939A0
#define TRICK_RABBIT_FREE_RUN_INIT 0x80296750
#define TRICK_RABBIT_SNOW_INIT 0x80298550
#define PENGUIN_SKATER_INIT 0x8027CECC

static bool isToCatch(u32 init) {
    return init == RUNAWAY_RABBIT_INIT || init == TRICK_RABBIT_INIT || init == TRICK_RABBIT_FREE_RUN_INIT ||
           init == TRICK_RABBIT_SNOW_INIT || init == PENGUIN_SKATER_INIT;
}

// The player an actor's own logic should see: player 2 when playing and
// nearer (as targeting.cpp's targetPos), else null (the game's player).
static MarioActor* aimFor(const LiveActor* actor) {
    MpState* state = mpState();
    MarioActor* player2 = mpActivePlayer2();
    MarioActor* player1;
    MarioActor* aim = nullptr;
    u32 init;

    if (player2 == nullptr) {
        return nullptr;
    }
    init = (*reinterpret_cast< u32* const* >(actor))[VTABLE_INIT];
    if (!(init >= ENEMY_TEXT_START && init < ENEMY_TEXT_END) && !(init >= BOSS_TEXT_START && init < BOSS_TEXT_END) &&
            !(init >= RIDE_TEXT_START && init < RIDE_TEXT_END) && !isToCatch(init) ||
        init == TRIPOD_BOSS_INIT) {
        return nullptr;
    }
    player1 = MR::getMarioHolder()->getMarioActor();
    if (player1 == player2 || state->respawnPending[1] || !player2->isEnableNerveChange()) {
        return nullptr;
    }
    // Player 1 is bound to it (grabbed, riding): it is player 1's.
    if (player1->_934 && player1->_924 != nullptr && player1->_924->mHost == actor) {
        return nullptr;
    }
    if (MR::isDemoActive()) {
        return nullptr;
    }
    if (actor->mPosition.squared(player2->mPosition) < actor->mPosition.squared(player1->mPosition)) {
        aim = player2;
    }
#ifdef MP_DEBUG
    if (actor == state->debug.aimTarget) {
        state->debug.aimChoices[aim != nullptr]++;
    }
#endif
    return aim;
}

/* --- the actor's own logic --------------------------------------------- */

/* The three hooks in LiveActor::movement run for every moving actor, every
 * frame, and for nearly all of them the functions below (runLogic,
 * updateSensors) change nothing. The hooks see that first and then go
 * straight on to the game's function (no stack frame: both ends are
 * jumps). Nothing to do means:
 *   - no aim to put back afterwards (not inside an aimed actor's logic), and
 *   - player 2 is not in play (no bind, no aim), or
 *   - player 2 is not bound to this actor, holds nothing and swings no Bomb
 *     Boo (mpEnterBind enters nothing; updateSensors enters no scope, so
 *     its hook skips this test), and the class's init function lies in none
 *     of the 64 KB pages that hold aimFor's ranges (so aimFor gives null).
 *     The pages hold a little more than the ranges: those actors take the
 *     full functions, which decide as before.
 * (So while player 2 holds a pole, a ride or a launch star, every other
 * actor outside those pages stays on the quick path.)
 * (always_inline: built for size, CodeWarrior would call isNothingToAim.
 * The full functions are defined after the hooks so that they are called,
 * not inlined into them.)
 */
static void runLogic(Spine* spine, LiveActor* actor);
static void updateSensors(LiveActor* actor);

#define AIM_PAGE(address) ((address) >> 16)

#pragma push
#pragma always_inline on
inline bool isNothingToAim(const LiveActor* actor, bool bindScope) {
    const MpState* state = mpState();
    const MarioActor* player2 = state->player2;
    u32 page;

    if (state->aimPlayer != nullptr) {
        return false;
    }
    if (player2 == nullptr || state->player2Parked) {
        return true;
    }
    // (mpEnterBind's test, binds.cpp; mpIsBindHost written out.)
    if (bindScope && (player2->_934 && player2->_924 != nullptr && player2->_924->mHost == actor ||
                      player2->_468 != 0 || player2->_424 != nullptr || state->player2BooCount != 0 ||
                      actor == state->pullBeam2)) {
        return false;
    }
    page = AIM_PAGE((*reinterpret_cast< u32* const* >(actor))[VTABLE_INIT]);
    return !(page >= AIM_PAGE(BOSS_TEXT_START) && page <= AIM_PAGE(ENEMY_TEXT_END)) &&
           !(page >= AIM_PAGE(RIDE_TEXT_START) && page <= AIM_PAGE(RIDE_TEXT_END)) &&
           !(page >= AIM_PAGE(PENGUIN_SKATER_INIT) && page <= AIM_PAGE(TRICK_RABBIT_SNOW_INIT));
}

static void updateSpineQuick(Spine* spine, LiveActor* actor) {
    if (isNothingToAim(actor, true)) {
        spine->update();
        return;
    }
    runLogic(spine, actor);
}

// Replaces LiveActor::movement's call of Spine::update (the actor's nerve);
// movement keeps the actor in r31.
static asm void updateSpineInMovement(register Spine* spine) {
    nofralloc
    mr r4, r31
    b updateSpineQuick
}

// Replaces LiveActor::movement's (virtual) call of control.
static void controlActorQuick(LiveActor* actor) {
    if (isNothingToAim(actor, true)) {
        actor->control();
        return;
    }
    runLogic(nullptr, actor);
}

// Replaces LiveActor::movement's call of MR::tryUpdateHitSensorsAll (the
// actor places its hit sensors: LiveActor::updateHitSensor).
static void updateSensorsQuick(LiveActor* actor) {
    if (isNothingToAim(actor, false)) {
        MR::tryUpdateHitSensorsAll(actor);
        return;
    }
    updateSensors(actor);
}
#pragma pop

// The actor's nerve (spine: movement calls it only for an actor with one)
// or, spine null, its control.
static void runLogic(Spine* spine, LiveActor* actor) {
    MpState* state = mpState();
    MarioActor* outer = state->aimPlayer;  // an actor running another's logic
    MpPlayerScope saved;
    bool bound = mpEnterBind(actor, &saved);  // binds.cpp: player 2 holds it

    state->aimPlayer = bound ? nullptr : aimFor(actor);
    if (spine != nullptr) {
        spine->update();
    } else {
        actor->control();
    }
    state->aimPlayer = outer;
    if (bound) {
        mpLeavePlayer2(&saved);
    }
}

static void updateSensors(LiveActor* actor) {
    MpState* state = mpState();
    MarioActor* outer = state->aimPlayer;

    state->aimPlayer = aimFor(actor);
    MR::tryUpdateHitSensorsAll(actor);
    state->aimPlayer = outer;
}

kmCall(0x801654FC, updateSpineInMovement);
kmCall(0x8016551C, controlActorQuick);
kmCall(0x8016556C, updateSensorsQuick);

/* --- the player the game's player reads answer with --------------------- */

// Replaces MarioAccess::getPlayerActor calls in MR:: player reads.
static MarioActor* aimedPlayerActor() {
    MarioActor* aim = mpState()->aimPlayer;

    if (aim != nullptr) {
#ifdef MP_DEBUG
        mpState()->debug.aimReads++;
#endif
        return aim;
    }
    return MarioAccess::getPlayerActor();  // (the replaced call itself: a jump, no stack frame)
}

// Replaces MarioHolder::getMarioActor calls in MarioAccess player reads.
static MarioActor* aimedHolderActor(const MarioHolder* holder) {
    MarioActor* aim = mpState()->aimPlayer;

    if (aim != nullptr) {
#ifdef MP_DEBUG
        mpState()->debug.aimReads++;
#endif
        return aim;
    }
    return holder->mActor;
}

// Place and facing.
kmCall(0x803F1F40, aimedPlayerActor);  // MR::getPlayerPos
kmCall(0x803F1F64, aimedPlayerActor);  // MR::getPlayerCenterPos
kmCall(0x803F1FC8, aimedPlayerActor);  // MR::getPlayerRotate
kmCall(0x803F2058, aimedPlayerActor);  // MR::getPlayerGravity
kmCall(0x803F20D0, aimedPlayerActor);  // MR::calcDistanceToPlayer(const TVec3f&)
kmCall(0x803F2108, aimedPlayerActor);  // MR::getPlayerUpVec
kmCall(0x803F213C, aimedPlayerActor);  // MR::getPlayerFrontVec
kmCall(0x803F217C, aimedPlayerActor);  // MR::getPlayerSideVec
kmCall(0x803F21B4, aimedPlayerActor);  // MR::getPlayerGroundPos
kmCall(0x80303408, aimedHolderActor);  // MarioAccess::getVelocity (MR::getPlayerVelocity), 3 reads
kmCall(0x8030341C, aimedHolderActor);
kmCall(0x80303438, aimedHolderActor);
kmCall(0x80303464, aimedHolderActor);  // MarioAccess::getLastMove (MR::getPlayerLastMove)
// State an enemy checks on its target.
kmCall(0x803F1EB0, aimedPlayerActor);  // MR::isPlayerDead
kmCall(0x803F3474, aimedPlayerActor);  // MR::isPlayerHidden
kmCall(0x803F2884, aimedPlayerActor);  // MR::isPlayerDamaging
kmCall(0x803F26F0, aimedPlayerActor);  // MR::isPlayerElementMode
kmCall(0x803F2754, aimedPlayerActor);  // MR::isPlayerElementModeInvincible
kmCall(0x803F2784, aimedPlayerActor);  // MR::isPlayerElementModeBee
kmCall(0x803F27E4, aimedPlayerActor);  // MR::isPlayerElementModeTeresa
kmCall(0x803026E4, aimedHolderActor);  // MarioAccess::isSquat (MR::isPlayerSquat), 2 reads
kmCall(0x803026FC, aimedHolderActor);
kmCall(0x80304694, aimedHolderActor);  // MarioAccess::isInWaterMode (MR::isPlayerInWaterMode), 2 reads
kmCall(0x803046B8, aimedHolderActor);
kmCall(0x8030286C, aimedHolderActor);  // MarioAccess::isSwimming (MR::isPlayerSwimming)
kmCall(0x80302508, aimedHolderActor);  // MarioAccess::isOnGround (MR::isOnGroundPlayer), 3 reads
kmCall(0x8030251C, aimedHolderActor);
kmCall(0x80302534, aimedHolderActor);
// A ground pound or a spin near it (Poihana's shock and waking, Wigglers,
// Monty Moles, Karikari...).
kmCall(0x80302564, aimedHolderActor);  // MarioAccess::isHipDropFalling (MR::isPlayerHipDropFalling), 4 reads
kmCall(0x8030257C, aimedHolderActor);
kmCall(0x80302594, aimedHolderActor);
kmCall(0x803025AC, aimedHolderActor);
kmCall(0x803025E8, aimedHolderActor);  // MarioAccess::isHipDropLand (MR::isPlayerHipDropLand)
kmCall(0x80302618, aimedHolderActor);  // MarioAccess::isSwingAction (MR::isPlayerSwingAction), 3 reads
kmCall(0x80302634, aimedHolderActor);
kmCall(0x80302654, aimedHolderActor);
kmCall(0x80303EF4, aimedHolderActor);  // MarioAccess::calcSpinPullVelocity (a spun Boo or Li'l Cinder drifts with the spin)

/* --- momentary pushes ---------------------------------------------------- */

// Player 2 becomes "the player" (interaction.cpp's scope) when the running
// logic aims at player 2 and no scope has done it yet.
static bool enterAimedPlayer(MpPlayerScope* saved) {
    MpState* state = mpState();

    if (state->aimPlayer == nullptr || state->aimPlayer != state->player2 ||
        MR::getMarioHolder()->getMarioActor() == state->player2) {
        return false;
    }
    mpEnterPlayer2(saved);
    return true;
}

// Replace MR::jumpPlayer, MR::forceJumpPlayer, MR::forceFlyPlayer and
// MR::pushPlayer (each a jump to its MarioAccess function).
typedef void (*PlayerPush)(const TVec3f&, u32);

static void pushAimedPlayer(PlayerPush push, const TVec3f& velocity);

static void jumpPlayer(const TVec3f& velocity) {
    pushAimedPlayer(MarioAccess::freeJump, velocity);
}

static void forceJumpPlayer(const TVec3f& velocity) {
    pushAimedPlayer(MarioAccess::forceJump, velocity);
}

static void forceFlyPlayer(const TVec3f& target, const TVec3f& direction, s32 frames) {
    MpPlayerScope saved;
    bool entered = enterAimedPlayer(&saved);

    MarioAccess::forceFly(target, direction, frames);
    if (entered) {
        mpLeavePlayer2(&saved);
    }
}

// (MarioAccess::addVelocity takes the velocity alone: the 0 after it goes
// unread.)
static void pushPlayer(const TVec3f& velocity) {
    pushAimedPlayer(reinterpret_cast< PlayerPush >(MarioAccess::addVelocity), velocity);
}

// The push (push(velocity, 0)) as the player the running logic aims at.
// (Defined after its callers: called, not inlined into each.)
static void pushAimedPlayer(PlayerPush push, const TVec3f& velocity) {
    MpPlayerScope saved;
    bool entered = enterAimedPlayer(&saved);

    push(velocity, 0);
    if (entered) {
        mpLeavePlayer2(&saved);
    }
}

// Replaces MR::tryPlayerPullActor (a JetTurtle shell that appears ready to
// be taken: a Koopa (NokonokoLand) turning into its shell when touched, a
// Magikoopa's Koopa, a shell taken out of its holder): the player nearer the
// shell pulls it into their hands, as the touch was theirs. (The touch
// only sets the Koopa's nerve; the shell comes from its own logic a frame
// later, where "the player" was player 1, however far.)
static void tryPlayerPullActor(HitSensor* sensor) {
    MpState* state = mpState();
    MarioActor* player2 = mpActivePlayer2();
    MpPlayerScope saved;
    bool entered = false;

    if (player2 != nullptr && !state->p2Context && state->player1 != nullptr &&
        sensor->mPosition.squared(player2->mPosition) < sensor->mPosition.squared(state->player1->mPosition)) {
        mpEnterPlayer2(&saved);
        entered = true;
    }
    MarioAccess::getPlayerActor()->tryTornadoPull(sensor);
    if (entered) {
        mpLeavePlayer2(&saved);
    }
}

kmBranch(0x803F2FC4, tryPlayerPullActor);
kmBranch(0x803F2404, jumpPlayer);
kmBranch(0x803F240C, forceJumpPlayer);
kmBranch(0x803F2414, forceFlyPlayer);
kmBranch(0x803F3458, pushPlayer);
