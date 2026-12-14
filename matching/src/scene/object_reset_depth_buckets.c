#include "scene_object.h"

extern SceneObject *D_800B31B8[48];

void object_reset_depth_buckets(void)
{
    heap_fill(D_800B31B8, sizeof(D_800B31B8), 0);
}
