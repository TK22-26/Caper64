#include "common.h"
#include "catalog.h"

void resource_evict_secondary(ResourceCatalog *catalog, void *data)
{
    ResourceRecord *record = catalog->secondary->records;
    s32 found = 0;
    u32 i;

    for (i = 0; !found && i < catalog->secondary->count; record++, i++) {
        if (record->cache == data) {
            resource_deallocate(record->cache);
            record->cache = NULL;
            found = 1;
        }
    }
}
