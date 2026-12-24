/* Player 2's camera: a second set of the game's own.
 *
 * The game has one camera, the stage's CameraDirector: it chooses a camera
 * by the player's place and state (camera areas, the ground's camera code,
 * swimming, flying, a pull star), runs event cameras over it (rides, poles,
 * launch stars, cannons, talks), reads the D-pad and C, and smooths the
 * result. All of it is about "the player" and draws from the stage's camera
 * data. Player 2 has a CameraDirector of their own (MpState::camera2) that
 * runs the same code on the same data with player 2 as "the player", so
 * Luigi's camera behaves as Mario's does everywhere. Until 2026-12-22
 * split.cpp worked out a chase camera of its own that imitated the game's
 * area by area.
 *   - Made with player 2 (mpCreatePlayer2Camera): its own cameras, camera
 *     men, target, smoothing, rails and shot; shared with the stage's: the
 *     camera data (chunks), registers and the shaker (camera shakes per
 *     half: split.cpp).
 *   - It moves right after the stage's (moveCameras, CameraDirector's
 *     vtable entry), in player 2's scope and with player 2's last view in
 *     the CameraContext, which has player 1's back afterwards. The view
 *     goes to MpSplit::p2View, the field of view to MpState::splitFovy;
 *     split.cpp swaps them in for player 2's half.
 *   - MR::getCameraDirector gives player 2's while the running code acts
 *     for player 2 (MpState::p2Camera: player 2's update, the logic and
 *     messages of what they are bound to, their talks). Every camera
 *     request of the game goes through it, so the pole, flight, cannon and
 *     talk cameras player 2 causes, their ends and resets, and the
 *     questions about them are player 2's own, and player 1's camera
 *     knows nothing of them.
 *   - It starts over (startOver) when player 2 comes into play and after a
 *     jump to another place (a respawn, a teleport): beside player 1 as
 *     player 1's camera stands, else behind player 2, as the game's does.
 */
#include "kamek.h"
#include "mp.hpp"
#include "Game/AreaObj/CubeCamera.hpp"
#include "Game/Camera/Camera.hpp"
#include "Game/Camera/CameraContext.hpp"
#include "Game/Camera/CameraCover.hpp"
#include "Game/Camera/CameraDirector.hpp"
#include "Game/Camera/CameraHolder.hpp"
#include "Game/Camera/CameraManEvent.hpp"
#include "Game/Camera/CameraManGame.hpp"
#include "Game/Camera/CameraManSubjective.hpp"
#include "Game/Camera/CameraParamChunk.hpp"
#include "Game/Camera/CameraParamChunkID.hpp"
#include "Game/Camera/CameraPoseParam.hpp"
#include "Game/Camera/CameraRailHolder.hpp"
#include "Game/Camera/CameraTargetHolder.hpp"
#include "Game/Camera/CameraTargetObj.hpp"
#include "Game/Camera/CameraViewInterpolator.hpp"
#include "Game/Camera/OnlyCamera.hpp"
#include "Game/Enemy/BegomanSpring.hpp"
#include "Game/Enemy/JumpGuarder.hpp"
#include "Game/MapObj/GCapture.hpp"
#include "Game/MapObj/MarioLauncher.hpp"
#include "Game/MapObj/WarpPod.hpp"
#include "Game/NPC/TalkMessageCtrl.hpp"
#include "Game/NPC/TicoFat.hpp"
#include "Game/Player/Mario.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Player/MarioWarp.hpp"
#include "Game/Scene/SceneObjHolder.hpp"
#include "Game/Util/AreaObjUtil.hpp"
#include "Game/Util/ActorCameraUtil.hpp"
#include "Game/Util/CameraUtil.hpp"
#include "Game/Util/DemoUtil.hpp"
#include "Game/Util/GravityUtil.hpp"
#include "Game/Util/MathUtil.hpp"
#include "Game/Util/MultiEventCamera.hpp"
#include <cstring>

#define CUT_DISTANCE 1500.0f     // player 2 moved this far at once (a teleport, a respawn): the camera starts over
#define BESIDE_DISTANCE 1500.0f  // player 1 is this near: ... as player 1's camera stands
#define SUBJECTIVE_CLOSE 1       // endSubjectiveCamera's argument up to this: at once, not eased
#define POD_DISTANCE 400.0f      // a player this near a warp pad stands on it

// Vtables of the rides that keep player 1's camera (mpEndRideCamera), and
// where they keep their camera's ActorCameraInfo.
#define VTABLE_FLUFF 0x805BA978
#define VTABLE_POLE 0x805BB430
#define VTABLE_SWING_ROPE 0x805BC454
#define VTABLE_TRAPEZE 0x805BCE3C
#define CAMERA_INFO_POLE 0xBC
#define CAMERA_INFO_SWING_ROPE 0xF4
#define CAMERA_INFO_TRAPEZE 0x104

CameraContext* mpCameraContext() {
    if (!MR::isExistSceneObj(SceneObj_CameraContext)) {
        return nullptr;
    }
    // (MR::getSceneObj< CameraContext >, without a copy of the template.)
    return static_cast< CameraContext* >(MR::getSceneObjHolder()->getObj(SceneObj_CameraContext));
}

// The stage's camera: player 1's.
static inline CameraDirector* camera1() {
    return static_cast< CameraDirector* >(MR::getSceneObjHolder()->getObj(SceneObj_CameraDirector));
}

