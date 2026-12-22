/* MP_DEBUG_STARBITS (debug builds): star bits with each Wii Remote
 * (starbits.cpp, screenpos.cpp). EggStarGalaxy. t = frames since player 2
 * appeared. 50 star bits at t=1100, and player 2 is put far from player 1
 * (MP_DEBUG_STARBITS_X/Y/Z, default beside the start planet's pipe, about
 * 3200 from player 1: each player's half shows their own surroundings).
 * Phases (each: one pointer on screen, the other off):
 *   A t=1260-1399  Wii Remote 2 in player 2's half, on the ground 300 to
 *                  the right of player 2 (and 150 further from the camera);
 *                  B pressed every 40 frames: shots. Wii Remote 1's pointer
 *                  on the ground beside player 1 in player 1's half at the
 *                  same time (no B): two depth reads a frame
 *   B t=1420-1599  a star bit dropped beside player 2 (240 right, 120
 *                  further); Wii Remote 2's pointer on it (player 2's
 *                  half): collected for player 2
 *   C t=1620-1759  Wii Remote 1 in player 1's half, on the ground to the
 *                  right of player 1, B: shots (control)
 *   D t=1780-1959  a bit dropped in front of player 1, Wii Remote 1 on it
 *                  (player 1's half): collected for player 1 (control)
 *   E t=1980-2139  a bit dropped in front of player 2, Wii Remote 1 on it
 *                  in player 2's half: collected for player 1 (Wii Remote
 *                  1's pointer is player 1's, within 15000 of player 1)
 *   F t=2160-2299  Wii Remote 2 in player 1's half, on the ground in front
 *                  of player 1, B: the co-star's shot through player 1's
 *                  camera (as before)
 * MP_DEBUG_STARBITS_LINE=dx: in phase A Wii Remote 2's pointer is at the
 * split line + dx (x = half the screen's width + dx): from x = 416 on it is
 * player 2's half (screenpos.cpp's halfAt), left of it player 1's.
 * Logs: `starbits shot` (start, goal, where the bit is, every 4 frames for
 * 24 frames after each shot), `starbits depth` (the world position under
 * the pointer from the depth read in its half, and how far from the point
 * aimed at), `starbits bit` (the dropped bit: count, position, distance
 * from each player, going to a player, dead). starbits.cpp logs `star bit
 * ... goes to player 2` and `player 2 shoots a star bit from ... at ...`.
 *
 * MP_DEBUG_STARBITS_FEED (instead of the phases; EggStarGalaxy with
 * MP_DEBUG_SCENARIO=2 has a Hungry Luma): the Hungry Luma nearest player 1
 * is made hungry (as its talk does); from t=1200 player 1 is held 200
 * beside it and player 2 300 on its other side; from t=1300 the pointer of Wii
 * Remote MP_DEBUG_STARBITS_FEED_WHO (default 2) is on the Luma in that
 * player's half with B held. `feed` lines every 20 frames: bits the Luma
 * still wants, the count, its "near" and "pointed" counters, who feeds.
 * Fed by Wii Remote 2: `wants` and `count` fall together, `p2 feeds 1`.
 * Ends at t=1600 (`test done: feed`).
 * MP_DEBUG_STARBITS_FEED_HIDE=d: player 1 is held d units before the Luma
 * on the line from player 2's camera instead, so Wii Remote 2's pointer
 * rests on Mario's body: the Luma is not fed (`p2 feeds 0`, `wants` and
 * `count` stay), as with Wii Remote 1's pointer on something in front.
 * Each `feed` line is followed by a `feed t=N layouts` line: the pointer
 * guidance's parts shown (frame 1, frame 2, text) and the half it was drawn
 * in (-1: whole screen; 2: each player's parts in their own half), the
 * meter (alive, the Wii Remote it follows), the half its counter was drawn
 * in (-1: whole screen), the screen: split (0 or 1), both halves every
 * frame (1: 60 fps, 0: 30 fps), one screen ("When close: One screen" in
 * effect), and whose the guidance's last text request was (`text of
 * player N`).
 * The text ("Aim at the Luma and press B") shows about 30 frames after the
 * feeder's pointer is on the screen and hides itself 240 frames after (the
 * game's time-out), so it is judged at t=1400.
 * MP_DEBUG_STARBITS_FEED_P1_AWAY=d: player 2 is held 200 from the Luma
 * (near it), player 1 d away (not near). With _WHO=1: Wii Remote 1 feeds,
 * and the meter is still player 1's (`feed t=1300: player 1 near 0, player
 * 2 near 1`, then `meter 1 follows Wii Remote 1`). With _WHO=2 and _OFF:
 * the guidance stays player 2's after Wii Remote 2 leaves the screen
 * (player 2 is the only one near): its "2P" frame in player 2's half.
 * MP_DEBUG_STARBITS_FEED_OFF=t: from t on the feeding Wii Remote's pointer
 * is off the screen (its "point at the screen" guidance shows). With _WHO=2
 * and no _P1_AWAY player 1 is the nearer player: once nobody points at the
 * Luma its guidance is player 1's (Wii Remote 1's frame in player 1's half),
 * not player 2's who fed it last.
 * MP_DEBUG_STARBITS_FEED_ONE_SCREEN: the setting "When close: One screen" is
 * turned on at t=1100 (the players stand 500 apart: one picture). Goes with
 * -D MP_DEBUG_SPLIT=0 (split off) and =1 (30 fps) as well, which need
 * nothing here.
 */
