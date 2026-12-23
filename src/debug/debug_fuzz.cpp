/* MP_DEBUG_FUZZ=SEED (debug builds): both players play at random.
 *
 * A search for faults no written test goes near: each player runs about,
 * jumps, spins, crouches and ground-pounds, shoots star bits and turns
 * the camera by chance, in whatever stage the build starts. They walk into
 * enemies, off edges, into water, onto launch stars and into characters,
 * die and respawn, alone and both at once. Nothing is judged but the run
 * itself: no crash screen, no invalid read or write, and the run reaches
 * its end (-D MP_DEBUG_END=N: `test done: t=N`).
 *
 *   sh scripts/fuzz.sh GALAXY...
 *
 * The input comes from the frame count and the seed alone (no state), so a
 * run can be repeated: time is cut into pieces of FUZZ_PIECE frames per
 * player, and a hash of (seed, piece, player) picks the piece's stick
 * direction and buttons:
 *   stick   one of 8 directions; 1 piece in 8 none
 *           (half of the time, the first half of every FUZZ_LONG frames:
 *           straight ahead, so the players leave the place they started in)
 *   A       1 in 3: pressed for 12 frames (a jump; in a talk, the next page)
 *   shake   1 in 4: at the piece's start (a spin)
 *   Z       1 in 6: frames 14 to 24 (crouch; after a jump, a ground pound)
 *   B       1 in 8: at frame 5 (a star bit)
 *   D-pad   1 in 8: left or right held (the camera turns); 1 in 32: up
 *           (first-person view) with down at the piece's end
 *   C       1 in 16: at frame 8 (the camera behind the player)
 * During a cutscene only A is pressed (5 frames in every 40), so talks and
 * windows close. Player 2's remote is driven only while player 2 exists.
 * Every 450 frames from t=1200 a player is put beside an object of the
 * stage picked by the hash (mpDebugFuzzFrame): `fuzz t=N: player K to
 * object ...`. Wii Remote 2 drops out now and then, for 2 frames to 4
 * seconds (mpDebugFuzzPadGone): player 2 parks and comes back, wherever
 * they are. Every frame the rules of two-player play are checked
 * (checkRules): a broken one logs `fuzz BAD t=N: ...`.
 * MP_DEBUG_FUZZ_TOUR=N: a tour of the galaxies (tour, below).
 */
#include "kamek.h"
#include "mp.hpp"

#ifdef MP_DEBUG
#ifndef MP_DEBUG_FUZZ
void mpDebugFuzzFrame(MpState*) {
}

void mpDebugFuzzInput() {
}
#else
#include "Game/LiveActor/AllLiveActorGroup.hpp"
#include "Game/LiveActor/LiveActor.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Player/MarioHolder.hpp"
#include "Game/Util/LiveActorUtil.hpp"
#include "Game/Util/ObjUtil.hpp"
#include <revolution/os.h>
#include "Game/System/WPad.hpp"
#include "Game/System/WPadHVSwing.hpp"
#include "Game/System/WPadHolder.hpp"
#include "Game/System/WPadStick.hpp"
#include "Game/Util/DemoUtil.hpp"
#include "Game/Util/GamePadUtil.hpp"
#include "Game/Util/SequenceUtil.hpp"
#include "Game/LiveActor/Spine.hpp"
#include "Game/Scene/Scene.hpp"
#include "Game/Scene/SceneObjHolder.hpp"
#include "Game/Scene/StopSceneController.hpp"
#include "Game/System/GameSystem.hpp"
#include "Game/System/GameSystemSceneController.hpp"

#define FUZZ_PIECE 40
#define FUZZ_LONG 480
#define KPAD_Z 0x2000  // Nunchuk

static u32 hash(u32 piece, u32 channel) {
    u32 h = (MP_DEBUG_FUZZ + 1) * 2654435761u ^ piece * 40503u ^ (channel + 1) * 0x9E3779B9u;

    h ^= h >> 15;
    h *= 0x2C1B3C6Du;
    h ^= h >> 12;
    h *= 0x297A2D39u;
    h ^= h >> 15;
    return h;
}

static void press(u32* words, u32 buttons, bool trigger) {
    words[1] |= buttons;  // held
    if (trigger) {
        words[2] |= buttons;  // just pressed
    }
}

