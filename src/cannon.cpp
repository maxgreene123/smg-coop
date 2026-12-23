/* Player 2 in a cannon (MarioLauncher).
 *
 * A player walking into a cannon is bound to it (binds.cpp lets player 2
 * in). The cannon then runs as player
 * 2's like any bind: its logic and messages with player 2 as "the player"
 * (A and B read Wii Remote 2), its event cameras (the aim camera, the
 * flight camera) and camera resets go to player 2's camera (camera.cpp),
 * its shakes to player 2's half (split.cpp). What is left is the cannon's
 * own use of Wii Remote 1's pointer and of the game's camera, here:
 *   - the cannon asks where pointer 1 is (the sight, whether it may fire,
 *     the shot's direction): pointer 2 for player 2;
 *   - Wii Remote 1's "point at the screen" guidance and its cursor mode:
 *     not for player 2;
 *   - the shot goes along the ray under the pointer through player 2's view
 *     (screenpos.cpp maps the pointer to the half of the view that is set);
 *   - the aim camera (CameraDPD) turns with the pointer's place in the half
 *     of the player who aims;
 *   - the cannon's telescope frame (a full-screen layout that darkens the
 *     screen's edges while aiming) is drawn in player 2's half only,
 *     centred there;
 *   - Wii Remote 2 off the screen while aiming: the game's "2P" pointer
 *     notice (StarPointerGuidance's second frame), in player 2's half
 *     (also while player 1's guidance shows in player 1's half: two
 *     cannons at once).
 * Player 1 in a cannon while the screen is split: player 2 plays on
 * (player2.cpp); player 1's telescope frame is drawn in player 1's half,
 * the aim camera follows Wii Remote 1's pointer in that half, and player
 * 2's half keeps its own field of view. Both players may be in two cannons
 * at once. With split screen "Off", player 1's cannon carries player 2
 * along (parked), one player is let into a cannon at a time (binds.cpp),
 * and the screen splits while player 2 is in a cannon (split.cpp): the
 * aim view and the flight in player 2's half, player 1 plays on in theirs.
 * A shot that hits nothing kills its player after 360 frames (the game's
 * rule); the respawn lets go of the cannon standing (no landing jump: it
 * threw the respawned player off a ledge).
 */
#include "kamek.h"
#include "mp.hpp"
#include "Game/LiveActor/HitSensor.hpp"
#include "Game/LiveActor/Spine.hpp"
#include "Game/MapObj/MarioLauncher.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Screen/StarPointerController.hpp"
#include "Game/Screen/StarPointerDirector.hpp"
#include "Game/Screen/StarPointerGuidance.hpp"
#include "Game/Util/ActorSensorUtil.hpp"
#include "Game/Util/CameraUtil.hpp"
#include "Game/Util/GamePadUtil.hpp"
#include "Game/Util/PlayerUtil.hpp"
#include "Game/Util/MathUtil.hpp"
#include "Game/Util/ScreenUtil.hpp"
#include "Game/Util/StarPointerUtil.hpp"
#include "Game/Screen/LayoutManager.hpp"
#include <nw4r/lyt/drawInfo.h>
#include <nw4r/lyt/layout.h>
#include <nw4r/lyt/pane.h>
#include <revolution/gx/GXTransform.h>
#include <revolution/os.h>


#define AIM_NERVE 0x806A0A58   // NrvMarioLauncher::MarioLauncherNrvAim::sInstance
#define KILL_NERVE 0x806A0A60  // ... MarioLauncherNrvKill (the shot hit nothing: its player is killed)
// The cannon's aim camera (MR::declareLauncherCamera, MarioLauncher::doAim,
// CameraDPD::calc).
#define GUIDANCE_SCALE 0.75f       // the pointer guidance in a half: its text box (64% of the screen wide) fits

bool mpInCannon(const MarioActor* player) {
    return mpIsBoundByType(player, ATYPE_MARIO_LAUNCHER_BIND);
}

