/* Player 2: a second MarioActor, playing the other character (Luigi when
 * player 1 is Mario), created right after player 1 in every game stage.
 *
 * The game only knows one player: MarioHolder (and so MarioAccess, the
 * camera, the HUD, ...) keeps pointing at player 1. Player 2 is updated like
 * any other actor; while it moves, it reads Wii Remote 2 (input.cpp), sees
 * its own camera (camera.cpp) and the game's "is Luigi" flag says what
 * player 2 is.
 *
 * A player who would die respawns at the partner (respawn.cpp). In debug
 * and test builds (MP_DEBUG, MP_WARP) button 1 teleports a player to the
 * partner; release builds have no teleport. The two never hit each other,
 * but they are solid to each other: bodies that overlap push each other
 * apart.
 *
 * Player 2 is "parked" (hidden, untouchable, not updated, kept at player
 * 1) through the stage intro, until player 1 has landed and the intro is
 * over, then appears beside player 1; when the intro flies player 1 in,
 * player 2 flies in alongside (flyin.cpp). The "Player 2: Off" setting, or
 * Wii Remote 2 disconnecting, parks player 2 the same way, and so do
 * cutscenes, the star-get and player 1's miss (cutscenes.cpp). Player 2
 * comes back once player 1 has settled (on the ground or swimming, shown,
 * free, no cutscene) for half a second; after three seconds free without
 * that (a player 1 who keeps jumping), at their next landing that lasts
 * four frames.
 *
 * Each player grabs poles, swings, vines and rides and takes launch stars,
 * sling stars, pipes, pull stars and cannons on their own (binds.cpp,
 * cannon.cpp). When player 1 gets into a cannon, player 2 travels along,
 * parked, and appears beside player 1 once player 1 has landed.
 */
#include "kamek.h"
#include "mp.hpp"
#include "Game/AreaObj/CubeCamera.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/LiveActor/HitSensor.hpp"
#include "Game/Player/MarioHolder.hpp"
#include "Game/System/DrawSyncManager.hpp"
#include "Game/Util/ActorSensorUtil.hpp"
#include "Game/Util/DemoUtil.hpp"
#include "Game/Util/EffectUtil.hpp"
#include "Game/Util/EventUtil.hpp"
#include "Game/Util/ObjUtil.hpp"
#include "Game/Util/SceneUtil.hpp"
#include <revolution/os.h>
#include <mem.h>
#ifdef MP_DEBUG_MEMORY
#include "Game/Util/MemoryUtil.hpp"
#include <JSystem/JKernel/JKRSolidHeap.hpp>
#endif

#define INIT_ANIMATION_NORMAL 1  // MarioActor::init2: standing, no stage-in animation
#define LANDED_FRAMES 30          // player 1 on the ground this long: intro over
// A player 1 who keeps jumping (or flies, or hangs on a pole) is never on
// the ground for LANDED_FRAMES in a row: player 2 waited for as long as
// that went on (1270 frames in a script that jumped every 50). Once player
// 1 has been free this long since the last cutscene (no cutscene, shown,
// not down), a short stand is enough: the next landing that lasts
// QUICK_FRAMES (a ledge brushed in a fall lasts a frame or two).
#define WAIT_FRAMES 180
#define QUICK_FRAMES 4
// Player 2 appears this far beside player 1 (on its footing): clear of
// player 1's body (2 x BODY_RADIUS). It was 50: the push apart moved player
// 1 by 15 units after every cutscene, and the game's camera, at rest until
// then, started to follow.
#define APPEAR_SIDE 85.0f
#define APPEAR_HEIGHT 60.0f       // ... and this far above
// Player 1 may stand at a ledge: for this long a player 2 who fell past the
// ground beside them is put above player 1 (flyin.cpp's mpGuardLanding; a
// fall that far takes about 30 frames). Until 2026-12-22 player 2 fell and
// was down (Space Junk, after the cutscene of the Toad's sling pod).
#define APPEAR_GUARD_FRAMES 60
#define BODY_RADIUS 40.0f         // a player's body: the two stay twice this apart...
#define BODY_HEIGHT 120.0f        // ... unless one is this far above the other (jumping over)

