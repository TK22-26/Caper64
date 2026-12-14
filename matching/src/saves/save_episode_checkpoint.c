#include "episode_save.h"

void save_episode_checkpoint(void) {
    D_800BBA18 = D_800BAFF4;
    copy_string(D_800BB9C0, D_800C0DD8);
    copy_string(D_800C0258, D_800BB028);
    resource_copy_bytes(D_800948E0, D_800948D8, sizeof(D_800948E0));
    resource_copy_bytes(D_800948EC, D_800948E8, 16);
    resource_copy_bytes(D_800948D4, D_800948D0, 16 * sizeof(s16));
    resource_copy_bytes(D_800948F4, D_800948F0, D_800948F8);
    resource_copy_bytes(D_800B2E48, D_800BB178, sizeof(D_800B2E48));
    resource_copy_bytes(D_800B9980, D_800C15E0, sizeof(D_800B9980));
    save_inventory_snapshot();
}
