/* Star bits for player 2: Wii Remote 2 shoots and collects them for
 * player 2, from player 2's half.
 *
 * The game has two star bit shooters, one per Wii Remote (the second for
 * the co-star). Each frame a shooter aims at the world point under its
 * pointer (the depth read back from the picture: screenpos.cpp reads it
 * per half), clamped around "the player", and B throws a bit from the
 * camera's position. Loose bits ask whether either pointer is on them
 * (within reach of "the player") and fly to "the player". So Wii Remote 2
 * shot and collected through player 1's camera, for Mario. Here:
 *   - Wii Remote 2's shooter, while its pointer is in player 2's half, runs
 *     with player 2's view in the CameraContext (the camera's position and
 *     directions, the half for screen positions) and player 2 as "the
 *     player" (Wii Remotes not swapped: the shooter reads Wii Remote 2
 *     itself). The bit it throws is marked as player 2's, and its flight
 *     (the Throw nerve) runs the same way: player 2's gravity, its hits
 *     turned on once past player 2. Wii Remote 2's pointer in player 1's
 *     half: as before (the co-star's shot through player 1's camera);
 *   - a loose bit within reach of player 1 under Wii Remote 1's pointer
 *     goes to player 1; one within reach of player 2 under Wii Remote 2's
 *     pointer (seen through the camera of the half that pointer is in,
 *     costar.cpp) goes to player 2: marked by its target sensor (player 2's
 *     body; a spin by player 2 sets it to player 2's sensor too), its
 *     flight and the end of it (ToTarget, ToPlayerEnd) run with player 2 as
 *     "the player". A bit player 2 touches is marked as well. The count is
 *     shared (the game's).
 *   - a Hungry Luma (TicoFat, TicoGalaxy) in feeding mode (player 1 near
 *     it, or in its guidance area) reads Wii Remote 1's pointer and B.
 *     Wii Remote 2's pointer on it counts too (through the camera of the
 *     half it is in), and then Wii Remote 2's B feeds; the bit flies from
 *     player 2's camera when that pointer is in player 2's half. The Luma's
 *     feeder (Wii Remote 2 fed it last, or player 2 is the nearer player)
 *     is player 2: the meter follows Wii Remote 2's pointer and its counter
 *     is drawn in player 2's half. Its pointer guidance goes to the player
 *     the game's rule picks now (the Wii Remote on it, else the nearer
 *     player); player 2's is Wii Remote 2's: "Aim at the Luma and press B"
 *     while it points at the screen, its "point at the screen" frame while
 *     it does not, both in player 2's half.
 * Without player 2 in play, all as the game does.
 */
#include "kamek.h"
#include "mp.hpp"
#include "Game/LiveActor/HitSensor.hpp"
#include "Game/LiveActor/Spine.hpp"
#include "Game/MapObj/StarPiece.hpp"
#include "Game/MapObj/StarPieceDirector.hpp"
#include "Game/NPC/TalkMessageCtrl.hpp"
#include "Game/NPC/TicoFat.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Screen/FullnessMeter.hpp"
#include "Game/Screen/StarPointerController.hpp"
#include "Game/Screen/StarPointerDirector.hpp"
#include "Game/Screen/StarPointerGuidance.hpp"
#include "Game/Screen/StarPointerTarget.hpp"
#include "Game/Util/EventUtil.hpp"
#include "Game/Util/GamePadUtil.hpp"
#include "Game/Util/ObjUtil.hpp"
#include "Game/Util/PlayerUtil.hpp"
#include "Game/Util/StarPointerUtil.hpp"
#include <revolution/os.h>

#define PLAYER2_SHOT 0x7FC0B1D2  // StarPiece::_A4 (written by a throw, never read): thrown by player 2
#define REACH 225000000.0f       // StarPiece::tryGotJudge: 15000 units, squared
#define WEAK "\x8E\xE3"          // the rumble "weak" (Shift-JIS, as the game's own strings)

static inline bool isPlayer2Shot(const StarPiece* piece) {
    return *reinterpret_cast< const u32* >(&piece->_A4) == PLAYER2_SHOT;
}

// Going to player 2 (flying there, or shrinking into them).
static inline bool isForPlayer2(const StarPiece* piece) {
    const HitSensor* sensor = piece->mTargetSensor;
    return sensor != nullptr && sensor->mHost == mpState()->player2;
}

