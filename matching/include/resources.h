#ifndef CAPER_RESOURCES_H
#define CAPER_RESOURCES_H

#include "scene_types.h"

/* Only the resource manager needs to interpret the cartridge directory. */
typedef struct ResourceCatalog ResourceCatalog;
extern ResourceCatalog *gResourceCatalog;

s32 resource_open_catalog(ResourceCatalog *catalog, u32 start, u32 size, u32 secondaryROM);
void resource_close_catalog(ResourceCatalog *catalog);
void resource_flush_catalog(ResourceCatalog *catalog);
void *resource_load_secondary(ResourceCatalog *catalog, const char *name);
void resource_evict_secondary(ResourceCatalog *catalog, void *data);
ModelTree *resource_load_models(ResourceCatalog *catalog, const char *name);
AnimationClip *resource_load_commands(ResourceCatalog *catalog, const char *name);
s32 resource_populate_nodes(ResourceCatalog *catalog, SceneObject *object, ModelTree *tree,
                            SceneNode **nodes, SceneNode *root);

void *load_rom_block(u32 offset, u32 size);
u8 resource_name_hash(const char *name);
void resource_rom_transfer(u32 offset, void *dest, u32 size);

void resource_store_cart_word(u32 offset, u32 value);

#endif
