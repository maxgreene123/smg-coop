/* MP_DEBUG_BINDS=VTABLE (debug builds): a player binds to an object
 * (binds.cpp): a pole, a vine, a swing, a launch star, a pipe...
 * t = frames since player 2 appeared.
 *   t=1150       the live actor with that vtable nearest the spot
 *                MP_DEBUG_BINDS_X/Y/Z (default: nearest player 1) is the
 *                target
 *   t=1200-1260  the player (player 2; player 1 with MP_DEBUG_BINDS_WHO=1,
 *                for comparison) is held at it, MP_DEBUG_BINDS_UP units
 *                above (default 0), until bound
 *                With MP_DEBUG_BINDS_WALK=d instead: put d units beside it
 *                (and UP above) at t=1200; from t=1215 to t=1440 the stick
 *                is held towards it (through that player's camera) and A
 *                is pressed every 45 frames, until bound (poles and vines
 *                only take a player in the air moving at them)
 *                With MP_DEBUG_BINDS_BESIDE=d: held d units beside it,
 *                t=1200-1299, and shaking as below (Bomb Boos: the spin
 *                catches one that is near; bosses.cpp)
 *                With MP_DEBUG_BINDS_POINT as well: no shaking; from t=1210
 *                that player's pointer is on the target, where it shows in
 *                their half through their camera, and from t=1240 their A
 *                is held, once the target has been in their picture for
 *                30 frames (the beam takes a target only with A up; pull stars: that player alone is pulled, by
 *                their own beam; the other stays, never parked). WHO=3:
 *                both at once, player 1 held on the other side (each
 *                pulled by their own beam to the same star). "point"
 *                lines: the pointer, the depth under it (what lies behind
 *                the pull star), where the target shows and how deep it is
 *                from that camera.
 *                With MP_DEBUG_BINDS_ENDMSG=msg and
 *                MP_DEBUG_BINDS_ENDMSG_T=t (and WHO=1): at t the target
 *                gets that message, as from its goal (Star Ball: 0xB3,
 *                manta ray: 0xEF): player 1 gets off the ride and player
 *                2, who rode along parked, joins beside player 1.
 *                POINT with MP_DEBUG_BINDS_POINT_HIDE=h: the player is not
 *                moved; t=1200-1499 the pull star is held h units above
 *                where they stand at t=1200 and 600 ahead as their camera
 *                looks (h negative: under the ground, behind it from their
 *                camera: it must not be caught). POINT with MP_DEBUG_BINDS_STROKE: player 1 also
 *                near; while player 2 is held, t=1400-1449 Wii Remote 1's
 *                pointer is stroked across player 2's beam (where it shows
 *                in player 1's half), t=1450-1499 Wii Remote 2's (in player
 *                2's half); "spin" lines: the beam's turning speed (only
 *                Wii Remote 2's strokes should turn it). POINT with
 *                MP_DEBUG_BINDS_KILL=T: player 2 is killed at t=T (on the
 *                beam), and every step from t=1200 on runs again from
 *                t=T+200 (the beam must let go and work again).
 *                Before, t=1160-1199, the depth check: Wii Remote 1's
 *                pointer is on player 1 in player 1's half and (player 2's
 *                test) Wii Remote 2's on player 1 as player 2's half shows
 *                them. "depth" lines: each pointer's depth beside player
 *                1's distance from that camera (they should agree to about
 *                a body's size, or to the ground just behind), and how far
 *                Wii Remote 1's world position is from player 1
 *                With MP_DEBUG_BINDS_CANNON instead (cannons: vtable
 *                0x805847FC): no shaking; t=1260-1699 that player's pointer
 *                is on screen in the middle of their picture (their half
 *                while split), moved by MP_DEBUG_BINDS_CANNON_X/Y screen
 *                units (default 0); the A press at t=1500 fires. Pass for
 *                player 2: "player 2 aims a cannon", "player 2 fires a
 *                cannon", player 2 lands far away, "p1" in place with
 *                "bound 0 cam 0", never "parked 1"; frames: player 2's
 *                half shows the cannon's aim view while aiming. With
 *                MP_DEBUG_BINDS_CANNON_CANCEL as well: "Player 2: Off"
 *                t=1400-1429 (player 2 lets go while aiming; the cannon
 *                goes back to waiting, its sight and frame off), then on.
 *                Wii Remote 1's raw pointer (what turns player 1's aim
 *                camera) is put at the same spot as its star pointer.
 *                With MP_DEBUG_BINDS_CANNON_LATE=T: the pointer is off the
 *                screen t=1260 to T-1, on it from T (the pointer guidance).
 *                Lines `cannon guidance t=N: frame1 A frame2 B text C drawn
 *                in half H` every 20 frames: Wii Remote 1's frame, Wii
 *                Remote 2's "2P" frame, the text, the half the guidance
 *                was drawn in (-1 whole screen, 2 each player's parts in
 *                their own half: cannon.cpp)
 *                With MP_DEBUG_BINDS_CANNON_B: B at t=1400 instead of A at
 *                t=1500 (out of the cannon: Reject, standing beside it).
 *                With MP_DEBUG_BINDS_CANNON_P1_X/_Y/_Z: player 1 is held at
 *                that spot (another cannon) t=1200-1259 as well, both
 *                pointers are scripted and both press A (two cannons at
 *                once)
 *   t=1205-1700  that player's Wii Remote is shaken every 40 frames (launch
 *                and sling stars fire on a shake); not with WALK, CANNON
 *   t=1500       ... and its A is pressed (poles, swings, vines: jump off)
 * With MP_DEBUG_BINDS_FRAME=T every time above is T-1150 later (a target
 * that only shows up in a boss fight).
 * With MP_DEBUG_BINDS_NERVE=ADDRESS as well (and BESIDE): from that time a
 * live target is looked for every frame until there is one (Bomb Boos come
 * out of Bouldergeist's rocks), the times above count from then, and the
 * holding and shaking stop once the target's nerve is that one (a caught
 * Bomb Boo follows the player's hand: holding the player beside it would
 * push both away). "bind: target caught" is logged then.
 * With MP_DEBUG_BINDS_NEAR=d: only a target within d units of the spot
 * counts (Bouldergeist's own Bomb Boos, not one elsewhere in the galaxy).
 * Every 20 frames (t=1160-2400): both players' position and bound flag,
 * whether an event camera runs on the game's camera, player 2 hidden and
 * parked, the target's nerve.
 * Pass (player 2): "p2 ... bound 1" soon after t=1205 while "p1" keeps its
 * position with "bound 0" and "cam 0"; player 2 moves with the object
 * (launch star: far away), then "bound 0"; never parked; no "sits out".
 */