// Replaces MR::getCameraDirector.
static CameraDirector* getCameraDirector() {
    const MpState* state = mpState();

    if (state->p2Camera && state->camera2 != nullptr) {
        return state->camera2;
    }
    return camera1();
}

kmBranch(0x8009B08C, getCameraDirector);

// Replaces the MR::getCameraDirector of MR::pauseOnCameraDirector and
// MR::pauseOffCameraDirector (a cutscene keeps the camera moving while the
// scene is held): the stage's always, which moves player 2's too
// (moveCameras). Player 2's transformation asks for it.
static CameraDirector* getCameraDirectorToPause() {
    return camera1();
}

kmCall(0x803C8990, getCameraDirectorToPause);
kmCall(0x803C89B4, getCameraDirectorToPause);

// Replaces CameraDirector::setTargetPlayer (every event camera's start and
// end points its camera at MarioHolder's player: player 1 during player 2's
// own update): player 2's camera films player 2.
static void setTargetPlayer(CameraDirector* director, const MarioActor* player) {
    const MpState* state = mpState();

    if (director == state->camera2) {
        player = state->player2;
    }
    director->mTargetHolder->set(player);
}

kmBranch(0x80099EA4, setTargetPlayer);

// A stage has made player 2 (player2.cpp): player 2's camera, as
// CameraDirector's constructor makes the stage's. Not made by that
// constructor: it would join the scene's update, and make a second screen
// cover and blur. (The cover hides a cut of player 1's camera behind the
// last picture, the whole screen; player 2's cuts go to a dummy.)
void mpCreatePlayer2Camera(MarioActor* player2) {
    CameraDirector* own = static_cast< CameraDirector* >(operator new(sizeof(CameraDirector)));

    memcpy(own, camera1(), sizeof(CameraDirector));
    own->mTargetObj = nullptr;
    own->mStack = new CameraDirector::CameraManStack();
    own->mOnlyCamera = new OnlyCamera("OnlyCamera2");
    own->mPoseParam1 = new CameraPoseParam();
    own->mHolder = new CameraHolder("CameraHolder2");
    own->mTargetHolder = new CameraTargetHolder();
    own->mViewInterpolator = new CameraViewInterpolator();
    own->mCover = static_cast< CameraCover* >(operator new(sizeof(CameraCover)));
    own->mCameraManGame = new CameraManGame(own->mHolder, own->mChunkHolder, "CameraManGame2");
    own->mCameraManEvent = new CameraManEvent(own->mHolder, own->mChunkHolder, "CameraManEvent2");
    own->mCameraManSubjective = new CameraManSubjective("CameraManSubjective2");
    // (A rail remembers how far along it the camera is: the haunted
    // corridor's camera, CameraTwistedPassage, moves on from there.)
    own->mRailHolder = new CameraRailHolder("CameraRailHolder2");
    // (Set by the game with a camera's first data only: without any, the
    // default camera would move by a pointer never set.)
    own->mCameraManGame->mCamera->mCameraMan = own->mCameraManGame;
    own->mEventNum = 0;
    own->mIsStartCameraActive = false;
    own->push(own->mCameraManGame);
    own->mCameraManSubjective->owned(own);
    own->setTargetPlayer(player2);
    mpState()->camera2 = own;
    mpState()->camera2Runs = false;
    mpState()->camera2Category = 1 << CubeCameraArea::ECategory_Normal;
}

// Player 2 lets go of what they were bound to because they respawn or sit
// out: the event cameras it started for them are over (nobody may end them
// any more; a springy enemy's next one would have been player 1's).
void mpEndPlayer2EventCameras() {
    CameraDirector* own = mpState()->camera2;

    if (own == nullptr) {
        return;
    }
    if (mpState()->flight2 != nullptr) {
        mpState()->flight2->_8 = -1;  // (MultiEventCamera::isEnd)
        mpState()->flight2 = nullptr;
    }
    while (own->mStack->mCount > 1) {
        own->pop();
    }
    for (s32 i = 0; i < NR_FIFO_ITEMS; i++) {
        own->mCameraManEvent->mItems[i].mFirst.mChunk = nullptr;
        own->mCameraManEvent->mItems[i].mSecond.mChunk = nullptr;
    }
    own->mCameraManEvent->mChunk = nullptr;
    own->mEventNum = 0;
    own->setTargetPlayer(mpState()->player2);
}

static inline bool isInEvent(const CameraDirector* own) {
    return own->getCurrentCameraMan() == own->mCameraManEvent;
}

// Player 1 lets go of a ride to respawn or to join a cutscene. The game has
// no such moment (its player dies, the stage starts again): the ride forgets
// its rider and nothing else, and these keep the camera. A dandelion puff
// went on filming the place where it burst; a pole and the two kinds of
// swing leave their own camera running.
void mpEndRideCamera(const LiveActor* ride) {
    MpState* state = mpState();
    bool player2 = state->p2Camera;
    u32 info;

    state->p2Camera = false;
    switch (*reinterpret_cast< const u32* >(ride)) {
    case VTABLE_FLUFF:
        camera1()->setTargetPlayer(state->player1);
        info = 0;
        break;
    case VTABLE_POLE:
        info = CAMERA_INFO_POLE;
        break;
    case VTABLE_SWING_ROPE:
        info = CAMERA_INFO_SWING_ROPE;
        break;
    case VTABLE_TRAPEZE:
        info = CAMERA_INFO_TRAPEZE;
        break;
    default:
        info = 0;
    }
    if (info != 0) {
        MR::endActorCamera(ride, *reinterpret_cast< ActorCameraInfo* const* >(reinterpret_cast< const u8* >(ride) + info), true);
    }
    state->p2Camera = player2;
}

