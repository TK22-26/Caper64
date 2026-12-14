#include "common.h"
#include "catalog.h"

void resource_flush_catalog(ResourceCatalog *catalog)
{
    ResourceRecord *models = catalog->models->records;
    ResourceRecord *commands = catalog->commands->records;
    ResourceRecord *secondary = catalog->secondary->records;
    u32 i;

    for (i = 0; i < catalog->models->count; i++, models++) {
        if (models->cache) {
            resource_deallocate(models->cache);
            models->cache = NULL;
        }
    }
    for (i = 0; i < catalog->commands->count; i++, commands++) {
        if (commands->cache) {
            resource_deallocate(commands->cache);
            commands->cache = NULL;
        }
    }
    for (i = 0; i < catalog->secondary->count; i++, secondary++) {
        if (secondary->cache) {
            resource_deallocate(secondary->cache);
            secondary->cache = NULL;
        }
    }
}
