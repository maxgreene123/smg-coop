/* Areas and stood-on objects that only looked at player 1 (hazards.cpp
 * has the hazards).
 *
 * Mario's own update reads most areas at its own position (water, gravity,
 * 2D sections, lava and other floors, quicksand, checkpoints), so those
 * already work for player 2. What is fixed here asks "the player"
 * (MarioHolder's actor: player 1) from the object's side:
 *   - switch areas (hidden coins, cannons, gravity zones, stairs...);
 *   - stood-on objects (collapsing tiles, waiting platforms, flip panels);
 *   - invisible walls (CollisionArea), which only pushed player 1 out;
 *   - "Death" floors, which killed player 1 whoever touched them;
 *   - the player light (dark rooms, caves), shared by both players.
 * Player 2's answers come from the game's own code, run with player 2 as
 * "the player" (interaction.cpp's scope).
 */
#include "kamek.h"
#include "mp.hpp"
#include "Game/AreaObj/CollisionArea.hpp"
#include "Game/AreaObj/SwitchArea.hpp"
#include "Game/LiveActor/ActorLightCtrl.hpp"
#include "Game/LiveActor/HitSensor.hpp"
#include "Game/LiveActor/LiveActor.hpp"
#include "Game/Map/HitInfo.hpp"
#include "Game/MapObj/ClipAreaHolder.hpp"
#include "Game/Player/MarioAccess.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Player/MarioHolder.hpp"
#include "Game/Util/ActorSensorUtil.hpp"
#include "Game/Util/ActorSwitchUtil.hpp"
#include "Game/Util/PlayerUtil.hpp"

/* --- switch areas --------------------------------------------------------- */

/* A switch area (SwitchCube, SwitchSphere, SwitchCylinder: 522 in the
 * game's stages) turns its switch A on (or off) while "the player" is
 * inside; SwitchArea::movement only looks at player 1, so player 2 going
 * ahead found coins missing, enemies asleep and the old gravity. Each
 * player now has a say: the area triggers if either player is inside (on
 * the ground, for the areas that ask for it); a "while inside" area
 * (Obj_arg0 set) switches back off only once neither is; a player in the
 * air over an "on the ground only" area changes nothing, as before.
 * Player 2 arriving first also starts the cutscenes and Cosmic Mario races
 * some areas start (with player 1 wherever player 1 is).
 */
#define VOTE_NONE 0     // in the air over an "on the ground only" area: no change
#define VOTE_TRIGGER 1  // inside: switch A on (off for the "reverse" kind)
#define VOTE_LEAVE 2    // outside: a "while inside" area switches off

// "The player"'s vote, as SwitchArea::isUpdate's ground rule and
// SwitchArea::movement's volume check decide it.
static s32 playerVote(SwitchArea* area, bool switchBOn) {
    if (area->mObjArg2 != -1 && !MR::isOnGroundPlayer()) {
        return VOTE_NONE;
    }
    if (switchBOn && area->isInVolume(*MR::getPlayerPos())) {
        return VOTE_TRIGGER;
    }
    return VOTE_LEAVE;
}

// SwitchArea's vtable entry for movement.
static void moveSwitchArea(SwitchArea* area) {
    MpPlayerScope saved;
    bool switchBOn;
    s32 vote1;
    s32 vote2;

    if (mpActivePlayer2() == nullptr) {
        area->SwitchArea::movement();
        return;
    }
    // SwitchArea::isUpdate without its ground rule (asked per player
    // below): a one-shot area is done once its switch is set.
    if (area->mObjArg0 == -1) {
        if (area->mObjArg1 == -1 ? area->isOnSwitchA() : !area->isOnSwitchA()) {
            return;
        }
    }
    switchBOn = !area->isValidSwitchB() || area->isOnSwitchB();
    vote1 = playerVote(area, switchBOn);
    mpEnterPlayer2(&saved);
    vote2 = playerVote(area, switchBOn);
    mpLeavePlayer2(&saved);

    if (vote1 == VOTE_TRIGGER || vote2 == VOTE_TRIGGER) {
        if (area->mObjArg1 == -1) {
            area->onSwitchA();
        } else {
            area->offSwitchA();
        }
    } else if (vote1 == VOTE_LEAVE && vote2 == VOTE_LEAVE && area->mObjArg0 != -1) {
        area->offSwitchA();
    }
}

kmWritePointer(0x80551560, moveSwitchArea);

/* --- stood-on objects ----------------------------------------------------- */

