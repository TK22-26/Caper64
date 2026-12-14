#include "common.h"
#include "contact.h"

s32 contact_test_object_node(SceneObject *object, SceneNode *other,
                              Vector3 *a, Vector3 *b)
{
    SceneNode *left;
    Vector3 motionA, motionB;
    s32 found = 0;

    if (!object->hidden && !other->owner->hidden && (other->flags & NODE_COLLIDABLE)) {
        object_update_motion(object);
        object_update_motion(other->owner);
        for (left = object->nodes; left; left = left->next) {
            if (left->flags & NODE_COLLIDABLE) {
                contact_test_nodes(&object->velocity, left, other, &found, a, b, &motionA, &motionB);
            }
        }
    }
    return found;
}
