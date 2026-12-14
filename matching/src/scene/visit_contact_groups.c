#include "scene_query.h"

extern u32 gContactGroupIds[];
extern u32 gContactGroupCount;

SceneObject *visit_contact_groups(SceneObject *object, SceneContact callback, u32 *flags)
{
    u32 bits;

    *flags = 0;
    object = visit_contacts(object, gRoomObjectIndex, callback, &bits);
    *flags |= bits;
    if (object) {
        object = visit_object_groups(object, gContactGroupIds, gContactGroupCount, callback, &bits);
        *flags |= bits;
    }
    return object;
}