#include "kamek.h"
#include "mp.hpp"

#ifdef MP_DEBUG
#ifndef MP_DEBUG_BINDS
void mpDebugBindsFrame(MpState* state) {
}

void mpDebugBindsInput() {
}
#else
#include "Game/LiveActor/AllLiveActorGroup.hpp"
#include "Game/LiveActor/HitSensor.hpp"
#include "Game/LiveActor/LiveActor.hpp"
#include "Game/LiveActor/Spine.hpp"
#include "Game/Player/Mario.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/System/WPad.hpp"
#include "Game/System/WPadHolder.hpp"
#include "Game/System/WPadHVSwing.hpp"
#include "Game/System/WPadStick.hpp"
#include "Game/Util/CameraUtil.hpp"
#include "Game/Util/LiveActorUtil.hpp"
#if defined(MP_DEBUG_BINDS_POINT) || defined(MP_DEBUG_BINDS_CANNON) || defined(MP_DEBUG_BINDS_BLOW)
#include "Game/Screen/StarPointerController.hpp"
#include "Game/Screen/StarPointerDirector.hpp"
#include "Game/Screen/StarPointerLayout.hpp"
#include "Game/Util/MathUtil.hpp"
#include "Game/Util/ScreenUtil.hpp"
#include "Game/Util/StarPointerUtil.hpp"
#endif
#ifdef MP_DEBUG_BINDS_CANNON
#include "Game/Screen/StarPointerGuidance.hpp"
#include "Game/System/WPadPointer.hpp"
#endif
#include <revolution/os.h>

#ifndef MP_DEBUG_BINDS_WHO
#define MP_DEBUG_BINDS_WHO 2
#endif
#ifndef MP_DEBUG_BINDS_UP
#define MP_DEBUG_BINDS_UP 0.0f
#endif
#ifndef MP_DEBUG_BINDS_FRAME
#define MP_DEBUG_BINDS_FRAME 1150
#endif
#ifndef MP_DEBUG_BINDS_CANNON_X
#define MP_DEBUG_BINDS_CANNON_X 0.0f
#endif
#ifndef MP_DEBUG_BINDS_CANNON_Y
#define MP_DEBUG_BINDS_CANNON_Y 0.0f
#endif

// The live actor with the test's vtable nearest a spot.
static LiveActor* findTarget(const TVec3f& spot) {
    AllLiveActorGroup* group = MR::getAllLiveActorGroup();
    LiveActor* best = nullptr;
    f32 bestDistance = 0.0f;

    for (s32 i = 0; i < group->getObjNum(); i++) {
        LiveActor* actor = group->getActor(i);
        f32 distance = actor->mPosition.squared(spot);
        if (*reinterpret_cast< u32* >(actor) == MP_DEBUG_BINDS && !MR::isDead(actor) &&
#ifdef MP_DEBUG_BINDS_NEAR
            distance < MP_DEBUG_BINDS_NEAR * MP_DEBUG_BINDS_NEAR &&
#endif
            (best == nullptr || distance < bestDistance)) {
            best = actor;
            bestDistance = distance;
        }
    }
    return best;
}

