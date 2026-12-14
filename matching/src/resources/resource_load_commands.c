#include "primary_resource.h"

AnimationClip *resource_load_commands(ResourceCatalog *catalog, const char *name)
{
    return load_primary_record(catalog, name, 1);
}
