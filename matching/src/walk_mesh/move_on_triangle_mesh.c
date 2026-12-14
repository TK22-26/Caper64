#include "room_motion.h"

/* A collision may restart the search at the original triangle. */
#define SLIDE_FROM_WALL(edge) { \
    slide_along_boundary(&from, &to, &hit, &normal, &movement, &speed, bounce, slides); \
    to.x = from.x + movement.x; \
    to.z = from.z + movement.z; \
    collided = 1; \
    wall = (edge); \
    if (face != floor) { \
        face = floor; \
        entry = -1; \
        wall = -1; \
    } \
    slides++; \
}

#define RETRY_AFTER_CONTACT() { \
    collided = 1; \
    wall = -1; \
    if (face != floor) { \
        face = floor; \
        entry = -1; \
    } \
    slides++; \
}

s32 move_on_triangle_mesh(void *navigation, RoomFloor *floor, RoomFloor **next,
                          RoomPoint *position, RoomPoint *move, RoomPoint *velocity,
                          u32 clearance, u32 elasticity)
{
    Float3 movement, speed, normal, hit, from, to;
    f32 x, z;
    f32 radius, bounce;
    Triangle *face, *adjacent;
    s32 attempts, slides;
    s32 wall, entry;
    s32 collided, done, canRetry;

    gWalkMeshTriangles = ((MeshIndex *)navigation)->triangles;
    slides = 0;
    attempts = 0;
    bounce = (f32)elasticity / 4096;
    radius = clearance;
    *next = floor;
    from.x = position->x;
    from.y = 0;
    from.z = position->z;
    collided = 0;
    /* Quantize the incoming Q12 motion to whole world units before testing edges. */
    movement.x = move->x / 4096;
    movement.y = 0;
    movement.z = move->z / 4096;
    speed.x = move->x / 4096;
    speed.y = 0;
    speed.z = move->z / 4096;
    to.x = from.x + movement.x;
    to.y = 0;
    to.z = from.z + movement.z;
    *next = floor;
    if (floor) {
        face = floor;
        wall = -1;
        entry = -1;
        done = 0;
        do {
            if (wall != 0 && face->neighborAB == -1 &&
                movement.x * face->ab.x + movement.z * face->ab.z < 0 &&
                intersect_boundary_ab(face, &from, &to, &hit, &normal, radius)) {
                SLIDE_FROM_WALL(0);
            } else if (wall != 1 && face->neighborBC == -1 &&
                movement.x * face->bc.x + movement.z * face->bc.z < 0 &&
                intersect_boundary_bc(face, &from, &to, &hit, &normal, radius)) {
                SLIDE_FROM_WALL(1);
            } else if (wall != 2 && face->neighborCA == -1 &&
                movement.x * face->ca.x + movement.z * face->ca.z < 0 &&
                intersect_boundary_ca(face, &from, &to, &hit, &normal, radius)) {
                SLIDE_FROM_WALL(2);
            } else if (face->linkAB != -1 &&
                       resolve_adjacent_edges(face, &gWalkMeshTriangles[face->neighborAB], &from, &to,
                                              &movement, &speed, radius, bounce, slides, 0)) {
                RETRY_AFTER_CONTACT();
            } else if (face->linkBC != -1 &&
                       resolve_adjacent_edges(face, &gWalkMeshTriangles[face->neighborBC], &from, &to,
                                              &movement, &speed, radius, bounce, slides, 0)) {
                RETRY_AFTER_CONTACT();
            } else if (face->linkCA != -1 &&
                       resolve_adjacent_edges(face, &gWalkMeshTriangles[face->neighborCA], &from, &to,
                                              &movement, &speed, radius, bounce, slides, 0)) {
                RETRY_AFTER_CONTACT();
            } else if (face->linkAB != -1 &&
                       resolve_adjacent_caps(face, &gWalkMeshTriangles[face->neighborAB], &from, &to,
                                              &movement, &speed, radius, bounce, slides, 0)) {
                RETRY_AFTER_CONTACT();
            } else if (face->linkBC != -1 &&
                       resolve_adjacent_caps(face, &gWalkMeshTriangles[face->neighborBC], &from, &to,
                                              &movement, &speed, radius, bounce, slides, 0)) {
                RETRY_AFTER_CONTACT();
            } else if (face->linkCA != -1 &&
                       resolve_adjacent_caps(face, &gWalkMeshTriangles[face->neighborCA], &from, &to,
                                              &movement, &speed, radius, bounce, slides, 0)) {
                RETRY_AFTER_CONTACT();
            } else {
                adjacent = face;
                if (!contains_float_xz(face, &to)) {
                    if (entry != 0 && face->neighborAB != -1 &&
                        segment_intersection(face->a.x, face->a.z, face->b.x, face->b.z,
                                             from.x, from.z, to.x, to.z, &x, &z)) {
                        entry = face->linkAB;
                        adjacent = &gWalkMeshTriangles[face->neighborAB];
                    } else if (entry != 1 && face->neighborBC != -1 &&
                        segment_intersection(face->b.x, face->b.z, face->c.x, face->c.z,
                                             from.x, from.z, to.x, to.z, &x, &z)) {
                        entry = face->linkBC;
                        adjacent = &gWalkMeshTriangles[face->neighborBC];
                    } else if (entry != 2 && face->neighborCA != -1 &&
                        segment_intersection(face->c.x, face->c.z, face->a.x, face->a.z,
                                             from.x, from.z, to.x, to.z, &x, &z)) {
                        entry = face->linkCA;
                        adjacent = &gWalkMeshTriangles[face->neighborCA];
                    }
                }
                if (face != adjacent) {
                    wall = -1;
                    face = adjacent;
                } else {
                    *next = face;
                    done = 1;
                }
            }
            attempts++;
            canRetry = attempts < 20;
        } while (!done && canRetry);

        /* Stay on the original face if repeated collisions exhaust the search. */
        if (done) {
            to.x = from.x + movement.x;
            to.z = from.z + movement.z;
        } else {
            *next = floor;
            to.x = from.x;
            to.z = from.z;
        }
        move->x = (to.x - position->x) * 4096;
        move->y = 0;
        move->z = (to.z - position->z) * 4096;
        velocity->x = speed.x * 4096;
        velocity->y = 0;
        velocity->z = speed.z * 4096;
    }
    return collided;
}
