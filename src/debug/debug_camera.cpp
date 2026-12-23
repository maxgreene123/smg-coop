/* MP_DEBUG_CAMERA_AREA [MP_DEBUG_CAMERA_AREA_X/Y/Z] (debug builds): player
 * 2's camera (camera.cpp: a second set of the game's own) in a camera area,
 * held against player 1's at the same spot. The spot must be on the ground;
 * default: Good Egg's pirate ship (Mario's start 15 of
 * OceanTwinPiratesZone, area c:0451, looking along +X).
 * t = frames since player 2 appeared.
 *   t=1100-1135  outside (both players at the start): Wii Remote 2's D-pad
 *                left, the camera turns
 *   t=1150       player 2 put at the spot: the camera starts over there (a
 *                cut), by the area
 *   t=1260-1295  D-pad left again: a camera that looks one fixed way stays
 *   t=1400       player 2 put beside player 1 (no area); t=1420-1455 D-pad
 *                left: the camera turns again
 *   t=1480       player 1 put at the spot (player 2 stays out): the game's
 *                own camera there
 *   t=1699       "camera area same: ...": the angle between player 2's
 *                camera at t=1250 and player 1's now (cosine x1000), and
 *                how far their places differ, each as seen from its player.
 *                The same camera: 1000 and next to nothing, where the
 *                area's camera depends on the spot only.
 * Lines "camera area t=N ...: p2 area A ... dot D": D is the cosine
 * (x1000) between player 2's camera's direction and the direction the
 * area's data ask for (expectedDirection), both levelled; "p1 camera ...
 * dot" the same for player 1's camera. A is "cat C" (the areas looked up: 1
 * walking, 2 swimming, 4 at the water's surface) and the area's chunk and
 * camera type (0 a fixed direction, 1 a tower, 5 a fixed point, 34 a 2D
 * section's slide...). Ends at t=1700 with "test done: camera area".
 *
 * MP_DEBUG_CAMERA_AREA=2 [_X/_Y/_Z] [_STICK_X/_STICK_Y] [_BACK]: player 2
 * walks (or swims) through camera areas. t=1150 put at the spot; t=1200 to
 * 1599 Wii Remote 2's stick held (default right: round a tower; _BACK: the
 * other way from t=1400); t=1620 player 1 put at the spot (player 1's
 * camera there, "p1 camera" lines from t=1640). Lines every 10 frames
 * ("walk"), on each change of the area's camera type ("area changed") and
 * for the 10 frames after it ("blend": the direction's turn in the frame,
 * cosine x1000, and the eye's step); "snap" for a frame whose turn is over
 * 10 degrees or whose eye jumps more than 2000 (none: a pass); at t=1605
 * the largest of both.
 *
 * MP_DEBUG_SHAKE (debug builds): camera shakes per half (split.cpp). A
 * strong shake (MR::shakeCameraStrong) is asked for at t=1200 as player 2
 * (in their scope), at t=1300 as from player 1's own update, at t=1400 by
 * nobody (the world's). For 30 frames after each, a line
 *   shake t=N: half 1 A, half 2 B
 * gives the offset (x100000) each half's projection was last set up with.
 * A pass: after t=1200 only half 2 moves, after t=1300 only half 1, after
 * t=1400 both, by the same amount. Ends at t=1450 with "test done: shake".
 */
#include "kamek.h"
#include "mp.hpp"

#ifdef MP_DEBUG
#if !defined(MP_DEBUG_CAMERA_AREA) && !defined(MP_DEBUG_SHAKE)
void mpDebugCameraFrame(MpState*) {
}

void mpDebugCameraInput() {
}
#elif defined(MP_DEBUG_SHAKE)
#include "Game/Util/ObjUtil.hpp"
#include <revolution/os.h>

static void shakeAsPlayer2(s32) {
    MR::shakeCameraStrong();
}

void mpDebugCameraFrame(MpState* state) {
    u32 t = state->debug.stageFrames;

    if (state->player2 == nullptr) {
        return;
    }
    if (t == 1200) {
        mpActAsPlayer2(shakeAsPlayer2, 0);
    }
    if (t == 1300) {
        state->player1Moving = true;
        MR::shakeCameraStrong();
        state->player1Moving = false;
    }
    if (t == 1400) {
        MR::shakeCameraStrong();
    }
    if (t >= 1200 && t < 1430 && t % 100 < 30) {
        OSReport("[mp] shake t=%u: half 1 %d, half 2 %d\n", t, (int)(state->debug.shakeSeen[0] * 100000.0f),
                 (int)(state->debug.shakeSeen[1] * 100000.0f));
    }
    if (t == 1450) {
        mpDebugTestDone("shake");
    }
}

