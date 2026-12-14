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

extern u8 gSaveBuffer[];
extern s32 gEpisodeIndex, gPlayerCourage, gSavedCourage;
extern u32 gEpisodeTicks;
extern s32 gControlStyle, gEffectsVolume, gMusicVolume;
extern char gRoomName[16], gEntranceName[16], gSavedRoomName[16], gSavedEntranceName[16];
extern u8 gEpisodeFlags[8], gSavedEpisodeFlags[8];
extern s16 *gScriptVariables, *gSavedScriptVariables;
extern u8 *gScriptFlags, *gSavedScriptFlags;
extern u8 *gCollectedPickupBits, *gSavedPickupBits;
extern u32 gPickupBitsetBytes;
extern s32 gSelectedItemId, gInventoryCount;
extern u8 *gInventoryFlags;
extern RoomScriptState gEpisodeScriptState[1], gSavedEpisodeState[1];
extern RoomScriptState gRoomScriptStates[19], gSavedRoomStates[19];

extern void reset_episode_events(void);
extern void save_inventory_snapshot(void);
extern void restore_inventory_snapshot(void);

void read_save_episode(void);
void unpack_episode_save(void);
u8 *pack_episode_save(void);
u32 episode_save_size(void);
void save_episode_checkpoint(void);
void restore_episode_checkpoint(void);
void release_pickup_bits(void);
s32 allocate_pickup_bits(u32 count);

void begin_episode_clock(void);

#endif
