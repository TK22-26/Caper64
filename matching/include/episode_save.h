#ifndef CAPER_EPISODE_SAVE_H
#define CAPER_EPISODE_SAVE_H

#include "room_script.h"

/* The inventory follows the variable-length pickup bitmap. Its two word
 * fields can be unaligned, so the save code copies all fields as bytes. */
enum {
    SAVE_EPISODE = 0,
    SAVE_SECONDS = 4,
    SAVE_CONTROL_STYLE = 8,
    SAVE_FX_VOLUME = 12,
    SAVE_MUSIC_VOLUME = 16,
    SAVE_COURAGE = 20,
    SAVE_ROOM = 24,
    SAVE_ENTRANCE = 40,
    SAVE_EPISODE_FLAGS = 56,
    SAVE_SCRIPT_FLAGS = 64,
    SAVE_VARIABLES = 80,
    SAVE_PICKUP_SIZE = 112,
    SAVE_PICKUPS = 116,
    SAVE_ITEM_BASE = SAVE_PICKUPS,
    SAVE_COUNT_BASE = SAVE_ITEM_BASE + 4,
    SAVE_INVENTORY_BASE = SAVE_COUNT_BASE + 4
};

extern u8 D_800C09A0[];
extern s32 D_800BB9D0, D_800BAFF4, D_800BBA18;
extern u32 D_800BBA68;
extern s32 D_80086ED8, D_80086EDC, D_80086EE0;
extern char D_800C0DD8[16], D_800BB028[16], D_800BB9C0[16], D_800C0258[16];
extern u8 D_800948E0[8], D_800948D8[8];
extern s16 *D_800948D4, *D_800948D0;
extern u8 *D_800948EC, *D_800948E8;
extern u8 *D_800948F4, *D_800948F0;
extern u32 D_800948F8;
extern s32 D_800C0BA4, D_800B3310;
extern u8 *D_800B595C;
extern RoomScriptState D_800B2E48[1], D_800BB178[1];
extern RoomScriptState D_800B9980[19], D_800C15E0[19];

extern void resource_copy_bytes(const void *src, void *dst, u32 size);
extern char *copy_string(char *dst, const char *src);
extern void *resource_allocate_clear(u32 size);
extern void resource_deallocate(void *memory);
extern void music_set_master_volume(s32 group, s32 volume);
extern void reset_episode_events(void);
extern void save_inventory_snapshot(void);
extern void restore_inventory_snapshot(void);

void read_save_episode(void);
void unpack_episode_save(void);
u8 *pack_episode_save(void);
u32 episode_save_size(void);
void save_episode_checkpoint(void);
void restore_episode_checkpoint(void);
s32 pickup_available(u32 id);
void mark_pickup_collected(u32 id);
void release_pickup_bits(void);
s32 allocate_pickup_bits(u32 count);

#endif
