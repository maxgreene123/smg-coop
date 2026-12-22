/* The rides a whole stage is built around, for two players: the Star Ball
 * (Tamakoro) and the manta ray (SurfRay). The stage has one, and one ride
 * holds one player, so player 2 gets one of their own, made with the
 * stage's (its init) from the same placement. Each ride takes its own
 * player only (binds.cpp) and runs as the player on it like any other bind
 * (Wii Remote 2's tilt, A, shake and rumble for player 2).
 *
 * The Star Ball. The player rides it from the start to the goal, where it
 * breaks and lets the stage's Power Star out.
 *   - Player 2's ball is put beside the stage's on the first frame; it has
 *     no tutorial sign of its own and does not declare the star again (both
 *     balls have the same name, and the star goes by its declarer's name);
 *   - the ride's music is started and stopped by the first rider only, and
 *     its tempo follows one ball: player 1's while ridden, else player 2's;
 *   - the first ball to reach the goal lets the star out; the second one
 *     just breaks; the goal hole takes one ball at a time, and lets go of
 *     one whose rider is gone;
 *   - a rider who goes down respawns like any player (respawn.cpp), and
 *     their ball comes along: it is put where the partner's ball last
 *     rolled on the ground, the player above it, and they land on it. The
 *     same when player 2 comes back (a cutscene's end, Wii Remote 2 back)
 *     while player 1 rides on;
 *   - while player 2 does not play (off, no Wii Remote 2, out of lives)
 *     their idle ball is taken out of the stage.
 *
 * The manta ray. The stage is a race (RaceManager), with a tutorial and
 * talks before it and a cutscene after it, all built around player 1 on the
 * stage's ray. Outside the race player 2 rides along, parked, as before
 * (player2.cpp). While the race runs player 2 has a ray of their own:
 *   - it joins no group (the tutorial's and the coach's messages are for
 *     the stage's ray) and waits out of the stage;
 *   - when the race runs and player 1 is on their ray, player 2 comes back
 *     (player2.cpp) above their ray, which is put beside player 1's, facing
 *     the same way; they land on it and it starts at once;
 *   - a ray whose rider is gone (parked, the race over) leaves the stage;
 *   - the race's judge follows the player further along (respawn.cpp), so
 *     either player's finish ends the race;
 *   - a fall while the race runs (or while player 1 is on the ray) is the
 *     game's own miss for both, as on a daredevil comet (respawn.cpp): the
 *     race starts again.
 */
#include "kamek.h"
#include "mp.hpp"
#include "Game/GameAudio/AudTamakoroBgmCtrl.hpp"
#include "Game/LiveActor/HitSensor.hpp"
#include "Game/LiveActor/LiveActor.hpp"
#include "Game/MapObj/BallOpener.hpp"
#include "Game/Player/Mario.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Ride/SurfRay.hpp"
#include "Game/Ride/Tamakoro.hpp"
#include "Game/Ride/TamakoroTutorial.hpp"
#include "Game/Scene/SceneObjHolder.hpp"
#include "Game/System/GameSystemFunction.hpp"
#include "Game/Util/ActorMovementUtil.hpp"
#include "Game/Util/ActorSensorUtil.hpp"
#include "Game/Util/LiveActorUtil.hpp"
#include "Game/Util/MapUtil.hpp"
#include "Game/Util/ObjUtil.hpp"
#include "Game/Util/SceneUtil.hpp"
#include "Game/Util/SoundUtil.hpp"
#include <revolution/os.h>
#include <mem.h>

#define BALL_RADIUS 150.0f
#define BALL_BESIDE 340.0f    // player 2's ball starts this far beside the stage's
#define BALL_NEAR 2500.0f     // a free ball this near its player is walked to, not brought
#define RAY_BESIDE 450.0f     // player 2's ray appears this far beside player 1's...
#define RAY_ABOVE 250.0f      // ... and player 2 this far above it
#define RAY_IDLE_FRAMES 150   // a ray out in the stage this long with no rider leaves it

