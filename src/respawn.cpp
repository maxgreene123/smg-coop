/* Respawn at partner ("Respawn: At partner" setting): a player who would
 * die (no health left, crushed, burnt, fallen off, swallowed by a black
 * hole...) loses one of their lives (lives.cpp) and reappears with full
 * health above where the other player last stood (so two players falling
 * into a pit together do not respawn above each other in mid-air and fall
 * again), while the other player is alive. With no
 * lives left, player 1 gets the game's own miss and player 2 sits out the
 * stage. Both going down within a frame of each other respawn too, each
 * above where the other last stood. Only a partner who is already in the
 * game's own miss (or not free to act) means the game's miss for both; and
 * on a daredevil comet every death is the game's miss.
 *
 * Death starts either at MarioActor::forceKill (falling out of the stage
 * and other instant kills) or by switching to one of MarioActor's game-over
 * nerves; both are caught before the game-over state runs (which would
 * start the miss: event camera, game-over demo). The respawn itself waits
 * for the start of the player's next update (player2.cpp), outside Mario's
 * own state code. Death areas (pits) also catch player 2 (they only check
 * player 1).
 */
#include "kamek.h"
#include "mp.hpp"
#include "Game/AreaObj/DeathArea.hpp"
#include "Game/LiveActor/Spine.hpp"
#include "Game/Player/Mario.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Player/MarioHolder.hpp"
#include "Game/Util/EventUtil.hpp"
#include "Game/Util/RailUtil.hpp"
#include <revolution/os.h>

#define RESPAWN_HEIGHT 250.0f  // above the partner's safe spot
#define SAFE_FRAMES 30         // standing this long makes a spot safe (not a ledge brushed in a fall)

static bool isGameOverNerve(const Nerve* nerve) {
    return nerve == &NrvMarioActor::MarioActorNrvGameOver::sInstance ||
           nerve == &NrvMarioActor::MarioActorNrvGameOverAbyss::sInstance ||
           nerve == &NrvMarioActor::MarioActorNrvGameOverAbyss2::sInstance ||
           nerve == &NrvMarioActor::MarioActorNrvGameOverFire::sInstance ||
           nerve == &NrvMarioActor::MarioActorNrvGameOverBlackHole::sInstance ||
           nerve == &NrvMarioActor::MarioActorNrvGameOverNonStop::sInstance ||
           nerve == &NrvMarioActor::MarioActorNrvGameOverSink::sInstance;
}

// 0 = player 1, 1 = player 2, -1 = not a player.
static s32 playerIndex(const LiveActor* actor) {
    MpState* state = mpState();

    if (state->player2 == nullptr) {
        return -1;
    }
    if (actor == state->player2) {
        return 1;
    }
    if (actor == MR::getMarioHolder()->getMarioActor()) {
        return 0;
    }
    return -1;
}

// A player is about to die: respawn instead? (marks the respawn)
static bool catchDeath(const LiveActor* actor) {
    MpState* state = mpState();
    s32 index = playerIndex(actor);
    MarioActor* partner;

    if (index < 0 || !state->settings.respawnAtPartner || state->player2Parked || state->retryKill) {
        return false;
    }
    // A daredevil comet (one health, no way to get more): a hit on either
    // player is the game's own miss, and the stage starts again. The miss
    // only runs from player 1's death: player 2's is held back here, and
    // player 1 goes down in their place at their next update
    // (mpRespawnIfPending); player 2 then sits the miss out as any other.
    if (MR::isGalaxyDarkCometAppearInCurrentStage()) {
        if (index == 0) {
            return false;
        }
        state->missPending = true;
        return true;
    }
    partner = index == 0 ? state->player2 : MR::getMarioHolder()->getMarioActor();
    // The partner is in the game's own miss already (or otherwise not
    // free): the game's miss for both. A partner who is only waiting for
    // their own respawn (both went down within a frame of each other) is no
    // reason: each then comes back above where the other last stood.
    // So is a player 2 who went down with no lives left on this very frame
    // (out, but not parked yet): nobody to come back to.
    if (!partner->isEnableNerveChange() || (index == 0 && state->player2Out)) {
        return false;
    }
    if (!state->respawnPending[index]) {
        // A respawn costs the player a life (lives.cpp).
        if (!mpSpendLife(index)) {
            if (index == 0) {
                return false;  // player 1 out of lives: the game's miss
            }
            mpLog("[mp] player 2 down with no lives left: out for this stage\n");
            return true;  // player 2 sits out (player2.cpp parks them)
        }
        mpLog("[mp] player %d down: respawning at partner\n", index + 1);
    }
    state->respawnPending[index] = true;
    return true;
}