// How far gravity at player 2's place points the way it does at player
// 1's: 1 the same, -1 the other way. Worked out, not asked of player 2: a
// player who was just moved has the old place's until their next update.
static f32 sameGravity(const MarioActor* player2, const MarioActor* player1) {
    TVec3f gravity2;
    TVec3f gravity1;

    MR::calcGravityVectorOrZero(player2, player2->mPosition, &gravity2, nullptr, 0);
    MR::calcGravityVectorOrZero(player1, player1->mPosition, &gravity1, nullptr, 0);
    return gravity2.dot(gravity1);
}

// Player 2's camera starts over: behind player 2 (the game's own reset);
// beside player 1 it takes the camera data player 1's has now (the last
// area's, the start's: player 2 did not walk through the areas that led
// here; without any of its own it takes player 1's from anywhere) and
// stands to player 2 as player 1's to player 1. The stage's start
// camera is over once its player has moved: a jump counts.
static void startOver(CameraDirector* own, const MarioActor* player2, bool jumped) {
    const MarioActor* player1 = mpState()->player1;
    const CameraDirector* stage = camera1();
    CameraManGame* man = own->mCameraManGame;
    const CameraManGame* man1 = stage->mCameraManGame;
    TVec3f apart = player2->mPosition - player1->mPosition;
    bool beside = apart.squared() < BESIDE_DISTANCE * BESIDE_DISTANCE &&
                  sameGravity(player2, player1) > 0.7f;

    if (!own->mIsSubjectiveCamera) {
        own->mIsStartSubjectiveCamera = false;
        own->mSubjectiveFrame = 0;
    }
    if (beside || man->mChunk == nullptr) {
        man->mChunk = man1->mChunk;
        if (man->mChunk != nullptr) {
            man->mCamera = own->mHolder->getCameraInner(man->mChunk->mCameraTypeIndex);
        }
    }
    if (beside) {
        own->mIsStartCameraActive = stage->mIsStartCameraActive;
        own->mStartTime = 0;  // (checkStartCondition: the stage's start camera ends as its player moves, but for the first 30 frames: they land)
        man->mIsStartPosActive = man1->mIsStartPosActive;
    }
    if (jumped) {
        own->started();
    }
    own->resetCameraMan();
    if (beside && !isInEvent(stage)) {
        man->mPoseParam->copyFrom(*man1->mPoseParam);
        man->mPoseParam->mPos += apart;
        man->mPoseParam->mWatchPos += apart;
    }
}

// Player 2's camera, one frame (CameraDirector::movement, but for the
// shaker and what only the stage's camera has). The CameraContext's view is
// player 2's from backLastMtx on.
static void moveCamera2(CameraDirector* own, const MarioActor* player2) {
    MpState* state = mpState();
    bool anew = !state->camera2Runs;
    bool jumped = false;

    // (Pipes and the like take a player far at once too, bound to them and
    // under event cameras that see to it.)
    if (!anew && !player2->_934 && !isInEvent(own)) {
        jumped = state->camera2Last.squared(player2->mPosition) > CUT_DISTANCE * CUT_DISTANCE;
        anew = state->split.together || jumped;
    }
    state->camera2Last.set(player2->mPosition);
    own->backLastMtx();
    own->mTargetHolder->movement();
    if (anew) {
        startOver(own, player2, jumped);
        mpLog("[mp] player 2's camera starts over: data %d, %d of 1000 along player 1's gravity\n", own->mCameraManGame->mChunk != nullptr,
              (int)(sameGravity(player2, state->player1) * 1000.0f));
    }
    own->getCurrentCameraMan()->mMatrix.set(MR::getCameraInvViewMtx());
    own->updateCameraMan();
    if (anew) {
        own->setInterpolation(0);  // (not eased from the old place into a camera area found here)
    }
    own->calcPose();
    own->createViewMtx();
    own->calcSubjective();
    own->checkStartCondition();
    own->checkEndOfEventCamera();
    own->mRequestCameraManReset = false;
    own->mRequestCameraLocalOffsetReset = false;
    state->camera2Runs = true;
}

#ifdef MP_DEBUG
// For the tests' logs: where player 2's camera is and looks.
static void describeCamera2(MpSplit* split, const MarioActor* player2, const CameraContext* context) {
    const TVec3f& gravity = player2->getAirGravityVec();
    TVec3f up = -gravity;
    TVec3f eye(context->mViewInv.mMtx[0][3], context->mViewInv.mMtx[1][3], context->mViewInv.mMtx[2][3]);
    TVec3f forward(-context->mViewInv.mMtx[0][2], -context->mViewInv.mMtx[1][2], -context->mViewInv.mMtx[2][2]);
    TVec3f offset = player2->mPosition + up * 120.0f - eye;
    f32 d = forward.dot(up);

    forward -= up * d;
    if (forward.squared() > 0.0001f) {
        forward.setLength(1.0f);
    }
    d = offset.dot(up);
    offset -= up * d;
    for (s32 i = 0; i < 3; i++) {
        split->p2Up[i] = context->mViewInv.mMtx[i][1];
        split->p2Forward[i] = (&forward.x)[i];
        split->p2Eye[i] = (&eye.x)[i];
        split->p2Target[i] = (&MR::getCameraWatchPos().x)[i];
    }
    split->p2Back = offset.length();
    split->p2Height = -d;
}