// Tamakoro's, SurfRay's and RaceManager's nerves (US addresses) and the
// fields used here that Petari's headers keep private.
#define NERVE_STAND_BY_BIND reinterpret_cast< const Nerve* >(0x806A1B2C)
#define NERVE_BIND_END reinterpret_cast< const Nerve* >(0x806A1B74)
#define NERVE_RAY_WAIT reinterpret_cast< const Nerve* >(0x806A1A90)
#define NERVE_RAY_RIDE_FREE reinterpret_cast< const Nerve* >(0x806A1A9C)
#define NERVE_RAY_READY reinterpret_cast< const Nerve* >(0x806A1AC0)
#define NERVE_RACE_RUNS reinterpret_cast< const Nerve* >(0x806A0258)  // RaceManagerNrvRace
#define FIELD(type, actor, offset) (*reinterpret_cast< type* >(reinterpret_cast< u8* >(actor) + (offset)))
#define BALL_MOMENT(ball) FIELD(TVec3f, ball, 0x100)
#define BALL_BGM(ball) FIELD(AudTamakoroBgmCtrl*, ball, 0x144)
#define RAY_SPEEDS 0x8C        // mSurfSpeed, mOrthoSpeed, mOrthoVelocity, mSteerRate, mSteerAccel...
#define RAY_AXES 0xA8          // ... mFront, mUp, mSide, mBaseUp, mBaseSide...
#define RAY_AXES_END 0xE4      // ... mGroundNormal
#define RAY_SIDE(ray) FIELD(TVec3f, ray, 0xC0)
#define RAY_RIDER(ray) FIELD(LiveActor*, ray, 0xFC)
#define RAY_IN_TUTORIAL_AREA(ray) FIELD(u16, ray, 0x184)  // mInTutorialArea, mInTutorial

static inline Tamakoro* ballOf(s32 index) {
    return static_cast< Tamakoro* >(mpState()->ball[index]);
}

// The player of that index rides their ball.
static bool isRiding(s32 index) {
    const MpState* state = mpState();
    const MarioActor* player = index == 0 ? state->player1 : state->player2;

    return player != nullptr && state->ball[index] != nullptr && mpIsBindHost(player, state->ball[index]);
}

// The manta ray's race runs (its count-down is over, nobody has finished).
// (Defined at the end of the file: called, not inlined into each caller.)
static bool isRaceRunning();

// Player 1 is on the manta ray and the race does not run: player 2 rides
// along, parked (player2.cpp).
bool mpRideCarriesBoth(const MarioActor* player1) {
    const LiveActor* ray = mpState()->ray[0];

    return ray != nullptr && mpIsBindHost(player1, ray) && !isRaceRunning();
}

// The ride a player is on where the partner may be put (respawn.cpp's safe
// spot, player2.cpp's come-back), else null: their ball while it rolls on
// the ground, their ray while the race runs.
const LiveActor* mpRideOnGround(const MarioActor* player) {
    const MpState* state = mpState();
    s32 index = player == state->player2 ? 1 : 0;
    const LiveActor* ride = state->ball[index];

    if (ride != nullptr) {
        return mpIsBindHost(player, ride) && MR::isBindedGround(ride) ? ride : nullptr;
    }
    ride = state->ray[index];
    return ride != nullptr && mpIsBindHost(player, ride) && isRaceRunning() ? ride : nullptr;
}

// The ride is the other player's (binds.cpp: not offered to this one).
bool mpRideOfPartner(const LiveActor* ride, bool isPlayer2) {
    const MpState* state = mpState();
    s32 partner = isPlayer2 ? 0 : 1;

    return state->player2 != nullptr && (ride == state->ball[partner] || ride == state->ray[partner]);
}

// A player's fall is the game's own miss for both now (respawn.cpp): in
// the manta ray's stage while the race runs or player 1 is on the ray. (On
// foot, before and after the ride, a player respawns at the partner as
// anywhere.)
bool mpRideMissForBoth() {
    const MpState* state = mpState();

    return state->ray[1] != nullptr && (isRaceRunning() || mpIsBindHost(state->player1, state->ray[0]));
}

/* --- the Star Ball -------------------------------------------------------- */

// Tamakoro's vtable entry for init: with the stage's ball, player 2's.
static void initBall(Tamakoro* ball, const JMapInfoIter& iter) {
    MpState* state = mpState();
    Tamakoro* second;

    ball->Tamakoro::init(iter);
    if (state->rideCreating || !MR::isEqualSceneName("Game")) {
        return;
    }
#ifdef MP_DEBUG_MEMORY
    u32 mark[2];
    mpDebugMemoryMark(mark);
#endif
    state->ball[0] = ball;
    state->rideCreating = true;
    second = new Tamakoro(ball->mName);
    second->Tamakoro::init(iter);
    state->rideCreating = false;
    state->ball[1] = second;
    state->ball2Placed = false;
    state->ride2Away = false;
#ifdef MP_DEBUG_MEMORY
    mpDebugMemoryCost("player 2's Star Ball", mark);
#endif
    mpLog("[mp] player 2's Star Ball %p made with the stage's %p\n", second, ball);
}

kmWritePointer(0x805BC7A4, initBall);

