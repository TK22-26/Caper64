#ifndef CAPER_ROOM_MOTION_H
#define CAPER_ROOM_MOTION_H

#include "room_actors.h"

extern void *gRoomMesh;

s32 clip_walk_segment(void *navigation, RoomFloor *floor, RoomFloor **next,
                      RoomPoint *start, RoomPoint *end);
void find_actor_escape(RoomFloor *floor, RoomPoint *start, RoomPoint *target, RoomPoint *result);
s32 find_actor_detour(RoomFloor *floor, RoomPoint *start, RoomPoint *goal);
s32 move_on_triangle_mesh(void *navigation, RoomFloor *floor, RoomFloor **next,
                          RoomPoint *position, RoomPoint *move, RoomPoint *velocity,
                          u32 clearance, u32 elasticity);
s32 contact_test_objects_moving(RoomActor *first, RoomActor *second,
                                RoomPoint *pointA, RoomPoint *pointB,
                                RoomPoint *motionA, RoomPoint *motionB);
s32 contact_resolve_ground_motion(RoomPoint *pointA, RoomPoint *motionA,
                                  RoomPoint *pointB, RoomPoint *motionB, s32 weight);

#endif