// For every test (tests/judge.sh looks for this line in all logs): outside
// an event camera player 2's camera films player 2 (or the dandelion puff
// that carries them: Fluff::receiveOtherMsg).
static void checkTarget(const CameraDirector* own, const MarioActor* player2) {
    const CameraTargetHolder* holder = own->mTargetHolder;

    if (!isInEvent(own) && !player2->_934 && (holder->mTarget != holder->mTargetPlayer || holder->mTargetPlayer->mActor != player2)) {
        OSReport("[mp] t=%u player 2's camera films something else\n", mpState()->debug.stageFrames);
    }
}

// Also for every test: whose camera is under an event camera, and whose
// films its own player outside one.
static void logEventCameras(const CameraDirector* stage, const CameraDirector* own) {
    MpState* state = mpState();
    u8 now = isInEvent(stage) | (stage->mTargetHolder->mTarget == stage->mTargetHolder->mTargetPlayer) << 2;

    if (own != nullptr) {
        now |= isInEvent(own) << 1 | (own->mTargetHolder->mTarget == own->mTargetHolder->mTargetPlayer) << 3;
    }
    if (now != state->debug.eventCameras) {
        state->debug.eventCameras = now;
        OSReport("[mp] t=%u event cameras: p1 %d p2 %d, films its player: p1 %d p2 %d\n", state->debug.stageFrames, now & 1,
                 now >> 1 & 1, now >> 2 & 1, now >> 3 & 1);
    }
}

// Also for every test: both players stand side by side on the ground, with
// no event camera, and their cameras use other camera data (areas, ground
// codes, the start) for a second. Right after they came different ways (the
// game keeps the last area's camera outside all areas); a thing to look at
// otherwise.
static void checkAlike(const CameraDirector* own, const MarioActor* player2) {
    const MarioActor* player1 = mpState()->player1;
    const CameraDirector* stage = camera1();
    const CameraParamChunk* chunk1 = stage->mCameraManGame->mChunk;
    const CameraParamChunk* chunk2 = own->mCameraManGame->mChunk;
    u32* frames = &mpState()->debug.cameraApart;

    if (mpState()->debug.startCameras != (stage->mIsStartCameraActive | own->mIsStartCameraActive << 1)) {
        mpState()->debug.startCameras = stage->mIsStartCameraActive | own->mIsStartCameraActive << 1;
        OSReport("[mp] t=%u start camera: p1 %d p2 %d\n", mpState()->debug.stageFrames, stage->mIsStartCameraActive,
                 own->mIsStartCameraActive);
    }
    if (chunk1 == chunk2 || chunk1 == nullptr || chunk2 == nullptr || isInEvent(stage) || isInEvent(own) || player1->_934 ||
        player2->_934 || player1->mPosition.squared(player2->mPosition) > 200.0f * 200.0f ||
        !player1->getMovementStates()._1 || !player2->getMovementStates()._1) {
        *frames = 0;
        return;
    }
    if (++*frames == 60) {
        // (The areas where they stand: other ones, and they stand on either
        // side of a border.)
        const AreaObj* area1 = MR::getAreaObj("CubeCamera", player1->mPosition);
        const AreaObj* area2 = MR::getAreaObj("CubeCamera", player2->mPosition);
        OSReport("[mp] t=%u side by side, other cameras: p1 %d %s (type %d, start %d), p2 %d %s (type %d, start %d) | areas %04lx %04lx\n",
                 mpState()->debug.stageFrames, chunk1->mParamChunkID->mZoneID, chunk1->mParamChunkID->mName, chunk1->mCameraTypeIndex,
                 stage->mIsStartCameraActive, chunk2->mParamChunkID->mZoneID, chunk2->mParamChunkID->mName, chunk2->mCameraTypeIndex,
                 own->mIsStartCameraActive, area1 != nullptr ? area1->mObjArg0 : -1, area2 != nullptr ? area2->mObjArg0 : -1);
    }
}
#endif

// CameraDirector's vtable entry for movement: the stage's camera, then
// player 2's (the CameraContext and the category of the camera areas looked
// for, a global of the game's, are player 1's again afterwards).
static void moveCameras(CameraDirector* stage) {
    MpState* state = mpState();
    CameraDirector* own = state->camera2;
    const MarioActor* player2 = mpActivePlayer2();
    CameraContext* context;
    u8 view[sizeof(CameraContext) - sizeof(NameObj)];
    MpPlayerScope scope;
    s32 category;

    stage->CameraDirector::movement();
#ifdef MP_DEBUG
    logEventCameras(stage, own);
#endif
    if (own == nullptr || player2 == nullptr) {
        state->camera2Runs = false;
        return;
    }
    context = mpCameraContext();
    memcpy(view, &context->mView, sizeof(view));
    category = CubeCameraArea::sCubeCategory;
    CubeCameraArea::sCubeCategory = state->camera2Category;
    mpEnterPlayer2(&scope);
    state->p2Camera = true;
    moveCamera2(own, player2);
    memcpy(state->split.p2View, &context->mView, sizeof(state->split.p2View));
    state->splitFovy[0] = context->mFovy;
#ifdef MP_DEBUG
    describeCamera2(&state->split, player2, context);
    checkTarget(own, player2);
    checkAlike(own, player2);
#endif
    mpLeavePlayer2(&scope);
    state->camera2Category = CubeCameraArea::sCubeCategory;
    CubeCameraArea::sCubeCategory = category;
    memcpy(&context->mView, view, sizeof(view));
}

kmWritePointer(0x8056035C, moveCameras);