// MarioActor's seven game-over nerve objects lie in a row in the game's
// data, one word each (US: MarioActorNrvGameOver at 0x8069F03C to
// ...GameOverSink at 0x8069F054, in isGameOverNerve's order).
#define GAME_OVER_NERVES_SIZE (7 * 4)

// Replaces LiveActor::setNerve (two instructions: mSpine->setNerve): every
// nerve change of every actor, so any nerve outside that row goes straight
// on, as in the game (no stack frame: both ends are jumps; setNerve is
// defined after it so that it is called, not inlined).
static void setNerve(LiveActor* actor, const Nerve* nerve);

static void setNerveQuick(LiveActor* actor, const Nerve* nerve) {
    if (reinterpret_cast< u32 >(nerve) - reinterpret_cast< u32 >(&NrvMarioActor::MarioActorNrvGameOver::sInstance) <
        GAME_OVER_NERVES_SIZE) {
        setNerve(actor, nerve);
        return;
    }
    actor->mSpine->setNerve(nerve);
}

kmBranch(0x80165824, setNerveQuick);

static void setNerve(LiveActor* actor, const Nerve* nerve) {
    if (isGameOverNerve(nerve) && catchDeath(actor)) {
        return;
    }
    actor->mSpine->setNerve(nerve);
}

// MarioActor::forceKill's first instruction (overwritten below), then the
// rest of it.
static asm void forceKillOriginal(register MarioActor* actor, register u32 type) {
    nofralloc
    stwu r1, -80(r1)
    lis r12, 0x802B
    ori r12, r12, 0x8838  // MarioActor::forceKill + 4
    mtctr r12
    bctr
}

// Kill types 1, 2 and 5 are not deaths but the game sending the player back
// to try again: a lost race (against Cosmic Mario, the penguins, a Boo) and
// a comet's or a mission's time running out (MR::forceKillPlayerByWaterRace,
// ...ByGhostRace, ...ByGroundRace). They must stay the game's own miss: the
// stage restarts. Caught as deaths, a lost race restarted nothing, and a
// timer that had run out killed player 1 again on every frame until the
// lives were gone.
static bool isRetryKill(u32 type) {
    return type == 1 || type == 2 || type == 5;
}

static void forceKill(MarioActor* actor, u32 type) {
    MpState* state = mpState();

    if (isRetryKill(type)) {
        state->retryKill = true;  // catchDeath lets the game-over nerve through
        forceKillOriginal(actor, type);
        state->retryKill = false;
        return;
    }
    if (actor->isEnableNerveChange() && catchDeath(actor)) {
        return;
    }
    forceKillOriginal(actor, type);
}

kmBranch(0x802B8834, forceKill);

/* Races along a rail (the penguins' swim, the Boo races): the race's judge
 * (PlayerRacer, on the race's rail) follows "the player": the one further
 * along the rail now, so either player's finish wins the race. (Cosmic
 * Mario's race ends at its Power Star, which either player can take.)
 */
static asm bool updateRacerOriginal(register LiveActor*, register const void*) {
    nofralloc
    stwu r1, -96(r1)
    lis r12, 0x8019
    ori r12, r12, 0x8240  // PlayerRacer::updateRacer + 4
    mtctr r12
    bctr
}

