#include "episode_save.h"
#include "game_strings.h"

void save_episode_checkpoint(void) {
    gSavedCourage = gPlayerCourage;
    copy_string(gSavedRoomName, gRoomName);
    copy_string(gSavedEntranceName, gEntranceName);
    resource_copy_bytes(gEpisodeFlags, gSavedEpisodeFlags, sizeof(gEpisodeFlags));
    resource_copy_bytes(gScriptFlags, gSavedScriptFlags, 16);
    resource_copy_bytes(gScriptVariables, gSavedScriptVariables, 16 * sizeof(s16));
    resource_copy_bytes(gCollectedPickupBits, gSavedPickupBits, gPickupBitsetBytes);
    resource_copy_bytes(gEpisodeScriptState, gSavedEpisodeState, sizeof(gEpisodeScriptState));
    resource_copy_bytes(gRoomScriptStates, gSavedRoomStates, sizeof(gRoomScriptStates));
    save_inventory_snapshot();
}