// Replaces CameraManGame::tryShiftToGCapture's call of
// MR::isPlayerGCaptured, which asks the stage's pull star beam (player
// 1's): player 2's camera asks player 2's.
static bool isPlayerGCaptured() {
    const MpState* state = mpState();

    if (!state->p2Context) {
        return MR::isPlayerGCaptured();
    }
    return state->pullBeam2 != nullptr && static_cast< const GCapture* >(state->pullBeam2)->_108 != nullptr;
}

kmCall(0x800A6060, isPlayerGCaptured);

// Replaces MR::startStartPosCamera's call of the director's (the stage's
// start camera, which stays until its player moves): both players', when
// player 2 is in play already (the "Welcome to the Galaxy!" after an opening
// flight over the stage).
static void startStartPosCamera(CameraDirector* director, bool interpolate) {
    CameraDirector* own = mpState()->camera2;

    director->startStartPosCamera(interpolate);
    if (own != nullptr && own != director && mpActivePlayer2() != nullptr) {
        own->startStartPosCamera(interpolate);
        own->mStartTime = 0;
    }
}

kmCall(0x803C8668, startStartPosCamera);

/* --- the end of an event camera ------------------------------------------- */

// Each original's first instruction (overwritten by the hooks below), then
// the rest of it.
static asm void endEventOriginal(register CameraDirector*, register s32, register const char*, register bool,
                                 register s32) {
    nofralloc
    stwu r1, -32(r1)
    lis r12, 0x8009
    ori r12, r12, 0x9B48  // CameraDirector::endEvent + 4
    mtctr r12
    bctr
}

static asm void endEventAtLandingOriginal(register CameraDirector*, register s32, register const char*,
                                          register s32) {
    nofralloc
    stwu r1, -32(r1)
    lis r12, 0x8009
    ori r12, r12, 0x9C1C  // CameraDirector::endEventAtLanding + 4
    mtctr r12
    bctr
}

static inline bool hasEvent(const CameraDirector* director, CameraParamChunk* chunk) {
    return isInEvent(director) && director->mCameraManEvent->isInFIFO(chunk);
}

// An object that player 2 has left (landed from a launch star, jumped off a
// pole) ends the camera it started for them from its own logic, which is
// no longer player 2's business: an event camera that only player 2's
// camera runs.
static bool isPlayer2sEvent(const CameraDirector* director, s32 zone, const char* name) {
    CameraDirector* own = mpState()->camera2;
    CameraParamChunk* chunk;

    if (own == nullptr || director == own || !isInEvent(own)) {
        return false;
    }
    chunk = own->getEventParameter(zone, name);
    return hasEvent(own, chunk) && !hasEvent(director, chunk);
}

// Replaces CameraDirector::endEvent.
static void endEvent(CameraDirector* director, s32 zone, const char* name, bool resetView, s32 frames) {
    MpPlayerScope saved;

    if (!isPlayer2sEvent(director, zone, name)) {
        endEventOriginal(director, zone, name, resetView, frames);
        return;
    }
    mpEnterPlayer2(&saved);
    mpState()->p2Camera = true;
    endEventOriginal(mpState()->camera2, zone, name, resetView, frames);
    mpLeavePlayer2(&saved);
}

// Replaces CameraDirector::endEventAtLanding.
static void endEventAtLanding(CameraDirector* director, s32 zone, const char* name, s32 frames) {
    if (isPlayer2sEvent(director, zone, name)) {
        director = mpState()->camera2;
    }
    endEventAtLandingOriginal(director, zone, name, frames);
}

kmBranch(0x80099B44, endEvent);
kmBranch(0x80099C18, endEventAtLanding);

/* --- the bosses' cameras -------------------------------------------------- */

/* Some bosses take the player's camera while the fight goes on: Bowser as he
 * rolls, jumps, falls and flees, Dino Piranha and Bugaboom when they are hit,
 * Major Burrows when he spins out. They ask for "the" camera from their own
 * logic, for nobody in particular: player 2's follows as well, about player
 * 2 where the camera is about the player. (A cutscene's cameras take the
 * whole screen: only the stage's.)
 */
static bool enterCamera2(MpPlayerScope* scope) {
    MpState* state = mpState();

    if (state->camera2 == nullptr || mpActivePlayer2() == nullptr) {
        return false;
    }
    mpEnterPlayer2(scope);
    state->p2Camera = true;
    return true;
}

// The game's camera first, whoever hit the boss (true: player 2's was asked).
static bool enterCamera1() {
    MpState* state = mpState();
    bool player2 = state->p2Camera;

    state->p2Camera = false;
    return player2;
}

static bool startBossCamera(const LiveActor* boss, const ActorCameraInfo* info, const char* name, s32 frames) {
    MpPlayerScope scope;
    bool player2 = enterCamera1();
    bool result = MR::startMultiActorCameraNoTarget(boss, info, name, frames);

    mpState()->p2Camera = player2;
    if (enterCamera2(&scope)) {
        mpLog("[mp] a boss's camera: for player 2 too\n");
        MR::startMultiActorCameraNoTarget(boss, info, name, frames);
        mpLeavePlayer2(&scope);
    }
    return result;
}

static bool startBossCameraSelf(const LiveActor* boss, const ActorCameraInfo* info, const char* name, s32 frames) {
    MpPlayerScope scope;
    bool player2 = enterCamera1();
    bool result = MR::startMultiActorCameraTargetSelf(boss, info, name, frames);

    mpState()->p2Camera = player2;
    if (enterCamera2(&scope)) {
        mpLog("[mp] a boss's camera: for player 2 too\n");
        MR::startMultiActorCameraTargetSelf(boss, info, name, frames);
        mpLeavePlayer2(&scope);
    }
    return result;
}