// Player 1 is in a cannon with split screen "Off", or on the manta ray
// outside its race (rides.cpp: the tutorial and the talks are built around
// player 1; in the race player 2 has a ray of their own, as on the Star
// Ball): player 2 goes along, parked until player 1 stands again. In a
// cannon the pair arrives together (player 2 uses a cannon alone otherwise,
// and plays on beside player 1's while split: cannon.cpp). (Not on a pull
// star: player 2 has their own beam, binds.cpp. Not in a bubble: every
// player gets their own from the bubble maker.)
static bool isTravelling(const MarioActor* player) {
    if (!player->_934 || player->_924 == nullptr) {
        return false;
    }
    if (player->_924->isType(ATYPE_MARIO_LAUNCHER_BIND)) {
        // A cannon: only with split screen "Off" (one picture, player 1's:
        // player 2 would be left behind). Split, player 2 plays on.
        return mpState()->settings.splitScreen == SPLIT_OFF;
    }
    return mpRideCarriesBoth(player);
}

// Move a player, like MarioAccess::setTrans does for player 1.
void mpWarpPlayer(MarioActor* actor, const TVec3f& pos) {
    // Not standing here yet, whatever last frame's "on the ground" says
    // (respawn.cpp's safe spots).
    mpState()->standFrames[actor == mpState()->player2 ? 1 : 0] = 0;
    actor->mPosition.set(pos);
    actor->getMario()->mPosition = pos;
    if (actor->getMovementStates()._37) {
        actor->getMario()->_688 = pos;
    }
    // A player standing on ground that moves is kept on it by the game: each
    // frame Mario goes to the place recorded on that ground
    // (Mario::moveRelativePosition), which took a moved player straight
    // back (found 2026-12-22 on Space Junk's start platform: a player put
    // 60000 units away stood on the platform again a frame later; the
    // game's own setTrans has no such line, its callers move a player who
    // is bound or hidden). Forget that record.
    actor->getMario()->invalidateRelativePosition();
    actor->_1C0 = true;
    actor->mCameraTrans = pos;
    MR::updateHitSensorsAll(actor);
}

// Hide like MarioAccess::hide, and turn off its hit sensors. A player 2
// holding on to something lets go.
void mpParkPlayer2(MarioActor* player2) {
    mpDropBind(player2);
    mpPullStarLetGo();
    player2->_482 = true;
    MR::forceDeleteEffectAll(player2);
    MR::invalidateHitSensors(player2);
    mpState()->player2Parked = true;
}

// Put a player just beside the other, a little above (the players don't
// collide). "Above" is against the gravity field: a MarioActor's is its
// Mario's getAirGravityVec (LiveActor::mGravity is not updated, and
// getGravityVec follows the floor's slope).
void mpWarpBeside(MarioActor* actor, MarioActor* partner) {
    TVec3f pos = partner->mPosition;
    pos += partner->getMario()->mSideVec * APPEAR_SIDE;
    pos -= partner->getAirGravityVec() * APPEAR_HEIGHT;
    mpWarpPlayer(actor, pos);
}

static void unparkPlayer2(MarioActor* player2, MarioActor* player1) {
    const LiveActor* ride = mpRideOnGround(player1);
    TVec3f up = -(ride != nullptr ? ride->mGravity : player1->getAirGravityVec());
    TVec3f spot = ride != nullptr ? ride->mPosition - up * 150.0f : player1->mPosition;

    // (rides.cpp: in a Star Ball stage player 2's ball comes along, and
    // player 2 lands on it.)
    if (mpRideComesAlong(1, &spot, up)) {
        mpWarpPlayer(player2, spot);
    } else {
        mpWarpBeside(player2, player1);
        mpState()->landingFrames = APPEAR_GUARD_FRAMES;
    }
    player2->_482 = false;
    MR::validateHitSensors(player2);
    // (As the game does after each of its own validateHitSensors of a
    // player: the "dummy" sensor is no body, only a sender of messages
    // whose place cylinderPushCheck sets. Left on, player 2 had a second
    // player sphere at the feet from each come-back to the next bind.)
    player2->getSensor("dummy")->invalidate();
    mpState()->player2Parked = false;
    mpLog("[mp] player 2 joins\n");
}

