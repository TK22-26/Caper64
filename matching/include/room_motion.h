#ifndef CAPER_ROOM_MOTION_H
#define CAPER_ROOM_MOTION_H

#include "room_actors.h"

extern void *D_800B2F70;

s16 heading_integer(s32 x1, s32 z1, s32 x2, s32 z2);
s32 distance_int3(RoomPoint *a, RoomPoint *b);
u32 length_int3(RoomPoint *point);
void euler_rotation_q12(RoomPoint *angles, Basis *matrix);
void transform_transposed_q12(Basis *matrix, RoomPoint *in, RoomPoint *out);
s32 clip_walk_segment(void *navigation, RoomFloor *floor, RoomFloor **next,
                      RoomPoint *start, RoomPoint *end);
void find_actor_escape(RoomFloor *floor, RoomPoint *start, RoomPoint *target, RoomPoint *result);
s32 find_actor_detour(RoomFloor *floor, RoomPoint *start, RoomPoint *goal);
RoomFloor *find_floor_triangle(void *navigation, RoomPoint *position);
s32 plane_height(RoomFloor *floor, RoomPoint *position);
s32 move_on_triangle_mesh(void *navigation, RoomFloor *floor, RoomFloor **next,
                          RoomPoint *position, RoomPoint *move, RoomPoint *velocity,
                          u32 clearance, u32 elasticity);
s32 contact_test_objects_moving(RoomActor *first, RoomActor *second,
                                RoomPoint *pointA, RoomPoint *pointB,
                                RoomPoint *motionA, RoomPoint *motionB);
s32 contact_resolve_ground_motion(RoomPoint *pointA, RoomPoint *motionA,
                                  RoomPoint *pointB, RoomPoint *motionB, u32 weight);

#endif