static bool startBossCameraOther(const LiveActor* boss, const ActorCameraInfo* info, const char* name,
                                 const CameraTargetArg& target, s32 frames) {
    MpPlayerScope scope;
    bool player2 = enterCamera1();
    bool result = MR::startMultiActorCameraTargetOther(boss, info, name, target, frames);

    mpState()->p2Camera = player2;
    if (enterCamera2(&scope)) {
        mpLog("[mp] a boss's camera: for player 2 too\n");
        MR::startMultiActorCameraTargetOther(boss, info, name, target, frames);
        mpLeavePlayer2(&scope);
    }
    return result;
}

static bool endBossCamera(const LiveActor* boss, const ActorCameraInfo* info, const char* name, bool resetView,
                          s32 frames) {
    MpPlayerScope scope;
    bool player2 = enterCamera1();
    bool result = MR::endMultiActorCamera(boss, info, name, resetView, frames);

    mpState()->p2Camera = player2;
    if (enterCamera2(&scope)) {
        MR::endMultiActorCamera(boss, info, name, resetView, frames);
        mpLeavePlayer2(&scope);
    }
    return result;
}

static void startSpinOutCamera(const char* name, const CameraTargetArg& target, s32 frames) {
    MpPlayerScope scope;
    bool player2 = enterCamera1();

    MR::startGlobalEventCamera(name, target, frames);
    mpState()->p2Camera = player2;
    if (enterCamera2(&scope)) {
        mpLog("[mp] a boss's camera: for player 2 too\n");
        MR::startGlobalEventCamera(name, target, frames);
        mpLeavePlayer2(&scope);
    }
}

static void endSpinOutCamera(const char* name, s32 frames, bool resetView) {
    MpPlayerScope scope;
    bool player2 = enterCamera1();

    MR::endGlobalEventCamera(name, frames, resetView);
    mpState()->p2Camera = player2;
    if (enterCamera2(&scope)) {
        MR::endGlobalEventCamera(name, frames, resetView);
        mpLeavePlayer2(&scope);
    }
}

kmBranch(0x8005F96C, startBossCamera);     // KoopaFunction::startKoopaCamera's (Bowser) MR::startMultiActorCameraNoTarget
kmBranch(0x8005F9BC, endBossCamera);       // KoopaFunction::endKoopaCamera's MR::endMultiActorCamera
kmBranch(0x8003CBB8, startBossCameraSelf); // BossStinkBug::startEventCamera's (Bugaboom) MR::startMultiActorCameraTargetSelf
kmBranch(0x8003CBCC, endBossCamera);       // BossStinkBug::endEventCamera's MR::endMultiActorCamera
kmCall(0x800448E4, startBossCameraOther);  // DinoPackun::startDamageCamera's (Dino Piranha) MR::startMultiActorCameraTargetOther
kmCall(0x80044934, endBossCamera);         // DinoPackun::endDamageCamera's MR::endMultiActorCamera
kmCall(0x8004F44C, startSpinOutCamera);    // Dodoryu::startSpinOutCamera's (Major Burrows) MR::startGlobalEventCamera
kmBranch(0x8004F46C, endSpinOutCamera);    // Dodoryu::endSpinOutCamera's MR::endGlobalEventCamera

/* --- jumps off an enemy --------------------------------------------------- */

/* The springy enemies (a Topman, a beamer or a guarder with a spring on its
 * head) throw whoever stomps them high up and film the flight: started
 * from the stomp's message (interaction.cpp: player 2's camera for player
 * 2's), led on and ended by the enemy's own logic, which asks after "the
 * player": player 2, for a flight of player 2's (MpState::flight2).
 */
static void startFlight(MultiEventCamera* camera, s32 frames) {
    MpState* state = mpState();

    camera->start(frames);
    if (state->p2Camera) {
        state->flight2 = camera;
    } else if (state->flight2 == camera) {
        state->flight2 = nullptr;
    }
}

static bool enterFlight(const MultiEventCamera* camera, MpPlayerScope* scope) {
    return camera != nullptr && camera == mpState()->flight2 && enterCamera2(scope);
}

/* A cannon starts its flight camera with the shot (its player still bound
 * to it: the right camera's) and ends it from its own logic a while after
 * the landing, by a name all cannons share. Two in flight at once: player
 * 2's landing ended player 1's, and player 2's stayed until player 1's.
 */
static void startCannonFlight(s32 frames, const MarioLauncher* cannon) {
    MpState* state = mpState();

    if (state->p2Camera) {
        state->cannon2 = cannon;
    } else if (state->cannon2 == cannon) {
        state->cannon2 = nullptr;
    }
    MR::startLauncherFlightCamera(frames);
}

static void endCannonFlight(const MarioLauncher* cannon) {
    MpPlayerScope scope;

    if (cannon != mpState()->cannon2) {
        MR::endLauncherFlightCamera();
    } else if (enterCamera2(&scope)) {
        MR::endLauncherFlightCamera();
        mpLeavePlayer2(&scope);
    }  // (else they sat out meanwhile: mpEndPlayer2EventCameras)
}

static asm void startCannonFlightFromEject(register s32) {
    nofralloc
    mr r4, r29
    b startCannonFlight
}

static asm void endCannonFlightFromLand() {
    nofralloc
    mr r3, r31
    b endCannonFlight
}