#include "kamek.h"
#include "mp.hpp"

#ifdef MP_DEBUG
#ifndef MP_DEBUG_STARBITS
void mpDebugStarbitsFrame(MpState*) {
}

void mpDebugStarbitsInput() {
}
#else
#include "Game/LiveActor/AllLiveActorGroup.hpp"
#include "Game/LiveActor/LiveActorGroup.hpp"
#include "Game/MapObj/StarPiece.hpp"
#include "Game/MapObj/StarPieceDirector.hpp"
#include "Game/LiveActor/Spine.hpp"
#include "Game/NPC/TalkMessageCtrl.hpp"
#include "Game/NPC/TicoFat.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Screen/StarPointerController.hpp"
#include "Game/Screen/StarPointerDirector.hpp"
#include "Game/Screen/StarPointerGuidance.hpp"
#include "Game/Screen/FullnessMeter.hpp"
#include "Game/Util/CameraUtil.hpp"
#include "Game/Util/EventUtil.hpp"
#include "Game/Util/LayoutUtil.hpp"
#include "Game/Util/LiveActorUtil.hpp"
#include "Game/Util/MathUtil.hpp"
#include "Game/Util/ScreenUtil.hpp"
#include "Game/Util/StarPointerUtil.hpp"
#include <revolution/os.h>

#ifndef MP_DEBUG_STARBITS_X
#define MP_DEBUG_STARBITS_X -5385.0f
#define MP_DEBUG_STARBITS_Y -11909.0f
#define MP_DEBUG_STARBITS_Z -17570.0f
#endif
#define KPAD_B 0x0400

// The phase at t: 'A'..'F', or 0.
static char phase(u32 t) {
    if (t >= 1260 && t < 1400) {
        return 'A';
    }
    if (t >= 1420 && t < 1600) {
        return 'B';
    }
    if (t >= 1620 && t < 1760) {
        return 'C';
    }
    if (t >= 1780 && t < 1960) {
        return 'D';
    }
    if (t >= 1980 && t < 2140) {
        return 'E';
    }
    if (t >= 2160 && t < 2300) {
        return 'F';
    }
    return 0;
}

// The pointer used in a phase (0 or 1), the player whose ground or bit it
// aims at, and the half it points in.
static s32 phaseChannel(char p) {
    return (p == 'A' || p == 'B' || p == 'F') ? 1 : 0;
}

static bool phaseAtPlayer2(char p) {
    return p == 'A' || p == 'B' || p == 'E';
}

static bool phaseShoots(char p) {
    return p == 'A' || p == 'C' || p == 'F';
}

// A point on the ground in front of a player and to the right, as their
// half's camera sees it (the camera's directions, level), so that the
// player is not in the way.
static void frontOf(TVec3f* out, MarioActor* player, bool player2, f32 distance) {
    TVec3f forward, side, up;

    if (player2) {
        mpUsePlayer2View();
    }
    forward = MR::getCamZdir();
    side = MR::getCamXdir();
    if (player2) {
        mpUsePlayer1View();
    }
    up = -player->getAirGravityVec();
    forward -= up * forward.dot(up);
    MR::normalizeOrZero(&forward);
    out->set(player->mPosition);
    *out += forward * (distance * 0.3f);
    *out += side * (distance * 0.6f);
}

