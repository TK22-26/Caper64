#include "scene_object.h"
#include "scene_query.h"
#include "scene_view.h"

void object_reset_depth_buckets(void)
{
    heap_fill(gObjectDepthBuckets, sizeof(gObjectDepthBuckets), 0);
}