// Player 1 plays again (after the stage intro, travel, a cutscene): shown
// (some bosses keep player 1 hidden between two cutscenes), not down, no
// cutscene of any kind and no opening camera...
static bool isPlayer1Free(MarioActor* player1) {
    return !player1->_482 && player1->isEnableNerveChange() && !MR::isDemoActive() &&
           !MR::isStageStateScenarioOpeningCamera();
}

// ... and stands where player 2 may appear beside them: on the ground or
// swimming (Kingfin is fought under water) or a Boo (floats, never on the
// ground: in Boo's Boneyard's race player 2 waited the whole race), bound
// to nothing. Or rolling along on their Star Ball (rides.cpp: player 2
// comes back onto their own).
static bool isPlayer1Standing(MarioActor* player1) {
    return mpRideOnGround(player1) != nullptr ||
           (player1->getMovementStates()._1 || player1->IsMarioSwimming() || player1->mPlayerMode == PlayerMode_Teresa) &&
               !player1->_934;
}

// Before each of player 2's updates: false while player 2 waits (parked).
static bool isPlayer2Ready(MarioActor* player2, MarioActor* player1) {
    MpState* state = mpState();
    const char* cutscene;

    if (!state->settings.player2 || !mpPadConnected(1) || isTravelling(player1) || state->player2Out) {
        // Player 2 off in the settings, no Wii Remote 2, travelling with
        // player 1, or out of lives: park until back.
        if (!state->player2Parked) {
            mpParkPlayer2(player2);
            if (isTravelling(player1)) {
                mpLog("[mp] player 2 rides along on player 1's ride\n");
            }
        }
        state->player1LandedFrames = 0;
        state->player1FreeFrames = 0;
        mpWarpPlayer(player2, player1->mPosition);
        return false;
    }
    if (state->player2FlyIn) {
        return true;
    }
    // A cutscene, the star-get or player 1's miss (cutscenes.cpp), also one
    // that started without passing cutscenes.cpp's hooks.
    cutscene = mpPlayer2Cutscene(player1);
    if (cutscene != nullptr) {
        mpSitOut(cutscene);  // (also starts both counts again)
        mpWarpPlayer(player2, player1->mPosition);
        return false;
    }
    if (!state->player2Parked) {
        return true;
    }
    if (!isPlayer1Free(player1)) {
        state->player1FreeFrames = 0;
        state->player1LandedFrames = 0;
    } else {
        if (state->player1FreeFrames < WAIT_FRAMES) {
            state->player1FreeFrames++;
        }
        state->player1LandedFrames = isPlayer1Standing(player1) ? state->player1LandedFrames + 1 : 0;
    }
    if (state->player1LandedFrames < (state->player1FreeFrames < WAIT_FRAMES ? LANDED_FRAMES : QUICK_FRAMES)) {
        mpWarpPlayer(player2, player1->mPosition);
        return false;
    }
    if (state->player1LandedFrames < LANDED_FRAMES) {
        mpLog("[mp] player 2 stops waiting for player 1 to settle\n");
    }
    unparkPlayer2(player2, player1);
    return true;
}

// The star-get starts (cutscenes.cpp) while player 2 still waits, parked,
// for player 1 to settle after a cutscene: player 1 took the star before
// that (the penguin race's star, out at once after the coach's talk, and
// player 1 jumps into it). Player 2 joins now, beside player 1, to
// celebrate with them. Not while player 2 stays parked for a reason of its
// own (off, no Wii Remote 2, travelling, out of lives, a respawn).
bool mpRejoinForStar() {
    MpState* state = mpState();
    MarioActor* player2 = state->player2;
    MarioActor* player1 = state->player1;

    if (player2 == nullptr || player1 == nullptr || !state->player2Parked || state->player2FlyIn ||
        !state->settings.player2 || !mpPadConnected(1) || isTravelling(player1) || state->player2Out ||
        state->respawnPending[1] || player2->mHealth == 0) {
        return false;
    }
    unparkPlayer2(player2, player1);
    return true;
}