static bool isNear(const TVec3f& center, const StarPiece* piece) {
    f32 x = center.x - piece->mPosition.x;
    f32 y = center.y - piece->mPosition.y;
    f32 z = center.z - piece->mPosition.z;
    return x * x + y * y + z * z <= REACH;
}

// Replaces StarPiece::tryGotJudge (a loose bit under a pointer flies to
// "the player"): each Wii Remote's pointer for its own player.
static void tryGotJudge(StarPiece* piece) {
    MarioActor* player2 = mpActivePlayer2();
    bool near1 = isNear(*MR::getPlayerCenterPos(), piece);
    bool near2 = player2 != nullptr && isNear(player2->_2A0, piece);
    bool pointed;

    if (!near1 && !near2 || !piece->mFlags._1) {
        piece->_C8 = -1;
        return;
    }
    piece->_C8 = (piece->_C8 + 91) % 90;
    if (piece->_C8 == 20) {
        piece->emitGettableEffect(4.0f);
    }
    if (piece->mGettableDelayCounter >= 0) {
        return;
    }
    if (player2 == nullptr) {
        pointed = MR::isStarPointerPointing1Por2P(piece, WEAK, false, false);
    } else {
        pointed = near1 && MR::isStarPointerPointing1P(piece, WEAK, false, false);
    }
    if (pointed) {
        piece->mTargetSensor = nullptr;
        piece->goToPlayer(TVec3f(piece->_8C));
        return;
    }
    if (near2 && MR::isStarPointerInScreen(1) && mpPlayer2Pointing(piece, WEAK, false)) {
        piece->goToPlayer(TVec3f(piece->_8C));
        piece->mTargetSensor = player2->getSensor("body");
#ifdef MP_DEBUG
        OSReport("[mp] star bit at (%d %d %d) goes to player 2, %d from player 2\n", (int)piece->mPosition.x,
                 (int)piece->mPosition.y, (int)piece->mPosition.z, (int)player2->_2A0.distance(piece->mPosition));
#endif
    }
}

kmBranch(0x8023F854, tryGotJudge);

// Replaces StarPiece::receiveOtherMsg's call of touchPlayer (a player
// touched a loose bit): in player 2's message scope, the bit is player
// 2's (it shrinks into them).
static void touchedBy(StarPiece* piece) {
    MarioActor* player2 = mpState()->player2;

    piece->mTargetSensor = mpState()->p2Context ? player2->getSensor("body") : nullptr;
    piece->touchPlayer();
}

kmCall(0x8023FE48, touchedBy);

// The three nerve execute functions below are two instructions each:
// "lwz r3, 0(r4)" (the spine's actor), "b StarPiece::exeX". The hooks
// replace the first; the second, at execute + 4, is exeX on the bit.
typedef void (*PieceExe)(StarPiece*);
#define EXE_TO_TARGET 0x802405B8      // -> StarPiece::exeToTarget
#define EXE_TO_PLAYER_END 0x802405A8  // -> StarPiece::exeToPlayerEnd
#define EXE_THROW 0x802405A0          // -> StarPiece::exeThrow

// A bit's nerve, with player 2 as "the player" (and, for player 2's shots,
// player 2's view) if it is player 2's: a shot (shot: the Throw nerve)
// thrown by player 2, else a bit going to player 2.
static void runPiece(Spine* spine, u32 exe, bool shot) {
    MpState* state = mpState();
    StarPiece* piece = static_cast< StarPiece* >(spine->mExecutor);
    MpPlayerScope saved;
    bool setView;

    if (!(shot ? isPlayer2Shot(piece) : isForPlayer2(piece)) || mpActivePlayer2() == nullptr) {
        reinterpret_cast< PieceExe >(exe)(piece);
        return;
    }
    setView = shot && !state->split.p2ViewSet;
    if (setView) {
        mpUsePlayer2View();
    }
    mpEnterPlayer2(&saved);
    reinterpret_cast< PieceExe >(exe)(piece);
    mpLeavePlayer2(&saved);
    if (setView) {
        mpUsePlayer1View();
    }
}

