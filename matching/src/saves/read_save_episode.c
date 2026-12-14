#include "episode_save.h"

void read_save_episode(void) {
    resource_copy_bytes(D_800C09A0 + SAVE_EPISODE, &D_800BB9D0, sizeof(D_800BB9D0));
}