static bool updateRacer(LiveActor* racer, const void* manager) {
    MarioActor* player2 = mpActivePlayer2();
    MpPlayerScope saved;
    bool goal;

    if (player2 == nullptr ||
        MR::calcNearestRailCoord(racer, player2->mPosition) <= MR::calcNearestRailCoord(racer, mpState()->player1->mPosition)) {
        return updateRacerOriginal(racer, manager);
    }
    mpEnterPlayer2(&saved);
    goal = updateRacerOriginal(racer, manager);
    mpLeavePlayer2(&saved);
    return goal;
}

kmBranch(0x8019823C, updateRacer);  // PlayerRacer::updateRacer

// Before each player's update: remember where they stand (on the ground,
// free, alive) and which way is up there.
void mpRememberSafeSpot(MarioActor* actor, s32 index) {
    MpState* state = mpState();
    const TVec3f& gravity = actor->getAirGravityVec();

    if (!actor->getMovementStates()._1 || actor->_934 || actor->_482 || !actor->isEnableNerveChange() ||
        state->respawnPending[index]) {
        state->standFrames[index] = 0;
        return;
    }
    if (state->standFrames[index] < SAFE_FRAMES) {
        state->standFrames[index]++;
        return;
    }
    state->safeSpot[index][0] = actor->mPosition.x;
    state->safeSpot[index][1] = actor->mPosition.y;
    state->safeSpot[index][2] = actor->mPosition.z;
    state->safeUp[index][0] = -gravity.x;
    state->safeUp[index][1] = -gravity.y;
    state->safeUp[index][2] = -gravity.z;
    state->safeSpotSet[index] = true;
}

// At the start of a player's update: carry out a pending respawn.
void mpRespawnIfPending(MarioActor* actor, s32 index, MarioActor* partner) {
    MpState* state = mpState();
    s32 other = index ^ 1;
    TVec3f pos;

    if (index == 0 && state->missPending) {
        state->missPending = false;
        if (actor->isEnableNerveChange()) {
            mpLog("[mp] daredevil comet: player 2 down, the miss is player 1's too\n");
            actor->mHealth = 0;
            // As a hit at no health: the fall-down animation (the miss waits
            // for its end), then the game-over state (not through catchDeath).
            actor->changeGameOverAnimation();
            actor->mSpine->setNerve(&NrvMarioActor::MarioActorNrvGameOver::sInstance);
        }
        return;
    }
    if (!state->respawnPending[index]) {
        return;
    }
    state->respawnPending[index] = false;
    mpDropBind(actor);  // off the pole or ride they went down on
    mpLetGoClinging(index);  // interaction.cpp: the Karikari biting them let go
    actor->getMario()->closeStatus(nullptr);  // out of damage/falling states
    actor->getMario()->stopJump();  // and out of the jump (a lava hop's carried the respawned player 1000 up)
    actor->mHealth = actor->mMaxHealth;
    actor->mVelocity.zero();
    // Straight above where the partner last stood: beside them could be
    // over lava or a pit, and the partner may be in the air (falling into
    // the same pit). "Above" is against the gravity field there (Mario's
    // getAirGravityVec; getGravityVec follows the floor's slope).
    if (state->safeSpotSet[other]) {
        pos.set(state->safeSpot[other][0] + state->safeUp[other][0] * RESPAWN_HEIGHT,
                state->safeSpot[other][1] + state->safeUp[other][1] * RESPAWN_HEIGHT,
                state->safeSpot[other][2] + state->safeUp[other][2] * RESPAWN_HEIGHT);
    } else {
        pos = partner->mPosition;
        pos -= partner->getAirGravityVec() * RESPAWN_HEIGHT;
    }
    mpWarpPlayer(actor, pos);
}

// DeathArea's vtable entry for movement: death areas (the bottomless pits
// below planets) only check player 1; check player 2 too.
static void moveDeathArea(DeathArea* area) {
    MarioActor* player2 = mpActivePlayer2();

    area->DeathArea::movement();
    if (player2 != nullptr && area->getDeathType() == DeathArea::DeathType_Any &&
        area->isInVolume(player2->mPosition)) {
        player2->forceKill(0);  // respawn, or the game's miss (forceKill above)
    }
}

kmWritePointer(0x80550F44, moveDeathArea);
