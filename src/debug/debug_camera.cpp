/* MP_DEBUG_CAMERA_WALL (debug builds): player 2's camera beside a wall
 * (split.cpp, keepNearPlaneClear). t = frames since player 2 appeared.
 * At t=MP_DEBUG_CAMERA_WALL_T (default 1200; later where a cutscene runs
 * then) 16 level lines of 4000 units go out around player 1, 100 above
 * their feet. For each one that meets an upright face of the map, a camera
 * is made up 10 units in front of that face, looking along it: its near
 * plane (about 40 to each side) is in the wall. The camera goes through
 * the same function as player 2's own, and the log gives how far the wall
 * is from the near plane's centre before and after:
 *   camera wall: line N, wall D away: near plane B from the wall, after: A
 * A pass: every "after" is 75 or more (the clearance kept), every "before"
 * about 10. No such line: the stage has no upright face near player 1.
 * Ends 20 frames later with "test done: camera wall".
 *
 * MP_DEBUG_CAMERA_AREA [MP_DEBUG_CAMERA_AREA_X/Y/Z] (debug builds): player
 * 2's camera in a camera area whose camera looks one fixed way
 * (CAM_TYPE_XZ_PARA; split.cpp, cameraAreaForward). The spot must be in
 * such an area, on the ground; default: Good Egg's pirate ship (Mario's
 * start 15 of OceanTwinPiratesZone, area c:0451, looking along +X).
 *   t=1100-1135  outside (both players at the start): Wii Remote 2's D-pad
 *                left, the camera turns about 90 degrees
 *   t=1150       player 2 put at the spot: the area is found, the camera
 *                looks its way at once (a cut)
 *   t=1260-1295  D-pad left again: the camera stays
 *   t=1310       the camera is turned 90 degrees away (as if player 2 had
 *                walked in looking elsewhere): it turns back, eased
 *   t=1400       player 2 put beside player 1 (no area); t=1420-1455 D-pad
 *                left: the camera turns again
 *   t=1480       player 1 put at the spot (player 2 stays out): the game's
 *                own camera there, to compare with the direction worked out
 * Lines "camera area t=N ...: p2 area A ... dot D": D is the cosine
 * (x1000) between player 2's camera's direction and the area's, both
 * levelled; "p1 camera ... dot" the same for player 1's camera. Ends at
 * t=1700 with "test done: camera area".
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
#if !defined(MP_DEBUG_CAMERA_WALL) && !defined(MP_DEBUG_CAMERA_AREA) && !defined(MP_DEBUG_SHAKE)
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
#include "Game/Camera/CameraContext.hpp"
#include "Game/Camera/CameraDirector.hpp"
#include "Game/Camera/CameraParamChunk.hpp"
#include "Game/Camera/CameraParamChunkHolder.hpp"
#include "Game/Camera/CameraParamChunkID.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Scene/SceneObjHolder.hpp"
#include "Game/Util/AreaObjUtil.hpp"
#include "Game/Util/MathUtil.hpp"
#include <revolution/os.h>
#include <cstdio>
#include <cstring>

#ifndef MP_DEBUG_CAMERA_AREA_X
#define MP_DEBUG_CAMERA_AREA_X 22894.0f
#define MP_DEBUG_CAMERA_AREA_Y 9300.0f
#define MP_DEBUG_CAMERA_AREA_Z (-36325.0f)
#endif

static void levelled(TVec3f* v, const TVec3f& up) {
    *v -= up * v->dot(up);
    MR::normalize(v);
}

// The area at a spot (category Normal, as split.cpp looks), its camera's
// type, and the direction split.cpp works out (levelled against up): the
// cosine (x1000) between that and forward, or -9999 with no such area.
static s32 areaDot(const TVec3f& pos, const TVec3f& up, const TVec3f& forward, char* text) {
    s32 category = CubeCameraArea::sCubeCategory;
    CubeCameraArea* area;
    f32 dir[3];
    TVec3f look;
    TVec3f flat = forward;
    s32 type = -1;

    CubeCameraArea::sCubeCategory = 1;
    area = static_cast< CubeCameraArea* >(MR::getAreaObj("CubeCamera", pos));
    CubeCameraArea::sCubeCategory = category;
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
    switch (mpDebugCameraArea(dir, pos)) {
    case 0:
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

static void logPlayer2(MpState* state, const char* what) {
    MarioActor* p2 = state->player2;
    TVec3f up(state->split.p2Up[0], state->split.p2Up[1], state->split.p2Up[2]);
    TVec3f forward(state->split.p2Forward[0], state->split.p2Forward[1], state->split.p2Forward[2]);
    char text[96];
    s32 dot = areaDot(p2->mPosition, up, forward, text);

    OSReport("[mp] camera area t=%u %s: p2 (%d %d %d) area %s | camera (%d %d %d)/1000 dot %ld eye (%d %d %d)\n",
             state->debug.stageFrames, what, (int)p2->mPosition.x, (int)p2->mPosition.y, (int)p2->mPosition.z, text,
             (int)(forward.x * 1000.0f), (int)(forward.y * 1000.0f), (int)(forward.z * 1000.0f), dot, (int)state->split.p2Eye[0],
             (int)state->split.p2Eye[1], (int)state->split.p2Eye[2]);
}

// Player 1's camera (the game's): its direction from the view matrix
// (player 1's view, also while player 2's is set).
static void logPlayer1(MpState* state) {
    MarioActor* p1 = state->player1;
    CameraContext* context = MR::getSceneObj< CameraContext >(SceneObj_CameraContext);
    const f32(*view)[4] = state->split.p2ViewSet ? state->split.p1View : context->mView.mMtx;
    TVec3f up = -p1->getAirGravityVec();
    TVec3f forward(-view[2][0], -view[2][1], -view[2][2]);
    char text[96];
    s32 dot;

    MR::normalize(&up);
    dot = areaDot(p1->mPosition, up, forward, text);
    OSReport("[mp] camera area t=%u p1 camera: p1 (%d %d %d) area %s | camera (%d %d %d)/1000 dot %ld eye (%d %d %d)\n",
             state->debug.stageFrames, (int)p1->mPosition.x, (int)p1->mPosition.y, (int)p1->mPosition.z, text,
             (int)(forward.x * 1000.0f), (int)(forward.y * 1000.0f), (int)(forward.z * 1000.0f), dot,
             (int)-(view[0][0] * view[0][3] + view[1][0] * view[1][3] + view[2][0] * view[2][3]),
             (int)-(view[0][1] * view[0][3] + view[1][1] * view[1][3] + view[2][1] * view[2][3]),
             (int)-(view[0][2] * view[0][3] + view[1][2] * view[1][3] + view[2][2] * view[2][3]));
}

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
    if (t == 1310) {
        // 90 degrees away, about "up": as if walked in looking elsewhere.
        f32* f = state->split.p2Forward;
        const f32* u = state->split.p2Up;
        f32 side[3] = { u[1] * f[2] - u[2] * f[1], u[2] * f[0] - u[0] * f[2], u[0] * f[1] - u[1] * f[0] };
        f[0] = side[0];
        f[1] = side[1];
        f[2] = side[2];
        OSReport("[mp] camera area t=%u: player 2's camera turned 90 degrees away\n", t);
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
        (t >= 1310 && t <= 1370 && t % 5 == 0) || t == 1410 || t == 1420 || t == 1460) {
        logPlayer2(state, t < 1150 || t >= 1400 ? "outside" : "inside");
    }
    if (t >= 1480 && t % 20 == 0) {
        logPlayer2(state, "p2 outside");
        logPlayer1(state);
    }
    if (t == 1700) {
        mpDebugTestDone("camera area");
    }
}

// After the Wii Remotes are read: Wii Remote 2's D-pad left.
void mpDebugCameraInput() {
    MpState* state = mpState();
    u32 t = state->debug.stageFrames;
    u32* buttons = mpPadButtons(1);  // [1] held, [2] just pressed

    if (state->player2 == nullptr || buttons == nullptr) {
        return;
    }
    if ((t >= 1100 && t < 1136) || (t >= 1260 && t < 1296) || (t >= 1420 && t < 1456)) {
        buttons[1] |= KPAD_LEFT;
    }
}
#else
#include "Game/Map/HitInfo.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Util/MapUtil.hpp"
#include "Game/Util/MathUtil.hpp"
#include <revolution/os.h>

#ifndef MP_DEBUG_CAMERA_WALL_T
#define MP_DEBUG_CAMERA_WALL_T 1200
#endif

// How far the map is from a point along a direction, up to 400.
static s32 clearance(const TVec3f& from, const TVec3f& direction) {
    TVec3f hit;

    if (!MR::getFirstPolyOnLineToMap(&hit, nullptr, from, direction * 400.0f)) {
        return 400;
    }
    return (s32)from.distance(hit);
}

void mpDebugCameraFrame(MpState* state) {
    u32 t = state->debug.stageFrames;
    MarioActor* p1 = state->player1;

    if (p1 == nullptr || state->player2 == nullptr) {
        return;
    }
    if (t == MP_DEBUG_CAMERA_WALL_T + 20) {
        mpDebugTestDone("camera wall");
    }
    if (t == MP_DEBUG_CAMERA_WALL_T) {
        TVec3f up = -p1->getAirGravityVec();
        TVec3f from = p1->mPosition + up * 100.0f;
        TVec3f side(up.y, -up.x, 0.0f);  // any direction across "up"
        TVec3f other, hit;

        if (side.squared() < 0.01f) {
            side.set(0.0f, up.z, -up.y);
        }
        MR::normalize(&side);
        other.cross(up, side);
        for (s32 i = 0; i < 16; i++) {
            f32 angle = i * 0.3926991f;  // 22.5 degrees
            TVec3f dir = side * MR::cos(angle) + other * MR::sin(angle);
            Triangle wall;

            if (MR::getFirstPolyOnLineToMap(&hit, &wall, from, dir * 4000.0f)) {
                TVec3f normal = *wall.getFaceNormal();
                f32 tilt = normal.dot(up);
                TVec3f along;

                if (tilt < -0.3f || tilt > 0.3f || normal.dot(dir) > -0.3f) {
                    continue;  // (a floor or a slope, or seen from behind)
                }
                along.cross(normal, up);
                MR::normalize(&along);
                {
                    // 10 in front of the wall (and back along the line, off
                    // any edge), looking along the wall.
                    TVec3f eye = hit + normal * 10.0f;
                    TVec3f target = eye + along * 600.0f;
                    TVec3f centre = eye + along * 100.0f;
                    f32 eyeArray[3] = { eye.x, eye.y, eye.z };
                    f32 targetArray[3] = { target.x, target.y, target.z };
                    f32 upArray[3] = { up.x, up.y, up.z };
                    s32 before = clearance(centre, -normal);
                    TVec3f forward;

                    mpDebugNearPlaneClear(eyeArray, targetArray, upArray);
                    eye.set(eyeArray[0], eyeArray[1], eyeArray[2]);
                    forward = target - eye;
                    MR::normalize(&forward);
                    centre = eye + forward * 100.0f;
                    OSReport("[mp] camera wall: line %ld, wall %d away: near plane %ld from the wall, after: %ld\n", i,
                             (int)from.distance(hit), before, clearance(centre, -normal));
                }
            }
        }
    }
}

void mpDebugCameraInput() {
}
#endif
#endif
