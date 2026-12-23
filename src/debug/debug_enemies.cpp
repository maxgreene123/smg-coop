/* MP_DEBUG_ENEMIES=VTABLE (debug builds): a player plays with an enemy while
 * the other stays where they are (far away). t = frames since player 2
 * appeared.
 *   MP_DEBUG_ENEMIES_ACTS=digits: the acts, one per 400-frame window from
 *     t=1200 (the first digit's from t=1200, the next from t=1600...); each
 *     act takes the live enemy with that vtable nearest the spot
 *     (MP_DEBUG_ENEMIES_X/_Y/_Z, else player 1 where he stands at t=1199),
 *     or keeps the last one (MP_DEBUG_ENEMIES_KEEP):
 *       1 stomp: the player is put 250 above it (its "up") and falls on it
 *       2 ground pound: 450 above it (and MP_DEBUG_ENEMIES_POUND_AHEAD in
 *         front of it: a ground pound beside it), Nunchuk Z 10 frames later
 *       3 spin and kick: 130 in front of it, a shake at +10 (stunned), then
 *         the stick into it from +40 to +200 (the kick)
 *       4 touch: 250 in front of it, the stick into it from +10 to +70
 *       5 star bit: 700 in front of it (with 50 star bits), the player's
 *         pointer on it in their half, B at +30, +90, +150
 *       6 grabbed: 150 in front of it, nothing pressed (it comes to them),
 *         shakes from +200 to +260 (Karikari let go of a spinning player)
 *       7 the player is killed at +10 (respawns at the other player)
 *       8 watch: 400 in front of it, nothing pressed
 *       9 walk in: as 4, then A (a jump) at +80
 *   MP_DEBUG_ENEMIES_WHO=1: player 1 is the one who plays (player 2 stays).
 *   MP_DEBUG_ENEMIES_AT=VTABLE: "in front of it" is the side away from the
 *     live actor with that vtable nearest the target (a coconut spun or
 *     kicked flies at it); "victim" lines log that actor.
 *   MP_DEBUG_ENEMIES_BRING=d (with _AT): that actor is held d behind the
 *     target, as seen from the player, and half as high up (a spun coconut
 *     rises so), until the target moves off its place.
 * Logs ("[mp] enemy ..."): every 5 frames to +150, then every 30 to +390:
 * the enemy's nerve, whether dead, place; the player's height above it
 * (along its up), distance, life, what they hold or are bound to; the
 * other player's distance and life; coins, star bits, Karikari clinging;
 * whether player 1's (cam) and player 2's camera (cam2) runs an event camera.
 * Over after the last act's window: "test done: enemies".
 */
#include "kamek.h"
#include "mp.hpp"

#ifdef MP_DEBUG
void mpDebugEnemiesFrame(MpState* state);  // called by debug.cpp's mpDebugFrame
void mpDebugEnemiesInput();                // ... and its debugInput

#ifndef MP_DEBUG_ENEMIES
void mpDebugEnemiesFrame(MpState* state) {
}

void mpDebugEnemiesInput() {
}
#else
#include "Game/Camera/CameraDirector.hpp"
#include "Game/Enemy/KarikariDirector.hpp"
#include "Game/LiveActor/AllLiveActorGroup.hpp"
#include "Game/Scene/SceneObjHolder.hpp"
#include "Game/LiveActor/HitSensor.hpp"
#include "Game/LiveActor/LiveActor.hpp"
#include "Game/LiveActor/Spine.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Screen/StarPointerController.hpp"
#include "Game/Screen/StarPointerDirector.hpp"
#include "Game/System/WPad.hpp"
#include "Game/System/WPadHolder.hpp"
#include "Game/System/WPadHVSwing.hpp"
#include "Game/System/WPadStick.hpp"
#include "Game/Util/ActorMovementUtil.hpp"
#include "Game/Util/CameraUtil.hpp"
#include "Game/Util/EventUtil.hpp"
#include "Game/Util/LiveActorUtil.hpp"
#include "Game/Util/MathUtil.hpp"
#include "Game/Util/ObjUtil.hpp"
#include "Game/Util/ScreenUtil.hpp"
#include "Game/Util/SceneUtil.hpp"
#include "Game/Util/StarPointerUtil.hpp"
#include <revolution/os.h>

