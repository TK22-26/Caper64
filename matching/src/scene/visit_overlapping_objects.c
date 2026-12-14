#include "common.h"
#include "scene_query.h"

SceneObject *visit_overlapping_objects(SceneObject *object, SceneObject *first,
                                       SceneContact callback, u32 *flags)
{
    ObjectWatch self, next;
    SceneObject *other;

    *flags = 0;
    other = object_query_secondary_list(first, &object->position, object->radius, NULL, 1);
    if (other) {
        self.notify = NULL;
        object_watch(object, &self);
        next.notify = watch_next_object;
        while (other && self.target) {
            /* Preserve the next group member across callbacks that remove objects. */
            object_watch(other->groupNext, &next);
            if (callback) {
                *flags |= callback(object, other);
            } else if (other->contact) {
                *flags |= other->contact(other, object);
            }
            other = next.target;
            object_unwatch(&next);
            if (other && self.target) {
                other = object_query_secondary_list(other, &object->position, object->radius, NULL, 1);
            }
        }
        object = self.target;
        object_unwatch(&self);
    }
    return object;
}
