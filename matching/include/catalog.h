#ifndef CAPER_CATALOG_H
#define CAPER_CATALOG_H

#include "scene_object.h"
#include "screen_clip.h"
#include "resources.h"

typedef struct {
    const char *name;
    u32 offset;
    u32 length;
    void *cache;
} ResourceRecord;

typedef struct {
    u16 start, count;
} NameBucket;

typedef struct {
    ResourceRecord *records;
    u32 count;
    NameBucket buckets[256];
} ResourceTable;

/* The ROM header is read directly into the catalog. Offsets are replaced
 * with pointers as the three directory tables are brought into RAM. */
struct ResourceCatalog {
    u32 reserved00;
    ResourceTable *models, *commands, *secondary;
    u32 primaryROM, secondaryROM;
    ResourceRecord *secondaryRecords, *commandRecords;
};

struct ModelList {
    u32 header[2];
    DisplayCommand commands[0];
};

/* Commands 1 through 7 combine the three transform components by bit.
 * Sound and the two node operations are individual opcodes. */
enum {
    POSE_ROTATE = 1,
    POSE_TRANSLATE = 2,
    POSE_SCALE = 4,
    POSE_SOUND = 8,
    POSE_TEXTURE = 16,
    POSE_TREE_FLAG = 17
};

#define COMPRESSED_RESOURCE 0x80000000u
#define STORED_LENGTH 0x7fffffffu
#define MODEL_OFFSET 0x00ffffffu

void decode_yay0(const void *data, void *dest);

void *resource_load_secondary_record(ResourceCatalog *catalog, ResourceRecord *record);
void resource_relocate_display_list(ResourceCatalog *catalog, NodeData *node, DisplayCommand *command);
s32 resource_relocate_models(ResourceCatalog *catalog, ModelTree *tree);
s32 resource_relocate_commands(ResourceCatalog *catalog, AnimationClip *animation);

#endif
