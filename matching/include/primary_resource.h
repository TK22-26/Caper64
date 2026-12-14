#ifndef CAPER_PRIMARY_RESOURCE_H
#define CAPER_PRIMARY_RESOURCE_H

#include "common.h"
#include "catalog.h"
#include "game_strings.h"

static __inline__ s32 relocate_primary(ResourceCatalog *catalog, void *data, s32 commands)
{
    if (commands) {
        return resource_relocate_commands(catalog, data);
    }
    return resource_relocate_models(catalog, data);
}

/* Models and animation commands share a directory format and a cache.
 * The table and the fixups after loading are the only differences. */
static __inline__ void *load_primary_record(ResourceCatalog *catalog, const char *name,
                                            s32 commands)
{
    u8 hash = resource_name_hash(name);
    s32 found = 0;
    ResourceTable *table = commands ? catalog->commands : catalog->models;
    u32 remaining = table->buckets[hash].count;
    u32 start = table->buckets[hash].start;
    ResourceRecord *records = table->records;
    void *data = NULL;

    while ((!found) & (remaining != 0)) {
        ResourceRecord *record = (ResourceRecord *)((start * sizeof(ResourceRecord)) + (u32)records);
        if (!compare_strings(record->name, name)) {
            found = 1;
            data = record->cache;
            if (!data) {
                if (record->length & COMPRESSED_RESOURCE) {
                    u32 *packed = resource_allocate(record->length & STORED_LENGTH);
                    if (packed) {
                        resource_rom_transfer(catalog->primaryROM + record->offset, packed,
                                              record->length & STORED_LENGTH);
                        data = resource_allocate(*packed);
                        record->cache = data;
                        if (data) {
                            decode_yay0(packed + 1, data);
                        }
                        resource_deallocate(packed);
                        if (!relocate_primary(catalog, data, commands)) {
                            resource_deallocate(data);
                            data = NULL;
                            record->cache = NULL;
                        }
                    }
                } else {
                    data = resource_allocate(record->length);
                    record->cache = data;
                    if (data) {
                        resource_rom_transfer(catalog->primaryROM + record->offset, data, record->length);
                        if (!relocate_primary(catalog, data, commands)) {
                            resource_deallocate(data);
                            data = NULL;
                            record->cache = NULL;
                        }
                    }
                }
            }
        } else {
            start++;
            remaining--;
        }
    }
    return data;
}

#endif