// Replaces Tamakoro::init's call of MR::declarePowerStar: once, by the
// stage's ball.
static void declareBallStar(const NameObj* ball) {
    if (!mpState()->rideCreating) {
        MR::declarePowerStar(ball);
    }
}

kmCall(0x803379EC, declareBallStar);

// Replaces Tamakoro::exeBindStartLand's call of TamakoroTutorial::requestEnd
// (the game's balls all have a tutorial: a ball without one called it on a
// null pointer).
static void endTutorial(TamakoroTutorial* tutorial) {
    if (tutorial != nullptr) {
        tutorial->requestEnd();
    }
}

kmCall(0x80339058, endTutorial);

// The partner of the player the running ball code acts for rides a ball:
// the ride's music plays already.
static inline bool isPartnerRiding() {
    return isRiding(mpState()->p2Context ? 0 : 1);
}

// Replace Tamakoro::requestBind's call of MR::stopStageBGM and
// Tamakoro::exeBindStartLand's calls of MR::startStageBGM and
// AudTamakoroBgmCtrl::init (a rider gets on: the stage's music gives way to
// the ride's): not while the partner rides.
static void stopMusicForRide(u32 frames) {
    if (!isPartnerRiding()) {
        MR::stopStageBGM(frames);
    }
}

static void startRideMusic(const char* name, bool flag) {
    if (!isPartnerRiding()) {
        MR::startStageBGM(name, flag);
    }
}

static void initRideMusic(AudTamakoroBgmCtrl* music) {
    if (!isPartnerRiding()) {
        music->init();
    }
}

kmCall(0x803386AC, stopMusicForRide);
kmCall(0x80338EBC, startRideMusic);
kmCall(0x80338ECC, startRideMusic);
kmCall(0x80338ED4, initRideMusic);

// Replaces Tamakoro::control's call of AudTamakoroBgmCtrl::control (the
// music's tempo follows the ball's speed): by one ball only, player 1's
// while ridden, else player 2's.
static void controlRideMusic(AudTamakoroBgmCtrl* music, f32 speed, bool disabled, s32 frames) {
    s32 lead = isRiding(0) ? 0 : isRiding(1) ? 1 : -1;

    if (lead < 0 || music == BALL_BGM(ballOf(lead))) {
        music->control(speed, disabled, frames);
    }
}

kmCall(0x80337D84, controlRideMusic);

// Replaces Tamakoro::exeBindEnd's call of MR::requestAppearPowerStar (the
// ball broke at the goal): the first ball's only.
static void appearBallStar(const NameObj* ball, const TVec3f& pos) {
    if (!MR::isStageStatePowerStarAppeared()) {
        MR::requestAppearPowerStar(ball, pos);
    }
}

kmCall(0x80339D24, appearBallStar);

// BallOpener's vtable entry for receiveOtherMsg (a ball rolls into the goal
// hole): a second ball waits while the hole holds the first (and its rider:
// moveHole below). (The hole
// keeps one ball: it took the newcomer and left the first one in it, its
// rider stuck on it, its collision off for good.)
static bool takeBallInHole(BallOpener* hole, u32 msg, HitSensor* sender, HitSensor* receiver) {
    if (hole->mBoundSensor != nullptr && hole->mBoundSensor != sender) {
        return false;
    }
    return hole->BallOpener::receiveOtherMsg(msg, sender, receiver);
}

kmWritePointer(0x8057AF60, takeBallInHole);

// BallOpener's vtable entry for movement (LiveActor::movement): before the
// hole's nerve runs, a ball whose rider is gone (taken off it by a respawn,
// a cutscene, Wii Remote 2 dropping out: the ball waits for a rider again,
// NERVE_STAND_BY_BIND) no longer holds the hole. Held on, it kept the
// other ball out for up to 225 frames (the hole's centring, at most 180,
// then its opening); the hole went on setting its velocity after it was
// brought along to the partner (pulled back towards the hole's axis), and
// the opening's end message broke it there once its rider was back on it.
// The hole waits again (its wait nerve is the one that reads mBoundSensor
// before using it): the next ball to roll in is taken. (In the game alone
// a ball in the hole always has its rider: a miss ends the stage.)
#define NERVE_HOLE_WAIT reinterpret_cast< const Nerve* >(0x806A0478)  // BallOpenerNrvWait

static void moveHole(BallOpener* hole) {
    if (hole->mBoundSensor != nullptr && hole->mBoundSensor->mHost->isNerve(NERVE_STAND_BY_BIND)) {
        mpLog("[mp] the goal hole lets go of a ball with no rider\n");
        hole->mBoundSensor = nullptr;
        hole->setNerve(NERVE_HOLE_WAIT);
    }
    hole->LiveActor::movement();
}

