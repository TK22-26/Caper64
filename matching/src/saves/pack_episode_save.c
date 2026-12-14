#include "episode_save.h"

u8 *pack_episode_save(void) {
    u32 seconds;
    u32 offset;

    save_episode_checkpoint();
    resource_copy_bytes(&D_800BB9D0, D_800C09A0 + SAVE_EPISODE, 4);
    seconds = D_800BBA68 / 60;
    resource_copy_bytes(&seconds, D_800C09A0 + SAVE_SECONDS, 4);
    resource_copy_bytes(&D_80086ED8, D_800C09A0 + SAVE_CONTROL_STYLE, 4);
    resource_copy_bytes(&D_80086EDC, D_800C09A0 + SAVE_FX_VOLUME, 4);
    resource_copy_bytes(&D_80086EE0, D_800C09A0 + SAVE_MUSIC_VOLUME, 4);
    resource_copy_bytes(&D_800BAFF4, D_800C09A0 + SAVE_COURAGE, 4);
    resource_copy_bytes(D_800C0DD8, D_800C09A0 + SAVE_ROOM, sizeof(D_800C0DD8));
    resource_copy_bytes(D_800BB028, D_800C09A0 + SAVE_ENTRANCE, sizeof(D_800BB028));
    resource_copy_bytes(D_800948E0, D_800C09A0 + SAVE_EPISODE_FLAGS, sizeof(D_800948E0));
    resource_copy_bytes(D_800948EC, D_800C09A0 + SAVE_SCRIPT_FLAGS, 16);
    resource_copy_bytes(D_800948D4, D_800C09A0 + SAVE_VARIABLES, 16 * sizeof(s16));
    resource_copy_bytes(&D_800948F8, D_800C09A0 + SAVE_PICKUP_SIZE, 4);
    resource_copy_bytes(D_800948F4, D_800C09A0 + SAVE_PICKUPS, D_800948F8);

    offset = SAVE_PICKUPS + D_800948F8;
    resource_copy_bytes(&D_800C0BA4, D_800C09A0 + offset, 4);
    offset += 4;
    resource_copy_bytes(&D_800B3310, D_800C09A0 + offset, 4);
    offset += 4;
    resource_copy_bytes(D_800B595C, D_800C09A0 + offset, D_800B3310);
    return D_800C09A0;
}