// Replace the execute functions of StarPiece's nerves ToTarget (flies to
// "the player" or a gift's receiver: a receiver is never player 2),
// ToPlayerEnd (shrinks into "the player") and Throw (a shot).
static void executeToTarget(const void*, Spine* spine) {
    runPiece(spine, EXE_TO_TARGET, false);
}

static void executeToPlayerEnd(const void*, Spine* spine) {
    runPiece(spine, EXE_TO_PLAYER_END, false);
}

static void executeThrow(const void*, Spine* spine) {
    runPiece(spine, EXE_THROW, true);
}

kmBranch(0x802405B4, executeToTarget);     // NrvStarPiece::HostTypeNrvToTarget::execute
kmBranch(0x802405A4, executeToPlayerEnd);  // NrvStarPiece::HostTypeNrvToPlayerEnd::execute
kmBranch(0x8024059C, executeThrow);        // NrvStarPiece::HostTypeNrvThrow::execute

// Replaces StarPieceShooter::control (vtable): Wii Remote 2's shooter, with
// its pointer in player 2's half, aims and throws through player 2's view
// for player 2.
static void shooterControl(StarPieceShooter* shooter) {
    MpState* state = mpState();
    MpPlayerScope saved;
    StarPiece* next;
    s32 count;

    if (shooter->_A0 != 1 || mpActivePlayer2() == nullptr || mpPointerHalf(1) != 1 || state->split.p2ViewSet) {
        shooter->StarPieceShooter::control();
        return;
    }
    // The bit a shot takes (StarPieceDirector::getDeadStarPiece's).
    next = static_cast< StarPiece* >(MR::getStarPieceDirector()->getDeadActor());
    count = MR::getStarPieceNum();
    mpUsePlayer2View();
    mpEnterPlayer2(&saved);
    state->p2Context = false;  // the shooter reads Wii Remote 2 by its channel
    shooter->StarPieceShooter::control();
    mpLeavePlayer2(&saved);
    mpUsePlayer1View();
    if (next != nullptr && MR::getStarPieceNum() < count) {
        *reinterpret_cast< u32* >(&next->_A4) = PLAYER2_SHOT;
#ifdef MP_DEBUG
        OSReport("[mp] player 2 shoots a star bit from (%d %d %d) at (%d %d %d)\n", (int)next->_A8.x, (int)next->_A8.y,
                 (int)next->_A8.z, (int)next->_B4.x, (int)next->_B4.y, (int)next->_B4.z);
#endif
    }
}

kmWritePointer(0x8058F518, shooterControl);

/* --- feeding a Hungry Luma with Wii Remote 2 ------------------------------ */

// After TicoFat::updatePointing's question "is Wii Remote 1's pointer on
// me?": Wii Remote 2's pointer on the Luma counts too.
#define NO_DEPTH 99999.0f       // (the game's own value for "do not check the depth")
#define POINTER_RADIUS 20.0f    // the pointer's own size, in pixels

// Wii Remote 2's pointer is on the Luma. Not the game's question
// (MR::isStarPointerPointing2P): that one says no while a Luma's meter
// shows (the pointer's "star bit target" mode counts Wii Remote 2's
// pointer out). The Luma's pointer target is asked itself, through the
// camera of the half the pointer is in. The depth under the pointer is
// checked as for Wii Remote 1: not while the Luma eats (it is the fed
// bits' on their way then), otherwise yes (a Luma behind a wall or a hill
// is not fed).
static bool pointer2OnLuma(const LiveActor* luma, bool eating) {
    const StarPointerController* controller = &StarPointerFunction::getStarPointerDirector()->mControllers[1];
    f32 depth = NO_DEPTH;
    bool other, pointed;

    if (luma->mStarPointerTarget == nullptr || !controller->isInScreen()) {
        return false;
    }
    if (!eating) {
        if (!mpPointer2DepthRead()) {
            return false;
        }
        depth = controller->getViewDistZ();
    }
    other = mpPointerHalf(1) != mpState()->split.pointerHalf;
    if (other) {
        mpPointerCamera(1);
    }
    pointed = luma->mStarPointerTarget->isPointing(controller->mPastInfo.mPos, depth, POINTER_RADIUS);
    if (other) {
        mpPointerCamera(0);
    }
    return pointed;
}

