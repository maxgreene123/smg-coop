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
#include "Game/Map/RaceManager.hpp"
#include "Game/Map/RaceRail.hpp"
#include "Game/AreaObj/DeathArea.hpp"
#include "Game/LiveActor/Spine.hpp"
#include "Game/Player/Mario.hpp"
#include "Game/Player/MarioAccess.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Player/MarioHolder.hpp"
#include "Game/System/GameDataFunction.hpp"
#include "Game/Util/EventUtil.hpp"
#include "Game/Util/PlayerUtil.hpp"
#include "Game/Util/RailUtil.hpp"
#include "Game/Util/StarPointerUtil.hpp"
#include <revolution/os.h>
#include <cstring>

#define RESPAWN_HEIGHT 250.0f  // above the partner's safe spot
#define SAFE_FRAMES 30         // standing this long makes a spot safe (not a ledge brushed in a fall)
#define RESPAWN_STALE 4000.0f  // a safe spot farther than this from its player is stale: the next ground counts at once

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
    // The same on the manta ray (rides.cpp: its stage is a race around
    // player 1; a fall starts it again).
    if (MR::isGalaxyDarkCometAppearInCurrentStage() || mpRideMissForBoth()) {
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
// ...GameOverSink at 0x8069F054, in this order: GameOver, GameOverAbyss,
// GameOverAbyss2, GameOverFire, GameOverBlackHole, GameOverNonStop,
// GameOverSink). A nerve in that row is one of the seven: nothing else lies
// between them.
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

// A game-over nerve (setNerveQuick checked the row).
static void setNerve(LiveActor* actor, const Nerve* nerve) {
    if (catchDeath(actor)) {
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
static inline bool isRetryKill(u32 type) {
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

#define RACE_JUDGE_LENGTH 10000.0f  // the judge's own limit for a step along the rail (PlayerRacer::updateRacer)

// How far along the rail a player has come: the place on the rail nearest
// them, taken only if it is within the judge's step of where they were (as
// the judge does). The penguins' course is a ring: a player waiting at its
// start line is also at the rail's end, and read as "further along" there
// they held the judge, so the other player's finish never counted.
// (The feet, not the judge's body centre (MR::getPlayerCenterPos): with the
// centre the scripted finish of p-race1 never counted, the place stuck about
// 1000 short. The script jumps to 5 before the rail's end, then across it;
// a centre even 10 past the end is nearest the rail's start (the ring's ends
// meet), a step the limit refuses, and crossing the goal's plane counts only
// within 100 of the end. A swimmer passes the last 100 units over several
// frames and is judged there. Where the centre is refused so, the judge's
// own check below falls back to this place.)
static void followRacer(f32* coord, const LiveActor* racer, const MarioActor* player) {
    f32 now = MR::calcNearestRailCoord(racer, player->mPosition);
    f32 step = now - *coord;

    if (step < RACE_JUDGE_LENGTH && step > -RACE_JUDGE_LENGTH) {
        *coord = now;
    }
}

static bool updateRacer(LiveActor* racer, const void* manager) {
    MpState* state = mpState();
    MarioActor* player2 = mpActivePlayer2();
    PlayerRacer* judge = static_cast< PlayerRacer* >(racer);
    MpPlayerScope saved;
    bool goal;

    if (state->player1 == nullptr) {
        return updateRacerOriginal(racer, manager);  // no player 2 made this stage (MP_DIAG's start without one)
    }
    if (static_cast< const LiveActor* >(manager)->mSpine->mStep == 0) {
        // The race starts: both where the judge starts.
        state->raceCoord[0] = judge->mRailCoord;
        state->raceCoord[1] = judge->mRailCoord;
    }
    followRacer(&state->raceCoord[0], racer, state->player1);
    if (player2 == nullptr) {
        // Player 2 gone (parked, Wii Remote 2 away) while the judge followed
        // them: back to player 1's place (the judge's step limit would keep
        // player 2's). Never ahead (one player all along): the judge's own.
        if (state->raceCoord[1] > state->raceCoord[0]) {
            judge->mRailCoord = state->raceCoord[0];
        }
        state->raceCoord[1] = state->raceCoord[0];
        return updateRacerOriginal(racer, manager);
    }
    followRacer(&state->raceCoord[1], racer, player2);
    if (state->raceCoord[1] <= state->raceCoord[0]) {
        judge->mRailCoord = state->raceCoord[0];
        return updateRacerOriginal(racer, manager);
    }
    judge->mRailCoord = state->raceCoord[1];
    mpEnterPlayer2(&saved);
    goal = updateRacerOriginal(racer, manager);
    mpLeavePlayer2(&saved);
    return goal;
}

kmBranch(0x8019823C, updateRacer);  // PlayerRacer::updateRacer

/* Cosmic Mario (GhostPlayer) loses his race once "the player" plays the
 * star-get animation: his control goes from Run to his lost state then
 * (GhostPlayer::control), and his touch of the star wins only while it does
 * not (GhostPlayer::attackSensor). Both read MR::getPlayerCurrentBckName,
 * player 1's animation outside player 2's scope. When player 2 takes the
 * star, player 1 celebrates beside them in the same animation
 * (cutscenes.cpp), but not when player 1 cannot (a respawn pending, no
 * health): then only player 2 played it, and Cosmic Mario ran on through
 * the star-get. Either player's star-get animation counts. (The function's
 * only other caller, the Observatory's star return, waits for
 * "ResultWait".)
 */
#define STAR_GET_BCK "powerstarget"  // the bck of the star-get animation (MR::startBckPlayer("PowerStarGet"))

static const char* playerBckName() {
    MpState* state = mpState();
    const MarioActor* other = MR::getMarioHolder()->getMarioActor() == state->player2 ? state->player1 : state->player2;

    if (other != nullptr && strcmp(other->getMario()->getCurrentBckName(), STAR_GET_BCK) == 0) {
        return STAR_GET_BCK;
    }
    return MarioAccess::getCurrentBckName();  // the player's (MarioHolder's actor)
}

kmBranch(0x803F2318, playerBckName);  // MR::getPlayerCurrentBckName (a single branch to MarioAccess::getCurrentBckName)

// The player's safe spot is set and farther than RESPAWN_STALE from them.
static bool isSafeSpotFar(const MpState* state, s32 index, const MarioActor* actor) {
    TVec3f spot(state->safeSpot[index][0], state->safeSpot[index][1], state->safeSpot[index][2]);

    return state->safeSpotSet[index] && actor->mPosition.squared(spot) > RESPAWN_STALE * RESPAWN_STALE;
}

// Before each player's update: remember where they stand (on the ground,
// free, alive) and which way is up there.
// A player on a Star Ball that rolls on the ground "stands" where the ball
// touches it (rides.cpp: the partner's ball is put there).
void mpRememberSafeSpot(MarioActor* actor, s32 index) {
    MpState* state = mpState();
    const LiveActor* ride = mpRideOnGround(actor);

    if (ride == nullptr && (!actor->getMovementStates()._1 || actor->_934) || actor->_482 ||
        !actor->isEnableNerveChange() || state->respawnPending[index]) {
        state->standFrames[index] = 0;
        return;
    }
    // (On the ground at all, far from the last safe spot: that one is from
    // before something carried the player off, and may be gone since. Bowser
    // 3's cutscene carries both from his stairs, which fall apart, to his
    // planets; a player 2 dodging him there never stood still long enough,
    // and player 1 came back above the fallen stairs and went down again and
    // again until the lives ran out. A launch star, a pipe, a warp likewise.)
    if (state->standFrames[index] < SAFE_FRAMES && !isSafeSpotFar(state, index, actor)) {
        state->standFrames[index]++;
        return;
    }
    // (Place and "up" only now, for a spot that counts: most frames end
    // above.)
    const TVec3f& gravity = ride != nullptr ? ride->mGravity : actor->getAirGravityVec();
    TVec3f pos = actor->mPosition;

    if (ride != nullptr) {
        pos = ride->mPosition + gravity * 150.0f;  // the ball's radius below its centre
    }
    state->safeSpot[index][0] = pos.x;
    state->safeSpot[index][1] = pos.y;
    state->safeSpot[index][2] = pos.z;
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
    TVec3f up;

    if (index == 0 && state->missPending) {
        state->missPending = false;
        if (actor->isEnableNerveChange()) {
            mpLog("[mp] %s: player 2 down, the miss is player 1's too\n", mpRideMissForBoth() ? "manta ray" : "daredevil comet");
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
    // Health back first: a damage state closed at no health ends in a game
    // over (MarioParalyze::close, the electric shock: forceGameOver), which
    // was caught as a second death, a second life gone for one.
    actor->mHealth = actor->mMaxHealth;
    actor->getMario()->closeStatus(nullptr);  // out of damage/falling states
    actor->getMario()->stopJump();  // and out of the jump (a lava hop's carried the respawned player 1000 up)
    actor->mVelocity.zero();
    // What only a restarting stage undoes in the game. Squashed
    // (MarioActor::setPress: a Thwomp, Megaleg's foot), the player lay flat
    // beside the partner for 1000 frames, touched nothing, could not move,
    // and kept that one animation for good, as after freezing to death in
    // icy water (MarioFreeze::notice); the pointers of both stayed off (the
    // mode a death sets, held under the player's name).
    actor->_390 = 0;  // the squash's timer
    actor->_394 = 0;  // the wobble after it
    if (!actor->_EA4) {
        actor->_B90 = false;  // animations held (a cutscene holds them too)
        actor->_F44 = true;   // touches the world (MR::onBind each frame)
        actor->stopAnimation(nullptr);
    }
    MR::endStarPointerMode(actor);
    // Straight above where the partner last stood: beside them could be
    // over lava or a pit, and the partner may be in the air (falling into
    // the same pit). "Above" is against the gravity field there (Mario's
    // getAirGravityVec; getGravityVec follows the floor's slope).
    if (state->safeSpotSet[other]) {
        pos.set(state->safeSpot[other][0], state->safeSpot[other][1], state->safeSpot[other][2]);
        up.set(state->safeUp[other][0], state->safeUp[other][1], state->safeUp[other][2]);
    } else {
        pos = partner->mPosition;
        up = -partner->getAirGravityVec();
    }
    // (rides.cpp: in a Star Ball stage the player's ball comes along, and
    // the player lands on it.)
    if (!mpRideComesAlong(index, &pos, up)) {
        pos += up * RESPAWN_HEIGHT;
    }
    mpWarpPlayer(actor, pos);
    // In a race: as far along the rail as the partner (followRacer's step
    // limit would keep the place they went down at for ever).
    state->raceCoord[index] = state->raceCoord[other];
}

// The game holds every cutscene back while the player "confronts death"
// (MR::canStartDemo asks MR::isPlayerConfrontDeath: no health, or one and
// hurt), for the miss it expects. With respawn at partner, player 1 going
// down is no miss while player 2 is there to come back to and a life is
// left; held back for nothing, a boss's cutscene started late and broke
// the fight: player 1, burnt at one health by Fiery Dino Piranha's fire
// while player 2 sent his tail ball flying, kept his damage cutscene back
// for 180 frames; the ball came back meanwhile, and the cutscene, once it
// started, waited for ever for the ball's hit (a hang). Player 2 (the
// player inside player 2's scope) going down is never the miss (but on a
// daredevil comet).
static bool isConfrontingMiss() {
    MpState* state = mpState();
    MarioActor* player2 = mpActivePlayer2();
    bool darkComet;

    if (!MR::isPlayerConfrontDeath()) {
        return false;
    }
    darkComet = MR::isGalaxyDarkCometAppearInCurrentStage() || mpRideMissForBoth();  // (catchDeath's rule)
    if (player2 != nullptr && MR::getMarioHolder()->getMarioActor() == player2) {
        return darkComet;
    }
    if (player2 == nullptr || !state->settings.respawnAtPartner || darkComet || !player2->isEnableNerveChange()) {
        return true;
    }
    return GameDataFunction::getPlayerLeft() <= 0 && (state->player2Lives <= 0 || state->player2Out);  // (no life to spend: mpSpendLife)
}

kmCall(0x803C9F64, isConfrontingMiss);  // MR::canStartDemo's call to MR::isPlayerConfrontDeath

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
