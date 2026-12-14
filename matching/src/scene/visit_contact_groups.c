#include "scene_query.h"

extern u32 D_800849AC[];
extern u32 D_800849B4;

SceneObject *visit_contact_groups(SceneObject *object, SceneContact callback, u32 *flags)
{
    u32 bits;

    *flags = 0;
    object = visit_contacts(object, D_800B2FF0, callback, &bits);
    *flags |= bits;
    if (object) {
        object = visit_object_groups(object, D_800849AC, D_800849B4, callback, &bits);
        *flags |= bits;
    }
    return object;
}