// Every FUZZ_VISIT frames from t=FUZZ_VISIT_FROM on, a player is put beside
// an object of the stage picked by the hash (an enemy, a character, a launch
// star, an item, a platform...), a little above it: one time both players
// (player 2 beside player 1), the next time player 2 alone, so the two are
// often far apart. What happens there is up to the random input.
#define FUZZ_VISIT 450
#define FUZZ_VISIT_FROM 1200
#define FUZZ_VISIT_UP 200.0f

// What must hold on every frame of a two-player stage, whatever the players
// do. A broken rule logs one "fuzz BAD" line (scripts/fuzz.sh counts them as
// errors):
//   - between frames nothing is left as player 2's: the remote swap is off
//     and "the player" is player 1;
//   - positions are numbers, and inside the game's world;
//   - a respawn is carried out within a second;
//   - player 2, with lives left and Wii Remote 2 on, is not left parked
//     while player 1 stands or swims for 20 seconds in all (no cutscene,
//     alive, free);
//   - player 1 is not left held (sitting out, listening) for more than 20
//     seconds with no cutscene.
#define FUZZ_STUCK 1200

static bool isBadPlace(const TVec3f& p) {
    return !(p.x > -1e7f && p.x < 1e7f && p.y > -1e7f && p.y < 1e7f && p.z > -1e7f && p.z < 1e7f);  // (NaN fails too)
}

static void bad(const MpState* state, const char* what) {
    OSReport("[mp] fuzz BAD t=%u: %s\n", state->debug.stageFrames, what);
}

// Player 1's update has not run for 2 seconds with no cutscene (the nerve
// step stands still): what holds the stage? The game scene's state (the
// address of its nerve: NrvGameScene's sInstance objects in symbols.txt,
// 0x806A1BD0 is play), the frames a scene stop has left, the pause menu.
#define FUZZ_FROZEN 120

static void frozen(MpState* state, const MarioActor* player1) {
    MpDebug* debug = &state->debug;
    s32 step = player1->mSpine->mStep;
    const Scene* scene;
    u32 nerve;

    debug->fuzzFrozen = step == debug->fuzzStep && !MR::isDemoActive() && !state->player1Parked ? debug->fuzzFrozen + 1 : 0;
    debug->fuzzStep = step;
    if (debug->fuzzFrozen != FUZZ_FROZEN || debug->stageFrames < FUZZ_VISIT_FROM) {
        return;  // (not in the stage's intro)
    }
    scene = (*reinterpret_cast< GameSystem** >(0x806A1228))->mSceneController->getCurrentSceneForExecute();
    nerve = scene != nullptr && scene->mSpine != nullptr ? reinterpret_cast< u32 >(scene->mSpine->mCurrNerve) : 0;
    if (nerve != 0x806A1BD0) {
        // Not in play (GameSceneAction): a state of the game's own. A comet's
        // retry buttons and GAME OVER's save window wait for a pointer, which
        // the random input does not give; a movie plays to its end.
        OSReport("[mp] fuzz t=%u: the stage stands at the game's %s (scene nerve %08x)\n", debug->stageFrames,
                 nerve == 0x806A1BE4 ? "comet retry buttons" : nerve == 0x806A1BE8 ? "GAME OVER save window" :
                 nerve == 0x806A1BEC ? "movie" : "own state", nerve);
        return;
    }
    OSReport("[mp] fuzz BAD t=%u: player 1's update has not run for 2 seconds with no cutscene: scene nerve %08x, scene stop %d, "
             "settings menu %d, p1 hidden %d bound %d free %d health %d, p2 parked %d out %d\n",
             debug->stageFrames, nerve,
             (int)MR::getSceneObj< StopSceneController >(SceneObj_StopSceneController)->mFrame, state->menu.open, player1->_482,
             player1->_934, player1->isEnableNerveChange(), (int)player1->mHealth, state->player2Parked, state->player2Out);
}

