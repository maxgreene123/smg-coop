/* Player 2's own lives, a lives counter for them in the HUD, shared
 * refills (coins heal, air bubbles refill both players) and power-ups for
 * whoever touches the item.
 *
 * Player 1's lives are the game's (the save file's). Player 2 keeps a count
 * of their own: it starts at player 1's when player 2 first plays, every
 * 1-up the players earn adds to both, and with "Respawn: At partner" a death
 * costs the dying player one (respawn.cpp). Player 2 with no lives left sits
 * out the rest of the stage and comes back with PLAYER2_LIVES_BACK.
 *
 * The HUD gets a second PlayerLeft counter (the "Mario x 4" counter, with
 * the icon of the character player 2 plays), created with the game's. It
 * runs the game's own counter logic, reading player 2's count instead: MR::getPlayerLeft
 * answers player 2's lives while that counter updates. It shows and hides
 * with player 1's, in player 2's half with split screen, above player 1's
 * without.
 */
#include "kamek.h"
#include "mp.hpp"
#include "Game/Player/MarioAccess.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Player/MarioHolder.hpp"
#include "Game/Screen/PlayerLeft.hpp"
#include "Game/System/GameDataFunction.hpp"
#include "Game/Util/EventUtil.hpp"
#include "Game/Util/LayoutUtil.hpp"
#include "Game/Util/LiveActorUtil.hpp"
#include <nw4r/lyt/pane.h>

#define PLAYER2_LIVES_BACK 3     // after sitting out a stage
#define LIVES_MAX 99
#define COUNTER2_ABOVE 46.0f      // player 2's counter above player 1's (no split screen)

// Replaces MR::getPlayerLeft (one instruction: GameDataFunction's).
static s32 getPlayerLeft() {
    MpState* state = mpState();
    return state->livesOverride ? state->player2Lives : GameDataFunction::getPlayerLeft();
}

kmBranch(0x803CC3CC, getPlayerLeft);

// When a stage creates player 2 (player2.cpp).
void mpLivesStageStart() {
    MpState* state = mpState();

    if (!state->player2LivesSet) {
        state->player2Lives = GameDataFunction::getPlayerLeft();
        state->player2LivesSet = true;
    } else if (state->player2Lives <= 0) {
        state->player2Lives = PLAYER2_LIVES_BACK;
    }
    state->player2Out = false;
    state->lastGameLives = GameDataFunction::getPlayerLeft();
}

#define PLAYERLEFT_SHOWN 0x20  // PlayerLeft's (private) count on screen

// Show a lost life right away: the counter only counts up by itself (the
// game shows losses on its miss screen, which a respawn skips).
static void showLives(PlayerLeft* counter, s32 lives) {
    if (counter != nullptr) {
        *reinterpret_cast< s32* >(reinterpret_cast< char* >(counter) + PLAYERLEFT_SHOWN) = lives;
        MR::setTextBoxNumberRecursive(counter, "Counter", lives);  // PlayerLeft::updateCounter
    }
}

// A player is down and will respawn at the partner: one life. False if
// they had none left (player 1: the game's miss; player 2: sits out).
bool mpSpendLife(s32 index) {
    MpState* state = mpState();

    if (index == 0) {
        if (GameDataFunction::getPlayerLeft() <= 0) {
            // Player 1 has none left: one of player 2's, if there is one
            // (a game over while the partner still has lives would end the
            // session for both).
            if (state->player2Lives <= 0 || state->player2Out) {
                return false;
            }
            state->player2Lives--;
            showLives(state->hud.lives2, state->player2Lives);
            return true;
        }
        GameDataFunction::addPlayerLeft(-1);
        state->lastGameLives = GameDataFunction::getPlayerLeft();
        showLives(state->hud.lives1, state->lastGameLives);
        return true;
    }
    if (state->player2Lives <= 0) {
        state->player2Out = true;
        return false;
    }
    state->player2Lives--;
    showLives(state->hud.lives2, state->player2Lives);
    return true;
}