kmWritePointer(0x8057AF00, moveHole);

/* --- the manta ray -------------------------------------------------------- */

// SurfRay's vtable entry for init: with the stage's ray, player 2's.
static void initRay(SurfRay* ray, const JMapInfoIter& iter) {
    MpState* state = mpState();
    SurfRay* second;

    ray->SurfRay::init(iter);
    if (state->rideCreating || !MR::isEqualSceneName("Game")) {
        return;
    }
#ifdef MP_DEBUG_MEMORY
    u32 mark[2];
    mpDebugMemoryMark(mark);
#endif
    state->ray[0] = ray;
    state->rideCreating = true;
    second = new SurfRay(ray->mName, 0);
    second->SurfRay::init(iter);
    state->rideCreating = false;
    second->makeActorDead();
    state->ray[1] = second;
    state->ride2Away = true;
#ifdef MP_DEBUG_MEMORY
    mpDebugMemoryCost("player 2's manta ray", mark);
#endif
    mpLog("[mp] player 2's manta ray %p made with the stage's %p\n", second, ray);
}

kmWritePointer(0x805BBFF8, initRay);

// Replaces SurfRay::init's call of MR::joinToGroupArray (the ray joins the
// coach's group: the tutorial's messages go to its members): not player
// 2's ray.
static void* joinRayGroup(LiveActor* ray, const JMapInfoIter& iter, const char* name, s32 max) {
    if (mpState()->rideCreating) {
        return nullptr;
    }
    return MR::joinToGroupArray(ray, iter, name, max);
}

kmCall(0x80330E04, joinRayGroup);

/* --- both ----------------------------------------------------------------- */

// A player is put somewhere by the mod (a respawn, player 2 coming back):
// their ride comes along. In: the spot the partner stands or rides at and
// "up" there. True: the ride is there now, and *pos is where the player
// goes, above it; they land on it.
//   - A Star Ball rests at the spot, unless the partner is on foot and the
//     ball lies on the ground near by (the player walks to it).
//   - Player 2's manta ray, while the race runs and player 1 rides: beside
//     player 1's ray, facing its way.
bool mpRideComesAlong(s32 index, TVec3f* pos, const TVec3f& up) {
    MpState* state = mpState();
    Tamakoro* ball = ballOf(index);
    LiveActor* ray = state->ray[1];
    TVec3f at;

    if (ray != nullptr) {
        LiveActor* first = state->ray[0];

        if (index != 1 || mpRideOnGround(state->player1) == nullptr) {
            return false;
        }
        if (state->ride2Away) {
            ray->makeActorAppeared();
            state->ride2Away = false;
        }
        memset(&FIELD(u8, ray, RAY_SPEEDS), 0, RAY_AXES - RAY_SPEEDS);
        memcpy(&FIELD(u8, ray, RAY_AXES), &FIELD(u8, first, RAY_AXES), RAY_AXES_END - RAY_AXES);
        RAY_RIDER(ray) = nullptr;
        RAY_IN_TUTORIAL_AREA(ray) = 0;
        at = first->mPosition + RAY_SIDE(first) * RAY_BESIDE;
        ray->setNerve(NERVE_RAY_WAIT);
        MR::resetPosition(ray, at);
        MR::validateHitSensors(ray);
        state->ride2Idle = 0;
        pos->set(at.x + up.x * RAY_ABOVE, at.y + up.y * RAY_ABOVE, at.z + up.z * RAY_ABOVE);
        mpLog("[mp] player 2's manta ray comes along\n");
        return true;
    }
    if (state->ball[1] == nullptr || ball == nullptr) {
        return false;
    }
    if (index == 1 && state->ride2Away) {
        ball->makeActorAppeared();
        state->ride2Away = false;
    } else if (MR::isDead(ball) || ball->isNerve(NERVE_BIND_END)) {
        return false;  // broken at the goal
    }
    // (A ball in the air is on its way down a pit, however near.)
    if (!isRiding(index ^ 1) && MR::isBindedGround(ball) && ball->mPosition.squared(*pos) < BALL_NEAR * BALL_NEAR) {
        return false;
    }
    at.set(pos->x + up.x * BALL_RADIUS, pos->y + up.y * BALL_RADIUS, pos->z + up.z * BALL_RADIUS);
    ball->setNerve(NERVE_STAND_BY_BIND);
    MR::resetPosition(ball, at);
    BALL_MOMENT(ball).zero();
    MR::validateHitSensors(ball);
    pos->set(pos->x + up.x * MP_RIDE_HEIGHT, pos->y + up.y * MP_RIDE_HEIGHT, pos->z + up.z * MP_RIDE_HEIGHT);
    mpLog("[mp] player %d's Star Ball comes along\n", index + 1);
    return true;
}