static bool lumaPointed(const LiveActor* luma, bool player1Points, bool eating) {
    MpState* state = mpState();

    state->feedPlayer2 = !player1Points && mpActivePlayer2() != nullptr && pointer2OnLuma(luma, eating);
    if (state->feedPlayer2 || player1Points) {
        state->feedLuma = luma;
        state->feedLumaBy2 = state->feedPlayer2;
    }
    return player1Points || state->feedPlayer2;
}

// Replaces TicoFat::updatePointing's call of
// MR::isStarPointerPointing1PWithoutCheckZ (while eating)...
static bool lumaPointedEating(const LiveActor* luma, const char* strength, bool touch, bool noShoot) {
    return lumaPointed(luma, MR::isStarPointerPointing1PWithoutCheckZ(luma, strength, touch, noShoot), true);
}

// ... and of MR::isStarPointerPointing (otherwise).
static bool lumaPointedWaiting(const LiveActor* luma, s32 channel, bool touch, const char* strength) {
    return lumaPointed(luma, MR::isStarPointerPointing(luma, channel, touch, strength), false);
}

kmCall(0x802908B4, lumaPointedEating);
kmCall(0x802908CC, lumaPointedWaiting);

// Replaces TicoFat::control's MR::testCorePadButtonB(0): the B of the Wii
// Remote that points.
static bool feederButtonB(s32 channel) {
    if (mpState()->feedPlayer2) {
        return (mpPadHold(1) & KPAD_B) != 0;
    }
    return MR::testCorePadButtonB(channel);
}

kmCall(0x8028FD7C, feederButtonB);

// Replaces TicoFat::shootStarPiece's and TicoGalaxy::shootStarPiece's call
// of MR::giftStarPieceToTarget: the bit starts beside the camera, player
// 2's when Wii Remote 2 feeds from player 2's half.
static bool giftFromFeeder(HitSensor* mouth, u32 count) {
    MpState* state = mpState();
    bool view = state->feedPlayer2 && mpPointerHalf(1) == 1 && !state->split.p2ViewSet;
    bool context = state->p2Context;
    bool given;

    if (view) {
        mpUsePlayer2View();
    }
    // (The feed's sound comes from the feeder's Wii Remote: input.cpp sends
    // the speaker sounds of player 2's context to Wii Remote 2.)
    state->p2Context = context || state->feedPlayer2;
    given = MR::giftStarPieceToTarget(mouth, count);
    state->p2Context = context;
    if (view) {
        mpUsePlayer1View();
    }
    return given;
}

kmCall(0x80290270, giftFromFeeder);  // TicoFat::shootStarPiece
kmCall(0x80291BA8, giftFromFeeder);  // TicoGalaxy::shootStarPiece

// Replaces the Hungry Lumas' calls of MR::tryRumblePadVeryWeak(this, 0) (a
// bit leaves for the Luma, a bit arrives): the Wii Remote that feeds.
static bool rumbleFeeder(const void* luma, s32) {
    return MR::tryRumblePadVeryWeak(luma, mpState()->feedPlayer2 ? 1 : 0);
}

kmCall(0x80290290, rumbleFeeder);  // TicoFat::shootStarPiece
kmCall(0x80290328, rumbleFeeder);  // TicoFat::receiveStarPiece
kmCall(0x80291BC8, rumbleFeeder);  // TicoGalaxy::shootStarPiece

// Whether a Hungry Luma is player 2's. By its last pointer: Wii Remote 2
// was the last Wii Remote to point at it (with now: within its last 4
// frames, its "pointed" counter _178, which updatePointing sets after the
// guidance). Else by nearness, the game's rule for one player (its talk's
// "near"; talk.cpp lets either player near start its feeding): player 2 is
// near it and player 1 is not, or both are and player 2 is the nearer.
//   - its meter and counter (the feeder): the last pointer at any time;
//   - its pointer guidance (now): whom the game's rule picks now. (By the
//     last pointer, a Luma player 2 fed kept its guidance player 2's after
//     player 2 left and player 1 came, until Wii Remote 1 pointed at it.)
static bool lumaOfPlayer2(const TicoFat* luma, bool now) {
    const MpState* state = mpState();
    const MarioActor* player1 = state->player1;
    const MarioActor* player2 = mpActivePlayer2();
    MpPlayerScope saved;
    bool near1, near2;

    if (player2 == nullptr || player1 == nullptr) {
        return false;
    }
    if (state->feedLuma == luma && (!now || luma->_178 > 0)) {
        return state->feedLumaBy2;
    }
    near1 = luma->_16C->isNearPlayer(-1.0f);
    mpEnterPlayer2(&saved);
    near2 = luma->_16C->isNearPlayer(-1.0f);
    mpLeavePlayer2(&saved);
    if (near1 && near2) {
        return player2->mPosition.squared(luma->mPosition) < player1->mPosition.squared(luma->mPosition);
    }
    return near2;
}