static void logShot(MpDebug* debug, u32 t) {
    StarPiece* piece = static_cast< StarPiece* >(debug->starbitsShot);
    u32 age = t - debug->starbitsShotFrame;

    if (piece == nullptr || age > 24 || age % 4 != 0) {
        return;
    }
    OSReport("[mp] starbits shot t=%u +%u: start (%d %d %d) goal (%d %d %d) bit (%d %d %d) dead %d p2shot %d\n", t, age,
             (int)piece->_A8.x, (int)piece->_A8.y, (int)piece->_A8.z, (int)piece->_B4.x, (int)piece->_B4.y,
             (int)piece->_B4.z, (int)piece->mPosition.x, (int)piece->mPosition.y, (int)piece->mPosition.z,
             MR::isDead(piece), *reinterpret_cast< u32* >(&piece->_A4) == 0x7FC0B1D2);
}

#ifdef MP_DEBUG_STARBITS_FEED
#ifndef MP_DEBUG_STARBITS_FEED_WHO
#define MP_DEBUG_STARBITS_FEED_WHO 2
#endif
// The Luma's class: TicoFat (0x805A076C), or another with
// MP_DEBUG_STARBITS_FEED_VTABLE (the Comet Observatory's TicoGalaxy: 0x805A09A4).
#ifdef MP_DEBUG_STARBITS_FEED_VTABLE
#define TICO_FAT_VTABLE MP_DEBUG_STARBITS_FEED_VTABLE
#else
#define TICO_FAT_VTABLE 0x805A076C
#endif

