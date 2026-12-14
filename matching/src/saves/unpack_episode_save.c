#include "episode_save.h"
#include "room_inventory.h"
#include "sequence/playback.h"

void unpack_episode_save(void) {
    u32 seconds;
    u32 offset;

    resource_copy_bytes(gSaveBuffer + SAVE_EPISODE, &gEpisodeIndex, 4);
    resource_copy_bytes(gSaveBuffer + SAVE_SECONDS, &seconds, 4);
    gEpisodeTicks = seconds * 60;
    resource_copy_bytes(gSaveBuffer + SAVE_CONTROL_STYLE, &gControlStyle, 4);
    resource_copy_bytes(gSaveBuffer + SAVE_FX_VOLUME, &gEffectsVolume, 4);
    resource_copy_bytes(gSaveBuffer + SAVE_MUSIC_VOLUME, &gMusicVolume, 4);
    music_set_master_volume(2, gMusicVolume * 327);
    music_set_master_volume(1, gEffectsVolume * 327);
    resource_copy_bytes(gSaveBuffer + SAVE_COURAGE, &gPlayerCourage, 4);
    resource_copy_bytes(gSaveBuffer + SAVE_ROOM, gRoomName, sizeof(gRoomName));
    resource_copy_bytes(gSaveBuffer + SAVE_ENTRANCE, gEntranceName, sizeof(gEntranceName));
    resource_copy_bytes(gSaveBuffer + SAVE_EPISODE_FLAGS, gEpisodeFlags, sizeof(gEpisodeFlags));
    resource_copy_bytes(gSaveBuffer + SAVE_SCRIPT_FLAGS, gScriptFlags, 16);
    resource_copy_bytes(gSaveBuffer + SAVE_VARIABLES, gScriptVariables, 16 * sizeof(s16));
    resource_copy_bytes(gSaveBuffer + SAVE_PICKUP_SIZE, &gPickupBitsetBytes, 4);
    resource_copy_bytes(gSaveBuffer + SAVE_PICKUPS, gCollectedPickupBits, gPickupBitsetBytes);

    offset = SAVE_PICKUPS + gPickupBitsetBytes;
    resource_copy_bytes(gSaveBuffer + offset, &gSelectedItemId, 4);
    offset += 4;
    resource_copy_bytes(gSaveBuffer + offset, &gInventoryCount, 4);
    offset += 4;
    resource_copy_bytes(gSaveBuffer + offset, gInventoryFlags, gInventoryCount);
    reset_episode_events();
}