#ifndef MP_DEBUG_ENEMIES_ACTS
#define MP_DEBUG_ENEMIES_ACTS 1
#endif
#ifndef MP_DEBUG_ENEMIES_WHO
#define MP_DEBUG_ENEMIES_WHO 2
#endif
#ifndef MP_DEBUG_ENEMIES_POUND_AHEAD
#define MP_DEBUG_ENEMIES_POUND_AHEAD 0.0f
#endif
#define ENEMIES_START 1200
#define ENEMIES_WINDOW 400
#define KPAD_B 0x0400
#define KPAD_Z 0x2000  // Nunchuk

// Karikari clinging to a player (the director's own count; interaction.cpp
// answers MR::getKarikariClingNum per player).
static s32 clingCount() {
    if (!MR::isExistSceneObj(SceneObj_KarikariDirector)) {
        return 0;
    }
    return MR::getSceneObj< KarikariDirector >(SceneObj_KarikariDirector)->mClingNum;
}

// The act of window `index` (0 = first digit), or 0 past the last.
static s32 actAt(s32 index) {
    u32 acts = MP_DEBUG_ENEMIES_ACTS;
    s32 count = 0;

    for (u32 rest = acts; rest != 0; rest /= 10) {
        count++;
    }
    if (index < 0 || index >= count) {
        return 0;
    }
    for (s32 i = count - 1; i > index; i--) {
        acts /= 10;
    }
    return acts % 10;
}

// The live actor with the test's vtable nearest a spot.
static LiveActor* findActor(u32 vtable, const TVec3f& spot) {
    AllLiveActorGroup* group = MR::getAllLiveActorGroup();
    LiveActor* best = nullptr;
    f32 bestDistance = 0.0f;

    for (s32 i = 0; i < group->getObjNum(); i++) {
        LiveActor* actor = group->getActor(i);
        f32 distance = actor->mPosition.squared(spot);
        if (*reinterpret_cast< u32* >(actor) == vtable && !MR::isDead(actor) &&
            (best == nullptr || distance < bestDistance)) {
            best = actor;
            bestDistance = distance;
        }
    }
    return best;
}

static LiveActor* findEnemy(const TVec3f& spot) {
    return findActor(MP_DEBUG_ENEMIES, spot);
}

static TVec3f enemyUp(const LiveActor* enemy) {
    TVec3f up(-enemy->mGravity.x, -enemy->mGravity.y, -enemy->mGravity.z);
    if (up.squared() < 0.01f) {
        up.set(0.0f, 1.0f, 0.0f);
    }
    return up;
}

// Where the act puts the player: `ahead` in front of the enemy (across
// its up), `above` up from it.
static void putAt(MarioActor* player, const LiveActor* enemy, f32 ahead, f32 above) {
    TVec3f up = enemyUp(enemy);
    TVec3f front;
    TVec3f pos = enemy->mPosition;

    MR::calcFrontVec(&front, enemy);
#ifdef MP_DEBUG_ENEMIES_AT
    if (mpState()->debug.enemyVictim != nullptr) {
        front = enemy->mPosition - mpState()->debug.enemyVictim->mPosition;
    }
#endif
    front -= up * front.dot(up);
    if (front.squared() < 0.01f) {
        front.set(up.y, -up.x, 0.0f);
        if (front.squared() < 0.01f) {
            front.set(0.0f, up.z, -up.y);
        }
    }
    front.setLength(1.0f);
    pos += front * ahead;
    pos += up * (above > 0.0f ? above : 30.0f);
    mpWarpPlayer(player, pos);
}

static LiveActor* heldBy(const MarioActor* player) {
    return player->_424 != nullptr ? player->_424->mHost : nullptr;
}

static LiveActor* boundTo(const MarioActor* player) {
    return player->_934 && player->_924 != nullptr ? player->_924->mHost : nullptr;
}