void mpDebugCameraInput() {
}
#elif defined(MP_DEBUG_CAMERA_AREA)
#include "Game/AreaObj/CubeCamera.hpp"
#include "Game/Camera/CameraCalc.hpp"
#include "Game/Camera/CameraContext.hpp"
#include "Game/Camera/CameraDirector.hpp"
#include "Game/Camera/CameraParamChunk.hpp"
#include "Game/Camera/CameraParamChunkHolder.hpp"
#include "Game/Camera/CameraParamChunkID.hpp"
#include "Game/Camera/CameraRegisterHolder.hpp"
#include "Game/Player/Mario.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Player/MarioState.hpp"
#include "Game/Player/MarioSwim.hpp"
#include "Game/Scene/SceneObjHolder.hpp"
#include "Game/System/WPad.hpp"
#include "Game/System/WPadHolder.hpp"
#include "Game/System/WPadStick.hpp"
#include "Game/Util/AreaObjUtil.hpp"
#include "Game/Util/MathUtil.hpp"
#include "Game/Util/SceneUtil.hpp"
#include <revolution/os.h>
#include <cstdio>
#include <cstring>

#ifndef MP_DEBUG_CAMERA_AREA_X
#define MP_DEBUG_CAMERA_AREA_X 22894.0f
#define MP_DEBUG_CAMERA_AREA_Y 9300.0f
#define MP_DEBUG_CAMERA_AREA_Z (-36325.0f)
#endif

/* --- what a camera area's camera does ------------------------------------- */

/* The direction the game's camera takes in a camera area, worked out from
 * the area's data without running that camera: what the test holds both
 * players' cameras against. (Until 2026-12-22 player 2's own camera went by
 * this, in split.cpp.)
 */