// Debug and test builds: button 1 on a player's Wii Remote goes to the
// partner (to catch up in tests; not in the release).
#if defined(MP_DEBUG) || defined(MP_WARP)
static void tryTeleport(MarioActor* actor, MarioActor* partner, s32 channel) {
    if ((mpPadTrigger(channel) & KPAD_1) && actor->isEnableNerveChange() && partner->isEnableNerveChange() &&
        !actor->_934 && !MR::isDemoActive()) {
        mpWarpBeside(actor, partner);
    }
}
#else
inline void tryTeleport(MarioActor*, MarioActor*, s32) {
}
#endif

// A player the other can bump into: playing, alive, bound to nothing.
static bool isSolid(const MarioActor* player) {
    return !player->_482 && !player->_934 && player->isEnableNerveChange();
}

// The players are solid to each other: when their bodies overlap (seen
// along gravity), each is pushed half the overlap away from the other,
// through Mario's own push (Mario::push: added to this frame's movement, so
// walls and edges still stop a pushed player). A player walking into the
// other pushes them along.
static void pushPlayersApart(MarioActor* player1, MarioActor* player2) {
    MpState* state = mpState();
    f32 height;
    f32 distance;

    if (!isSolid(player1) || !isSolid(player2) || state->respawnPending[0] || state->respawnPending[1] ||
        MR::isDemoActive()) {
        return;
    }
    const TVec3f& gravity = player1->getAirGravityVec();
    TVec3f apart = player2->mPosition - player1->mPosition;

    height = apart.dot(gravity);
    apart -= gravity * height;
    distance = apart.length();
    if (height > BODY_HEIGHT || height < -BODY_HEIGHT || distance >= 2.0f * BODY_RADIUS) {
        return;
    }
    if (distance < 1.0f) {
        apart = player1->getMario()->mSideVec;  // one inside the other: sideways
        distance = 0.0f;
    }
    apart.setLength((2.0f * BODY_RADIUS - distance) * 0.5f);
    player2->getMario()->push(apart);
    player1->getMario()->push(-apart);
}

// MarioActor's vtable entry for movement (where it reads its input).
static void movePlayer(MarioActor* actor) {
    MpState* state = mpState();
    MarioActor* player2 = state->player2;
    MarioActor* player1;
    s32 cubeCategory;

    if (player2 == nullptr) {
        actor->MarioActor::movement();
        return;
    }
    player1 = MR::getMarioHolder()->getMarioActor();
#ifdef MP_WARP
    actor->_EEB = true;  // test builds: both players can spin (warping skips the story)
#endif
    if (actor == player1) {
        if (state->player1Parked) {
            return;  // cutscenes.cpp: sits out player 2's star-get
        }
        mpRememberSafeSpot(player1, 0);
        mpCelebrate(player1);
        mpPlayer1Listens(player1, player2);
        // (Also with player 2 parked since the respawn was marked: by a
        // cutscene, a Wii Remote 2 that dropped out, their last life. Left
        // pending, the respawn had cost a life and the game's miss followed.)
        mpRespawnIfPending(player1, 0, player2);
        if (!state->player2Parked) {
            tryTeleport(player1, player2, 0);
            pushPlayersApart(player1, player2);
        }
        state->player1Moving = true;  // split.cpp: its camera shakes are player 1's own
        actor->MarioActor::movement();
        state->player1Moving = false;
        return;
    }
    if (actor != player2) {
        actor->MarioActor::movement();
        return;
    }
    if (!isPlayer2Ready(player2, player1)) {
        return;
    }
    if (!state->player2FlyIn) {
        mpRememberSafeSpot(player2, 1);
        mpRespawnIfPending(player2, 1, player1);
        tryTeleport(player2, player1, 1);
        mpFollowConversation(player2, player1);
        mpCelebrate(player2);
        mpGuardLanding(player2, player1);
    }

    mpUsePlayer2View();  // controls follow player 2's camera (split screen)
    state->p2Context = true;
    state->p2Camera = true;  // camera.cpp: ... and their own state code (warp pads) asks for it
    gIsLuigi = !state->player1Luigi;
    // (Mario::updateCubeCode looks for the camera area they are in, of the
    // category their camera goes by: a global of the game's, player 1's.)
    cubeCategory = CubeCameraArea::sCubeCategory;
    CubeCameraArea::sCubeCategory = state->camera2Category;
    player2->MarioActor::movement();
    CubeCameraArea::sCubeCategory = cubeCategory;
    gIsLuigi = state->player1Luigi;
    state->p2Camera = false;
    state->p2Context = false;
    mpUsePlayer1View();
}