static void checkRules(MpState* state) {
    MpDebug* debug = &state->debug;
    MarioActor* player1 = state->player1;
    MarioActor* player2 = state->player2;
    bool playing;

    if (player1 == nullptr || player2 == nullptr) {
        debug->fuzzParked = debug->fuzzHeld = debug->fuzzPending[0] = debug->fuzzPending[1] = debug->fuzzFrozen = 0;
        return;
    }
    frozen(state, player1);
    if (state->p2Context && debug->frame % 60 == 0) {
        bad(state, "the remote swap is on between frames");
    }
    if (MR::getMarioHolder()->getMarioActor() != player1 && debug->frame % 60 == 0) {
        bad(state, "the player is not player 1 between frames");
    }
    if ((isBadPlace(player1->mPosition) || isBadPlace(player2->mPosition)) && debug->frame % 60 == 0) {
        bad(state, "a player's position is not a place");
    }
    for (s32 i = 0; i < 2; i++) {
        // (Not while player 1's miss runs: a player 2 who went down in the
        // same moment sits it out, and the stage starts again or ends.)
        debug->fuzzPending[i] = state->respawnPending[i] && player1->isEnableNerveChange() ? debug->fuzzPending[i] + 1 : 0;
        if (debug->fuzzPending[i] == 60) {
            bad(state, i == 0 ? "player 1's respawn has waited a second" : "player 2's respawn has waited a second");
        }
    }
    playing = !MR::isDemoActive() && player1->isEnableNerveChange() && !player1->_482 && !player1->_934;
    // (Player 2 joins once player 1 stands or swims, player2.cpp: only such
    // frames count. A player 1 wedged in mid-air by a visit kept player 2
    // waiting for 20 seconds, as the rules have it.)
    if (!(state->player2Parked && !state->player2FlyIn && state->player2Lives > 0 && state->settings.player2 &&
          mpPadConnected(1))) {
        debug->fuzzParked = 0;
    } else if (playing && (player1->getMovementStates()._1 || player1->IsMarioSwimming()) &&
               ++debug->fuzzParked == FUZZ_STUCK) {
        const char* cutscene = mpPlayer2Cutscene(player1);
        const void* status = player1->getMario()->_97C;  // Mario's first active state (its vtable names it), or null

        bad(state, "player 2 has been parked while player 1 stood or swam for 20 seconds in all");
        OSReport("[mp] fuzz: player 1 on the ground %d, swimming %d, stood %u frames, sit-out \"%s\", opening camera %d, "
                 "player 2 out %d, player 1's state %08x\n",
                 player1->getMovementStates()._1, player1->IsMarioSwimming(), state->player1LandedFrames,
                 cutscene != nullptr ? cutscene : "", MR::isStageStateScenarioOpeningCamera(), state->player2Out,
                 status != nullptr ? *static_cast< const u32* >(status) : 0);
    }
    debug->fuzzHeld = (state->player1Parked || state->player1Listening) && !MR::isDemoActive() ? debug->fuzzHeld + 1 : 0;
    if (debug->fuzzHeld == FUZZ_STUCK) {
        bad(state, "player 1 has been held for 20 seconds with no cutscene");
    }
}

#ifdef MP_DEBUG_FUZZ_TOUR
// MP_DEBUG_FUZZ_TOUR=N: a tour of the galaxies. At a t between N and 2N
// (the hash picks it) the stage is left for another galaxy the hash picks, as
// the pause menu's Warp row leaves one (MR::requestChangeStageInGameMoving),
// whatever the players are doing just then: dead, parked, on a ride, in a
// talk, Wii Remote 2 gone. A search for what one stage leaves behind for the
// next. After MP_DEBUG_FUZZ_STAGES stages (default 8): "test done: tour".
#ifndef MP_DEBUG_FUZZ_STAGES
#define MP_DEBUG_FUZZ_STAGES 8
#endif

