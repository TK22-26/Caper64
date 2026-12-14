#include "episode_save.h"

void restore_episode_checkpoint(void) {
    D_800BAFF4 = D_800BBA18;
    copy_string(D_800C0DD8, D_800BB9C0);
    copy_string(D_800BB028, D_800C0258);
    resource_copy_bytes(D_800948D8, D_800948E0, sizeof(D_800948E0));
    resource_copy_bytes(D_800948E8, D_800948EC, 16);
    resource_copy_bytes(D_800948D0, D_800948D4, 16 * sizeof(s16));
    resource_copy_bytes(D_800948F0, D_800948F4, D_800948F8);
    resource_copy_bytes(D_800BB178, D_800B2E48, sizeof(D_800B2E48));
    resource_copy_bytes(D_800C15E0, D_800B9980, sizeof(D_800B9980));
    restore_inventory_snapshot();
    reset_episode_events();
}