// Coins and air bubbles (MR::incPlayerLife / MR::incPlayerOxygen, one
// instruction each: MarioAccess's) refill both players. MarioAccess acts on
// MarioHolder's player, so player 2 gets the same code by being it briefly.
static inline void forPlayer2(void (*refill)(u32), u32 amount) {
    if (mpActivePlayer2() != nullptr) {
        mpActAsPlayer2(reinterpret_cast< void (*)(s32) >(refill), amount);
    }
}

static void incPlayerLife(u32 amount) {
    MarioAccess::incLife(amount);
    forPlayer2(MarioAccess::incLife, amount);
}

static void incPlayerOxygen(u32 amount) {
    MarioAccess::incOxygen(amount);
    forPlayer2(MarioAccess::incOxygen, amount);
}

kmBranch(0x803F2680, incPlayerLife);
kmBranch(0x803F2684, incPlayerOxygen);

// Replaces MR::changePlayerItemStatus (one instruction: MarioAccess's), how
// items give power-ups (Bee, Boo, Fire, Ice, Spring, Rainbow, Life
// Mushroom...): to the player who touched the item.
static void changePlayerItemStatus(s32 status) {
    MarioActor* player2 = mpActivePlayer2();

    if (player2 != nullptr && mpState()->touchingPlayer == player2) {
        mpActAsPlayer2(MarioAccess::changeItemStatus, status);
    } else {
        MarioAccess::changeItemStatus(status);
    }
}

kmBranch(0x803F2868, changePlayerItemStatus);

// The Rainbow Star and the Life Mushroom (BenefitItemObj) are caught on
// touch (they remember the catcher) but give their power-up a frame later,
// from their own logic, where no player touches anything: it went to
// player 1. Here it goes to the player who caught the item.
#define BENEFIT_ITEM_CATCHER 0x134  // BenefitItemObj::mHitSensorActor

static void benefitItemStatus(s32 status, const LiveActor* item) {
    MarioActor* player2 = mpActivePlayer2();

    if (player2 != nullptr &&
        *reinterpret_cast< LiveActor* const* >(reinterpret_cast< const u8* >(item) + BENEFIT_ITEM_CATCHER) == player2) {
        mpActAsPlayer2(MarioAccess::changeItemStatus, status);
    } else {
        MarioAccess::changeItemStatus(status);
    }
}

// The item is in r31 in both callers.
static asm void benefitItemStatusFromCatch(register s32) {
    nofralloc
    mr r4, r31
    b benefitItemStatus
}

kmCall(0x801B3204, benefitItemStatusFromCatch);  // BenefitItemInvincible::exeCatch's MR::changePlayerItemStatus(7)
kmCall(0x801B38CC, benefitItemStatusFromCatch);  // BenefitItemLifeUp::exeCatch's MR::changePlayerItemStatus(10)

/* --- the HUD counter ----------------------------------------------------- */

static void movePlayerLeft(PlayerLeft* counter, f32 x, f32 y) {
    nw4r::lyt::Pane* root = MR::getRootPane(counter);
    root->mTranslate.x = x;
    root->mTranslate.y = y;
}

// Replaces CounterLayoutController::init's NameObj::initWithoutIter call
// for its PlayerLeft: initialise it, then create player 2's.
static void createPlayerLefts(PlayerLeft* counter1) {
    MpState* state = mpState();
    PlayerLeft* counter2;

    counter1->initWithoutIter();
    state->hud.lives2 = nullptr;
    if (!state->player2LivesSet) {
        // First stage since the game started: player 2 starts with player
        // 1's lives (set before the counter reads them).
        state->player2Lives = GameDataFunction::getPlayerLeft();
        state->player2LivesSet = true;
    }
    // 1-ups are counted from here on (mpLivesFrame).
    state->lastGameLives = GameDataFunction::getPlayerLeft();
#ifdef MP_DEBUG_MEMORY
    u32 mark[2];
    mpDebugMemoryMark(mark);
#endif
    counter2 = new PlayerLeft("MultiplayerPlayer2Left");
    state->livesOverride = true;  // its count starts at player 2's
    counter2->initWithoutIter();  // (its icon: playerLeftIsLuigi below)
    state->livesOverride = false;
    counter2->kill();
#ifdef MP_DEBUG_MEMORY
    mpDebugMemoryCost("player 2's lives counter", mark);
#endif
    state->hud.lives1 = counter1;
    state->hud.lives2 = counter2;
}

