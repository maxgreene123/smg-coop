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
 * Logs: `starbits shot` (start, goal, where the bit is, every 4 frames for
 * 24 frames after each shot), `starbits depth` (the world position under
 * the pointer from the depth read in its half, and how far from the point
 * aimed at), `starbits bit` (the dropped bit: count, position, distance
 * from each player, going to a player, dead). starbits.cpp logs `star bit
 * ... goes to player 2` and `player 2 shoots a star bit from ... at ...`.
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
#include "Game/LiveActor/LiveActorGroup.hpp"
#include "Game/MapObj/StarPiece.hpp"
#include "Game/MapObj/StarPieceDirector.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Screen/StarPointerController.hpp"
#include "Game/Screen/StarPointerDirector.hpp"
#include "Game/Util/CameraUtil.hpp"
#include "Game/Util/EventUtil.hpp"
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

// Before the update.
void mpDebugStarbitsFrame(MpState* state) {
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
