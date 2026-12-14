#ifndef CAPER_ROOM_INVENTORY_H
#define CAPER_ROOM_INVENTORY_H

#include "game_controller.h"
#include "room_models.h"

typedef struct {
    RoomActor actor;
    s32 item;
    RoomNode *joints[100];
} ItemPreview;

typedef struct {
    RoomActor actor;
    RoomNode *root;
    RoomNode *joints[0];
} InventoryModel;

ItemPreview *create_item_preview(void);
void spin_selected_item(ItemPreview *preview);
typedef char ItemName[16];
enum ItemStatus { ITEM_ABSENT, ITEM_HELD, ITEM_SPENT };

extern ItemName *gInventoryItemNames;
extern s32 gSelectedItemId;       /* Selected item */
extern s32 gLastAcquiredItemId;       /* Last item acquired */
extern s32 gLastUsedItemId;       /* Last item used */
extern s32 gInventoryCount;       /* Entry count */
extern u8 *gInventoryFlags;       /* One flag byte per entry */

extern s32 gSavedItemId;       /* Snapshot of the selection */
extern s32 gSavedInventoryCount;
extern u8 *gSavedInventoryFlags;

typedef struct {
    s32 id;
    const char *name;
    InventoryModel *model;
} InventoryEntry;

extern InventoryEntry *gCarouselEntries;
extern s32 gInventoryCloseRequested;      /* Close requested */
extern s32 gInventoryTurnStep;      /* Rotation per frame */
extern s32 gInventoryTurnFramesLeft;      /* Frames remaining */
extern s32 gCarouselIndex;      /* Visible item index */
extern s32 gInventoryTurning;      /* Turning */
extern ScreenViewport gInventoryViewport[];
extern Basis gInventoryViewMatrix;

InventoryModel *create_inventory_model(const char *name);
void release_inventory_models(void);
void draw_inventory_caption(void);
extern s32 gCarouselCount;

s32 item_held(const char *name);

s32 item_spent(const char *name);
s32 item_absent(const char *name);
s32 selected_item_matches(const char *name);
void consume_item(const char *name);
void reset_item(const char *name);
void release_inventory_buffers(void);
s32 load_inventory(s32 count, ItemName *names, const u8 *initial);
s32 build_inventory_carousel(RoomPad *current, RoomPad *previous);
void update_inventory_carousel(RoomPad *current, RoomPad *previous);
s32 initialize_inventory(void);
void clear_inventory(void);
void inventory_screen(void);
s32 load_inventory_art(void);

#endif