// Replaces JumpBeamer::control's and JumpGuarder::control's calls of
// JumpEmitter::updateEventCamera.
static void updateJumpCamera(JumpEmitter* emitter) {
    MpPlayerScope scope;
    bool player2 = enterFlight(emitter->mMultEventCamera, &scope);

    emitter->updateEventCamera();
    if (player2) {
        mpLeavePlayer2(&scope);
    }
}

// Replaces BegomanSpring::control's call of BegomanSpring::updateCamera.
static void updateSpringCamera(BegomanSpring* spring) {
    MpPlayerScope scope;
    bool player2 = enterFlight(spring->mEventCamera, &scope);

    spring->updateCamera();
    if (player2) {
        mpLeavePlayer2(&scope);
    }
}

kmCall(0x800FF084, startFlight);         // JumpEmitter::startEventCamera's MultiEventCamera::start
kmBranch(0x800D8B2C, startFlight);       // BegomanSpring::startCamera's (its last instruction)
kmCall(0x800FDDD0, updateJumpCamera);
kmCall(0x800FF564, updateJumpCamera);
kmCall(0x800D7C90, updateSpringCamera);
kmCall(0x801FAC20, startCannonFlightFromEject);  // MarioLauncher::doEject's MR::startLauncherFlightCamera
kmCall(0x801FA49C, endCannonFlightFromLand);     // MarioLauncher::exeLand's MR::endLauncherFlightCamera

/* --- warp pads -------------------------------------------------------------- */

/* A player's warp (MarioWarp, in r30 at its calls) starts the pad's camera
 * each frame before the jump and ends "the" pad's camera after it: one slot
 * in the pads' manager. Both players on their way at once, the first to
 * arrive ended the other's, or emptied the slot, and the second one's
 * camera stayed at the pad. A slot of its own for player 2 (warpPod2).
 */
static void swapWarpPod(WarpPodMgr* pods, const MarioModule* warp) {
    MpState* state = mpState();

    if (warp->getActor() == state->player2) {
        const LiveActor* pod = pods->_C;
        pods->_C = state->warpPod2;
        state->warpPod2 = pod;
    }
}

static void startPodCamera(WarpPodMgr* pods, const LiveActor* pod, const MarioModule* warp) {
    swapWarpPod(pods, warp);
    pods->startEventCamera(pod);
    swapWarpPod(pods, warp);
}

static void endPodCamera(WarpPodMgr* pods, const MarioModule* warp) {
    swapWarpPod(pods, warp);
    pods->endEventCamera();
    swapWarpPod(pods, warp);
}

static void notifyWarpEnd(WarpPodMgr* pods, WarpPod* pod, const MarioModule* warp) {
    swapWarpPod(pods, warp);
    pods->notifyWarpEnd(pod);
    swapWarpPod(pods, warp);
}

static asm void startPodCameraFromWarp(register WarpPodMgr*, register const LiveActor*) {
    nofralloc
    mr r5, r30
    b startPodCamera
}

static asm void endPodCameraFromWarp(register WarpPodMgr*) {
    nofralloc
    mr r4, r30
    b endPodCamera
}

static asm void notifyWarpEndFromWarp(register WarpPodMgr*, register WarpPod*) {
    nofralloc
    mr r5, r30
    b notifyWarpEnd
}

kmCall(0x80310E2C, startPodCameraFromWarp);  // MarioWarp::update's WarpPodMgr::startEventCamera
kmCall(0x803110A4, endPodCameraFromWarp);    // ... its WarpPodMgr::endEventCamera (arrived)
kmCall(0x80311220, endPodCameraFromWarp);    // MarioWarp::close's
kmCall(0x80311260, endPodCameraFromWarp);    // ... its second
kmCall(0x80311274, notifyWarpEndFromWarp);   // ... its WarpPodMgr::notifyWarpEnd

// Replaces WarpPod::movement's call of MR::endDemo: a hidden pad has shown
// itself, because somebody stepped on its partner. Its camera stays for the
// warp that follows at once and ends it. Stepped on by player 2, who comes
// back from the cutscene beside player 1: nobody warps, and player 1's
// camera stayed on the new pad.
static void endPodDemo(WarpPod* pod, const char* name) {
    const MarioActor* player1 = mpState()->player1;

    MR::endDemo(pod, name);
    if (player1 != nullptr && player1->mPosition.squared(pod->mPairPod->mPosition) > POD_DISTANCE * POD_DISTANCE) {
        mpLog("[mp] a warp pad has shown itself: nobody warps, its camera ends\n");
        pod->endEventCamera();
    }
}

kmCall(0x802511F8, endPodDemo);

/* --- the Hungry Luma ------------------------------------------------------- */

/* A Hungry Luma being fed films itself while "the player" is near. Near is
 * either player's (talk.cpp), its camera was player 1's: with only player 2
 * there, player 1's view went to the Luma from anywhere in the stage. Each
 * player's camera shows it while that player is near.
 */
#define HUNGRY_LUMA_CAMERA "デブチコカメラ"
#define HUNGRY_LUMA_FRAMES 120  // eased in and out over these (the game's)

static void showHungryLuma(TicoFat* luma, const CameraDirector* director, CameraParamChunk* chunk, bool isNear) {
    if (isNear == hasEvent(director, chunk)) {
        return;
    }
    if (isNear) {
        mpLog("[mp] the Hungry Luma's camera: player %d's\n", director == mpState()->camera2 ? 2 : 1);
        MR::startGlobalEventCamera(HUNGRY_LUMA_CAMERA, CameraTargetArg(luma), HUNGRY_LUMA_FRAMES);
    } else {
        MR::endGlobalEventCamera(HUNGRY_LUMA_CAMERA, HUNGRY_LUMA_FRAMES, true);
    }
}

