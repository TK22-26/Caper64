#ifndef CAPER_ROOM_INVENTORY_H
#define CAPER_ROOM_INVENTORY_H

#include "room_models.h"

typedef struct {
    RoomActor actor;
    s32 item;
    void *joints[100];
} ItemPreview;

typedef struct {
    RoomActor actor;
    RoomNode *root;
    void *joints[0];
} InventoryModel;

void spin_selected_item(ItemPreview *preview);
typedef char ItemName[16];
enum ItemStatus { ITEM_ABSENT, ITEM_HELD, ITEM_SPENT };

extern ItemName *D_800BFB28;
extern s32 D_800C0BA4;       /* Selected item */
extern s32 D_800B3294;       /* Last item acquired */
extern s32 D_800B796C;       /* Last item used */
extern s32 D_800B3310;       /* Entry count */
extern u8 *D_800B595C;       /* One flag byte per entry */

extern s32 D_800BB770;       /* Snapshot of the selection */
extern s32 D_800BB4EC;
extern u8 *D_800B587C;

typedef struct {
    s32 id;
    const char *name;
    InventoryModel *model;
} InventoryEntry;

extern InventoryEntry *D_80094DC4;
extern s32 D_80094DC0;      /* Close requested */
extern s32 D_80094DCC;      /* Rotation per frame */
extern s32 D_80094DD0;      /* Frames remaining */
extern s32 D_80094DD4;      /* Visible item index */
extern s32 D_80094DD8;      /* Turning */
extern ScreenViewport D_80094D00[];
extern Basis D_80094D80;

InventoryModel *create_inventory_model(const char *name);
void release_inventory_models(void);
void draw_inventory_caption(void);
extern s32 D_80094DC8;

s32 compare_strings(const char *left, const char *right);
void *resource_allocate_clear(u32 size);
void resource_copy_bytes(const void *source, void *destination, u32 size);
void resource_deallocate(void *memory);
void object_destroy_all(RoomActor **list);

#endif
