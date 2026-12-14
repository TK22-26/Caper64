#include "common.h"
#include "contact.h"

s32 contact_test_objects(SceneObject *object, SceneObject *other,
                              Vector3 *a, Vector3 *b)
{
    SceneNode *left, *right;
    Vector3 motionA, motionB;
    s32 found = 0;

    if (!object->hidden && !other->hidden) {
        object_update_motion(object);
        object_update_motion(other);
        for (left = object->nodes; left; left = left->next) {
            if (HAS_ENCLOSURES(left)) {
                for (right = other->nodes; right; right = right->next) {
                    if (HAS_ENCLOSURES(right)) {
                        contact_test_nodes(&object->velocity, left, right, &found, a, b, &motionA, &motionB);
                    }
                }
            }
        }
    }
    return found;
}