/* --- the cannon's pointer and camera calls ------------------------------- */

// Replaces the "li r3,0" that passes Wii Remote 1's channel to the star
// pointer reads of the cannon: Wii Remote 2's in player 2's scope.
static s32 pointerChannel() {
    return mpState()->p2Context ? 1 : 0;
}

kmCall(0x801F9ED0, pointerChannel);  // MarioLauncher::exeAim: MR::isStarPointerInScreen's channel
kmCall(0x801F9EE0, pointerChannel);  // ... MR::getStarPointerScreenPositionOrEdge's (the sight)
kmCall(0x801FA854, pointerChannel);  // MarioLauncher::doAim: MR::getStarPointerScreenPositionOrEdge's
kmCall(0x801FAA98, pointerChannel);  // MarioLauncher::doEject: MR::isStarPointerInScreen's
kmCall(0x801FAAE0, pointerChannel);  // ... MR::getStarPointerScreenPosition's (the shot)

// Replaces the cannon's calls of MR::requestMarioLauncherGuidance (Wii
// Remote 1 is asked to point at the screen, "aim with the pointer" shows):
// for player 2, the guidance's request for Wii Remote 2 (its "2P" frame
// shows while Wii Remote 2 points off the screen) and the same text as
// player 2's request (starbits.cpp's requestGuidance1P), both drawn in
// player 2's half (drawGuidance). (The "2P" request also here: the text's
// is refused while Wii Remote 1's pointer is not in use.)
static bool requestGuidance() {
    MpState* state = mpState();
    bool result;

    if (state->p2Context) {
        StarPointerFunction::getStarPointerDirector()->mGuidance->mIsActiveRequest2P = true;
        state->guidanceAsk2 = true;
    }
    result = MR::requestMarioLauncherGuidance();
    state->guidanceAsk2 = false;
    return result;
}

kmCall(0x801F9F14, requestGuidance);  // MarioLauncher::exeAim, pointer on screen
kmCall(0x801F9F34, requestGuidance);  // ... off screen
kmCall(0x801FA888, requestGuidance);  // MarioLauncher::doAim

// Replaces MarioLauncher::doAim's call of MR::startStarPointerModeMarioLauncher
// (Wii Remote 1's cursor while aiming): not for player 2. (The cannon's
// MR::endStarPointerMode then finds nothing to end.)
static void startPointerMode(void* cannon) {
    if (!mpState()->p2Context) {
        MR::startStarPointerModeMarioLauncher(cannon);
    }
#ifdef MP_DEBUG
    else {
        OSReport("[mp] player 2 aims a cannon\n");
    }
#endif
}

kmCall(0x801FA938, startPointerMode);

// Replaces MarioLauncher::doEject's call of MR::calcWorldRayDirectionFromScreen
// (the shot's direction, under the pointer, through the game's camera):
// through player 2's view for player 2.
static bool shotDirection(TVec3f* direction, const TVec2f& screenPos) {
    MpState* state = mpState();
    bool player2 = state->p2Context && !state->split.p2ViewSet;
    bool result;

    if (player2) {
        mpUsePlayer2View();
    }
    result = MR::calcWorldRayDirectionFromScreen(direction, screenPos);
    if (player2) {
        mpUsePlayer1View();
    }
#ifdef MP_DEBUG
    {
        f32 scale = 1000.0f / direction->length();
        OSReport("[mp] player %d fires a cannon at (%d %d), direction (%d %d %d) per 1000\n", state->p2Context ? 2 : 1,
                 (int)screenPos.x, (int)screenPos.y, (int)(direction->x * scale), (int)(direction->y * scale),
                 (int)(direction->z * scale));
    }
#endif
    return result;
}

kmCall(0x801FAAF0, shotDirection);

/* --- the telescope frame --------------------------------------------------- */

