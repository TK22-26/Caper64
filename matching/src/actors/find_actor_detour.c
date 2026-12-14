#include "room_motion.h"

s32 find_actor_detour(RoomFloor *floor, RoomPoint *start, RoomPoint *goal)
{
    Basis rotation;
    RoomPoint best, offset, end, waypoint;
    RoomFloor *next;
    s32 nearest, i, distance;
    /* The retail clear-path branch skips initialization and uses the
       caller's saved register. Initializing here changes that path. */
    s32 found;

    waypoint.x = 0;
    waypoint.y = 512;
    waypoint.z = 0;
    euler_rotation_q12(&waypoint, &rotation);
    best = *goal;
    offset.x = goal->x - start->x;
    offset.y = 0;
    offset.z = goal->z - start->z;
    waypoint.x = start->x + offset.x;
    waypoint.y = 0;
    waypoint.z = start->z + offset.z;

    if (clip_walk_segment(D_800B2F70, floor, &next, start, &waypoint)) {
        nearest = 999999;
        found = 0;
        offset.x *= 4;
        offset.z *= 4;
        for (i = 0; i < 8; i++) {
            transform_q12(&rotation, &offset, &offset);
            waypoint.x = start->x + offset.x;
            waypoint.y = 0;
            waypoint.z = start->z + offset.z;
            clip_walk_segment(D_800B2F70, floor, &next, start, &waypoint);
            end = *goal;
            if (!clip_walk_segment(D_800B2F70, next, &next, &waypoint, &end)) {
                distance = distance_int3(goal, &waypoint);
                if (!found) {
                    nearest = distance;
                    best = waypoint;
                } else if (distance < nearest) {
                    nearest = distance;
                    best = waypoint;
                }
                found = 1;
            }
        }
    }
    if (found) {
        *goal = best;
    }
    return found;
}
