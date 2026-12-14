#include "episode_save.h"

void read_save_episode(void) {
    resource_copy_bytes(gSaveBuffer + SAVE_EPISODE, &gEpisodeIndex, sizeof(gEpisodeIndex));
}
