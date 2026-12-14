#include "episode_save.h"
#include "game_strings.h"

void restore_episode_checkpoint(void) {
    gPlayerCourage = gSavedCourage;
    copy_string(gRoomName, gSavedRoomName);
    copy_string(gEntranceName, gSavedEntranceName);
    resource_copy_bytes(gSavedEpisodeFlags, gEpisodeFlags, sizeof(gEpisodeFlags));
    resource_copy_bytes(gSavedScriptFlags, gScriptFlags, 16);
    resource_copy_bytes(gSavedScriptVariables, gScriptVariables, 16 * sizeof(s16));
    resource_copy_bytes(gSavedPickupBits, gCollectedPickupBits, gPickupBitsetBytes);
    resource_copy_bytes(gSavedEpisodeState, gEpisodeScriptState, sizeof(gEpisodeScriptState));
    resource_copy_bytes(gSavedRoomStates, gRoomScriptStates, sizeof(gRoomScriptStates));
    restore_inventory_snapshot();
    reset_episode_events();
}
