/* Power-up models for both characters; the spin, fireball rumble and
 * power-up music per player (below).
 *
 * A MarioActor makes its Bee, Boo, Spring, Ice and Rainbow models only if
 * that character's archive is loaded (MarioActor::initBeeMario & co check
 * MR::isLoadedObjectOrLayoutArchive("BeeLuigi") ...), and a stage loads only
 * the save file character's: MorphItemObjNeo::makeArchiveList asks
 * MR::isPlayerLuigi. Player 2 is the other character, so player 2 has none
 * of these models, and taking the item (lives.cpp gives power-ups to the
 * player touching them) changes player 2's form with a null model
 * (MarioActor::setPlayerMode: _9E4->appear() for the Bee, _9A4 for Boo...):
 * a DSI exception on a Wii (the game freezes; Dolphin only logs "Invalid
 * read from 0x00000000" and jumps to 0).
 *
 * Every power-up item in a stage asks for both characters' archive. They
 * load like the item's own (into the file cache heap, MEM2): at most about
 * 210 KB per kind of power-up in the stage.
 */
#include "kamek.h"
#include "mp.hpp"
#include "Game/NameObj/NameObjArchiveListCollector.hpp"
#include "Game/Player/MarioAccess.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Player/MarioHolder.hpp"
#include "Game/System/WPad.hpp"
#include "Game/System/WPadHolder.hpp"
#include "Game/Util/ObjUtil.hpp"
#include "Game/Util/PlayerUtil.hpp"
#include "Game/Util/SoundUtil.hpp"
#include <revolution/os.h>
#include <cstring>

#define NAME_MAX 32

// The other character's archive name: "...Mario" <-> "...Luigi". False
// for any other name.
static bool otherCharacter(char* out, const char* name) {
    u32 length = strlen(name);
    const char* replacement;

    if (length < 5 || length >= NAME_MAX) {
        return false;
    }
    if (strcmp(name + length - 5, "Mario") == 0) {
        replacement = "Luigi";
    } else if (strcmp(name + length - 5, "Luigi") == 0) {
        replacement = "Mario";
    } else {
        return false;
    }
    strcpy(out, name);
    strcpy(out + length - 5, replacement);
    return true;
}

// Replaces MorphItemObjNeo::makeArchiveList's calls of
// NameObjArchiveListCollector::addArchive for the player's own archives.
static void addBothCharacters(NameObjArchiveListCollector* collector, const char* name) {
    char other[NAME_MAX];

    collector->addArchive(name);
#ifdef MP_DEBUG_NO_PLAYER2
    return;  // debug (memory comparisons): the game's own archives only
#endif
    if (otherCharacter(other, name)) {
        collector->addArchive(other);  // copied (NameObjArchiveListCollector::addArchive)
    }
}

kmCall(0x802009AC, addBothCharacters);  // HopperLuigi
kmCall(0x802009BC, addBothCharacters);  // HopperMario
kmCall(0x802009F4, addBothCharacters);  // BeeLuigi
kmCall(0x80200A04, addBothCharacters);  // BeeMario
kmCall(0x80200A30, addBothCharacters);  // TeresaLuigi
kmCall(0x80200A40, addBothCharacters);  // TeresaMario
kmCall(0x80200A84, addBothCharacters);  // IceLuigi
kmCall(0x80200A94, addBothCharacters);  // IceMario
kmCall(0x80200AD8, addBothCharacters);  // InvincibleLuigi
kmCall(0x80200AE8, addBothCharacters);  // InvincibleMario

/* The Boo form's skin (MarioActor::_9A4, "TeresaMario" or "TeresaLuigi")
 * draws in its own draw buffer group (DrawBufferType 0x17), which the
 * scene makes with room for one model (SceneNameObjListExecutor's
 * cDrawBufferListInitTable). With both characters' Boo models in a stage the
 * second model's executer was written past the group's one-entry array
 * (DrawBufferGroup::registerDrawBuffer, at the stage's start, unchecked),
 * and with both players Boos at once its list of active executers too: the
 * draw then read a pointer of rubbish (Boo's Boneyard with two Boos:
 * thousands of invalid reads and writes in DrawBuffer). Room for two.
 */