// Player 2's ray: started once they are on it (it waits for the race's
// start message, which went to player 1's ray), out of the stage again when
// its rider is gone.
static void moveRay2(MpState* state, LiveActor* ray) {
    const MarioActor* player2 = mpActivePlayer2();

    if (state->ride2Away) {
        return;
    }
    if (player2 != nullptr && mpIsBindHost(player2, ray)) {
        // (After the race player 2 is parked, which takes them off the
        // ray: it leaves on the frame after.)
        state->ride2Idle = 0;
        if (isRaceRunning() && ray->isNerve(NERVE_RAY_READY)) {
            ray->setNerve(NERVE_RAY_RIDE_FREE);
        }
        return;
    }
    if (player2 == nullptr || !isRaceRunning() || ++state->ride2Idle > RAY_IDLE_FRAMES) {
        ray->makeActorDead();
        state->ride2Away = true;
    }
}

// Every frame, before the game's update.
void mpRidesFrame() {
    MpState* state = mpState();
    Tamakoro* first = ballOf(0);
    Tamakoro* second = ballOf(1);
    const MarioActor* player1 = state->player1;
    bool wanted;
    s32 i;

    // Nothing to do in a stage with neither ride (most). Not while the
    // stage loads (player 1 is placed first; the loader
    // thread still places the rest, the map's collision with it: the ground
    // probe and the actor list changes below raced it) or after its end was
    // asked for (MR::isInitializeStateEnd is false from then on), nor while
    // a reset runs (that leaves the state at its end until the stage goes).
    if (second == nullptr && state->ray[1] == nullptr || player1 == nullptr || !MR::isInitializeStateEnd() ||
        GameSystemFunction::isResetProcessing()) {
        return;
    }
    if (state->ray[1] != nullptr) {
        moveRay2(state, state->ray[1]);
    }
    if (second == nullptr) {
        return;
    }
    // Player 2's ball starts beside the stage's, on the side where there is
    // ground (else at the same place: the balls pass through each other).
    if (!state->ball2Placed) {
        TVec3f up = -player1->getAirGravityVec();
        TVec3f side;
        TVec3f toPlayer = player1->mPosition - first->mPosition;

        state->ball2Placed = true;
        side.cross(up, toPlayer);
        if (side.squared() < 1.0f) {
            side = player1->getMario()->mSideVec;
        }
        side.setLength(BALL_BESIDE);
        for (i = 0; i < 2; i++) {
            TVec3f pos = first->mPosition + side;
            TVec3f from = pos + up * BALL_RADIUS;
            TVec3f hit;

            if (MR::getFirstPolyOnLineToMap(&hit, nullptr, from, up * (-3.0f * BALL_RADIUS))) {
                MR::resetPosition(second, pos);
                break;
            }
            side = -side;
        }
    }
    // An idle ball of a player 2 who does not play is out of the stage.
    wanted = state->player2 != nullptr && state->settings.player2 && mpPadConnected(1) && !state->player2Out;
    if (!wanted && !state->ride2Away && !MR::isDead(second) && second->isNerve(NERVE_STAND_BY_BIND)) {
        second->makeActorDead();
        state->ride2Away = true;
    } else if (wanted && state->ride2Away) {
        second->makeActorAppeared();
        state->ride2Away = false;
    }
    // A ball whose rider was taken off it (a respawn, a cutscene) waits
    // with its bind sensor still off: the game never needed it again. Taken
    // off in the goal hole, it also has its collision off (Tamakoro's
    // JumpHole: it fell through the ground for ever).
    for (i = 0; i < 2; i++) {
        Tamakoro* ball = ballOf(i);

        if (!MR::isDead(ball) && ball->isNerve(NERVE_STAND_BY_BIND)) {
            MR::validateHitSensor(ball, "Bind");
            MR::onBind(ball);
        }
    }
}

// The stage goes away (player2.cpp).
void mpRidesSceneEnd() {
    MpState* state = mpState();

    state->ball[0] = nullptr;
    state->ball[1] = nullptr;
    state->ray[0] = nullptr;
    state->ray[1] = nullptr;
}

static bool isRaceRunning() {
    return MR::isExistSceneObj(SceneObj_RaceManager) && MR::getSceneObj< LiveActor >(SceneObj_RaceManager)->isNerve(NERVE_RACE_RUNS);
}
