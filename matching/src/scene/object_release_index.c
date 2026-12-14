#include "scene_query.h"

void object_release_index(ObjectIndex *index)
{
    resource_deallocate(index->entries);
    resource_deallocate(index);
}