kmWrite32(0x80538ADC, 2);  // cDrawBufferListInitTable's capacity for DrawBufferType 0x17 (was 1)

/* The spin is story-locked: MR::setPlayerSwingPermission (the scene's
 * start: off before the save's spin event; that event: on) sets
 * MarioActor::_EEB on MarioHolder's actor only, and a MarioActor is made
 * with it on: player 2 could spin in the prologue. Player 2's follows.
 */
static void setPlayerSwingPermission(bool permission) {
    MpState* state = mpState();

#ifdef MP_DEBUG
    OSReport("[mp] spin permission %d (t=%u)\n", permission, state->debug.stageFrames);
#endif
    MarioAccess::getPlayerActor()->_EEB = permission;
    if (state->player1 != nullptr) {
        state->player1->_EEB = permission;
    }
    if (state->player2 != nullptr) {
        state->player2->_EEB = permission;
    }
}

kmBranch(0x803F223C, setPlayerSwingPermission);

/* Player 2's fireballs: a fireball's hit rumbles Wii Remote 1
 * (FireMarioBall::attackFire: MR::tryRumblePadMiddle(this, 0), from the
 * collision, outside player 2's scope; the throw itself runs in player 2's
 * update and already rumbles Wii Remote 2). Each MarioActor has its own
 * three (MarioActor::_B54).
 */
static bool isPlayer2Ball(const void* ball) {
    const MarioActor* player2 = mpState()->player2;

    return player2 != nullptr && (ball == (const void*)player2->_B54[0] || ball == (const void*)player2->_B54[1] ||
                                  ball == (const void*)player2->_B54[2]);
}

static bool rumbleFireBallHit(const void* ball, s32) {
    MpState* state = mpState();
    s32 channel = isPlayer2Ball(ball) != state->p2Context;

#ifdef MP_DEBUG
    // (MR::getWPad swaps the remotes inside player 2's scope.)
    OSReport("[mp] fireball hit: player %d's ball rumbles Wii Remote %d\n", isPlayer2Ball(ball) ? 2 : 1,
             MR::getWPad(channel)->mChannel + 1);
#endif
    return MR::tryRumblePadMiddle(ball, channel);
}

kmCall(0x802A3B08, rumbleFireBallHit);

// (A fireball's own logic needs no player 2 scope: it asks whether "the
// player" is near, and that question already takes the nearer player,
// targeting.cpp. Checked: Fire Luigi lit a torch with Mario 102,000 units
// away without one.)

/* Power-up music is one track for both players: the Rainbow, Fire and Ice
 * forms play theirs as the sub BGM, the Red Star's flight as the stage BGM,
 * and MarioActor::setPlayerMode stops it (MR::stopSubBGM, or
 * MR::startCurrentStageBGM for the flight) when a player leaves the form.
 * It keeps playing while the other player is still in such a form. (When
 * these are called, the player leaving the form still has it: two players
 * in such forms means the other one keeps it.)
 */
#define MODE_INVINCIBLE 1
#define MODE_FIRE 2
#define MODE_ICE 3
#define MODE_FLYING 7

static bool hasSubMusic(const MarioActor* player) {
    return player != nullptr && (player->mPlayerMode == MODE_INVINCIBLE || player->mPlayerMode == MODE_FIRE ||
                                 player->mPlayerMode == MODE_ICE);
}

static inline bool hasFlightMusic(const MarioActor* player) {
    return player != nullptr && player->mPlayerMode == MODE_FLYING;
}

static void stopPowerUpMusic(u32 frames) {
    MpState* state = mpState();

    bool stop = !hasSubMusic(state->player1) || !hasSubMusic(mpActivePlayer2());

#ifdef MP_DEBUG
    OSReport("[mp] power-up music: %s (p1 mode %d, p2 mode %d)\n", stop ? "stops" : "kept",
             state->player1 != nullptr ? state->player1->mPlayerMode : -1,
             state->player2 != nullptr ? state->player2->mPlayerMode : -1);
#endif
    if (stop) {
        MR::stopSubBGM(frames);
    }
}