// A full-screen layout drawn in one half only (0 player 1's, 1 player 2's):
// scaled around the screen's centre, moved to the centre of that half
// (layout units: the screen is LAYOUT_HALF_WIDTH * 2 wide) and kept inside
// it by the scissor. In the 30 fps split mode not on the frames that draw
// the other half (the layout is already in this half: a frame would darken
// twice).
static void drawInHalf(const LayoutActor* layout, s32 half, f32 scale) {
    const MpSplit* split = &mpState()->split;
    LayoutManager* manager = layout->mLayoutManager;
    f32(*view)[4] = manager->mDrawInfo.mViewMtx.m;
    u32 left, top, width, height;

    if (split->drawHalf == (half ^ 1)) {
        return;
    }
    GXGetScissor(&left, &top, &width, &height);
    mpSetScissorUnclipped(half * (split->fbWidth / 2), top, split->fbWidth / 2, height);
    view[0][0] = view[1][1] = scale;
    view[0][3] = half ? LAYOUT_HALF_WIDTH * 0.5f : LAYOUT_HALF_WIDTH * -0.5f;
    manager->mLayout->CalculateMtx(manager->mDrawInfo);
    layout->LayoutActor::draw();
    view[0][0] = view[1][1] = 1.0f;
    view[0][3] = 0.0f;
    manager->mLayout->CalculateMtx(manager->mDrawInfo);
    mpSetScissorUnclipped(left, top, width, height);
}

// MarioLauncherLayout's vtable entry for draw (LayoutActor's; every frame,
// shown or not). Shown while the screen is split: in the half of the
// player whose cannon it is.
static void drawTelescope(const MarioLauncherLayout* layout) {
    const MarioActor* player2 = mpState()->player2;

    if (!mpState()->split.active || layout->mFlag.mIsDead) {
        layout->LayoutActor::draw();
        return;
    }
    drawInHalf(layout, mpInCannon(player2) && static_cast< const MarioLauncher* >(player2->_924->mHost)->mLayout == layout, 1.0f);
}

kmWritePointer(0x805847D8, drawTelescope);

// The pointer guidance's three parts (each a pane and the spine that shows
// and hides it): Wii Remote 1's "point at the screen" frame, Wii Remote 2's
// ("2P"), and the text of a request ("Aim with the pointer...", "Aim at the
// Luma and press B"). A part is up (or appearing, or going) unless its
// spine waits in EndWait. (Not isExistGuidance: it says no while a text
// that timed out plays its end animation.)
#define GUIDANCE_END_WAIT 0x806A22BC  // NrvStarPointerGuidance::HostTypeNrvEndWait::sInstance
#define GUIDANCE_FRAME_1P "PointerFrame1"
#define GUIDANCE_FRAME_2P "PointerFrame2"
#define GUIDANCE_TEXT "NPointerGuide"

static inline bool isPartUp(const Spine* spine) {
    return spine->getCurrentNerve() != reinterpret_cast< const Nerve* >(GUIDANCE_END_WAIT);
}

// The guidance in one half, the other player's parts hidden for that draw
// (their panes put back as they were): the other player's frame, and the
// text when it is the other player's.
static void drawGuidanceParts(StarPointerGuidance* guidance, s32 half) {
    const LayoutManager* manager = guidance->mLayoutManager;
    nw4r::lyt::Pane* frame = manager->getPane(half ? GUIDANCE_FRAME_1P : GUIDANCE_FRAME_2P);
    nw4r::lyt::Pane* text = manager->getPane(GUIDANCE_TEXT);
    bool frameShown = frame->IsVisible();
    bool textShown = text->IsVisible();

    frame->SetVisible(false);
    text->SetVisible(textShown && (mpState()->guidanceBy >> half & 1));
    drawInHalf(guidance, half, GUIDANCE_SCALE);
    frame->SetVisible(frameShown);
    text->SetVisible(textShown);
}

