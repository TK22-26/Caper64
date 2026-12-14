#include "common.h"
#include "catalog.h"
#include "game_strings.h"

void *resource_load_secondary(ResourceCatalog *catalog, const char *name)
{
    void *data = NULL;
    u8 hash = resource_name_hash(name);
    s32 found = 0;
    ResourceTable *table = catalog->secondary;
    u32 remaining = table->buckets[hash].count;
    u32 start = table->buckets[hash].start;
    ResourceRecord *records = table->records;

    if (remaining) {
        ResourceRecord *record = (ResourceRecord *)((start * sizeof(ResourceRecord)) + (u32)records);
        do {
            if (!compare_strings(record->name, name)) {
                data = resource_load_secondary_record(catalog, record);
                found = 1;
            } else {
                record++;
                remaining--;
            }
        } while ((!found) & (remaining != 0));
    }
    return data;
}
