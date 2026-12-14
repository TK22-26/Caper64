#include "common.h"
#include "scene_query.h"

void sort_records(u8 *base, u32 count, u32 size, s32 (*compare)(void *, void *));

ObjectIndex *object_create_index(SceneObject *first)
{
    SceneObject *object;
    ObjectEntry *entries;
    ObjectIndex *index;
    s32 count = 0;
    u32 maxRadius = 0;
    s32 i, strip, next, groups;
    u32 size;

    for (object = first; object; object = object->listNext) {
        count++;
        if (maxRadius < object->radius) {
            maxRadius = object->radius;
        }
    }
    entries = resource_allocate(count * sizeof(*entries));
    if (entries) {
        count = 0;
        for (object = first; object; object = object->listNext) {
            entries[count].z = object->position.z;
            entries[count].object = object;
            count++;
        }
        sort_records((u8 *)entries, count, sizeof(*entries),
                     (s32 (*)(void *, void *))object_compare_positions);

        /* Count distinct strips before allocating the range table. */
        if (count) {
            groups = 1;
            strip = entries[0].object->position.x >> 15;
            for (i = 1; i < count; i++) {
                next = entries[i].object->position.x >> 15;
                if (next != strip) {
                    groups++;
                    strip = next;
                }
            }
        } else {
            groups = 0;
        }
        size = sizeof(*index) + groups * sizeof(ObjectStrip);
        index = resource_allocate(size);
        if (index) {
            index->end = (ObjectStrip *)((u8 *)index + size);
            index->entries = entries;
            index->maxRadius = maxRadius;
            if (groups) {
                groups = 0;
                strip = entries[0].object->position.x >> 15;
                index->strips[groups].strip = strip;
                index->strips[groups].begin = entries;
                index->strips[groups].end = entries + 1;
                for (i = 1; i < count; i++) {
                    next = entries[i].object->position.x >> 15;
                    /* Initialize a fresh range or extend the existing one.
                     * GCC merges the two end stores after assigning registers. */
                    if (next != strip) {
                        groups++;
                        strip = next;
                        index->strips[groups].strip = strip;
                        index->strips[groups].begin = &entries[i];
                        index->strips[groups].end = &entries[i + 1];
                    } else {
                        index->strips[groups].end = &entries[i + 1];
                    }
                }
            }
            return index;
        }
        resource_deallocate(entries);
    }
    return NULL;
}