static void feedFrame(MpState* state) {
    MpDebug* debug = &state->debug;
    u32 t = debug->stageFrames;
    MarioActor* p1 = state->player1;
    MarioActor* p2 = state->player2;
    TicoFat* luma = static_cast< TicoFat* >(debug->starbitsBit);
    bool player2Feeds = MP_DEBUG_STARBITS_FEED_WHO == 2;
    TVec3f forward, side, spot;
    TVec2f screen;
    bool onScreen;

    debug->pointerAimSet = false;
    if (p1 == nullptr || p2 == nullptr) {
        return;
    }
    if (t == 1100) {
        AllLiveActorGroup* group = MR::getAllLiveActorGroup();
        f32 best = 0.0f;
        MR::addStarPiece(50);
        for (s32 i = 0; i < group->getObjNum(); i++) {
            LiveActor* actor = group->getActor(i);
            f32 distance = actor->mPosition.squared(p1->mPosition);
            if (*reinterpret_cast< u32* >(actor) == TICO_FAT_VTABLE && (luma == nullptr || distance < best)) {
                luma = static_cast< TicoFat* >(actor);
                best = distance;
            }
        }
        debug->starbitsBit = luma;
#ifdef MP_DEBUG_STARBITS_FEED_ONE_SCREEN
        state->settings.together = 1;
#endif
        if (luma == nullptr) {
            OSReport("[mp] feed t=1100: no Hungry Luma in this scenario\n");
        } else {
            OSReport("[mp] feed t=1100: Hungry Luma at (%d %d %d) wants %ld, count %ld, dead %d\n", (int)luma->mPosition.x,
                     (int)luma->mPosition.y, (int)luma->mPosition.z, luma->_1E0, MR::getStarPieceNum(), MR::isDead(luma));
            if (MR::isDead(luma)) {
                luma->appear();  // (it appears with the story)
            }
        }
    }
    if (t == 1600) {
        mpDebugTestDone("feed");
    }
    if (luma == nullptr || t < 1200 || state->player2Parked) {
        return;
    }
    luma->mStartEat = true;
    state->landingFrames = 0;
    // The players on the ground on either side of the Luma, at spots that do
    // not depend on a camera: player 2 300 from it, player 1 200. Each
    // camera then rests behind its standing player with the Luma in the
    // picture. (Placed by player 2's camera, 700 back, player 2 ended up
    // behind the planet's horizon: the Luma was fed through the hill.)
    {
        TVec3f up = -p1->getAirGravityVec();

        side.set(up.y, -up.x, 0.0f);  // any direction across "up"
        if (side.squared() < 0.01f) {
            side.set(0.0f, up.z, -up.y);
        }
        side.setLength(1.0f);
        forward = up;  // (not used below)
    }
    spot = luma->mPosition;
#ifdef MP_DEBUG_STARBITS_FEED_P1_AWAY
    spot -= side * 200.0f;  // player 2 near the Luma, player 1 away from it
#else
    spot -= side * 300.0f;
#endif
    mpWarpPlayer(p2, spot);
    spot = luma->mPosition;
#ifdef MP_DEBUG_STARBITS_FEED_P1_AWAY
    spot += side * MP_DEBUG_STARBITS_FEED_P1_AWAY;
    if (t == 1300) {
        MpPlayerScope saved;
        bool near1 = luma->_16C->isNearPlayer(-1.0f);
        bool near2;

        mpEnterPlayer2(&saved);
        near2 = luma->_16C->isNearPlayer(-1.0f);
        mpLeavePlayer2(&saved);
        OSReport("[mp] feed t=1300: player 1 near %d, player 2 near %d\n", near1, near2);
    }
#else
    spot += side * 200.0f;
#endif
#ifdef MP_DEBUG_STARBITS_FEED_HIDE
    // Player 1's body between player 2's camera and the Luma instead: this
    // far before the Luma on the line from that camera (the pointer then
    // rests on Mario, in front of the Luma).
    {
        const f32(*view)[4] = state->split.p2View;
        TVec3f eye(-(view[0][0] * view[0][3] + view[1][0] * view[1][3] + view[2][0] * view[2][3]),
                   -(view[0][1] * view[0][3] + view[1][1] * view[1][3] + view[2][1] * view[2][3]),
                   -(view[0][2] * view[0][3] + view[1][2] * view[1][3] + view[2][2] * view[2][3]));
        TVec3f line = eye - luma->mPosition;

        line.setLength(MP_DEBUG_STARBITS_FEED_HIDE);
        spot = luma->mPosition + line;
        spot += p1->getAirGravityVec() * 80.0f;  // his middle on the line
    }
#endif
    mpWarpPlayer(p1, spot);
    if (t < 1300) {
        return;
    }
    // (30 fps split: after a frame that drew player 2's half the
    // CameraContext still holds player 2's view until the update starts.)
    mpUsePlayer1View();
    if (player2Feeds) {
        mpUsePlayer2View();
    }
    onScreen = MR::calcScreenPosition(&screen, luma->mPosition);
    if (player2Feeds) {
        mpUsePlayer1View();
    }
    debug->pointerAim[0] = screen.x;
    debug->pointerAim[1] = screen.y;
    debug->pointerAimSet = true;
    debug->starbitsChannel = MP_DEBUG_STARBITS_FEED_WHO - 1;
    debug->starbitsAim1Set = false;
    if (t % 20 == 0) {
        OSReport("[mp] feed t=%u: wants %ld, count %ld, near %ld pointed %ld | Wii Remote %d at (%d %d) on screen %d half %d | p2 feeds %d | nrv %p\n",
                 t, luma->_1E0, MR::getStarPieceNum(), luma->_174, luma->_178, MP_DEBUG_STARBITS_FEED_WHO, (int)screen.x,
                 (int)screen.y, onScreen, mpPointerHalf(MP_DEBUG_STARBITS_FEED_WHO - 1), state->feedPlayer2,
                 luma->mSpine->getCurrentNerve());
        StarPointerGuidance* guidance = StarPointerFunction::getStarPointerDirector()->mGuidance;
        OSReport("[mp] feed t=%u layouts: guidance frame1 %d frame2 %d text %d drawn in half %d | meter %d follows Wii Remote %d, counter drawn in half %d | split %d 60 fps %d one screen %d | text of player %d\n",
                 t, guidance->isExistFrame1P(), guidance->isExistFrame2P(), guidance->isExistGuidance(),
                 debug->guidanceHalf, !MR::isDead(luma->mMeter), state->feedHalf + 1, debug->counterHalf,
                 state->split.active, state->split.everyFrame, state->split.together, (state->guidanceBy & 2) ? 2 : 1);
    }
}
#endif

// Before the update.
void mpDebugStarbitsFrame(MpState* state) {
#ifdef MP_DEBUG_STARBITS_FEED
    feedFrame(state);
}

