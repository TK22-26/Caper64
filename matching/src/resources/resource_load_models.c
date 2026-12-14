#include "primary_resource.h"

ModelTree *resource_load_models(ResourceCatalog *catalog, const char *name)
{
    return load_primary_record(catalog, name, 0);
}
