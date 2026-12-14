#include "geometry.h"

s32 resolve_adjacent_edges(Triangle *origin, Triangle *face, Float3 *from, Float3 *to,
                           Float3 *movement, Float3 *velocity, f32 radius,
                           f32 restitution, s32 iteration, u32 depth)
{
    Float3 normal, hit;
    s32 resolved = 0;

    if (face->neighborAB == -1 &&
        movement->x * face->ab.x + movement->z * face->ab.z < 0 &&
        intersect_edge_ab(face, from, to, &hit, &normal, radius)) {
        slide_along_boundary(from, to, &hit, &normal, movement, velocity, restitution, iteration);
        to->x = from->x + movement->x;
        to->z = from->z + movement->z;
        resolved = 1;
    } else if (face->neighborBC == -1 &&
               movement->x * face->bc.x + movement->z * face->bc.z < 0 &&
               intersect_edge_bc(face, from, to, &hit, &normal, radius)) {
        slide_along_boundary(from, to, &hit, &normal, movement, velocity, restitution, iteration);
        to->x = from->x + movement->x;
        to->z = from->z + movement->z;
        resolved = 1;
    } else if (face->neighborCA == -1 &&
               movement->x * face->ca.x + movement->z * face->ca.z < 0 &&
               intersect_edge_ca(face, from, to, &hit, &normal, radius)) {
        slide_along_boundary(from, to, &hit, &normal, movement, velocity, restitution, iteration);
        to->x = from->x + movement->x;
        to->z = from->z + movement->z;
        resolved = 1;
    }

    /* A search may cross three links and must not return to its origin. */
    if (!resolved && depth < 3) {
        depth++;
        if (face->linkAB != -1 && origin != &gWalkMeshTriangles[face->neighborAB]) {
            resolved = resolve_adjacent_edges(origin, &gWalkMeshTriangles[face->neighborAB], from, to,
                                              movement, velocity, radius, restitution, iteration, depth);
        }
        if (!resolved && face->linkBC != -1 && origin != &gWalkMeshTriangles[face->neighborBC]) {
            resolved = resolve_adjacent_edges(origin, &gWalkMeshTriangles[face->neighborBC], from, to,
                                              movement, velocity, radius, restitution, iteration, depth);
        }
        if (!resolved && face->linkCA != -1 && origin != &gWalkMeshTriangles[face->neighborCA]) {
            resolved = resolve_adjacent_edges(origin, &gWalkMeshTriangles[face->neighborCA], from, to,
                                              movement, velocity, radius, restitution, iteration, depth);
        }
    }
    return resolved;
}