/* About 80 places ask MR::isOnPlayer / MR::isActorOnPlayer whether the
 * player stands on an object (collapsing tiles, platforms and UFOs that
 * wait for the player, rail movers, lotus leaves, floaters, flip panels).
 * Both read player 1, so tiles stayed put under player 2. Both now answer
 * for either player; inside player 2's scope (an interaction with player
 * 2) they answer for player 2 only, as before. What stands on more than
 * that (seesaws, palm leaves): mapobjects.cpp. Left as they are: a few
 * objects that then act on player 1 (WaterBazooka's throw,
 * StinkBugParent's shake).
 */

// Player 2 when in play and not already "the player".
static MarioActor* otherPlayer2() {
    MarioActor* player2 = mpActivePlayer2();

    if (player2 != nullptr && MR::getMarioHolder()->mActor == player2) {
        player2 = nullptr;
    }
    return player2;
}

// "The player" stands on the collision of this sensor (MR::isOnPlayer's body).
static inline bool isGroundedOn(const HitSensor* sensor) {
    Triangle* polygon = MarioAccess::getGroundingPolygon(0);
    return polygon != nullptr && polygon->mSensor == sensor;
}

// Replaces MR::isOnPlayer(const HitSensor*).
static bool isOnPlayer(const HitSensor* sensor) {
    MpPlayerScope saved;
    bool on;

    if (isGroundedOn(sensor)) {
        return true;
    }
    if (otherPlayer2() == nullptr) {
        return false;
    }
    mpEnterPlayer2(&saved);
    on = isGroundedOn(sensor);
    mpLeavePlayer2(&saved);
    return on;
}

kmBranch(0x803F2424, isOnPlayer);

// Player 2 stands on the actor (MarioAccess::isOnActor as player 2).
static inline bool isPlayer2OnActor(const LiveActor* actor) {
    MpPlayerScope saved;
    bool on;

    mpEnterPlayer2(&saved);
    on = MarioAccess::isOnActor(actor);
    mpLeavePlayer2(&saved);
    return on;
}

// Replaces MR::isActorOnPlayer (one instruction: MarioAccess::isOnActor);
// MR::isOnPlayer(const LiveActor*) branches here too.
static bool isActorOnPlayer(const LiveActor* actor) {
    if (MarioAccess::isOnActor(actor)) {
        return true;
    }
    return otherPlayer2() != nullptr && isPlayer2OnActor(actor);
}

kmBranch(0x803F2474, isActorOnPlayer);

// FlipPanel's vtable entry for movement (LiveActor::movement): a panel only
// player 2 stands on sees player 2 as "the player" (its landing check
// compares the panel with the player's ground; its rumble goes to the
// player's Wii Remote).
static void moveFlipPanel(LiveActor* panel) {
    MpPlayerScope saved;

    if (otherPlayer2() == nullptr || MarioAccess::isOnActor(panel) || !isPlayer2OnActor(panel)) {
        panel->LiveActor::movement();
        return;
    }
    mpEnterPlayer2(&saved);
    panel->LiveActor::movement();
    mpLeavePlayer2(&saved);
}

kmWritePointer(0x805803FC, moveFlipPanel);

/* --- invisible walls ------------------------------------------------------ */

/* A CollisionArea is a box the player may not enter (163 in the game's
 * stages). CollisionArea::movement finds the face nearest player 1, pushes
 * player 1 out and moves the box's one collision polygon onto that face, so
 * player 2 walked through. Player 2 now gets the same push, worked out the
 * same way as "the player"; the polygon stays where player 1 put it (moving
 * it for both every frame would leave neither a solid wall), so for player
 * 2 a box works as the game's polygon-less ones do, by pushing alone.
 */

// CollisionArea::movement's push, for "the player" (player 2 in its scope).
static void pushFromArea(CollisionArea* area) {
    TVec3f center = *MR::getPlayerCenterPos();
    f32 radius = area->_5C != 0 ? static_cast< f32 >(area->_5C) : MR::getPlayerHitRadius();
    AreaPolygon* polygon = area->mPolygon;
    TVec3f hitPos;
    TVec3f hitNormal;
    TVec3f push;
    bool hit;

    // hitCheck also moves the polygon onto the face it finds: not for
    // player 2.
    area->mPolygon = nullptr;
    hit = area->hitCheck(center, radius, &hitPos, &hitNormal);
    area->mPolygon = polygon;
    if (!hit) {
        return;
    }
    if (area->_3C == 0) {
        push = hitNormal;
        push.setLength(radius + area->_40);
    } else {
        push = center - hitPos;
        push.setLength(radius);
        push = hitPos + push - center;
    }
    if (push.dot(hitNormal) > 0.0f) {
        MR::pushPlayerFromArea(push);
    }
}