// StarPointerGuidance's vtable entry for draw (LayoutActor's): the pointer
// guidance is centred on the screen, across the split line. While split
// each part goes to its player's half: Wii Remote 1's frame to player 1's,
// Wii Remote 2's "2P" frame (player 2's cannon, a Luma player 2 feeds) to
// player 2's, the text to the halves of the players whose request it shows
// (starbits.cpp's guidanceBy: player 2's for a Luma player 2 feeds or a
// cannon of player 2's; player 1's when nobody's is known). With parts of
// both players up (two cannons at once) it is drawn once in each half, each
// time without the other player's parts.
static void drawGuidance(StarPointerGuidance* guidance) {
    const MpState* state = mpState();
    u32 halves = 0;  // the halves with parts up: 1 player 1's, 2 player 2's, 3 both

    if (isPartUp(guidance->mSpineFrame1P)) {
        halves = 1;
    }
    if (isPartUp(guidance->mSpineFrame2P)) {
        halves |= 2;
    }
    if (isPartUp(guidance->mSpineGuidance)) {
        halves |= state->guidanceBy != 0 ? state->guidanceBy : 1;
    }
    if (!state->split.active || halves == 0) {
#ifdef MP_DEBUG
        mpState()->debug.guidanceHalf = -1;
#endif
        guidance->LayoutActor::draw();
        return;
    }
#ifdef MP_DEBUG
    mpState()->debug.guidanceHalf = halves == 3 ? 2 : halves >> 1;
#endif
    if (halves == 3) {
        drawGuidanceParts(guidance, 0);
        drawGuidanceParts(guidance, 1);
        return;
    }
    drawInHalf(guidance, halves >> 1, GUIDANCE_SCALE);
}

kmWritePointer(0x805C5450, drawGuidance);

/* --- letting go while aiming ----------------------------------------------- */

// Replaces MarioLauncher::receiveOtherMsg's call of doLanding on RUSH_CANCEL
// (a player who lets go: player 2 parked for a cutscene or respawning,
// binds.cpp's mpDropBind). The game lets go only in flight; player 2 may be
// aiming: first leave the aim as B does (doReject: the sight and telescope
// frame off, the cannon shown again).
static bool cancelRide(MarioLauncher* cannon, s32 msg) {
    if (mpState()->p2Context && cannon->mSpine->mCurrNerve == reinterpret_cast< const Nerve* >(AIM_NERVE)) {
        cannon->doReject();
    }
    return cannon->doLanding(msg);
}

kmCall(0x801FA664, cancelRide);

// Replaces MarioLauncher::doLanding's call of MR::endBindAndPlayerJump (the
// player lets go with a jump along the shell's last movement). After a
// shot that hit nothing (nerve Kill: the game killed its player, the
// respawn lets go and puts them above the partner's last safe spot): let
// go standing, without the jump (it carried the respawned player off the
// ledge). Either player.
static void landJump(LiveActor* cannon, const TVec3f& jump, u32 flags) {
    if (cannon->mSpine->mCurrNerve == reinterpret_cast< const Nerve* >(KILL_NERVE)) {
        MR::endBindAndPlayerWait(cannon);
        return;
    }
    MR::endBindAndPlayerJump(cannon, jump, flags);
}

kmCall(0x801FAF9C, landJump);

// Replaces CameraDPD::calc's call of MR::getCorePadPointingPos (Wii Remote
// 1's pointer, -1..1 across the screen, turns player 1's aim camera; player
// 2's camera asks in player 2's scope: Wii Remote 2's): while split, across
// that player's half, as the sight and the shot see it.
static void aimPointingPos(TVec2f* pos, s32 channel) {
    const MpState* state = mpState();

    MR::getCorePadPointingPos(pos, channel);
    if (state->split.active) {
        pos->x = pos->x * 2.0f + (state->p2Context ? -1.0f : 1.0f);
    }
}

kmCall(0x8009836C, aimPointingPos);
