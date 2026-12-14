#ifndef CAPER_CATALOG_H
#define CAPER_CATALOG_H

#include "scene_object.h"
#include "screen_clip.h"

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
typedef struct {
    u32 reserved00;
    ResourceTable *models, *commands, *secondary;
    u32 primaryROM, secondaryROM;
    ResourceRecord *secondaryRecords, *commandRecords;
} ResourceCatalog;

typedef struct {
    u32 count;
    s32 joints[0];
} ModelTree;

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

typedef struct {
    u16 count, size;
    u8 data[0];
} FrameCommands;

typedef struct {
    u32 count, reserved;
    FrameCommands frames[0];
} AnimationClip;

#define COMPRESSED_RESOURCE 0x80000000u
#define STORED_LENGTH 0x7fffffffu
#define MODEL_OFFSET 0x00ffffffu

void *resource_allocate_clear(u32 bytes);
void resource_rom_transfer(u32 offset, void *dest, u32 size);
void decode_yay0(const void *data, void *dest);
u8 resource_name_hash(const char *name);
s32 compare_strings(const char *left, const char *right);

void *resource_load_secondary_record(ResourceCatalog *catalog, ResourceRecord *record);
void *resource_load_secondary(ResourceCatalog *catalog, const char *name);
void resource_relocate_display_list(ResourceCatalog *catalog, NodeData *node, DisplayCommand *command);
s32 resource_relocate_models(ResourceCatalog *catalog, ModelTree *tree);
s32 resource_relocate_commands(ResourceCatalog *catalog, AnimationClip *animation);
ModelTree *resource_load_models(ResourceCatalog *catalog, const char *name);
AnimationClip *resource_load_commands(ResourceCatalog *catalog, const char *name);

#endif