// Replaces TicoFat::control's call of updateGuidance (its requests of Wii
// Remote 1's pointer guidance: the text "Aim at the Luma and press B" while
// Wii Remote 1 points at the screen, its "point at the screen" frame while
// it does not). The requests made in it are player 2's when the guidance
// is (requestGuidance1P below).
static void lumaGuidance(TicoFat* luma) {
    MpState* state = mpState();

    state->guidanceAsk2 = lumaOfPlayer2(luma, true);
    luma->updateGuidance();
    state->guidanceAsk2 = false;
}

kmCall(0x8028FCC8, lumaGuidance);  // TicoFat::control: updateGuidance

// Replaces StarPointerGuidance::request1PGuidance (every request of Wii
// Remote 1's guidance comes through it): the game's function written out,
// with the request's player. A request of player 2's (guidanceAsk2) is Wii
// Remote 2's: its "2P" frame while Wii Remote 2 points off the screen (the
// game's request for Wii Remote 2), the request's text while it points at
// the screen. (checkRequest1P shows the text while Wii Remote 1 points at
// the screen, else Wii Remote 1's frame: player 2's 1P request is made only
// while Wii Remote 2 points at the screen, and counts as on it there:
// pointerInScreen1P.) The text is drawn in the halves of the players who
// asked for it with their pointer on the screen (guidanceNew, then
// guidanceBy; cannon.cpp's drawGuidance): both, with each in a cannon.
static bool requestGuidance1P(StarPointerGuidance* guidance, const char* message, bool timeOut) {
    MpState* state = mpState();

    if (!MR::isConnectedWPad(0) || !MR::isStarPointerValid(0) && !MR::isStarPointerModeMarioLauncher()) {
        return false;
    }
    if (state->guidanceAsk2) {
        guidance->mIsActiveRequest2P = true;
        if (!MR::isStarPointerInScreen(1)) {
            return true;
        }
        state->guidanceNew |= 2;
    } else if (MR::isStarPointerInScreen(0)) {
        state->guidanceNew |= 1;
    }
    guidance->mGuidanceMessage = message != nullptr ? MR::getLayoutMessageDirect(message) : nullptr;
    guidance->mIsActiveRequest1P = true;
    guidance->mIsTimeOutEnabled = timeOut;
    return true;
}

kmBranch(0x80386AD0, requestGuidance1P);  // StarPointerGuidance::request1PGuidance

// Replaces StarPointerGuidance::checkRequest1P's MR::isStarPointerInScreen(0)
// (asked once a frame, only while a 1P request runs): a request of player
// 2's counts as in the screen (it was made only while Wii Remote 2 pointed
// there), so it shows the text, never Wii Remote 1's frame or its sound.
// The requests since the last look become the text's players.
static bool pointerInScreen1P(s32 channel) {
    MpState* state = mpState();

    state->guidanceBy = state->guidanceNew;
    state->guidanceNew = 0;
    return (state->guidanceBy & 2) || MR::isStarPointerInScreen(channel);
}

kmCall(0x803866B4, pointerInScreen1P);  // StarPointerGuidance::checkRequest1P

// Replaces FullnessMeter::control's "li r3, 0" (the meter follows Wii
// Remote 1's pointer): the pointer of the Luma's feeder, so the meter sits
// at Wii Remote 2's pointer, in player 2's half, while player 2 feeds. Its
// counter ("14/100") goes to the feeder's half too (banner.cpp).
static s32 meterChannel(const FullnessMeter* meter) {
    u8 half = lumaOfPlayer2(static_cast< const TicoFat* >(meter->mHost), false);

    mpState()->feedHalf = half;
    return half;
}

kmCall(0x803571C0, meterChannel);  // FullnessMeter::control: li r3, 0