void mpDebugEnemiesFrame(MpState* state) {
    MpDebug* debug = &state->debug;
    u32 t = debug->stageFrames;
    MarioActor* p1 = state->player1;
    MarioActor* p2 = state->player2;
    MarioActor* who = MP_DEBUG_ENEMIES_WHO == 1 ? p1 : p2;
    MarioActor* other = MP_DEBUG_ENEMIES_WHO == 1 ? p2 : p1;
    s32 index;
    s32 act;
    u32 since;
    LiveActor* enemy;

    if (p1 == nullptr || p2 == nullptr) {
        return;
    }
    if (t < ENEMIES_START) {
        debug->enemyTarget = nullptr;
        debug->enemyHeld = nullptr;
        if (t == ENEMIES_START - 1) {
            debug->enemySpot[0] = p1->mPosition.x;
            debug->enemySpot[1] = p1->mPosition.y;
            debug->enemySpot[2] = p1->mPosition.z;
        }
        return;
    }
    index = (t - ENEMIES_START) / ENEMIES_WINDOW;
    since = (t - ENEMIES_START) % ENEMIES_WINDOW;
    act = actAt(index);
    if (act == 0) {
        if (since == 0) {
            mpDebugTestDone("enemies");
        }
        return;
    }
    if (since == 0) {
#ifdef MP_DEBUG_ENEMIES_X
        TVec3f spot(MP_DEBUG_ENEMIES_X, MP_DEBUG_ENEMIES_Y, MP_DEBUG_ENEMIES_Z);
#else
        TVec3f spot(debug->enemySpot[0], debug->enemySpot[1], debug->enemySpot[2]);
#endif
#ifdef MP_DEBUG_ENEMIES_KEEP
        if (debug->enemyTarget == nullptr)
#endif
        {
            debug->enemyTarget = findEnemy(spot);
        }
        enemy = debug->enemyTarget;
#ifdef MP_DEBUG_ENEMIES_AT
        debug->enemyVictim = enemy != nullptr ? findActor(MP_DEBUG_ENEMIES_AT, enemy->mPosition) : nullptr;
#endif
        if (enemy == nullptr) {
            OSReport("[mp] enemy t=%u act %ld: no live enemy with vtable %08x\n", t, act, MP_DEBUG_ENEMIES);
            return;
        }
        switch (act) {
        case 1: putAt(who, enemy, 0.0f, 250.0f); break;
        case 2: putAt(who, enemy, MP_DEBUG_ENEMIES_POUND_AHEAD, 450.0f); break;
        case 3: putAt(who, enemy, 130.0f, 0.0f); break;
        case 5:
            MR::addStarPiece(50);
            putAt(who, enemy, 700.0f, 0.0f);
            break;
        case 7: break;
        case 8: putAt(who, enemy, 400.0f, 0.0f); break;
        case 6: putAt(who, enemy, 150.0f, 0.0f); break;
        default: putAt(who, enemy, 250.0f, 0.0f); break;
        }
        state->landingFrames = 0;  // flyin.cpp would put player 2 back beside player 1
        OSReport("[mp] enemy t=%u act %ld: player %d at enemy %p (%d %d %d) nrv %p, the other player %d away\n", t, act,
                 MP_DEBUG_ENEMIES_WHO == 1 ? 1 : 2, enemy, (int)enemy->mPosition.x, (int)enemy->mPosition.y,
                 (int)enemy->mPosition.z, enemy->mSpine != nullptr ? enemy->mSpine->mCurrNerve : nullptr,
                 (int)other->mPosition.distance(enemy->mPosition));
    }
    enemy = debug->enemyTarget;
    if (enemy == nullptr) {
        return;
    }
#ifdef MP_DEBUG_ENEMIES_BRING
    if (since == 0) {
        debug->enemySpot[0] = enemy->mPosition.x;
        debug->enemySpot[1] = enemy->mPosition.y;
        debug->enemySpot[2] = enemy->mPosition.z;
    }
    if (debug->enemyVictim != nullptr && !MR::isDead(debug->enemyVictim) && since >= 5 &&
        enemy->mPosition.distance(TVec3f(debug->enemySpot[0], debug->enemySpot[1], debug->enemySpot[2])) < 40.0f) {
        TVec3f up = enemyUp(enemy);
        TVec3f away = enemy->mPosition - who->mPosition;

        away -= up * away.dot(up);
        MR::normalizeOrZero(&away);
        debug->enemyVictim->mPosition = enemy->mPosition + (away + up * 0.5f) * MP_DEBUG_ENEMIES_BRING;
        debug->enemyVictim->mVelocity.zero();
    }
#endif
    if (act == 7 && since == 10) {
        who->forceKill(0);
        OSReport("[mp] enemy t=%u: player %d killed\n", t, MP_DEBUG_ENEMIES_WHO == 1 ? 1 : 2);
    }
    if (since < 150 ? since % 5 == 0 : since % 30 == 0) {
        TVec3f up = enemyUp(enemy);
        TVec3f toWho = who->mPosition - enemy->mPosition;
        OSReport("[mp] enemy t=%u act %ld: nrv %p dead %d (%d %d %d) | player h %d d %d life %u holds %p bound %p | other d %d life %u holds %p bound %p | coins %ld bits %ld cling %ld on p%d cam %d cam2 %d\n",
                 t, act, enemy->mSpine != nullptr ? enemy->mSpine->mCurrNerve : nullptr, MR::isDead(enemy),
                 (int)enemy->mPosition.x, (int)enemy->mPosition.y, (int)enemy->mPosition.z, (int)toWho.dot(up),
                 (int)toWho.length(), who->mHealth, heldBy(who), boundTo(who), (int)other->mPosition.distance(enemy->mPosition),
                 other->mHealth, heldBy(other), boundTo(other), MR::getCoinNum(), MR::getStarPieceNum(),
                 clingCount(), state->clingPlayer2 ? 2 : 1, MR::isEventCameraActive(),
                 state->camera2 != nullptr && state->camera2->isEventCameraActive());
#ifdef MP_DEBUG_ENEMIES_AT
        if (debug->enemyVictim != nullptr) {
            const LiveActor* victim = debug->enemyVictim;
            OSReport("[mp] enemy t=%u victim %p nrv %p dead %d (%d %d %d): %d from the target\n", t, victim,
                     victim->mSpine != nullptr ? victim->mSpine->mCurrNerve : nullptr, MR::isDead(victim),
                     (int)victim->mPosition.x, (int)victim->mPosition.y, (int)victim->mPosition.z,
                     (int)victim->mPosition.distance(enemy->mPosition));
        }
#endif
        if (debug->enemyHeld != nullptr) {
            const LiveActor* held = debug->enemyHeld;
            OSReport("[mp] enemy t=%u held %p dead %d: %d from the player, %d from the other\n", t, held, MR::isDead(held),
                     (int)held->mPosition.distance(who->mPosition), (int)held->mPosition.distance(other->mPosition));
        }
    }
    if (heldBy(who) != nullptr || heldBy(other) != nullptr) {
        debug->enemyHeld = heldBy(who) != nullptr ? heldBy(who) : heldBy(other);
    }
    // The star bit act: the player's pointer on the enemy, in their half.
    debug->enemyPointerSet = false;
    if (act == 5 && since >= 10 && !MR::isDead(enemy)) {
        TVec2f screen;
        if (who == p2) {
            mpUsePlayer2View();
        }
        MR::calcScreenPosition(&screen, enemy->mPosition + enemyUp(enemy) * 60.0f);
        if (who == p2) {
            mpUsePlayer1View();
        }
        debug->enemyPointer[0] = screen.x;
        debug->enemyPointer[1] = screen.y;
        debug->enemyPointerSet = true;
    }
}

