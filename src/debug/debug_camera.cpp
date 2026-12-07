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
 */
#include "kamek.h"
#include "mp.hpp"

#ifdef MP_DEBUG
#ifndef MP_DEBUG_CAMERA_WALL
void mpDebugCameraFrame(MpState*) {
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
#endif
#endif
