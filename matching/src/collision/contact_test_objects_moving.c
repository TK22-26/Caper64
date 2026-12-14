#include "common.h"
#include "contact.h"

s32 contact_test_objects_moving(SceneObject *object, SceneObject *other,
                              Vector3 *a, Vector3 *b, Vector3 *motionA, Vector3 *motionB)
{
    SceneNode *left, *right;
    s32 found = 0;

    if (!object->hidden && !other->hidden) {
        object_update_motion(object);
        object_update_motion(other);
        motionA->x = motionA->y = motionA->z = 0;
        motionB->x = motionB->y = motionB->z = 0;
        for (left = object->nodes; left; left = left->next) {
            if (HAS_ENCLOSURES(left)) {
                for (right = other->nodes; right; right = right->next) {
                    if (HAS_ENCLOSURES(right)) {
                        contact_test_nodes(&object->velocity, left, right, &found, a, b, motionA, motionB);
                    }
                }
            }
        }
    }
    return found;
}