// After the Wii Remotes are read (debug.cpp's debugInput).
void mpDebugEnemiesInput() {
    MpState* state = mpState();
    MpDebug* debug = &state->debug;
    u32 t = debug->stageFrames;
    s32 channel = MP_DEBUG_ENEMIES_WHO == 1 ? 0 : 1;
    MarioActor* who = MP_DEBUG_ENEMIES_WHO == 1 ? state->player1 : state->player2;
    WPad* pad = MR::getWPad(channel);
    u32* buttons = mpPadButtons(channel);  // [1] held, [2] just pressed
    const LiveActor* enemy = debug->enemyTarget;
    s32 act;
    u32 since;
    bool stick = false;

    if (who == nullptr || pad == nullptr || buttons == nullptr || enemy == nullptr || t < ENEMIES_START) {
        return;
    }
    act = actAt((t - ENEMIES_START) / ENEMIES_WINDOW);
    since = (t - ENEMIES_START) % ENEMIES_WINDOW;
    switch (act) {
    case 2:
        if (since >= 10 && since < 16) {
            buttons[1] |= KPAD_Z;
            if (since == 10) {
                buttons[2] |= KPAD_Z;
            }
        }
        break;
    case 3:
        if (since >= 10 && since < 13) {
            pad->mCorePadSwing->mIsSwing = true;
            pad->mCorePadSwing->mIsTriggerSwing = since == 10;
        }
        stick = since >= 40 && since < 200;
        break;
    case 4: stick = since >= 10 && since < 70; break;
    case 9:
        stick = since >= 10 && since < 70;
        if (since >= 80 && since < 90) {
            buttons[1] |= KPAD_A;
            if (since == 80) {
                buttons[2] |= KPAD_A;
            }
        }
        break;
    case 6:
        if (since >= 200 && since < 260 && since % 20 < 3) {
            pad->mCorePadSwing->mIsSwing = true;
            pad->mCorePadSwing->mIsTriggerSwing = since % 20 == 0;
        }
        break;
    case 5:
        if (debug->enemyPointerSet) {
            StarPointerDirector* director = StarPointerFunction::getStarPointerDirector();
            for (s32 i = 0; i < 2; i++) {
                StarPointerController* c = &director->mControllers[i];
                if (i == channel) {
                    c->mInfo.mPos.x = debug->enemyPointer[0];
                    c->mInfo.mPos.y = debug->enemyPointer[1];
                    c->mInfo.mInScreen = true;
                } else {
                    c->mInfo.mPos.x = 4.0f;
                    c->mInfo.mPos.y = 4.0f;
                    c->mInfo.mInScreen = false;
                }
            }
            if ((since == 30 || since == 90 || since == 150) || (since > 30 && since % 60 < 4 && since <= 154)) {
                buttons[1] |= KPAD_B;
                if (since == 30 || since == 90 || since == 150) {
                    buttons[2] |= KPAD_B;
                }
            }
        }
        break;
    }
    if (stick) {
        // Through the player's camera: its right and forward (a view's rows
        // 0 and -2).
        const f32(*view)[4] = channel == 0 ? MR::getCameraViewMtx().mMtx : state->split.p2View;
        TVec3f to = enemy->mPosition - who->mPosition;
        TVec3f dir(to.x * view[0][0] + to.y * view[0][1] + to.z * view[0][2],
                   -(to.x * view[2][0] + to.y * view[2][1] + to.z * view[2][2]), 0.0f);
        if (dir.squared() > 1.0f) {
            dir.setLength(1.0f);
            pad->mStick->mStick.x = dir.x;
            pad->mStick->mStick.y = dir.y;
            pad->mStick->mSpeed = 1.0f;
        }
    }
}

// PunchingKinoko::requestPunch's MR::tryRumblePadStrong(this, 0): which Wii
// Remote the punched mushroom rumbles (channel 0 is swapped inside player
// 2's scope, input.cpp).
static bool logPunchRumble(const void* actor, s32 channel) {
    OSReport("[mp] enemy t=%u punching mushroom punched: rumbles Wii Remote %ld\n", mpState()->debug.stageFrames,
             MR::getWPad(channel)->mChannel + 1);
    return MR::tryRumblePadStrong(actor, channel);
}

kmCall(0x80214B44, logPunchRumble);  // PunchingKinoko::requestPunch: MR::tryRumblePadStrong (debug: logged)
#endif
#endif