kmWritePointer(0x805A39B0, movePlayer);

// MarioActor's vtable entry for calcAnim: the "is Luigi" flag (animation
// effects) for player 2.
static void calcAnimPlayer(MarioActor* actor) {
    MpState* state = mpState();

    if (actor != state->player2) {
        actor->MarioActor::calcAnim();
        return;
    }
    gIsLuigi = !state->player1Luigi;
    actor->MarioActor::calcAnim();
    gIsLuigi = state->player1Luigi;
}

kmWritePointer(0x805A39B8, calcAnimPlayer);

// Replaces MarioActor::init's call to MarioActor::init2 (the placement of
// player 1): create player 2 at the same spot.
static void initPlayers(MarioActor* player1, const TVec3f& pos, const TVec3f& rot, s32 animation) {
    MpState* state = mpState();
    MarioActor* player2;

    player1->init2(pos, rot, animation);
#ifdef MP_DEBUG
    if (MR::isEqualSceneName("Game") && MR::isStageFileSelect()) {
        mpDebugTitleStarted();  // debug.cpp: the debug stage loads a little later
    }
#endif
    // Not on the file select screen (a game stage with its own Mario).
    if (state->creatingPlayer2 || !MR::isEqualSceneName("Game") || MR::isStageDisablePauseMenu() || MR::isEqualStageName("AstroDome") || MR::isEqualStageName("LibraryRoom")) {  // file select, ending, galaxy select, storybook
        return;
    }
#ifdef MP_DEBUG_NO_PLAYER2
    return;  // debug: the game as it is, one player (memory comparisons)
#endif
#ifdef MP_DIAG
    // Test builds for the Wii (crash.cpp): Wii Remote 1's buttons held
    // while the stage loads choose a safer start for it.
    {
        u32 held = mpPadHold(0);

        if (held & KPAD_2) {
            state->settings.splitScreen = SPLIT_OFF;
        }
        if (held & KPAD_B) {
            state->settings.splitScreen = SPLIT_ALTERNATE;
        }
        if (held & KPAD_1) {
            return;  // no player 2: the game as it is
        }
    }
#endif

    state->player2 = nullptr;
    state->camera2 = nullptr;
    state->flight2 = nullptr;
    state->cannon2 = nullptr;
    state->warpPod2 = nullptr;
    state->player1 = player1;
    state->player1Parked = false;
    state->player1Listening = false;
    state->talkBusy = false;
    state->talkPlayer2 = false;
    memset(state->player2Boos, 0, sizeof(state->player2Boos));
    state->player2BooCount = 0;
    state->celebrating = nullptr;
#ifdef MP_DEBUG_MEMORY
    u32 freeMem1 = MR::getSceneHeapNapa()->getFreeSize();
    u32 freeMem2 = MR::getSceneHeapGDDR3()->getFreeSize();
#endif
    player2 = new MarioActor("Player2");
    state->creatingPlayer2 = true;
    player2->init2(pos, rot, INIT_ANIMATION_NORMAL);
    state->creatingPlayer2 = false;
    mpCreatePlayer2Camera(player2);
#ifdef MP_DEBUG_MEMORY
    OSReport("[mp] memory: player 2 costs %u KB MEM1, %u KB MEM2\n",
             (freeMem1 - MR::getSceneHeapNapa()->getFreeSize()) / 1024,
             (freeMem2 - MR::getSceneHeapGDDR3()->getFreeSize()) / 1024);
#endif
    mpParkPlayer2(player2);
    state->player1LandedFrames = 0;
    state->player1FreeFrames = 0;
    state->player2FlyIn = false;
    state->landingFrames = 0;  // (a stage left within three seconds of its fly-in)
    // MarioActor::init2 sets the global "is Luigi" flag that later model
    // setup (power-up suits) reads: back to player 1's.
    state->player1Luigi = MR::isPlayerLuigi();
    gIsLuigi = state->player1Luigi;
    state->respawnPending[0] = false;
    state->respawnPending[1] = false;
    state->missPending = false;
    state->safeSpotSet[0] = false;
    state->safeSpotSet[1] = false;
    state->standFrames[0] = 0;
    state->standFrames[1] = 0;
    mpLivesStageStart();
    state->player2 = player2;
    mpLog("[mp] player 2 %p created next to player 1 %p in %s\n", player2, player1, MR::getCurrentStageName());
}