static void tour(MpState* state) {
    static const char* const cGalaxies[] = {
        "AstroGalaxy",          "BattleShipGalaxy",        "BeltConveyerExGalaxy",    "BreakDownPlanetGalaxy",
        "CannonFleetGalaxy",    "CocoonExGalaxy",          "CosmosGardenGalaxy",      "CubeBubbleExLv1Galaxy",
        "CubeBubbleExLv2Galaxy", "DarkRoomGalaxy",         "EggStarGalaxy",           "FactoryGalaxy",
        "FishTunnelGalaxy",     "FlipPanelExGalaxy",       "FloaterOtaKingGalaxy",    "HeavenlyBeachGalaxy",
        "HeavensDoorGalaxy",    "HellProminenceGalaxy",    "HoneyBeeExGalaxy",        "HoneyBeeKingdomGalaxy",
        "IceVolcanoGalaxy",     "KoopaBattleVs1Galaxy",    "KoopaBattleVs2Galaxy",    "KoopaBattleVs3Galaxy",
        "KoopaJrShipLv1Galaxy", "OceanFloaterLandGalaxy",  "OceanPhantomCaveGalaxy",  "OceanRingGalaxy",
        "PeachCastleFinalGalaxy", "PeachCastleGardenGalaxy", "PhantomGalaxy",         "ReverseKingdomGalaxy",
        "SandClockGalaxy",      "SkullSharkGalaxy",        "SnowCapsuleGalaxy",       "StarDustGalaxy",
        "SurfingLv1Galaxy",     "SurfingLv2Galaxy",        "TamakoroExLv1Galaxy",     "TamakoroExLv2Galaxy",
        "TearDropGalaxy",       "TeresaMario2DGalaxy",     "TransformationExGalaxy",  "TriLegLv1Galaxy",
    };
    MpDebug* debug = &state->debug;
    u32 h = hash(debug->fuzzStages + 0x2000, 9);
    const char* galaxy = cGalaxies[(h >> 8) % (sizeof(cGalaxies) / sizeof(cGalaxies[0]))];

    if (state->player2 == nullptr) {
        debug->fuzzAsked = false;  // between stages
        return;
    }
    if (debug->fuzzAsked || debug->stageFrames < MP_DEBUG_FUZZ_TOUR + h % MP_DEBUG_FUZZ_TOUR || !mpDebugSceneRuns()) {
        return;
    }
    debug->fuzzAsked = true;
    if (++debug->fuzzStages == MP_DEBUG_FUZZ_STAGES) {
        OSReport("[mp] test done: tour\n");
        return;
    }
    OSReport("[mp] fuzz t=%u: tour, stage %u is %s (leaving with p2 parked %d, respawns pending %d %d, cutscene %d, lives %d)\n",
             debug->stageFrames, debug->fuzzStages + 1, galaxy, state->player2Parked, state->respawnPending[0],
             state->respawnPending[1], MR::isDemoActive(), state->player2Lives);
    MR::requestChangeStageInGameMoving(galaxy, 1);
}
#endif

void mpDebugFuzzFrame(MpState* state) {
    u32 t = state->debug.stageFrames;
    MarioActor* player1 = state->player1;
    MarioActor* player2 = mpActivePlayer2();
    AllLiveActorGroup* group;
    u32 visit;
    u32 h;

#ifdef MP_DEBUG_FUZZ_TOUR
    tour(state);
#endif
    checkRules(state);
    if (player1 == nullptr || player2 == nullptr || t < FUZZ_VISIT_FROM || t % FUZZ_VISIT != 0 || MR::isDemoActive() ||
        !player1->isEnableNerveChange() || !player2->isEnableNerveChange() || state->respawnPending[0] ||
        state->respawnPending[1]) {
        return;
    }
    group = MR::getAllLiveActorGroup();
    visit = t / FUZZ_VISIT;
    h = hash(visit + 0x1000, 7);
    for (s32 tries = 0; tries < 32; tries++) {
        LiveActor* actor = group->getActor((h + tries * 97) % group->getObjNum());
        MarioActor* who = (visit & 1) != 0 ? player2 : player1;
        TVec3f up;
        TVec3f pos;

        if (actor == nullptr || actor == player1 || actor == state->player2 || MR::isDead(actor) || MR::isClipped(actor) ||
            actor->getSensor("body") == nullptr || actor->mPosition.squared() < 1.0f) {
            continue;  // (at the origin: objects without a place of their own)
        }
        if (who->_934 || (who == player1 && player2->_934)) {
            return;  // held by a ride, a pole, a launch star: left there
        }
        up = -who->getAirGravityVec();
        pos = actor->mPosition + up * FUZZ_VISIT_UP;
        state->landingFrames = 0;  // (flyin.cpp's landing guard would take player 2 back)
        mpWarpPlayer(who, pos);
        if (who == player1) {
            mpWarpBeside(player2, player1);
        }
        OSReport("[mp] fuzz t=%u: player %d to object %p (vtable %08x) at (%d %d %d)\n", t, who == player1 ? 1 : 2, actor,
                 *reinterpret_cast< u32* >(actor), (int)actor->mPosition.x, (int)actor->mPosition.y, (int)actor->mPosition.z);
        return;
    }
}