// TicoFat's vtable entry for control, and TicoGalaxy's.
static void controlHungryLuma(TicoFat* luma) {
    MpPlayerScope scope;
    CameraDirector* stage = camera1();
    CameraParamChunk* chunk;
    bool near1;
    bool near2 = false;
    bool shown2 = false;

    luma->TicoFat::control();
    if (!luma->_170) {
        return;
    }
    chunk = stage->getEventParameter(0, HUNGRY_LUMA_CAMERA);
    near1 = luma->_16C->isNearPlayer(-1.0f);
    if (enterCamera2(&scope)) {
        near2 = luma->_16C->isNearPlayer(-1.0f);
        // (Neither: it goes on for some frames, and while it is pointed at.)
        if (near1 || near2) {
            showHungryLuma(luma, mpState()->camera2, chunk, near2);
        }
        shown2 = hasEvent(mpState()->camera2, chunk);
        mpLeavePlayer2(&scope);
    }
    if (near1 || near2 || !shown2) {
        showHungryLuma(luma, stage, chunk, near1 || !near2);
    }
}

// Replaces TicoFat::control's call of MR::startGlobalEventCamera.
static void startNoCamera() {
}

kmWritePointer(0x805A07B4, controlHungryLuma);
kmWritePointer(0x805A09EC, controlHungryLuma);  // TicoGalaxy (it becomes a galaxy)
kmCall(0x8028FD24, startNoCamera);
kmCall(0x8028FD54, endSpinOutCamera);  // ... of MR::endGlobalEventCamera: both players'

/* --- first-person view ---------------------------------------------------- */

/* Wii Remote 2's D-pad up puts player 2 in the game's own first-person
 * state (MarioFpView: they stand still and look; D-pad down or A leaves it),
 * and player 2's camera shows it as the game's does (calcSubjective, turned
 * by Nunchuk 2's stick). CameraDirector::startSubjectiveCamera also brings
 * the near plane closer, turns depth of field off and blurs the screen, for
 * the whole screen: player 2's view starts and ends without these. (The
 * state is in r31 at MarioFpView's calls.)
 */
static void startSubjectiveCamera(s32 frames, const MarioModule* view) {
    CameraDirector* own = mpState()->camera2;

    if (view->getActor() != mpState()->player2) {
        MR::startSubjectiveCamera(frames);
        return;
    }
    own->started();
    own->mIsSubjectiveCamera = true;
    if (!own->mIsStartSubjectiveCamera) {
        own->mIsStartSubjectiveCamera = true;
        own->mSubjectiveFrame = 0;
        own->mCameraManSubjective->activate(own);
    }
}

static void endSubjectiveCamera(s32 frames, const MarioModule* view) {
    CameraDirector* own = mpState()->camera2;

    if (view->getActor() != mpState()->player2) {
        MR::endSubjectiveCamera(frames);
        return;
    }
    own->mIsSubjectiveCamera = false;
    if (frames >= 0 && frames <= SUBJECTIVE_CLOSE) {
        own->mSubjectiveFrame = 0;
    }
}

static asm void startSubjectiveCameraFromState(register s32) {
    nofralloc
    mr r4, r31
    b startSubjectiveCamera
}

static asm void endSubjectiveCameraFromState(register s32) {
    nofralloc
    mr r4, r31
    b endSubjectiveCamera
}

kmCall(0x8031181C, startSubjectiveCameraFromState);  // MarioFpView::start's MR::startSubjectiveCamera
kmCall(0x80311904, endSubjectiveCameraFromState);    // MarioFpView::update's MR::endSubjectiveCamera (D-pad down, A)
kmCall(0x80311978, endSubjectiveCameraFromState);    // MarioFpView::close's
kmCall(0x803119C8, endSubjectiveCameraFromState);    // MarioFpView::forceClose's

// Replaces Mario::mainMove's call of MR::isPossibleToShiftToFirstPersonCamera
// (D-pad up: may the first-person view start?): player 2's camera answers
// for player 2 (their update asks their own), and there must be a half to
// show it in.
static bool canShiftToFirstPerson() {
    MpPlayerScope scope;
    bool possible;

    if (!mpState()->p2Context) {
        return MR::isPossibleToShiftToFirstPersonCamera();
    }
    // (In player 2's scope: the game asks whether "the player" stands still
    // on the ground. During their own update that was still player 1.)
    mpEnterPlayer2(&scope);
    possible = MR::isPossibleToShiftToFirstPersonCamera();
    mpLeavePlayer2(&scope);
    return possible && mpState()->split.active && !MR::isDemoActive();
}

kmCall(0x802AD10C, canShiftToFirstPerson);

// Replaces the call in Mario::isDisableStayHere that asks whether nothing
// pushes this player (push: their Mario::_350): it refuses the first-person
// view and ends a running one. Two players who touch push each other a
// little each frame, so beside the partner neither could look around: the
// partner's push does not count.
static bool isNotPushed(const TVec3f& push, f32 limit) {
    const MarioActor* player2 = mpActivePlayer2();

    return MR::isNearZero(push, limit) ||
           player2 != nullptr && player2->mPosition.squared(mpState()->player1->mPosition) < 150.0f * 150.0f;
}

kmCall(0x803116B8, isNotPushed);