void mpDebugBindsFrame(MpState* state) {
    MpDebug* debug = &state->debug;
    u32 t = debug->stageFrames;
    MarioActor* p1 = state->player1;
    MarioActor* p2 = state->player2;
    MarioActor* who = MP_DEBUG_BINDS_WHO == 1 ? p1 : p2;
    LiveActor* target;

#ifdef MP_DEBUG_BINDS_SEED
    // A vine (Plant) is a seed until a spin hits it: t=1060-1099 the player
    // is held beside the target's seed (its rail start) and spins
    // (mpDebugBindsInput); then it grows (use MP_DEBUG_BINDS_FRAME to give
    // it time before the walk).
    if (t >= 1060 && t < 1100 && !state->player2Parked) {
#ifdef MP_DEBUG_BINDS_X
        TVec3f seedSpot(MP_DEBUG_BINDS_X, MP_DEBUG_BINDS_Y, MP_DEBUG_BINDS_Z);
#else
        TVec3f seedSpot = p1->mPosition;
#endif
        LiveActor* seed = findTarget(seedSpot);
        if (seed != nullptr) {
            TVec3f up(-seed->mGravity.x, -seed->mGravity.y, -seed->mGravity.z);
            TVec3f side(up.y, -up.x, 0.0f);
            TVec3f pos = seed->mPosition;
            if (side.squared() < 0.01f) {
                side.set(0.0f, up.z, -up.y);
            }
            side.setLength(120.0f);
            pos += side;
            pos += up * 30.0f;
            mpWarpPlayer(who, pos);
            who->getMario()->invalidateRelativePosition();
            if (t == 1060) {
                OSReport("[mp] bind t=%u: player %d put beside the seed at (%d %d %d), spins\n", t, MP_DEBUG_BINDS_WHO,
                         (int)seed->mPosition.x, (int)seed->mPosition.y, (int)seed->mPosition.z);
            }
        }
    }
    if (t >= 1040 && t < MP_DEBUG_BINDS_FRAME && t % 20 == 0) {
#ifdef MP_DEBUG_BINDS_X
        TVec3f seedSpot(MP_DEBUG_BINDS_X, MP_DEBUG_BINDS_Y, MP_DEBUG_BINDS_Z);
#else
        TVec3f seedSpot = p1->mPosition;
#endif
        LiveActor* seed = findTarget(seedSpot);
        OSReport("[mp] bind t=%u seed: p%d (%d %d %d) ground %d | seed nrv %p\n", t, MP_DEBUG_BINDS_WHO,
                 (int)who->mPosition.x, (int)who->mPosition.y, (int)who->mPosition.z, who->getMovementStates()._1,
                 seed != nullptr && seed->mSpine != nullptr ? seed->mSpine->mCurrNerve : nullptr);
    }
#endif
#ifdef MP_DEBUG_BINDS_GO
    // The player goes to the spot first (t=1100 until the target is
    // looked for), alone: what comes out only for a player nearby (a
    // bubble maker's bubbles) comes out for them; the target is then the
    // live one nearest the spot.
    if (t >= 1100 && t % 20 == 0) {
        // How many live targets are within 2000 of the spot.
        AllLiveActorGroup* group = MR::getAllLiveActorGroup();
        TVec3f goSpot(MP_DEBUG_BINDS_X, MP_DEBUG_BINDS_Y, MP_DEBUG_BINDS_Z);
        s32 live = 0;
        for (s32 i = 0; i < group->getObjNum(); i++) {
            LiveActor* actor = group->getActor(i);
            if (*reinterpret_cast< u32* >(actor) == MP_DEBUG_BINDS && !MR::isDead(actor) &&
                actor->mPosition.squared(goSpot) < 2000.0f * 2000.0f) {
                live++;
            }
        }
        OSReport("[mp] bind t=%u: %ld live near the spot, p%d %d from it\n", t, live, MP_DEBUG_BINDS_WHO,
                 (int)who->mPosition.distance(goSpot));
    }
#ifdef MP_DEBUG_BINDS_ESCAPE
    // Out of the bubble (Nunchuk Z) at t=MP_DEBUG_BINDS_ESCAPE, then away
    // from the spot (put at the other player): does a new bubble come for
    // a player who comes back (t=ESCAPE+300)?
    if (t == MP_DEBUG_BINDS_ESCAPE + 120) {
        mpWarpBeside(who, who == p1 ? p2 : p1);
        OSReport("[mp] bind t=%u: player %d put beside the other\n", t, MP_DEBUG_BINDS_WHO);
    }
    if (t >= MP_DEBUG_BINDS_ESCAPE + 300 && t < MP_DEBUG_BINDS_ESCAPE + 320) {
        TVec3f backSpot(MP_DEBUG_BINDS_X, MP_DEBUG_BINDS_Y, MP_DEBUG_BINDS_Z);
        mpWarpPlayer(who, backSpot);
        who->getMario()->invalidateRelativePosition();
    }
#endif
    if (t >= 1100 && t < MP_DEBUG_BINDS_FRAME && !state->player2Parked) {
        TVec3f goSpot(MP_DEBUG_BINDS_X, MP_DEBUG_BINDS_Y, MP_DEBUG_BINDS_Z);
        mpWarpPlayer(who, goSpot);
        who->getMario()->invalidateRelativePosition();
        if (t == 1100) {
            OSReport("[mp] bind t=%u: player %d put at the spot, %d from the other\n", t, MP_DEBUG_BINDS_WHO,
                     (int)goSpot.distance((who == p1 ? p2 : p1)->mPosition));
        }
    }
#endif
    if (t < MP_DEBUG_BINDS_FRAME) {
        debug->bindTarget = nullptr;  // a new stage: the last one's target is gone
        debug->bindLogs = 0;
        debug->bindFrame = MP_DEBUG_BINDS_FRAME;
        debug->bindCaught = false;
        return;
    }
#ifdef MP_DEBUG_BINDS_NERVE
    // Until one is caught: a live target, looked for again when there is
    // none (yet) or the last one is gone.
    if (!debug->bindCaught && !state->player2Parked && (debug->bindTarget == nullptr || MR::isDead(debug->bindTarget)) &&
#ifdef MP_DEBUG_BINDS_GO
        (debug->bindTarget = findTarget(TVec3f(MP_DEBUG_BINDS_X, MP_DEBUG_BINDS_Y, MP_DEBUG_BINDS_Z))) != nullptr) {
#else
        (debug->bindTarget = findTarget(p1->mPosition)) != nullptr) {
#endif
        debug->bindFrame = t;
#else
    if (t == MP_DEBUG_BINDS_FRAME) {
#endif
#ifdef MP_DEBUG_BINDS_X
        TVec3f spot(MP_DEBUG_BINDS_X, MP_DEBUG_BINDS_Y, MP_DEBUG_BINDS_Z);
#else
        TVec3f spot = p1->mPosition;
#endif
#ifndef MP_DEBUG_BINDS_NERVE
        debug->bindTarget = findTarget(spot);
#endif
        target = debug->bindTarget;
        OSReport("[mp] bind: target %p (vtable %08x)", target, MP_DEBUG_BINDS);
        if (target != nullptr) {
            OSReport(" at (%d %d %d)", (int)target->mPosition.x, (int)target->mPosition.y, (int)target->mPosition.z);
        }
        OSReport("\n");
    }
    // Over 300 frames after the last shake (t=1700; -D MP_DEBUG_END=2401 for
    // every log line); at once with no object to test.
    if (t == (debug->bindTarget != nullptr ? 2001 : 1200)) {
        mpDebugTestDone("binds");
    }
#ifdef MP_DEBUG_BINDS_CANNON_CANCEL
    // Cannons: "Player 2: Off" t=1400-1429 (player 2 parked while aiming:
    // lets go of the cannon), then on again.
    if (t == 1400 || t == 1430) {
        state->settings.player2 = t == 1430;
        OSReport("[mp] bind t=%u: player 2 setting %d\n", t, state->settings.player2);
    }
#endif
    target = debug->bindTarget;
    // (Player 1's test goes on while player 2 rides along, parked.)
    if (target == nullptr || state->player2Parked && MP_DEBUG_BINDS_WHO != 1) {
        return;
    }
    t -= debug->bindFrame - 1150;  // the times below: as for a target chosen at t=1150
#ifdef MP_DEBUG_BINDS_ENDMSG
    // The end of a whole-stage ride without playing its course: at test
    // time MP_DEBUG_BINDS_ENDMSG_T the ride gets the message its goal sends
    // (Star Ball: ACTMES_END_BALL_BIND, 0xB3; manta ray: ACTMES_RACE_RESET,
    // 0xEF). The rider gets off; player 2, riding along parked, joins.
    if (t == MP_DEBUG_BINDS_ENDMSG_T) {
        HitSensor* sender = p1->getSensor("body");
        bool taken = target->receiveMessage(MP_DEBUG_BINDS_ENDMSG, sender, sender);
        OSReport("[mp] bind t=%u: ride end message %x sent: %d\n", debug->stageFrames, MP_DEBUG_BINDS_ENDMSG, taken);
    }
#endif
#ifdef MP_DEBUG_BINDS_KILL
    // Player 2 is killed at t=KILL (on the beam), then the test's steps
    // from t=1200 on run again from t=KILL+200: does the beam let go and
    // work again?
    if (t == MP_DEBUG_BINDS_KILL) {
        p2->forceKill(0);
        OSReport("[mp] bind t=%u: player 2 killed, bound %d\n", debug->stageFrames, p2->_934);
    }
    if (t >= MP_DEBUG_BINDS_KILL + 200) {
        t -= MP_DEBUG_BINDS_KILL + 200 - 1200;
        if (t == 1200) {
            OSReport("[mp] bind t=%u: second round\n", debug->stageFrames);
        }
    }
#endif
#ifdef MP_DEBUG_BINDS_POINT_HIDE
    // The pull star is held HIDE units above where player 2 stands at
    // t=1200 (negative: under the ground, behind it from player 2's
    // camera), t=1200-1499; player 2 is not moved.
    if (t == 1200) {
        // ... and 600 ahead, as that player's camera looks (higher up in
        // the picture than under the feet).
        const f32(*eye)[4] = who == p1 ? MR::getCameraViewMtx().mMtx : state->split.p2View;
        TVec3f ahead(-eye[2][0], -eye[2][1], -eye[2][2]);
        TVec3f up = -who->getAirGravityVec();
        ahead -= up * ahead.dot(up);
        ahead.setLength(600.0f);
        TVec3f spot = who->mPosition + up * MP_DEBUG_BINDS_POINT_HIDE + ahead;
        debug->bindHideSpot[0] = spot.x;
        debug->bindHideSpot[1] = spot.y;
        debug->bindHideSpot[2] = spot.z;
        OSReport("[mp] bind t=%u: pull star held %d above player %d, at (%d %d %d)\n", debug->stageFrames,
                 (int)MP_DEBUG_BINDS_POINT_HIDE, MP_DEBUG_BINDS_WHO, (int)spot.x, (int)spot.y, (int)spot.z);
    }
    if (t >= 1200 && t < 1500) {
        target->mPosition.set(debug->bindHideSpot[0], debug->bindHideSpot[1], debug->bindHideSpot[2]);
    }
#endif
#ifdef MP_DEBUG_BINDS_STROKE
    if (t > 1200 && t < 1540) {
        mpWarpPlayer(p1, TVec3f(debug->bindHideSpot[0], debug->bindHideSpot[1], debug->bindHideSpot[2]));
        p1->getMario()->invalidateRelativePosition();
    }
#endif
#ifdef MP_DEBUG_BINDS_NERVE
    if (!debug->bindCaught && target->mSpine != nullptr &&
        target->mSpine->mCurrNerve == reinterpret_cast< const Nerve* >(MP_DEBUG_BINDS_NERVE)) {
        debug->bindCaught = true;
        OSReport("[mp] bind t=%u: target caught (nerve %08x), %d from player 1, %d from player 2\n", debug->stageFrames,
                 MP_DEBUG_BINDS_NERVE, (int)target->mPosition.distance(p1->mPosition),
                 (int)target->mPosition.distance(p2->mPosition));
    }
#endif
#if defined(MP_DEBUG_BINDS_POINT_HIDE)
    if (false) {
#elif defined(MP_DEBUG_BINDS_WALK) || defined(MP_DEBUG_BINDS_BESIDE)
#ifdef MP_DEBUG_BINDS_BESIDE
    if (t >= 1200 && t < 1300 && !debug->bindCaught) {
#else
    if (t == 1200) {
#endif
        TVec3f up(-target->mGravity.x, -target->mGravity.y, -target->mGravity.z);
        TVec3f side(up.y, -up.x, 0.0f);  // any direction across "up"
        TVec3f pos = target->mPosition;
        if (side.squared() < 0.01f) {
            side.set(0.0f, up.z, -up.y);
        }
#if defined(MP_DEBUG_BINDS_POINT) && MP_DEBUG_BINDS_WHO == 2
        // Player 2 alone points through their own camera: the target
        // straight ahead of it (beside in an arbitrary direction it can
        // end up below the picture, and the pointer never reaches it).
        if (state->split.p2CameraValid) {
            const f32* forward = state->split.p2Forward;
            side.set(-forward[0], -forward[1], -forward[2]);
        }
#elif defined(MP_DEBUG_BINDS_POINT) && MP_DEBUG_BINDS_WHO == 1
        // Player 1 behind and beside it as the game's camera looks (in the arbitrary
        // direction the capsule planet was below player 1's picture; put
        // straight ahead, Mario's own body hid it from the pointer: no
        // bind).
        side = MR::getCamXdir() * 0.6f - MR::getCamZdir();  // ahead and to the left
#endif
#ifdef MP_DEBUG_BINDS_WALK
        side.setLength(MP_DEBUG_BINDS_WALK);
#else
        side.setLength(MP_DEBUG_BINDS_BESIDE);
#endif
        pos += side;
        pos += up * MP_DEBUG_BINDS_UP;
        if (!who->_934) {
            mpWarpPlayer(who, pos);
            // (A player who stood on moving ground would be carried back to it:
            // Mario::moveRelativePosition.)
            who->getMario()->invalidateRelativePosition();
        }
#ifdef MP_DEBUG_BINDS_STROKE
        // The stroke test: player 1 beside player 2's first spot, 200 to
        // the right as player 2's camera sees it (player 1's camera then
        // sees player 2's beam too).
        if (t == 1200) {
            const f32(*eye)[4] = state->split.p2View;
            TVec3f right(eye[0][0], eye[0][1], eye[0][2]);
            right.setLength(200.0f);
            debug->bindHideSpot[0] = pos.x + right.x;
            debug->bindHideSpot[1] = pos.y + right.y;
            debug->bindHideSpot[2] = pos.z + right.z;
        }
#endif
#if MP_DEBUG_BINDS_WHO == 3
        // Both: player 1 on the other side.
        pos -= side * 2.0f;
        if (!p1->_934) {
            mpWarpPlayer(p1, pos);
            p1->getMario()->invalidateRelativePosition();
        }
#endif
#else
    if (t >= 1200 && t < 1260 && !who->_934) {
        TVec3f pos = target->mPosition;
        pos -= target->mGravity * MP_DEBUG_BINDS_UP;
        mpWarpPlayer(who, pos);
#endif
        if (t == 1200) {
            OSReport("[mp] bind t=%u: player %d put on the target\n", debug->stageFrames, MP_DEBUG_BINDS_WHO);
        }
    }
#ifdef MP_DEBUG_BINDS_CANNON_P1_X
    // Both players in two cannons: player 1 held at the other one.
    if (t >= 1200 && t < 1260 && !p1->_934) {
        mpWarpPlayer(p1, TVec3f(MP_DEBUG_BINDS_CANNON_P1_X, MP_DEBUG_BINDS_CANNON_P1_Y, MP_DEBUG_BINDS_CANNON_P1_Z));
    }
#endif
    if (t >= 1160 && t <= 2400 && t % 20 == 0) {
        t = debug->stageFrames;
        OSReport("[mp] bind t=%u p1 (%d %d %d) bound %d cam %d | p2 (%d %d %d) bound %d hidden %d parked %d | nrv %p, rush list %u %u, scopes %u, target (%d %d %d), %d from p1, %d from p2, dead %d\n", t,
                 (int)p1->mPosition.x, (int)p1->mPosition.y, (int)p1->mPosition.z, p1->_934, MR::isEventCameraActive(),
                 (int)p2->mPosition.x, (int)p2->mPosition.y, (int)p2->mPosition.z, p2->_934, p2->_482,
                 state->player2Parked, target->mSpine != nullptr ? target->mSpine->mCurrNerve : nullptr, p1->_930, p2->_930, debug->bindScopes,
                 (int)target->mPosition.x, (int)target->mPosition.y, (int)target->mPosition.z,
                 (int)target->mPosition.distance(p1->mPosition), (int)target->mPosition.distance(p2->mPosition), MR::isDead(target));
        debug->bindScopes = 0;
#ifdef MP_DEBUG_BINDS_CANNON
        // The pointer guidance's parts and where they were drawn last frame
        // (cannon.cpp: -1 whole screen, 2 each player's parts in their half).
        {
            StarPointerGuidance* guidance = StarPointerFunction::getStarPointerDirector()->mGuidance;
            OSReport("[mp] cannon guidance t=%u: frame1 %d frame2 %d text %d drawn in half %d | split %d\n", t,
                     guidance->isExistFrame1P(), guidance->isExistFrame2P(), guidance->isExistGuidance(),
                     debug->guidanceHalf, state->split.active);
        }
#endif
#ifdef MP_DEBUG_BINDS_HOLD
        // Who holds it (MarioActor::_428[0], the held object's sensor), each player's
        // water state, and the shell's look (JetTurtle::exeThrowWait: swim
        // or carry, by "the player's" water state).
        OSReport("[mp] hold t=%u: held by p1 %d p2 %d | swimming p1 %d p2 %d | swim look %d carry look %d\n", t,
                 p1->_468 != 0 && p1->_428[0]->mHost == target, p2->_468 != 0 && p2->_428[0]->mHost == target,
                 p1->getMario()->isSwimming(), p2->getMario()->isSwimming(), MR::isBckPlaying(target, "SwimFlutterboard"),
                 MR::isBckPlaying(target, "CarryWait"));
#endif
    }
}

#ifdef MP_DEBUG_BINDS_POINT
// How far in front of a camera a place is.
static int viewDepth(const f32 (*view)[4], const TVec3f& pos) {
    return (int)-(pos.x * view[2][0] + pos.y * view[2][1] + pos.z * view[2][2] + view[2][3]);
}
#endif

// After the Wii Remotes are read (debug.cpp's debugInput).
void mpDebugBindsInput() {
    MpState* state = mpState();
    u32 t = state->debug.stageFrames;
    s32 channel = MP_DEBUG_BINDS_WHO == 1 ? 0 : 1;
    WPad* pad = MR::getWPad(channel);
    u32* buttons = mpPadButtons(channel);  // [1] held, [2] just pressed

#ifdef MP_DEBUG_BINDS_BLOW
    // A bubble the player is in (caught: MP_DEBUG_BINDS_NERVE) is blown
    // along: t=1300-1499 that player's A is held and their pointer is 400
    // units to the right of the bubble, as their half shows it (through
    // their camera). The bubble should drift left in that view.
    if (state->debug.bindCaught && state->debug.bindTarget != nullptr && buttons != nullptr && t >= 1300 && t < 1500) {
        StarPointerController* blower = &StarPointerFunction::getStarPointerDirector()->mControllers[channel];
        const f32(*eye)[4] = channel == 0 ? MR::getCameraViewMtx().mMtx : state->split.p2View;
        const TVec3f& bubble = state->debug.bindTarget->mPosition;
        TVec3f aim(eye[0][0], eye[0][1], eye[0][2]);  // the camera's right
        TVec2f screen;
        bool visible;

        aim.setLength(400.0f);
        aim += bubble;
        if (channel == 1) {
            mpUsePlayer2View();
        }
        visible = MR::calcScreenPosition(&screen, aim);
        if (channel == 1) {
            mpUsePlayer1View();
        }
        blower->mInfo.mPos.x = screen.x;
        blower->mInfo.mPos.y = screen.y;
        blower->mInfo.mInScreen = true;
        buttons[1] |= KPAD_A;
        if (t == 1300) {
            buttons[2] |= KPAD_A;
        }
        if (t % 20 == 0) {
            OSReport("[mp] blow t=%u: pointer %d at (%d %d) visible %d, bubble (%d %d %d), %d right of the camera\n", t,
                     channel + 1, (int)screen.x, (int)screen.y, visible, (int)bubble.x, (int)bubble.y, (int)bubble.z,
                     (int)(bubble.x * eye[0][0] + bubble.y * eye[0][1] + bubble.z * eye[0][2] + eye[0][3]));
        }
    }
#endif
#ifdef MP_DEBUG_BINDS_ESCAPE
    // Nunchuk Z: out of a bubble.
    if (state->player2 != nullptr && buttons != nullptr && t >= MP_DEBUG_BINDS_ESCAPE && t < MP_DEBUG_BINDS_ESCAPE + 6) {
        buttons[1] |= 0x2000;  // Nunchuk Z
        if (t == MP_DEBUG_BINDS_ESCAPE) {
            buttons[2] |= 0x2000;
        }
    }
#endif
#ifdef MP_DEBUG_BINDS_SEED
    // Spin at the vine's seed (mpDebugBindsFrame holds the player beside it).
    if (state->player2 != nullptr && pad != nullptr && t >= 1065 && t < 1100 && t % 15 < 3) {
        pad->mCorePadSwing->mIsSwing = true;
        pad->mCorePadSwing->mIsTriggerSwing = t % 15 == 0;
    }
#endif
    if (state->player2 == nullptr || state->debug.bindTarget == nullptr || pad == nullptr || buttons == nullptr ||
        state->debug.bindCaught) {
        return;
    }
    t -= state->debug.bindFrame - 1150;  // as in mpDebugBindsFrame
#ifdef MP_DEBUG_BINDS_KILL
    if (t >= MP_DEBUG_BINDS_KILL + 200) {
        t -= MP_DEBUG_BINDS_KILL + 200 - 1200;  // the second round (mpDebugBindsFrame)
    }
#endif
#ifdef MP_DEBUG_BINDS_WALK
    {
        MarioActor* who = channel == 0 ? state->player1 : state->player2;
        const LiveActor* target = state->debug.bindTarget;
        const f32(*view)[4] = channel == 0 ? MR::getCameraViewMtx().mMtx : state->split.p2View;
        TVec3f to = target->mPosition - who->mPosition;
        // Through the camera: its right and forward (a view's rows 0 and -2).
        TVec3f stick(to.x * view[0][0] + to.y * view[0][1] + to.z * view[0][2],
                     -(to.x * view[2][0] + to.y * view[2][1] + to.z * view[2][2]), 0.0f);

        if (t >= 1215 && t < 1440 && !who->_934 && stick.squared() > 1.0f) {
            stick.setLength(1.0f);
            pad->mStick->mStick.x = stick.x;
            pad->mStick->mStick.y = stick.y;
            pad->mStick->mSpeed = 1.0f;
            if (t % 45 < 12) {
                buttons[1] |= KPAD_A;
                if (t % 45 == 0) {
                    buttons[2] |= KPAD_A;
                }
            }
        }
#ifdef MP_DEBUG_BINDS_CLIMB
        // Vines and Creepers: shaking while bound climbs.
        if (t >= 1215 && t < 1700 && who->_934 && t % 20 < 3) {
            pad->mCorePadSwing->mIsSwing = true;
            pad->mCorePadSwing->mIsTriggerSwing = t % 20 == 0;
        }
#endif
    }
#elif defined(MP_DEBUG_BINDS_POINT)
    {
        StarPointerDirector* director = StarPointerFunction::getStarPointerDirector();
        StarPointerController* controller = &director->mControllers[channel];
        const f32(*view)[4] = channel == 0 ? MR::getCameraViewMtx().mMtx : state->split.p2View;
        TVec2f screen;
        bool visible;

        // The depth check, t=1160-1199: Wii Remote 1's pointer on player 1
        // (who stands still), where player 1 shows in their half; for
        // player 2's test Wii Remote 2's pointer too, where player 1 shows
        // in player 2's half.
        if (t >= 1160 && t < 1200) {
            const TVec3f& centre = state->player1->_2A0;  // MR::getPlayerCenterPos
            StarPointerController* first = &director->mControllers[0];

            MR::calcScreenPosition(&screen, centre);
            first->mInfo.mPos.x = screen.x;
            first->mInfo.mPos.y = screen.y;
            first->mInfo.mInScreen = true;
            if (t >= 1180 && t % 4 == 0) {
                OSReport("[mp] depth t=%u: pointer 1 depth %d, player 1 %d deep, world position %d from player 1", t,
                         (int)first->mPastInfo.mViewDistZ, viewDepth(MR::getCameraViewMtx().mMtx, centre),
                         (int)first->mWorldPos.distance(centre));
            }
            if (channel == 1) {
                mpUsePlayer2View();
                visible = MR::calcScreenPosition(&screen, centre);
                mpUsePlayer1View();
                if (t >= 1180 && t % 4 == 0) {
                    OSReport(" | pointer 2 at (%d %d) of %d depth %d, player 1 at (%d %d) visible %d, %d deep",
                             (int)controller->mPastInfo.mPos.x, (int)controller->mPastInfo.mPos.y, MR::getScreenWidth(),
                             (int)controller->mPastInfo.mViewDistZ, (int)screen.x, (int)screen.y, visible,
                             viewDepth(view, centre));
                }
                controller->mInfo.mPos.x = screen.x;
                controller->mInfo.mPos.y = screen.y;
                controller->mInfo.mInScreen = true;
            }
            if (t >= 1180 && t % 4 == 0) {
                OSReport("\n");
            }
        }
        // That player's pointer on the target (where it shows in their
        // half, through their camera) with A held: pull stars. WHO=3: both
        // players' pointers.
        if (t < 1210) {
            state->debug.pointSeen[0] = 0;  // (also before MP_DEBUG_BINDS_KILL's second round)
            state->debug.pointSeen[1] = 0;
        }
        for (s32 ch = MP_DEBUG_BINDS_WHO == 3 ? 0 : channel; ch <= channel && t >= 1210 && t < 1500; ch++) {
            const TVec3f& aim = state->debug.bindTarget->mPosition;
            u32* held = mpPadButtons(ch);

            controller = &director->mControllers[ch];
            view = ch == 0 ? MR::getCameraViewMtx().mMtx : state->split.p2View;
            if (ch == 1) {
                mpUsePlayer2View();
            }
            visible = MR::calcScreenPosition(&screen, aim);
            if (ch == 1) {
                mpUsePlayer1View();
            }
            if (t % 20 == 0 || t < 1216) {
                // The pointer as the game has it this frame (last frame's
                // write), the depth under it and how far the target is
                // from that camera; the cursor's kind (1: the hand).
                OSReport("[mp] point t=%u: pointer %d at (%d %d) of %d, on screen %d, depth %d | target at (%d %d) visible %d, %d deep | cursor %d\n",
                         t, ch + 1, (int)controller->mPastInfo.mPos.x, (int)controller->mPastInfo.mPos.y,
                         MR::getScreenWidth(), controller->mPastInfo.mInScreen, (int)controller->mPastInfo.mViewDistZ,
                         (int)screen.x, (int)screen.y, visible, viewDepth(view, aim), director->mStarPointerLayouts[ch].mPointerKind);
            }
            controller->mInfo.mPos.x = screen.x;
            controller->mInfo.mPos.y = screen.y;
            controller->mInfo.mInScreen = true;
#ifdef MP_DEBUG_BINDS_STROKE
            if (t >= 1400) {
                continue;  // A let go: the beam holds player 2 in its bubble
            }
#endif
            // A from t=1240, and only once the target has been in that
            // player's picture for 30 frames: the beam takes a target that is
            // pointed at with A up (GCapture::canRequestTarget), then A
            // pulls. (With A down before the camera had turned to the
            // capsule planet, player 1's run never took it.)
            {
                u8* seen = &state->debug.pointSeen[ch];

                if (*seen < 31) {
                    *seen = visible ? *seen + 1 : 0;
                }
                if (t >= 1240 && *seen >= 31 && held != nullptr) {
                    held[1] |= KPAD_A;
                    if (*seen == 31) {
                        held[2] |= KPAD_A;
                        *seen = 32;
                    }
                }
            }
        }
#ifdef MP_DEBUG_BINDS_STROKE
        // A let go at t=1400: the beam holds player 2 in its bubble (its
        // Hold nerve, up to 180 frames), which the pointer spins when
        // stroked across it. t=1420-1479 Wii Remote 1's pointer is stroked
        // across player 2's beam where it shows through player 1's camera,
        // t=1480-1539 Wii Remote 2's where it shows in player 2's half.
        // Only Wii Remote 2's should spin it ("spin" lines: its turning
        // speed).
        if (t >= 1400 && t < 1540) {
            s32 stroker = t < 1480 ? 0 : 1;
            StarPointerController* c = &director->mControllers[stroker];
            const LiveActor* beam = state->pullBeam2;
            const f32* spin = reinterpret_cast< const f32* >(reinterpret_cast< const u8* >(beam) + 0xF0);  // GCapture::_F0
            const Spine* spine = beam->mSpine;

            if (stroker == 1) {
                mpUsePlayer2View();
            }
            visible = MR::calcScreenPosition(&screen, beam->mPosition);
            if (stroker == 1) {
                mpUsePlayer1View();
            }
            if (t % 10 == 0) {
                OSReport("[mp] spin t=%u: pointer %d strokes at (%d %d) visible %d | beam nrv %p spin %d/1000, p2 bound %d\n", t,
                         t < 1420 ? 0 : stroker + 1, (int)screen.x, (int)screen.y, visible, spine->mCurrNerve,
                         (int)(1000.0f * MR::sqrt(spin[0] * spin[0] + spin[1] * spin[1] + spin[2] * spin[2])),
                         state->player2->_934);
            }
            // Across it, 6 screen units a frame. (A pointer written here has
            // no speed of its own: the controller's update takes its speed
            // from the Wii Remote, so it is set too.)
            if (t >= 1420) {
                c->mInfo.mPos.x = screen.x + ((s32)(t % 16) - 8) * 6.0f;
                c->mInfo.mPos.y = screen.y;
                c->mInfo.mInScreen = true;
                c->mScreenVel.set(6.0f, 0.0f);
            }
        }
#endif
    }
#elif defined(MP_DEBUG_BINDS_CANNON)
    // Cannons: that player's pointer on screen, in the middle of their
    // picture (their half; the whole screen while not split) moved
    // MP_DEBUG_BINDS_CANNON_X/Y units, t=1260-1699; A at t=1500 (below)
    // fires.
#ifdef MP_DEBUG_BINDS_CANNON_P1_X
    // Both players in two cannons: Wii Remote 1's pointer too.
    for (s32 ch = 0; ch < 2; ch++) {
        pad = MR::getWPad(ch);
#else
    {
        s32 ch = channel;
#endif
#ifdef MP_DEBUG_BINDS_CANNON_LATE
    // The pointer off the screen until then (the guidance shows).
    if (t >= 1260 && t < MP_DEBUG_BINDS_CANNON_LATE) {
        StarPointerFunction::getStarPointerDirector()->mControllers[ch].mInfo.mInScreen = false;
    }
    if (t >= MP_DEBUG_BINDS_CANNON_LATE && t < 1700) {
#else
    if (t >= 1260 && t < 1700) {
#endif
        StarPointerController* controller = &StarPointerFunction::getStarPointerDirector()->mControllers[ch];
        f32 x = MR::getScreenWidth() * 0.5f;

        if (state->split.active) {
            x *= ch == 1 ? 1.5f : 0.5f;
        }
        controller->mInfo.mPos.x = x + MP_DEBUG_BINDS_CANNON_X;
        controller->mInfo.mPos.y = MR::getScreenHeight() * 0.5f + MP_DEBUG_BINDS_CANNON_Y;
        controller->mInfo.mInScreen = true;
        // Wii Remote 1's raw pointer (-1..1 across the screen: what turns
        // player 1's aim camera) at the same spot; else Dolphin's emulated
        // pointer (wherever the mouse is) turns it.
        if (ch == 0) {
            WPadPointer* raw = pad->mPointer;
            if (raw->mEnablePastCount < 1) {
                raw->mEnablePastCount = 1;
            }
            raw->mIsPointInScreen = true;
            raw->mPointingPosArray[raw->mEnablePastCount - 1].set(controller->mInfo.mPos.x / MR::getScreenWidth() * 2.0f - 1.0f,
                                                                  controller->mInfo.mPos.y / MR::getScreenHeight() * 2.0f - 1.0f);
        }
    }
    }
#elif defined(MP_DEBUG_BINDS_HOLD)
    // Held things (shells): picked up by the touch at t=1200, carried, then
    // thrown with one shake at t=1400.
    if (t >= 1400 && t < 1403) {
        pad->mCorePadSwing->mIsSwing = true;
        pad->mCorePadSwing->mIsTriggerSwing = t == 1400;
    }
#else
    if (t >= 1205 && t < 1700 && t % 40 < 3) {
        pad->mCorePadSwing->mIsSwing = true;
        pad->mCorePadSwing->mIsTriggerSwing = t % 40 == 0;
    }
#endif
#ifdef MP_DEBUG_BINDS_CANNON_B
#define PRESS_FRAME 1400
#define PRESS_BUTTON 0x0400  // B: out of the cannon
#else
#define PRESS_FRAME 1500
#define PRESS_BUTTON KPAD_A
#endif
#ifndef MP_DEBUG_BINDS_STROKE  // (no A there: it would catch the pull star again)
    for (s32 ch = channel; ch >= 0 && t >= PRESS_FRAME && t < PRESS_FRAME + 6; ch--) {
        buttons = mpPadButtons(ch);
        buttons[1] |= PRESS_BUTTON;
        if (t == PRESS_FRAME) {
            buttons[2] |= PRESS_BUTTON;
        }
#ifndef MP_DEBUG_BINDS_CANNON_P1_X
        break;  // that player's only
#endif
    }
#endif
}
#endif
#endif
