#ifndef CAPER_SCENE_QUERY_H
#define CAPER_SCENE_QUERY_H

#include "scene_object.h"

typedef struct {
    s32 z;
    SceneObject *object;
} ObjectEntry;

/* Within each 32768-unit strip on X the entries are sorted by Z.
 * Both end pointers point one past the corresponding last record. */
typedef struct {
    s32 strip;
    ObjectEntry *begin, *end;
    u32 reserved;
} ObjectStrip;

typedef struct ObjectIndex {
    u32 maxRadius;
    ObjectStrip *end;
    ObjectEntry *entries;
    ObjectStrip strips[0];
} ObjectIndex;

extern SceneObject *gObjectDepthBuckets[48];

s32 object_compare_positions(ObjectEntry *a, ObjectEntry *b);
SceneObject *object_query_list(SceneObject *first, Vector3 *point, u32 radius,
                               SceneObject *head, s32 single);
SceneObject *object_query_secondary_list(SceneObject *first, Vector3 *point, u32 radius,
                                         SceneObject *head, s32 single);
SceneObject *object_query_index(ObjectIndex *index, Vector3 *point, u32 radius, SceneObject *head);

void watch_next_object(SceneObject *self, ObjectWatch *watch);
SceneObject *visit_overlapping_objects(SceneObject *object, SceneObject *first,
                                       SceneContact callback, u32 *flags);
SceneObject *visit_contacts(SceneObject *object, ObjectIndex *index, SceneContact callback, u32 *flags);
SceneObject *visit_object_groups(SceneObject *object, u32 *groups, u32 count,
                                 SceneContact callback, u32 *flags);

#endif