kmCall(0x802AED48, initPlayers);

// Replaces MarioActor::init2's call to MR::isPlayerLuigi: player 2 is the
// other character.
static bool isInitLuigi() {
    bool luigi = MR::isPlayerLuigi();
    return mpState()->creatingPlayer2 ? !luigi : luigi;
}

kmCall(0x802AEDA0, isInitLuigi);

// Replaces MarioActor::init2's call to MarioHolder::setMarioActor: the
// game's player stays player 1.
static void registerPlayer(MarioHolder* holder, MarioActor* actor) {
    if (!mpState()->creatingPlayer2) {
        holder->setMarioActor(actor);
    }
}

kmCall(0x802AF0E8, registerPlayer);

// Replaces GameSystemSceneController::destroyScene's call to
// DrawSyncManager::clearSceneCallback: the stage (and player 2) goes away.
static void forgetPlayer2(DrawSyncManager* manager) {
    MpState* state = mpState();

    state->player2 = nullptr;
    state->player1 = nullptr;
    state->camera2 = nullptr;
    state->flight2 = nullptr;
    state->cannon2 = nullptr;
    state->warpPod2 = nullptr;
    state->pullBeam2 = nullptr;
    state->explainPlayer2 = nullptr;
    // A talk that ends in another stage (Rosalina's "Yes" to the last
    // battle) is still going here, and the next scene may have no talks to
    // end it (the scenario select, a dome): its menus would listen to the
    // talker's Wii Remote alone (input.cpp, menuRemotes).
    state->talkBusy = false;
    state->talkPlayer2 = false;
    state->feedLuma = nullptr;  // starbits.cpp: only compared, but the next stage's Luma may get its address
    state->feedLumaBy2 = false;
    state->guidanceAsk2 = false;
    state->guidanceNew = 0;
    state->guidanceBy = 0;
    // split.cpp: no split without a stage (mpSplitBeforeCalcAnim took these
    // back a frame late: one frame of the loading screen cut to a half, and
    // the projection updated on the camera of the stage that is gone).
    state->split.active = false;
    state->split.half = 0;
    state->split.drawHalf = -1;
    state->split.p2ViewSet = false;
    state->split.p2CameraValid = false;
    // screenpos.cpp: no half's depth is pending (a remote that dropped
    // before its pointer moved kept one; with no scene its view is gone).
#ifndef MP_DEBUG_POINTER_OLD  // debug: the code before the fix (A/B only)
    state->pointerReadHalf[0] = -1;
    state->pointerReadHalf[1] = -1;
#endif
    mpRidesSceneEnd();
    // The stage's HUD goes with it (stages are torn down on a background
    // thread while frames still run: nothing may be left pointing into the
    // old stage; split.cpp looks its camera up each time).
    memset(&state->hud, 0, sizeof(state->hud));
    mpDebugSceneEnd();
    manager->clearSceneCallback();
}

kmCall(0x8039CF88, forgetPlayer2);

// MarioActor's vtable entry for attackSensor: the players never hit or push
// each other (touching would otherwise attack every frame: sparks
// everywhere).
// It is also where a player touches items: power-ups go to the player
// touching them (MpState::touchingPlayer, lives.cpp).
static void attackSensor(MarioActor* actor, HitSensor* own, HitSensor* other) {
    MpState* state = mpState();
    LiveActor* host = other->mHost;

    if (state->player2 != nullptr && host != actor &&
        (host == state->player2 || host == MR::getMarioHolder()->getMarioActor())) {
        return;
    }
    state->touchingPlayer = actor;
    actor->MarioActor::attackSensor(own, other);
    state->touchingPlayer = nullptr;
}

kmWritePointer(0x805A39F0, attackSensor);