static void phasesFrame(MpState* state) {
#endif
    MpDebug* debug = &state->debug;
    u32 t = debug->stageFrames;
    MarioActor* p1 = state->player1;
    MarioActor* p2 = state->player2;
    char p = phase(t);
    bool atPlayer2 = phaseAtPlayer2(p);
    MarioActor* who = atPlayer2 ? p2 : p1;
    StarPiece* bit = static_cast< StarPiece* >(debug->starbitsBit);
    TVec3f aim;
    TVec2f screen;

    debug->pointerAimSet = false;
    if (p1 == nullptr || p2 == nullptr) {
        return;
    }
    if (t == 1100) {
        MR::addStarPiece(50);
        mpWarpPlayer(p2, TVec3f(MP_DEBUG_STARBITS_X, MP_DEBUG_STARBITS_Y, MP_DEBUG_STARBITS_Z));
        state->landingFrames = 0;  // flyin.cpp would put player 2 back beside player 1
        OSReport("[mp] starbits t=1100: 50 star bits (count %ld), player 2 put at (%d %d %d)\n", MR::getStarPieceNum(),
                 (int)MP_DEBUG_STARBITS_X, (int)MP_DEBUG_STARBITS_Y, (int)MP_DEBUG_STARBITS_Z);
    }
    if (t == 2320) {
        mpDebugTestDone("starbits");
    }
    logShot(debug, t);
    if (p == 0 || state->player2Parked || !state->split.active) {
        return;
    }
    // A bit dropped in front of the player at the start of B, D, E.
    if (!phaseShoots(p) && (t == 1420 || t == 1780 || t == 1980)) {
        bit = static_cast< StarPiece* >(MR::getStarPieceDirector()->getDeadActor());
        debug->starbitsBit = bit;
        if (bit != nullptr) {
            frontOf(&aim, who, atPlayer2, 400.0f);
            aim -= who->getAirGravityVec() * 150.0f;
            bit->launch(aim, 0.0f, 0.0f, true, false);
            OSReport("[mp] starbits t=%u phase %c: a bit dropped at (%d %d %d), %d from p1, %d from p2, count %ld\n", t, p,
                     (int)aim.x, (int)aim.y, (int)aim.z, (int)aim.distance(p1->mPosition),
                     (int)aim.distance(p2->mPosition), MR::getStarPieceNum());
        }
    }
    if (phaseShoots(p)) {
        frontOf(&aim, who, atPlayer2, 500.0f);
    } else if (bit != nullptr && !MR::isDead(bit)) {
        aim = bit->mPosition;
    } else {
        aim = who->mPosition;
    }
    // Where the aim shows in the half the pointer is put in (A, B, E:
    // player 2's half; C, D, F: player 1's).
    if (atPlayer2) {
        mpUsePlayer2View();
    }
    MR::calcScreenPosition(&screen, aim);
    if (atPlayer2) {
        mpUsePlayer1View();
    }
#ifdef MP_DEBUG_STARBITS_LINE
    // Phase A with Wii Remote 2's pointer on the split line (+ dx).
    if (p == 'A') {
        screen.x = MR::getScreenWidth() * 0.5f + MP_DEBUG_STARBITS_LINE;
    }
#endif
    debug->pointerAim[0] = screen.x;
    debug->pointerAim[1] = screen.y;
    debug->pointerAimSet = true;
    debug->starbitsChannel = phaseChannel(p);
    // Phase A: Wii Remote 1's pointer too, on the ground beside player 1
    // in player 1's half (no B): both depths read in the same frames, each
    // after its own half.
    debug->starbitsAim1Set = p == 'A';
    if (p == 'A') {
        TVec3f aim1;
        TVec2f screen1;
        frontOf(&aim1, p1, false, 500.0f);
        MR::calcScreenPosition(&screen1, aim1);
        debug->starbitsAim1[0] = screen1.x;
        debug->starbitsAim1[1] = screen1.y;
        if (t % 10 == 0) {
            const TVec3f* world1 = MR::getStarPointerWorldPosUsingDepth(0);
            OSReport("[mp] starbits depth t=%u phase A: Wii Remote 1 at (%d %d) half %d read %d, depth world (%d %d %d), %d from the aim (%d %d %d)\n",
                     t, (int)screen1.x, (int)screen1.y, mpPointerHalf(0), state->pointerReadHalf[0], (int)world1->x,
                     (int)world1->y, (int)world1->z, (int)world1->distance(aim1), (int)aim1.x, (int)aim1.y, (int)aim1.z);
        }
    }
    if (t % 10 == 0) {
        s32 channel = debug->starbitsChannel;
        const TVec3f* world = MR::getStarPointerWorldPosUsingDepth(channel);
        OSReport("[mp] starbits depth t=%u phase %c: Wii Remote %d at (%d %d) half %d read %d, depth world (%d %d %d), %d from the aim (%d %d %d)\n",
                 t, p, channel + 1, (int)screen.x, (int)screen.y, mpPointerHalf(channel), state->pointerReadHalf[channel],
                 (int)world->x, (int)world->y, (int)world->z, (int)world->distance(aim), (int)aim.x, (int)aim.y, (int)aim.z);
        if (bit != nullptr && !phaseShoots(p)) {
            OSReport("[mp] starbits bit t=%u phase %c: count %ld, bit (%d %d %d) %d from p1, %d from p2, to a player %d, dead %d\n", t,
                     p, MR::getStarPieceNum(), (int)bit->mPosition.x, (int)bit->mPosition.y, (int)bit->mPosition.z,
                     (int)bit->mPosition.distance(p1->_2A0), (int)bit->mPosition.distance(p2->_2A0),
                     bit->mFlags.isGoToPlayer, MR::isDead(bit));
        }
        if (p == 'A' && t % 30 == 0) {
            mpUsePlayer2View();
            OSReport("[mp] starbits t=%u: player 2 at (%d %d %d), player 2's camera at (%d %d %d), player 1 at (%d %d %d)\n", t,
                     (int)p2->mPosition.x, (int)p2->mPosition.y, (int)p2->mPosition.z, (int)MR::getCamPos().x,
                     (int)MR::getCamPos().y, (int)MR::getCamPos().z, (int)p1->mPosition.x, (int)p1->mPosition.y,
                     (int)p1->mPosition.z);
            mpUsePlayer1View();
        }
        if (p == 'C' && t % 30 == 0) {
            OSReport("[mp] starbits t=%u: player 1's camera at (%d %d %d)\n", t, (int)MR::getCamPos().x,
                     (int)MR::getCamPos().y, (int)MR::getCamPos().z);
        }
    }
}