static void endFlightMusic() {
    MpState* state = mpState();

    if (!hasFlightMusic(state->player1) || !hasFlightMusic(mpActivePlayer2())) {
        MR::startCurrentStageBGM();
    }
}

kmCall(0x802C44A4, stopPowerUpMusic);  // setPlayerMode: leaving Fire
kmCall(0x802C4534, stopPowerUpMusic);  // ... Ice
kmCall(0x802C4550, stopPowerUpMusic);  // ... Rainbow
kmCall(0x802C4560, endFlightMusic);    // ... the Red Star's flight

/* Objects whose own logic asks whether the player standing on them is in a
 * form (their nerve: no player touches anything then, so the game's answer
 * is player 1's form, MR::isPlayerElementMode*):
 *   - a Bee flower (BeeFlowerHover::exeSoftTouchWait) gives way under a
 *     player who is not a Bee: it gave way under Bee Luigi while Mario was
 *     no Bee;
 *   - the ice a leaking pipe's water turns to (WaterLeakPipe::exeFreeze)
 *     stays while an Ice player stands on it.
 * Here the answer is for the players standing on them.
 */
#define MODE_BEE 4

// The player stands on the actor (MarioAccess::isOnActor, which reads
// MarioHolder's player).
static bool standsOn(MarioActor* player, const LiveActor* actor) {
    MarioHolder* holder = MR::getMarioHolder();
    MarioActor* saved = holder->mActor;
    bool on;

    if (player == nullptr) {
        return false;
    }
    holder->mActor = player;
    on = MarioAccess::isOnActor(actor);
    holder->mActor = saved;
    return on;
}

// Player 1, also in a stage the mod adds no player 2 to (MpState::player1
// is null there: the domes, the Library, a test build's "no player 2"
// start; a read through it would be an exception on a Wii).
static MarioActor* stagePlayer1() {
    MarioActor* player1 = mpState()->player1;

    return player1 != nullptr ? player1 : MR::getMarioHolder()->getMarioActor();
}

// BeeFlowerHover::exeSoftTouchWait: the flower holds while everyone on it
// is a Bee (nobody on it: a Bee just left).
static bool flowerHolds(const LiveActor* flower) {
    MarioActor* player1 = stagePlayer1();
    MarioActor* player2 = mpActivePlayer2();
    bool on1 = standsOn(player1, flower);
    bool on2 = standsOn(player2, flower);
    bool bee1 = player1->mPlayerMode == MODE_BEE;
    bool bee2 = player2 != nullptr && player2->mPlayerMode == MODE_BEE;

    if (on1 && !bee1 || on2 && !bee2) {
        return false;
    }
    return on1 || on2 || bee1 || bee2;
}

// WaterLeakPipe::exeFreeze: an Ice player stands on the ice.
static bool iceHolds(const LiveActor* ice) {
    MarioActor* player1 = stagePlayer1();
    MarioActor* player2 = mpActivePlayer2();

    return player1->mPlayerMode == MODE_ICE && standsOn(player1, ice) ||
           player2 != nullptr && player2->mPlayerMode == MODE_ICE && standsOn(player2, ice);
}

// The flower is in r31; the pipe in r30, its ice (WaterLeakPipe::mIceStep) at 0x8C.
static asm void flowerHoldsFromWait() {
    nofralloc
    mr r3, r31
    b flowerHolds
}

static asm void iceHoldsFromFreeze() {
    nofralloc
    lwz r3, 0x8C(r30)
    b iceHolds
}

kmCall(0x801B2B7C, flowerHoldsFromWait);  // BeeFlowerHover::exeSoftTouchWait: MR::isPlayerElementModeBee
kmCall(0x80252DF4, iceHoldsFromFreeze);   // WaterLeakPipe::exeFreeze: MR::isPlayerElementModeIce
