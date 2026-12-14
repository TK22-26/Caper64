#include "room_motion.h"

void find_actor_escape(RoomFloor *floor, RoomPoint *start, RoomPoint *target, RoomPoint *result)
{
    Basis rotation;
    RoomPoint best, ray, candidate;
    RoomFloor *next;
    s32 longest, i, distance;

    candidate.x = 0;
    candidate.y = -1024;
    candidate.z = 0;
    euler_rotation_q12(&candidate, &rotation);
    candidate.x = (start->x - target->x) * 10;
    candidate.y = 0;
    candidate.z = (start->z - target->z) * 10;
    transform_q12(&rotation, &candidate, &ray);

    candidate.x = 0;
    candidate.y = 256;
    candidate.z = 0;
    euler_rotation_q12(&candidate, &rotation);
    best.x = start->x + ray.x;
    best.y = 0;
    best.z = start->z + ray.z;
    longest = 0;
    for (i = 0; i < 8; i++) {
        candidate.x = start->x + ray.x;
        candidate.y = 0;
        candidate.z = start->z + ray.z;
        clip_walk_segment(D_800B2F70, floor, &next, start, &candidate);
        distance = distance_int3(start, &candidate);
        if (longest < distance) {
            best = candidate;
            longest = distance;
        }
        transform_q12(&rotation, &ray, &ray);
    }
    *result = best;
}