// Wii Remote 2 has dropped out (input.cpp, mpPadConnected): from t=1200, in
// one piece of FUZZ_DROP frames in four, from a moment in it the hash picks.
// Half of the drop-outs last 2 to 9 frames (a loose Nunchuk plug), the others
// half a second to 4 seconds (cut off at the piece's end).
#define FUZZ_DROP 300

bool mpDebugFuzzPadGone() {
    u32 t = mpState()->debug.stageFrames;
    u32 h = hash(t / FUZZ_DROP + 0x3000, 5);
    u32 at = t % FUZZ_DROP;
    u32 from = (h >> 4) % 240;
    u32 length = ((h >> 20) & 1) != 0 ? 2 + (h >> 12) % 8 : 30 + (h >> 12) % 210;

    return t >= 1200 && (h & 3) == 0 && at >= from && at < from + length;
}

void mpDebugFuzzInput() {
    static const f32 cDirections[8][2] = { { 1.0f, 0.0f },  { 0.7f, 0.7f },   { 0.0f, 1.0f },  { -0.7f, 0.7f },
                                           { -1.0f, 0.0f }, { -0.7f, -0.7f }, { 0.0f, -1.0f }, { 0.7f, -0.7f } };
    MpState* state = mpState();
    u32 frame = state->debug.frame;

    if (state->player1 == nullptr) {
        return;  // (not in a stage)
    }
    for (u32 channel = 0; channel < 2; channel++) {
        WPad* pad = MR::getWPad(channel);
        u32* words = mpPadButtons(channel);
        u32 time = frame + channel * 17;
        u32 at = time % FUZZ_PIECE;
        u32 h = hash(time / FUZZ_PIECE, channel);

        if (pad == nullptr || words == nullptr || (channel == 1 && state->player2 == nullptr)) {
            continue;
        }
        if (MR::isDemoActive()) {
            if (at < 5) {
                press(words, KPAD_A, at == 0);
            }
            continue;
        }
        if ((hash(time / FUZZ_LONG + 0x5555, channel) & 1) != 0 && time % FUZZ_LONG < FUZZ_LONG / 2) {
            // A long run one way, so the players leave the place they started in.
            pad->mStick->mStick.x = 0.0f;
            pad->mStick->mStick.y = 1.0f;
            pad->mStick->mSpeed = 1.0f;
        } else if ((h & 7) != 0) {
            const f32* direction = cDirections[(h >> 3) & 7];
            pad->mStick->mStick.x = direction[0];
            pad->mStick->mStick.y = direction[1];
            pad->mStick->mSpeed = 1.0f;
        }
        if ((h >> 6) % 3 == 0 && at < 12) {
            press(words, KPAD_A, at == 0);
        }
        if (((h >> 8) & 3) == 0 && at == 0) {
            pad->mCorePadSwing->mIsSwing = true;
            pad->mCorePadSwing->mIsTriggerSwing = true;
        }
        if ((h >> 10) % 6 == 0 && at >= 14 && at < 24) {
            press(words, KPAD_Z, at == 14);
        }
        if (((h >> 13) & 7) == 0 && at == 5) {
            press(words, KPAD_B, true);
        }
        if (((h >> 16) & 7) == 0) {
            press(words, (h >> 19) & 1 ? KPAD_LEFT : KPAD_RIGHT, at == 0);
        } else if (((h >> 16) & 31) == 1) {
            if (at == 2) {
                press(words, KPAD_UP, true);
            } else if (at == FUZZ_PIECE - 2) {
                press(words, KPAD_DOWN, true);
            }
        }
        if (((h >> 21) & 15) == 0 && at == 8) {
            press(words, KPAD_C, true);
        }
    }
}
#endif
#endif