// After the Wii Remotes are read and the pointers updated from them: the
// phase's pointer at the aim (the other off screen), B in the shooting
// phases (the shot takes the director's first dead bit this frame).
void mpDebugStarbitsInput() {
    MpState* state = mpState();
    MpDebug* debug = &state->debug;
    u32 t = debug->stageFrames;
    StarPointerDirector* director = StarPointerFunction::getStarPointerDirector();

    if (state->player2 == nullptr || !debug->pointerAimSet) {
        return;
    }
    for (s32 channel = 0; channel < 2; channel++) {
        StarPointerController* c = &director->mControllers[channel];
        if (channel == debug->starbitsChannel) {
            c->mInfo.mPos.x = debug->pointerAim[0];
            c->mInfo.mPos.y = debug->pointerAim[1];
            c->mInfo.mInScreen = true;
        } else if (debug->starbitsAim1Set) {
            c->mInfo.mPos.x = debug->starbitsAim1[0];
            c->mInfo.mPos.y = debug->starbitsAim1[1];
            c->mInfo.mInScreen = true;
        } else {
            c->mInfo.mPos.x = 4.0f;
            c->mInfo.mPos.y = 4.0f;
            c->mInfo.mInScreen = false;
        }
    }
#ifdef MP_DEBUG_STARBITS_FEED
#ifdef MP_DEBUG_STARBITS_FEED_OFF
    if (t >= MP_DEBUG_STARBITS_FEED_OFF) {
        StarPointerController* c = &director->mControllers[debug->starbitsChannel];
        c->mInfo.mPos.x = 4.0f;
        c->mInfo.mPos.y = 4.0f;
        c->mInfo.mInScreen = false;
    }
#endif
    {
        u32* held = mpPadButtons(debug->starbitsChannel);  // B held on the feeding Wii Remote
        if (held != nullptr) {
            held[1] |= KPAD_B;
        }
        return;
    }
#endif
    if (phaseShoots(phase(t)) && t % 40 >= 20 && t % 40 < 24) {
        u32* words = mpPadButtons(debug->starbitsChannel);
        if (words != nullptr) {
            words[1] |= KPAD_B;
            if (t % 40 == 20) {
                words[2] |= KPAD_B;
                debug->starbitsShot = MR::getStarPieceDirector()->getDeadActor();
                debug->starbitsShotFrame = t;
            }
        }
    }
}
#endif
#endif
