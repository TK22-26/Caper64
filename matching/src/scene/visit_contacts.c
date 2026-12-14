#include "common.h"
#include "scene_query.h"

SceneObject *visit_contacts(SceneObject *object, ObjectIndex *index, SceneContact callback, u32 *flags)
{
    ObjectWatch self;
    SceneObject *other;

    *flags = 0;
    other = object_query_index(index, &object->position, object->radius, NULL);
    if (other) {
        self.notify = NULL;
        object_watch(object, &self);
        while (other && self.target) {
            if (callback) {
                *flags |= callback(object, other);
            } else if (other->contact) {
                *flags |= other->contact(other, object);
            }
            other = other->sortNext;
        }
        object = self.target;
        object_unwatch(&self);
    }
    return object;
}
