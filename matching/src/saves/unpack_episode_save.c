#include "episode_save.h"

void unpack_episode_save(void) {
    u32 seconds;
    u32 offset;

    resource_copy_bytes(D_800C09A0 + SAVE_EPISODE, &D_800BB9D0, 4);
    resource_copy_bytes(D_800C09A0 + SAVE_SECONDS, &seconds, 4);
    D_800BBA68 = seconds * 60;
    resource_copy_bytes(D_800C09A0 + SAVE_CONTROL_STYLE, &D_80086ED8, 4);
    resource_copy_bytes(D_800C09A0 + SAVE_FX_VOLUME, &D_80086EDC, 4);
    resource_copy_bytes(D_800C09A0 + SAVE_MUSIC_VOLUME, &D_80086EE0, 4);
    music_set_master_volume(2, D_80086EE0 * 327);
    music_set_master_volume(1, D_80086EDC * 327);
    resource_copy_bytes(D_800C09A0 + SAVE_COURAGE, &D_800BAFF4, 4);
    resource_copy_bytes(D_800C09A0 + SAVE_ROOM, D_800C0DD8, sizeof(D_800C0DD8));
    resource_copy_bytes(D_800C09A0 + SAVE_ENTRANCE, D_800BB028, sizeof(D_800BB028));
    resource_copy_bytes(D_800C09A0 + SAVE_EPISODE_FLAGS, D_800948E0, sizeof(D_800948E0));
    resource_copy_bytes(D_800C09A0 + SAVE_SCRIPT_FLAGS, D_800948EC, 16);
    resource_copy_bytes(D_800C09A0 + SAVE_VARIABLES, D_800948D4, 16 * sizeof(s16));
    resource_copy_bytes(D_800C09A0 + SAVE_PICKUP_SIZE, &D_800948F8, 4);
    resource_copy_bytes(D_800C09A0 + SAVE_PICKUPS, D_800948F4, D_800948F8);

    offset = SAVE_PICKUPS + D_800948F8;
    resource_copy_bytes(D_800C09A0 + offset, &D_800C0BA4, 4);
    offset += 4;
    resource_copy_bytes(D_800C09A0 + offset, &D_800B3310, 4);
    offset += 4;
    resource_copy_bytes(D_800C09A0 + offset, D_800B595C, D_800B3310);
    reset_episode_events();
}
