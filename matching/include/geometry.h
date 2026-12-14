#ifndef CAPER_GEOMETRY_H
#define CAPER_GEOMETRY_H

#include "basis.h"

typedef struct {
    f32 x, y, z;
} Float3;

typedef struct {
    f32 x, z;
} EdgeNormal;

typedef struct {
    f32 xScale, zScale, offset;
} Projection;

typedef struct {
    char name[16];
    Vector3 eye, target, up;
    s32 fieldOfView, nearClip, farClip;
    u32 fogRange, fogDistance;
    u8 background[4], fog[4], ambient[4];
    u8 color[3][4], direction[3][4];
} MeshRecord108;

typedef struct {
    char name[16];
    Vector3 angles, scale, position;
} MeshRecord52;

typedef struct {
    char name[16];
    Float3 a, b, c;
    EdgeNormal ab, bc, ca;
    Projection height, u, v;
    s32 id;
    MeshRecord108 *shot;
    s16 neighborAB, neighborBC, neighborCA;
    s16 linkAB, linkBC, linkCA;
} Triangle;

typedef struct {
    u32 flags;
    s32 count;
    f32 *lengths;
    Float3 points[0];
} Spline;

typedef struct {
    u32 count;
    u32 reserved04;
    Spline first;
} SplineSet;

typedef struct {
    Spline *spline;
    f32 speed;
    f32 parameter;
    f32 step;
    s32 yaw, pitch;
    s32 segment;
    s32 direction;
    s32 repeat;
    Float3 previous;
} SplineCursor;

typedef struct {
    u32 count;
    Triangle *triangles;
    u32 count108;
    MeshRecord108 *records108;
    u32 count52;
    MeshRecord52 *records52;
} MeshIndex;

extern Triangle *gWalkMeshTriangles;

MeshRecord52 *find_mesh_record_52(MeshIndex *index, const char *name);
MeshRecord108 *find_mesh_record_108(MeshIndex *index, const char *name);

s32 intersect_edge_ab(Triangle *face, Float3 *from, Float3 *to,
                      Float3 *hit, Float3 *normal, f32 radius);
s32 intersect_edge_bc(Triangle *face, Float3 *from, Float3 *to,
                      Float3 *hit, Float3 *normal, f32 radius);
s32 intersect_edge_ca(Triangle *face, Float3 *from, Float3 *to,
                      Float3 *hit, Float3 *normal, f32 radius);
s32 intersect_caps_ab(Triangle *face, Float3 *from, Float3 *to,
                      Float3 *hit, Float3 *normal, f32 radius);
s32 intersect_caps_bc(Triangle *face, Float3 *from, Float3 *to,
                      Float3 *hit, Float3 *normal, f32 radius);
s32 intersect_caps_ca(Triangle *face, Float3 *from, Float3 *to,
                      Float3 *hit, Float3 *normal, f32 radius);
s32 intersect_boundary_ab(Triangle *face, Float3 *from, Float3 *to,
                          Float3 *hit, Float3 *normal, f32 radius);
s32 intersect_boundary_bc(Triangle *face, Float3 *from, Float3 *to,
                          Float3 *hit, Float3 *normal, f32 radius);
s32 intersect_boundary_ca(Triangle *face, Float3 *from, Float3 *to,
                          Float3 *hit, Float3 *normal, f32 radius);
void slide_along_boundary(Float3 *from, Float3 *to, Float3 *hit, Float3 *normal,
                          Float3 *movement, Float3 *velocity, f32 restitution, s32 iteration);
s32 resolve_adjacent_edges(Triangle *origin, Triangle *face, Float3 *from, Float3 *to,
                           Float3 *movement, Float3 *velocity, f32 radius,
                           f32 restitution, s32 iteration, u32 depth);
s32 resolve_adjacent_caps(Triangle *origin, Triangle *face, Float3 *from, Float3 *to,
                          Float3 *movement, Float3 *velocity, f32 radius,
                          f32 restitution, s32 iteration, u32 depth);
s32 trace_walk_segment(Triangle *face, Triangle **selected, Float3 *from, Float3 *to,
                       Float3 *movement, Float3 *hit, s32 entry);
s32 line_circle_roots(Float3 *from, Float3 *to, Float3 *center, f32 radius,
                      f32 *first, f32 *second);
s32 segment_intersection(f32 ax, f32 az, f32 bx, f32 bz, f32 cx, f32 cz, f32 dx, f32 dz,
                         f32 *hitX, f32 *hitZ);
s32 line_segment_intersection(f32 ax, f32 az, f32 bx, f32 bz, f32 cx, f32 cz, f32 dx, f32 dz,
                              f32 *hitX, f32 *hitZ);
void normalize_float3(Float3 *in, Float3 *out);
s32 contains_int_xz(Triangle *face, Vector3 *point);
s32 contains_float_xz(Triangle *face, Float3 *point);
s32 plane_height(Triangle *face, Vector3 *point);
void project_plane_xz(Triangle *face, Vector3 *point, Vector3 *result);
void load_triangle_mesh(void *data);
Triangle *find_floor_triangle(void *navigation, Vector3 *position);
s32 offset_edge_intersection(Float3 *from, Float3 *to, Float3 *a, Float3 *b,
                             Float3 *normal, Float3 *hit, f32 radius);
s32 edge_cap_intersection(Float3 *from, Float3 *to, Float3 *a, Float3 *b,
                          Float3 *normal, Float3 *hit, f32 radius);
s32 clockwise_or_collinear(f32 ax, f32 az, f32 bx, f32 bz, f32 cx, f32 cz);
f32 distance_xz(Float3 *a, Float3 *b);
f32 distance_float3(Float3 *a, Float3 *b);

s32 initialize_splines(SplineSet *set);
void free_spline_lengths(SplineSet *set);
void measure_spline(Spline *spline);
s32 step_spline_index(SplineCursor *cursor, s32 *index);
s32 advance_spline_cursor(SplineCursor *cursor);
f32 spline_length_float(Spline *spline, s32 index);
s32 wrapped_control_index(Spline *spline, s32 index, s32 delta);
void sample_cubic_spline(Spline *spline, s32 index, f32 t, Float3 *result);
void set_spline_speed(SplineCursor *cursor, f32 speed);
void initialize_spline_cursor(SplineCursor *cursor, Spline *path, s32 index, f32 t,
                              s32 direction, s32 repeat, f32 speed, s32 pitch, s32 yaw);
void spline_position_and_angles(SplineCursor *cursor, Float3 *position, Vector3 *angles);

void separate_from_walls(void *navigation, Triangle *current, Vector3 *point, Vector3 *out, s32 range);

#endif
