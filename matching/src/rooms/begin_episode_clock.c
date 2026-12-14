#include "episode_save.h"
#include "room_script.h"
#include "sdk/timers.h"

void begin_episode_clock(void)
{
    gEpisodeTicks = unsigned_long_quotient(read_system_time(), 46875000);
    heap_fill(gEpisodeFlags, sizeof(gEpisodeFlags), 0);
    heap_fill(gSavedEpisodeFlags, sizeof(gSavedEpisodeFlags), 0);
}