// CollisionArea's vtable entry for movement. Obj_arg0 (_50) set: the area
// never pushes; Obj_arg1 (_54) -1: a vanished Boo passes through.
static void moveCollisionArea(CollisionArea* area) {
    MpPlayerScope saved;

    area->CollisionArea::movement();
    if (mpActivePlayer2() == nullptr || !area->isValid() || area->_50 != -1) {
        return;
    }
    mpEnterPlayer2(&saved);
    if (area->_54 != -1 || !MR::isPlayerTeresaDisappear()) {
        pushFromArea(area);
    }
    mpLeavePlayer2(&saved);
}

kmWritePointer(0x80550E38, moveCollisionArea);

/* --- death floors --------------------------------------------------------- */

/* A floor or wall polygon with the "Death" floor code (the inside of
 * Ghostly Galaxy's mansion) is handled in Mario::damageFloorCheck and
 * Mario::damagePolygonCheck by MarioAccess::forceKill, which kills player
 * 1: player 2 touching one killed player 1, every frame. Both sites now
 * load the checking Mario's own actor (Mario::mActor, at +4) and kill it,
 * with the same death type, through MarioActor::forceKill (which
 * respawn.cpp watches), as Mario::damageWallCheck already does.
 */
#define DEATH_FLOOR_KILL 3  // the death type both sites passed to MarioAccess::forceKill

static void killTouchingPlayer(MarioActor* actor, u32 type) {
    actor->forceKill(type);
}

// Mario::damageFloorCheck (Mario in r31): "li r3,3; li r4,0; bl MarioAccess::forceKill".
kmWrite32(0x802D548C, 0x807F0004);  // lwz r3,4(r31): this->mActor
kmWrite32(0x802D5490, 0x38800000 | DEATH_FLOOR_KILL);  // li r4,3
kmCall(0x802D5494, killTouchingPlayer);

// Mario::damagePolygonCheck (Mario in r30): the same three instructions.
kmWrite32(0x802D57B4, 0x807E0004);  // lwz r3,4(r30): this->mActor
kmWrite32(0x802D57B8, 0x38800000 | DEATH_FLOOR_KILL);  // li r4,3
kmCall(0x802D57BC, killTouchingPlayer);

/* --- the player light ----------------------------------------------------- */

/* The players are drawn with "the player light" (LightDirector keeps one
 * player ActorLightCtrl, registered by MarioActor::init2): player 2's
 * replaced player 1's, so both players were lit by the light area player 2
 * stood in. It is now chosen when loaded for drawing: player 2's while
 * player 2's half is drawn, player 1's otherwise. Replaces
 * LightDirector::loadLightPlayer's call of ActorLightCtrl::loadLight.
 */
static void loadPlayerLight(const ActorLightCtrl* registered) {
    MpState* state = mpState();
    const ActorLightCtrl* light = registered;

    if (state->player2 != nullptr) {
        if (state->split.drawHalf == 1 && !state->player2Parked) {
            light = state->player2->mActorLightCtrl;
        } else {
            light = MR::getMarioHolder()->getMarioActor()->mActorLightCtrl;
        }
    }
    light->loadLight();
}

kmCall(0x80187DA0, loadPlayerLight);

/* --- the clip field switch ------------------------------------------------ */

/* Matter Splatter's hidden platforms hold a player only while "the player
 * is inside a clip area": the stage's ClipFieldSwitch turns its switch by
 * that, and the platforms (ClipFieldMapParts, SimpleClipPartsObj) turn
 * their collision on and off by the switch. It asked about player 1 only:
 * with player 1 outside every clip area, player 2 inside one had no floor.
 * The collision is the platform's, not a player's, so with either player
 * inside it holds both (a player outside the areas can then stand where
 * the game alone would let them fall: the lesser fault).
 */
// ClipFieldSwitch's vtable entry for control: either player.
static void controlClipFieldSwitch(LiveActor* field) {
    const MarioActor* player2 = mpActivePlayer2();
    const TVec3f* playerPos = MR::getPlayerPos();
    bool inside = MR::isInClipArea(*playerPos, 5.0f);

    field->mPosition = *playerPos;
    if (!inside && player2 != nullptr && MR::isInClipArea(player2->mPosition, 5.0f)) {
        inside = true;
        field->mPosition = player2->mPosition;
    }
    if (MR::isValidSwitchA(field)) {
        if (inside) {
            MR::onSwitchA(field);
        } else {
            MR::offSwitchA(field);
        }
    }
    if (MR::isValidSwitchB(field)) {
        if (inside) {
            MR::offSwitchB(field);
        } else {
            MR::onSwitchB(field);
        }
    }
}

kmWritePointer(0x8057D3B8, controlClipFieldSwitch);