kmCall(0x8034F530, createPlayerLefts);

// Replaces PlayerLeft::init's MR::isPlayerLuigi (the counter's icon: the
// game's Luigi animation in a Luigi save): player 2's counter (created while
// livesOverride is set) shows the other character.
static bool playerLeftIsLuigi() {
    return MR::isPlayerLuigi() != mpState()->livesOverride;
}

kmCall(0x80378770, playerLeftIsLuigi);

// PlayerLeft's vtable entry for movement: player 2's counter counts player
// 2's lives.
static void movePlayerLeftActor(PlayerLeft* counter) {
    MpState* state = mpState();

    if (counter != state->hud.lives2) {
        counter->LayoutActor::movement();
        return;
    }
    state->livesOverride = true;
    counter->LayoutActor::movement();
    state->livesOverride = false;
}

kmWritePointer(0x805C3B84, movePlayerLeftActor);

// CounterLayoutController::showAllLayout / hideAllLayout / kill: player 2's
// counter does what player 1's does.
static bool isCounter2Shown() {
    return mpState()->hud.lives2 != nullptr && mpActivePlayer2() != nullptr;
}

static void forceAppearPlayerLefts(PlayerLeft* counter1) {
    counter1->forceAppear();
    if (isCounter2Shown()) {
        mpState()->hud.lives2->forceAppear();
    }
}

static void disappearPlayerLefts(PlayerLeft* counter1) {
    counter1->disappear();
    if (isCounter2Shown()) {
        mpState()->hud.lives2->disappear();
    }
}

// (CounterLayoutController::kill's LayoutActor::kill of itself: all its
// counters go.)
static void killPlayerLefts(LayoutActor* controller) {
    controller->LayoutActor::kill();
    if (mpState()->hud.lives2 != nullptr) {
        mpState()->hud.lives2->kill();
    }
}

kmCall(0x8034F794, forceAppearPlayerLefts);
kmCall(0x8034F7F8, disappearPlayerLefts);
kmCall(0x8034F5F4, killPlayerLefts);

// Every frame (hud.cpp), once the HUD belongs to the current scene.
void mpLivesFrame() {
    MpState* state = mpState();
    PlayerLeft* counter2 = state->hud.lives2;
    s32 gameLives = GameDataFunction::getPlayerLeft();

    // 1-ups (mushrooms, 50 star bits, ...) are for both players.
    if (gameLives > state->lastGameLives && state->player2LivesSet) {
        state->player2Lives += gameLives - state->lastGameLives;
        if (state->player2Lives > LIVES_MAX) {
            state->player2Lives = LIVES_MAX;
        }
        if (state->player2Out && state->player2 != nullptr) {
            state->player2->mHealth = state->player2->mMaxHealth;  // went down with none left: back with full health
        }
        state->player2Out = false;  // a player 2 who sat out with no lives plays again
    }
    state->lastGameLives = gameLives;

    if (counter2 == nullptr) {
        return;
    }
    if (!isCounter2Shown()) {
        if (!MR::isDead(counter2)) {
            counter2->kill();
        }
        return;
    }
    if (MR::isDead(counter2)) {
        state->livesOverride = true;
        counter2->appear();
        state->livesOverride = false;
    }
    if (state->split.active) {
        movePlayerLeft(counter2, LAYOUT_HALF_WIDTH, 0.0f);
    } else {
        movePlayerLeft(counter2, 0.0f, COUNTER2_ABOVE);
    }
}
