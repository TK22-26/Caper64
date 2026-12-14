#include "common.h"
#include "catalog.h"

void *resource_load_secondary_record(ResourceCatalog *catalog, ResourceRecord *record)
{
    void *data = record->cache;

    if (!data) {
        if (record->length & COMPRESSED_RESOURCE) {
            u32 *packed = resource_allocate(record->length & STORED_LENGTH);
            if (packed) {
                resource_rom_transfer(catalog->secondaryROM + record->offset, packed,
                                      record->length & STORED_LENGTH);
                data = resource_allocate(*packed);
                record->cache = data;
                if (data) {
                    decode_yay0(packed + 1, data);
                }
                resource_deallocate(packed);
            }
        } else {
            data = resource_allocate(record->length);
            record->cache = data;
            if (data) {
                resource_rom_transfer(catalog->secondaryROM + record->offset, data, record->length);
            }
        }
    }
    return data;
}
