#include "scene_object.h"
#include "scene_view.h"

extern SceneObject *gObjectDepthBuckets[48];

void object_reset_depth_buckets(void)
{
    heap_fill(gObjectDepthBuckets, sizeof(gObjectDepthBuckets), 0);
}