static f32 dot(const f32* a, const f32* b) {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

static void cross(f32* out, const f32* a, const f32* b) {
    f32 x = a[1] * b[2] - a[2] * b[1];
    f32 y = a[2] * b[0] - a[0] * b[2];
    f32 z = a[0] * b[1] - a[1] * b[0];
    out[0] = x;
    out[1] = y;
    out[2] = z;
}

static void copy(f32* dst, const f32* src) {
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
}

// out = a - b.
static void sub(f32* out, const f32* a, const f32* b) {
    out[0] = a[0] - b[0];
    out[1] = a[1] - b[1];
    out[2] = a[2] - b[2];
}

// v takes away s times w.
static void subScaled(f32* v, f32 s, const f32* w) {
    v[0] -= s * w[0];
    v[1] -= s * w[1];
    v[2] -= s * w[2];
}

static f32 rsqrt(f32 x) {
    f32 y = __frsqrte(x);
    y = y * (1.5f - 0.5f * x * y * y);
    return y * (1.5f - 0.5f * x * y * y);
}

// Normalise v; false (v unchanged) if it is too short.
static bool normalize(f32* v) {
    f32 len2 = dot(v, v);
    f32 inv;
    if (len2 < 1e-6f) {
        return false;
    }
    inv = rsqrt(len2);
    v[0] *= inv;
    v[1] *= inv;
    v[2] *= inv;
    return true;
}

static inline f32 clamp(f32 x, f32 lo, f32 hi) {
    return x < lo ? lo : (x > hi ? hi : x);
}

// A camera area (CubeCamera) at that spot, of one of three kinds:
//   1  its camera looks one fixed way (CAM_TYPE_XZ_PARA, CameraParallel:
//      the most common camera of the areas; CAM_TYPE_2D_SLIDE,
//      CameraSlide: 2D sections), or circles a tower
//      (CAM_TYPE_TOWER, CAM_TYPE_TOWER_POS, CAM_TYPE_CHARMED_VECREG_TOWER:
//      from outside, on the line from the tower's axis through the player,
//      or up to the area's angle off that line; CAM_TYPE_INWARD_TOWER: from
//      the axis outward), or faces a boss (CAM_TYPE_CHARMED_VECREG), or
//      hangs over a roller or a round planet
//      (CAM_TYPE_TRUNDLE, CAM_TYPE_CHARMED_FIX): that way, from the camera
//      to the player, goes in out (one that looks steeply down: the way its
//      picture's top points, headingOf);
//   2  its camera stands at a fixed point and turns to the player
//      (CAM_TYPE_EYEPOS_FIX, CameraFixedPoint: rooms of the Comet
//      Observatory, corners of many stages; CAM_TYPE_POINT_FIX, CameraFix,
//      whose camera looks at a fixed point too): that point goes in out;
//   3  its camera stays where it is (CAM_TYPE_EYEPOS_FIX_THERE,
//      CameraFixedThere) and turns to the player.
// 0: no such area, or a tower's whose angle lets the camera be where it is.
// category: which areas count (cameraCategory: by the player's state); up:
// the player's; forward: the way the camera looks now (none: a tower's line
// alone counts); areaUp: takes the area's own "up" (a fixed way only: the
// game's camera there does not turn with the player's gravity; else it is
// left alone). CameraManGame::setCubeChunk finds the
// area's camera so: chunk "c:%04x" of its ID in its zone.
#define AREA_NONE 0
#define AREA_HEADING 1
#define AREA_POINT 2
#define AREA_THERE 3

// The areas the game's camera would take for that player
// (CameraManGame::checkStateShift, CameraTargetPlayer::isWaterMode,
// isOnWaterSurface): swimming, those for swimming or for the water's
// surface; else those for walking. (Its other two, a Gravity Capture and a
// flight, have no camera areas of this mod's kinds.)
static s32 cameraCategory(const Mario* mario) {
    if (!mario->isStatusActive(MarioStatus_Swim)) {
        return 1 << CubeCameraArea::ECategory_Normal;
    }
    if (mario->mSwim->isOnWaterSurface()) {
        return 1 << CubeCameraArea::ECategory_WaterSurface;
    }
    return 1 << CubeCameraArea::ECategory_Swim;
}

// The heading, for a level camera, of a camera of the game's that looks
// along look (a unit vector) with camUp at its picture's top: the way it
// looks, or, where that is within 30 degrees of straight down (or up), the
// way across the ground its picture's top points: "ahead" on the stick.
static s32 headingOf(f32* out, const f32* look, const f32* camUp, const f32* up) {
    f32 d = dot(look, up);

    if (d * d > 0.75f) {
        copy(out, camUp);
        if (d > 0.0f) {
            out[0] = -out[0];
            out[1] = -out[1];
            out[2] = -out[2];
        }
        d = dot(out, up);
        subScaled(out, d, up);
    } else {
        copy(out, look);
    }
    return dot(out, out) > 0.04f ? AREA_HEADING : AREA_NONE;
}

static s32 cameraArea(f32* out, const TVec3f& position, s32 category, const f32* up, const f32* forward = nullptr,
                      f32* areaUp = nullptr) {
    s32 saved = CubeCameraArea::sCubeCategory;
    CubeCameraArea* area;
    CameraParamChunk* chunk;
    const CameraGeneralParam* param;
    const f32(*zone)[4];
    s32 type;
    // A CameraParamChunkID as getChunk reads it (its zone and name only).
    struct {
        void* vtable;
        s8 zone;
        const char* name;
    } id;
    char name[8];

    CubeCameraArea::sCubeCategory = category;
    area = static_cast< CubeCameraArea* >(MR::getAreaObj("CubeCamera", position));
    CubeCameraArea::sCubeCategory = saved;
    if (area == nullptr) {
        return AREA_NONE;
    }
    sprintf(name, "c:%04x", static_cast< u16 >(area->mObjArg0));
    id.zone = area->mZoneID;
    id.name = name;
    chunk = MR::getCameraDirector()->mChunkHolder->getChunk(reinterpret_cast< const CameraParamChunkID& >(id));
    if (chunk == nullptr) {
        return AREA_NONE;
    }
    param = chunk->mGeneralParam;
    zone = MR::getZonePlacementMtx(area->mZoneID)->mMtx;
    type = chunk->mCameraTypeIndex;
    if (areaUp != nullptr && (type == 0 || type == 34)) {
        // CameraParallel::calcIdealPose, CameraSlide::calc.
        TVec3f y(0.0f, 1.0f, 0.0f);

        PSMTXMultVecSR(zone, type == 0 ? &y : &param->mUp, reinterpret_cast< Vec* >(areaUp));
    }
    // (The types are indices into CameraHolder's table.)
    if (type == 8) {
        return AREA_THERE;  // CAM_TYPE_EYEPOS_FIX_THERE
    }
    if (type == 5 || type == 4) {
        // CAM_TYPE_EYEPOS_FIX. CameraFixedPoint::calc: the point, placed by
        // its zone. CAM_TYPE_POINT_FIX: CamTranslatorFix::setParam and
        // CameraFix::calc: the camera is polarToCross(dist, axis x, axis y)
        // from the point it looks at.
        TVec3f offset(0.0f, 0.0f, 0.0f);
        f32 turned[3];

        if (type == 4) {
            MR::polarToCross(offset, &offset, param->mDist, param->mAxis.x, param->mAxis.y);
        }
        PSMTXMultVec(zone, &param->mWPoint, reinterpret_cast< Vec* >(out));
        PSMTXMultVecSR(zone, &offset, reinterpret_cast< Vec* >(turned));
        out[0] += turned[0];
        out[1] += turned[1];
        out[2] += turned[2];
        return AREA_POINT;
    }
    if (type == 1 || type == 10 || type == 7 || type == 31 || type == 27) {
        // CAM_TYPE_TOWER, CAM_TYPE_TOWER_POS. CameraTower::calcIdealPos (and
        // CameraTowerPos::calcIdealPose): the camera is out from the axis
        // (through the point, placed by its zone; none: up) past the player,
        // so it looks from the player to the axis.
        // CAM_TYPE_CHARMED_VECREG_TOWER (CameraCharmedVecRegTower::calc: the
        // arenas of Major Burrows and Bugaboom): the same, turned towards
        // the boss (the camera register the area's string names) by up to
        // angle B.
        // CAM_TYPE_INWARD_TOWER (CameraInwardTower::calcIdealPose: Honeyhive's
        // hollow, Freezeflame's corridor round the peak): the other way, from
        // the axis' side to the player and outward.
        // CAM_TYPE_CHARMED_VECREG (CameraCharmedVecReg::calc: Bouldergeist's
        // arena, Bowser's first): the "tower" is the boss, its axis the
        // player's up. Only an axis within 45
        // degrees of the player's "up": round a tower lying on its side
        // (Dreadnought's first planet) that way is down, and this camera
        // needs a level heading.
        TVec3f axis(param->mAxis);
        const TVec3f* boss = MR::getCameraDirector()->mRegisterHolder->getVec(param->mString.getCharPtr());
        f32 a[3];
        f32 d;

        if (MR::isNearZero(axis)) {
            axis.set(0.0f, 1.0f, 0.0f);
        }
        PSMTXMultVecSR(zone, &axis, reinterpret_cast< Vec* >(a));
        PSMTXMultVec(zone, &param->mWPoint, reinterpret_cast< Vec* >(out));
        if (type == 27) {
            copy(a, up);
            copy(out, &boss->x);
        }
        if (!normalize(a)) {
            return AREA_NONE;
        }
        d = dot(a, up);
        if (d * d < 0.5f) {
            return AREA_NONE;
        }
        sub(out, out, &position.x);
        d = dot(out, a);
        subScaled(out, d, a);
        // (On the axis itself the way is none: the camera stays free.)
        if (!(dot(out, out) > 1.0f)) {
            return AREA_NONE;
        }
        if (type == 7) {
            out[0] = -out[0];
            out[1] = -out[1];
            out[2] = -out[2];
        }
        if (type == 31 || forward != nullptr) {
            // The game's camera may be off that line by up to
            // pi * (1 - angle A) / 2 round the axis (CamTranslatorTower::
            // setParam, CameraTower::arrangeHorizontalPose: it stays where
            // it is inside that angle, the D-pad turns it there, and past
            // it the camera is held at the angle's edge). Angle A is 1 in a
            // third of the towers (no room: the line itself), 0 in others
            // (a quarter turn to each side). Inside the angle (and a degree
            // past it: eased, the camera only comes near the edge) this
            // camera is free too; past it, it goes to the edge on its side.
            // (The inward tower's camera leads player 1 by up to angle A,
            // the one that faces a boss may be off the line by up to axis y.)
            f32 f[3];
            f32 room = type == 7    ? param->mAngleA
                       : type == 31 ? param->mAngleB
                       : type == 27 ? param->mAxis.y
                                    : HALF_PI - param->mAngleA * HALF_PI;
            f32 sinB = MR::sin(room);
            f32 cosB = MR::cos(room);

            normalize(out);
            if (type == 31) {
                sub(f, &boss->x, &position.x);
                subScaled(f, -param->mDist, out);  // from the camera's place on the line
            } else {
                copy(f, forward);
                cosB -= 0.02f * sinB;
            }
            subScaled(f, dot(f, a), a);
            if (sinB > 0.01f && normalize(f)) {
                d = dot(f, out);
                if (d >= cosB) {
                    if (type != 31) {
                        return AREA_NONE;
                    }
                    copy(out, f);
                    return AREA_HEADING;
                }
                cosB = MR::cos(room);
                subScaled(f, d, out);
                if (normalize(f)) {
                    out[0] = out[0] * cosB + f[0] * sinB;
                    out[1] = out[1] * cosB + f[1] * sinB;
                    out[2] = out[2] * cosB + f[2] * sinB;
                }
            }
        }
        return AREA_HEADING;
    }
    if (type == 0) {
        // CAM_TYPE_XZ_PARA. CamTranslatorParallel::setParam and
        // CameraParallel::calcIdealPose: the camera is at
        // polarToCross(angleB, angleA - 90 degrees) from the player, turned
        // by its zone's placement.
        TVec3f look;

        MR::polarToCross(reinterpret_cast< const TVec3f& >(gZeroVec), &look, -1.0f, param->mAngleB, param->mAngleA - HALF_PI);
        PSMTXMultVecSR(zone, &look, reinterpret_cast< Vec* >(out));
        return AREA_HEADING;
    }
    if (type == 21) {
        // CAM_TYPE_TRUNDLE. CameraTrundle::calc: over a roller (its axis
        // through the point, both placed by the zone), looking down at the
        // player by angle A from the way round it (a right angle in most:
        // straight down), the axis across the picture; near its ends the
        // camera turns by up to angle B (up x: how far along the axis).
        f32 a[3];
        f32 r[3];
        f32 look[3];
        f32 camUp[3];
        f32 along;
        f32 sinA = MR::sin(param->mAngleA);
        f32 cosA = MR::cos(param->mAngleA);
        f32 turn = 0.0f;

        PSMTXMultVecSR(zone, &param->mAxis, reinterpret_cast< Vec* >(a));
        PSMTXMultVec(zone, &param->mWPoint, reinterpret_cast< Vec* >(r));
        sub(r, &position.x, r);
        if (!normalize(a)) {
            return AREA_NONE;
        }
        along = dot(r, a);
        subScaled(r, along, a);
        if (!normalize(r)) {
            return AREA_NONE;
        }
        cross(out, r, a);  // the way round
        look[0] = out[0] * cosA - r[0] * sinA;
        look[1] = out[1] * cosA - r[1] * sinA;
        look[2] = out[2] * cosA - r[2] * sinA;
        cross(camUp, a, look);
        if (param->mUp.x != 0.0f) {
            turn = param->mAngleB * clamp(along / param->mUp.x, -1.0f, 1.0f);
        }
        cross(out, camUp, look);
        look[0] = look[0] * MR::cos(turn) + out[0] * MR::sin(turn);
        look[1] = look[1] * MR::cos(turn) + out[1] * MR::sin(turn);
        look[2] = look[2] * MR::cos(turn) + out[2] * MR::sin(turn);
        return headingOf(out, look, camUp, up);
    }
    if (type == 19) {
        // CAM_TYPE_CHARMED_FIX. CameraCharmedFix::calc: on the line from the
        // base point (the axis parameter: a planet's middle, or a point
        // beside a disc) through the player, ahead of the player and looking
        // back (the point's z above 0: down at a planet), or behind and
        // looking on; the up parameter to the picture's top.
        TVec3f top(param->mUp);
        f32 look[3];
        f32 camUp[3];
        f32 d;

        if (MR::isNearZero(top)) {
            top.set(0.0f, 1.0f, 0.0f);
        }
        PSMTXMultVecSR(zone, &top, reinterpret_cast< Vec* >(camUp));
        PSMTXMultVec(zone, &param->mAxis, reinterpret_cast< Vec* >(look));
        if (param->mWPoint.z < 0.0f) {
            sub(look, &position.x, look);
        } else {
            sub(look, look, &position.x);
        }
        if (!normalize(look) || !normalize(camUp)) {
            return AREA_NONE;
        }
        d = dot(camUp, look);
        subScaled(camUp, d, look);
        if (!normalize(camUp)) {
            return AREA_NONE;
        }
        return headingOf(out, look, camUp, up);
    }
    if (type == 34) {
        // CAM_TYPE_2D_SLIDE. CamTranslatorSlide::setParam and
        // CameraSlide::calc: the camera stands its distance along
        // axis x up (turned by its zone) from a point that slides along the
        // axis, and looks back along that. (An axis along "up": the game
        // turns "up" round first; no area of the game's is so, none here.)
        f32 way[3];

        cross(way, &param->mUp.x, &param->mAxis.x);  // up x axis: -(axis x up)
        PSMTXMultVecSR(zone, reinterpret_cast< const Vec* >(way), reinterpret_cast< Vec* >(out));
        return dot(out, out) > 1e-4f ? AREA_HEADING : AREA_NONE;
    }
    return AREA_NONE;
}

static s32 expectedDirection(f32* out, const TVec3f& position, const MarioActor* player) {
    const TVec3f& gravity = player->getAirGravityVec();
    f32 up[3] = { -gravity.x, -gravity.y, -gravity.z };

    return cameraArea(out, position, cameraCategory(player->getMario()), up);
}

/* --- the test -------------------------------------------------------------- */

static void levelled(TVec3f* v, const TVec3f& up) {
    *v -= up * v->dot(up);
    MR::normalize(v);
}

// The area at a spot (for that player's state: walking, swimming, at the
// water's surface), its camera's type, and the direction the area's data
// ask for (levelled against up): the cosine (x1000) between that and
// forward, or -9999 with no such area (or one whose camera stays where it
// is).
static s32 areaDot(const TVec3f& pos, const TVec3f& up, const TVec3f& forward, char* text, const MarioActor* player, s32* typeOut) {
    s32 category = CubeCameraArea::sCubeCategory;
    CubeCameraArea* area;
    f32 dir[3];
    TVec3f look;
    TVec3f flat = forward;
    s32 type = -1;
    const Mario* mario = player->getMario();
    s32 bits = !mario->isStatusActive(MarioStatus_Swim) ? 1 : (mario->mSwim->isOnWaterSurface() ? 4 : 2);

    CubeCameraArea::sCubeCategory = bits;
    area = static_cast< CubeCameraArea* >(MR::getAreaObj("CubeCamera", pos));
    CubeCameraArea::sCubeCategory = category;
    text += sprintf(text, "cat %ld ", bits);
    if (area == nullptr) {
        sprintf(text, "none");
    } else {
        // (A CameraParamChunkID as getChunk reads it: zone and name.)
        struct {
            void* vtable;
            s8 zone;
            const char* name;
        } id;
        char name[8];
        CameraParamChunk* chunk;

        sprintf(name, "c:%04x", static_cast< u16 >(area->mObjArg0));
        id.zone = area->mZoneID;
        id.name = name;
        chunk = MR::getCameraDirector()->mChunkHolder->getChunk(reinterpret_cast< const CameraParamChunkID& >(id));
        if (chunk != nullptr) {
            type = chunk->mCameraTypeIndex;
        }
        sprintf(text, "%s zone %ld type %ld", name, (s32)area->mZoneID, type);
    }
    if (typeOut != nullptr) {
        *typeOut = area == nullptr ? -1 : type;
    }
    switch (expectedDirection(dir, pos, player)) {
    case 0:
    case 3:
        return -9999;
    case 2:
        // A fixed point: the camera looks from there to the spot.
        sprintf(text + strlen(text), " point (%d %d %d)", (int)dir[0], (int)dir[1], (int)dir[2]);
        dir[0] = pos.x - dir[0];
        dir[1] = pos.y - dir[1];
        dir[2] = pos.z - dir[2];
        break;
    }
    look.set(dir[0], dir[1], dir[2]);
    MR::normalize(&look);
    sprintf(text + strlen(text), " dir (%d %d %d)/1000", (int)(look.x * 1000.0f), (int)(look.y * 1000.0f),
            (int)(look.z * 1000.0f));
    levelled(&look, up);
    levelled(&flat, up);
    return (s32)(look.dot(flat) * 1000.0f);
}

// A player's view matrix (the CameraContext has player 2's while their half
// is drawn).
static const f32 (*viewOf(MpState* state, s32 index))[4] {
    if (index == 1) {
        return state->split.p2View;
    }
    return state->split.p2ViewSet ? state->split.p1View : mpCameraContext()->mView.mMtx;
}

static void eyeOf(TVec3f* eye, const f32 (*view)[4]) {
    eye->set(-(view[0][0] * view[0][3] + view[1][0] * view[1][3] + view[2][0] * view[2][3]),
             -(view[0][1] * view[0][3] + view[1][1] * view[1][3] + view[2][1] * view[2][3]),
             -(view[0][2] * view[0][3] + view[1][2] * view[1][3] + view[2][2] * view[2][3]));
}

// A player's camera: its direction and place from the view matrix.
static s32 logCamera(MpState* state, s32 index, const char* what) {
    MarioActor* player = index == 1 ? state->player2 : state->player1;
    const f32(*view)[4] = viewOf(state, index);
    TVec3f up = -player->getAirGravityVec();
    TVec3f forward(-view[2][0], -view[2][1], -view[2][2]);
    TVec3f eye;
    char text[112];
    s32 type;
    s32 dot;

    MR::normalize(&up);
    // A camera that looks steeply down (or up): the way its picture's top
    // points across the ground.
    if (forward.dot(up) > 0.866f) {
        forward.set(-view[1][0], -view[1][1], -view[1][2]);
    } else if (forward.dot(up) < -0.866f) {
        forward.set(view[1][0], view[1][1], view[1][2]);
    }
    eyeOf(&eye, view);
    dot = areaDot(player->mPosition, up, forward, text, player, &type);
    OSReport("[mp] camera area t=%u %s: p%ld (%d %d %d) area %s | camera (%d %d %d)/1000 dot %ld eye (%d %d %d)\n",
             state->debug.stageFrames, what, index + 1, (int)player->mPosition.x, (int)player->mPosition.y,
             (int)player->mPosition.z, text, (int)(forward.x * 1000.0f), (int)(forward.y * 1000.0f), (int)(forward.z * 1000.0f),
             dot, (int)eye.x, (int)eye.y, (int)eye.z);
    return type;
}

#if MP_DEBUG_CAMERA_AREA == 2
#ifndef MP_DEBUG_CAMERA_AREA_STICK_X
#define MP_DEBUG_CAMERA_AREA_STICK_X 1.0f
#endif
#ifndef MP_DEBUG_CAMERA_AREA_STICK_Y
#define MP_DEBUG_CAMERA_AREA_STICK_Y 0.0f
#endif

// MP_DEBUG_CAMERA_AREA=2: player 2 walks (or swims) through camera areas.
// Each frame: how far player 2's camera turned and its eye moved since the
// frame before (a snap: a turn of more than 10 degrees, or an eye that
// jumps more than 2000, in one frame); a line whenever the area's camera
// type changes, and for the 10 frames after it the turn and the eye's step.
static void walkFrame(MpState* state, u32 t) {
    MpDebug* debug = &state->debug;
    const f32(*view)[4] = viewOf(state, 1);
    f32 f[3] = { -view[2][0], -view[2][1], -view[2][2] };
    const f32* e = state->split.p2Eye;
    f32* last = debug->camWalkLast;
    f32 turn = f[0] * last[0] + f[1] * last[1] + f[2] * last[2];
    f32 step = PSVECDistance(reinterpret_cast< const Vec* >(e), reinterpret_cast< const Vec* >(last + 3));
    TVec3f up(state->split.p2Up[0], state->split.p2Up[1], state->split.p2Up[2]);
    TVec3f forward(f[0], f[1], f[2]);
    char text[112];
    s32 type;

    areaDot(state->player2->mPosition, up, forward, text, state->player2, &type);
    if (t > 1160) {
        if (turn < debug->camWalkTurn) {
            debug->camWalkTurn = turn;
        }
        if (step > debug->camWalkStep) {
            debug->camWalkStep = step;
        }
        if (turn < 0.985f || step > 2000.0f) {
            OSReport("[mp] camera area t=%u snap: turn %d/1000 eye step %d\n", t, (int)(turn * 1000.0f), (int)step);
        }
        if (type != debug->camWalkKind) {
            logCamera(state, 1, "area changed");
            debug->camWalkChanged = t;
        } else if (t - debug->camWalkChanged <= 10) {
            OSReport("[mp] camera area t=%u blend: turn %d/1000 eye step %d eye (%d %d %d)\n", t, (int)(turn * 1000.0f), (int)step,
                     (int)e[0], (int)e[1], (int)e[2]);
        }
    }
    debug->camWalkKind = type;
    for (s32 i = 0; i < 3; i++) {
        last[i] = f[i];
        last[i + 3] = e[i];
    }
}
#endif

void mpDebugCameraFrame(MpState* state) {
    u32 t = state->debug.stageFrames;
    MarioActor* p1 = state->player1;
    MarioActor* p2 = state->player2;
    TVec3f spot(MP_DEBUG_CAMERA_AREA_X, MP_DEBUG_CAMERA_AREA_Y, MP_DEBUG_CAMERA_AREA_Z);

    if (p1 == nullptr || p2 == nullptr || t < 1090 || t > 1700) {
        return;
    }
    if (t == 1150) {
        state->landingFrames = 0;  // (flyin.cpp's landing guard would take a player 2 far below player 1 back)
        mpWarpPlayer(p2, spot);
        OSReport("[mp] camera area t=%u: player 2 put at the spot\n", t);
    }
#if MP_DEBUG_CAMERA_AREA == 2
    // Walking: from t=1200 to 1599 Wii Remote 2's stick held (sideways: round
    // a tower whose camera looks at its axis); at t=1620 player 1 put at the
    // spot (the game's camera there, to compare).
    if (t == 1150) {
        state->debug.camWalkTurn = 1.0f;
        state->debug.camWalkStep = 0.0f;
        state->debug.camWalkChanged = 0;
    }
    if (t >= 1150 && t <= 1600) {
        walkFrame(state, t);
        if (t % 10 == 0) {
            logCamera(state, 1, "walk");
        }
    }
    if (t == 1605) {
        OSReport("[mp] camera area walk: largest turn in a frame %d/1000 (cosine), largest eye step %d\n",
                 (int)(state->debug.camWalkTurn * 1000.0f), (int)state->debug.camWalkStep);
    }
    if (t == 1620) {
        mpWarpPlayer(p1, spot);
        OSReport("[mp] camera area t=%u: player 1 put at the spot\n", t);
    }
    if (t >= 1640 && t % 20 == 0) {
        logCamera(state, 0, "p1 camera");
    }
#else
    if (t == 1250) {
        // What player 1's is held against at the end (camWalkLast: the
        // direction, then the eye from the player).
        const f32(*view)[4] = viewOf(state, 1);
        TVec3f eye;

        eyeOf(&eye, view);
        eye -= p2->mPosition;
        for (s32 i = 0; i < 3; i++) {
            state->debug.camWalkLast[i] = -view[2][i];
            state->debug.camWalkLast[i + 3] = (&eye.x)[i];
        }
    }
    if (t == 1699) {
        const f32(*view)[4] = viewOf(state, 0);
        const f32* last = state->debug.camWalkLast;
        TVec3f eye;

        eyeOf(&eye, view);
        eye -= p1->mPosition;
        OSReport("[mp] camera area same: directions %d/1000, places %d apart\n",
                 (int)(-(view[2][0] * last[0] + view[2][1] * last[1] + view[2][2] * last[2]) * 1000.0f),
                 (int)PSVECDistance(&eye, reinterpret_cast< const Vec* >(last + 3)));
    }
    if (t == 1400) {
        mpWarpBeside(p2, p1);
        OSReport("[mp] camera area t=%u: player 2 put beside player 1\n", t);
    }
    if (t == 1480) {
        mpWarpPlayer(p1, spot);
        OSReport("[mp] camera area t=%u: player 1 put at the spot\n", t);
    }
    if (t == 1100 || t == 1140 || (t >= 1150 && t <= 1250 && t % 10 == 0) || t == 1260 || t == 1300 ||
        t == 1350 || t == 1410 || t == 1420 || t == 1460) {
        logCamera(state, 1, t < 1150 || t >= 1400 ? "outside" : "inside");
    }
    if (t >= 1480 && t % 20 == 0) {
        logCamera(state, 1, "p2 outside");
        logCamera(state, 0, "p1 camera");
    }
#endif
    if (t == 1700) {
        mpDebugTestDone("camera area");
    }
}

// After the Wii Remotes are read: Wii Remote 2's D-pad left (=2: its stick).
void mpDebugCameraInput() {
    MpState* state = mpState();
    u32 t = state->debug.stageFrames;
    u32* buttons = mpPadButtons(1);  // [1] held, [2] just pressed

    if (state->player2 == nullptr || buttons == nullptr) {
        return;
    }
#if MP_DEBUG_CAMERA_AREA == 2
    if (t >= 1200 && t < 1600) {
        WPadStick* stick = MR::getWPad(1)->mStick;
#ifdef MP_DEBUG_CAMERA_AREA_BACK
        f32 sign = t < 1400 ? 1.0f : -1.0f;  // from t=1400 the other way (back out)
#else
        f32 sign = 1.0f;
#endif

        stick->mStick.x = MP_DEBUG_CAMERA_AREA_STICK_X * sign;
        stick->mStick.y = MP_DEBUG_CAMERA_AREA_STICK_Y * sign;
        stick->mSpeed = 1.0f;
    }
#else
    if ((t >= 1100 && t < 1136) || (t >= 1260 && t < 1296) || (t >= 1420 && t < 1456)) {
        buttons[1] |= KPAD_LEFT;
    }
#endif
}
#endif
#endif
