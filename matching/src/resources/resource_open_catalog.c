#include "common.h"
#include "catalog.h"

/* The DMA directory is updated in place. The cartridge re-reads each
 * new record pointer from the table before walking its name entries. */
#define DIRECTORY(table) (((volatile ResourceTable *)(table))->records)
#define FIX_RECORDS(table) \
    DIRECTORY(table) = (ResourceRecord *)((u8 *)models + ((u32)(table)->records - offset))

s32 resource_open_catalog(ResourceCatalog *catalog, u32 start, u32 size, u32 secondaryROM)
{
    ResourceTable *models, *commands, *secondary;
    ResourceRecord *modelNames, *commandNames, *secondaryNames;
    u32 offset, length, i;
    s32 failed = 0;

    resource_rom_transfer(start, catalog, sizeof(*catalog));
    offset = (u32)catalog->models;
    length = size - offset;
    models = resource_allocate(length);
    if (models) {
        resource_rom_transfer(start + (u32)catalog->models, models, length);
        catalog->models = models;
        catalog->primaryROM = start;
        catalog->secondaryROM = secondaryROM;
        models = catalog->models;
        commands = models + 1;
        secondary = models + 2;
        catalog->commands = commands;
        catalog->secondary = secondary;

        /* Only the directory tail was loaded, so normalize each offset
         * relative to its original start in the catalog. */
        FIX_RECORDS(models);
        modelNames = DIRECTORY(models);
        FIX_RECORDS(commands);
        commandNames = DIRECTORY(commands);
        FIX_RECORDS(secondary);
        catalog->commandRecords = commandNames;
        secondaryNames = DIRECTORY(secondary);
        catalog->secondaryRecords = secondaryNames;
        for (i = 0; i < models->count; i++, modelNames++) {
            modelNames->name = (char *)models + ((u32)modelNames->name - offset);
        }
        for (i = 0; i < commands->count; i++, commandNames++) {
            commandNames->name = (char *)models + ((u32)commandNames->name - offset);
        }
        for (i = 0; i < secondary->count; i++, secondaryNames++) {
            secondaryNames->name = (char *)models + ((u32)secondaryNames->name - offset);
        }
    } else {
        failed = 1;
    }
    return !failed;
}
