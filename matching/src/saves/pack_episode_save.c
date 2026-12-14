#include "episode_save.h"
#include "room_inventory.h"

u8 *pack_episode_save(void) {
    u32 seconds;
    u32 offset;

    save_episode_checkpoint();
    resource_copy_bytes(&gEpisodeIndex, gSaveBuffer + SAVE_EPISODE, 4);
    seconds = gEpisodeTicks / 60;
    resource_copy_bytes(&seconds, gSaveBuffer + SAVE_SECONDS, 4);
    resource_copy_bytes(&gControlStyle, gSaveBuffer + SAVE_CONTROL_STYLE, 4);
    resource_copy_bytes(&gEffectsVolume, gSaveBuffer + SAVE_FX_VOLUME, 4);
    resource_copy_bytes(&gMusicVolume, gSaveBuffer + SAVE_MUSIC_VOLUME, 4);
    resource_copy_bytes(&gPlayerCourage, gSaveBuffer + SAVE_COURAGE, 4);
    resource_copy_bytes(gRoomName, gSaveBuffer + SAVE_ROOM, sizeof(gRoomName));
    resource_copy_bytes(gEntranceName, gSaveBuffer + SAVE_ENTRANCE, sizeof(gEntranceName));
    resource_copy_bytes(gEpisodeFlags, gSaveBuffer + SAVE_EPISODE_FLAGS, sizeof(gEpisodeFlags));
    resource_copy_bytes(gScriptFlags, gSaveBuffer + SAVE_SCRIPT_FLAGS, 16);
    resource_copy_bytes(gScriptVariables, gSaveBuffer + SAVE_VARIABLES, 16 * sizeof(s16));
    resource_copy_bytes(&gPickupBitsetBytes, gSaveBuffer + SAVE_PICKUP_SIZE, 4);
    resource_copy_bytes(gCollectedPickupBits, gSaveBuffer + SAVE_PICKUPS, gPickupBitsetBytes);

    offset = SAVE_PICKUPS + gPickupBitsetBytes;
    resource_copy_bytes(&gSelectedItemId, gSaveBuffer + offset, 4);
    offset += 4;
    resource_copy_bytes(&gInventoryCount, gSaveBuffer + offset, 4);
    offset += 4;
    resource_copy_bytes(gInventoryFlags, gSaveBuffer + offset, gInventoryCount);
    return gSaveBuffer;
}
