#include "catalog.h"

void resource_close_catalog(ResourceCatalog *catalog)
{
    resource_flush_catalog(catalog);
    resource_deallocate(catalog->models);
}
