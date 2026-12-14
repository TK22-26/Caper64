#ifndef CAPER_CONTACT_H
#define CAPER_CONTACT_H

#include "scene_object.h"

#define NODE_COLLIDABLE 0x10
#define HAS_ENCLOSURES(node) ((node)->data->counts.packed && ((node)->flags & NODE_COLLIDABLE))

void square_components(Vector3 *vector, Vector3 *squares);
void transform_transposed_q12(Basis *matrix, Vector3 *src, Vector3 *dest);
void multiply_transposed_basis(Basis *matrix, Basis *src, Basis *dest);
void euler_rotation_q12(Vector3 *angles, Basis *dest);
void rotation_about_axis(Vector3 *axis, s16 angle, Basis *dest);
f32 sqrtf(f32 value);
s16 arcsine_q12(s16 value);
s16 heading_integer(s32 x1, s32 z1, s32 x2, s32 z2);
s16 heading_float(f32 x1, f32 z1, f32 x2, f32 z2);

s32 contact_keep_nearest(Vector3 *a, Vector3 *b, Vector3 *candidateA, Vector3 *candidateB);
s32 contact_nearest_sphere(Vector3 *point, Vector3 *center, s32 radius, s32 *found,
                           Vector3 *a, Vector3 *b);
s32 contact_nearest_box(Vector3 *point, Vector3 *center, Vector3 *extent, Basis *axes,
                        s32 *found, Vector3 *a, Vector3 *b);
s32 contact_test_spheres(Vector3 *a, Vector3 *b, s32 radiusA, s32 radiusB);
s32 contact_test_sphere_box(Vector3 *sphere, Vector3 *box, s32 radius,
                            Vector3 *extent, Basis *axes);
s32 contact_test_boxes(Vector3 *a, Vector3 *b, Vector3 *extentA, Vector3 *extentB,
                       Basis *axesA, Basis *axesB);
s32 contact_test_nodes(Vector3 *velocity, SceneNode *first, SceneNode *second, s32 *found,
                       Vector3 *a, Vector3 *b, Vector3 *motionA, Vector3 *motionB);

#endif
