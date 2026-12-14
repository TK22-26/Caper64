#ifndef CAPER_CONTACT_H
#define CAPER_CONTACT_H

#include "scene_object.h"

#define NODE_COLLIDABLE 0x10
#define HAS_ENCLOSURES(node) ((node)->data->counts.packed && ((node)->flags & NODE_COLLIDABLE))

void multiply_transposed_basis(Basis *matrix, Basis *src, Basis *dest);
void rotation_about_axis(Vector3 *axis, s16 angle, Basis *dest);
s16 arcsine_q12(s16 value);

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
