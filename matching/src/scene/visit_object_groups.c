#include "common.h"
#include "scene_query.h"

SceneObject *visit_object_groups(SceneObject *object, u32 *groups, u32 count,
                                 SceneContact callback, u32 *flags)
{
    u32 i, bits;

    *flags = 0;
    for (i = 0; (object != NULL) & (i < count); i++) {
        object = visit_overlapping_objects(object, gActorGroups[groups[i]], callback, &bits);
        *flags |= bits;
    }
    return object;
}
