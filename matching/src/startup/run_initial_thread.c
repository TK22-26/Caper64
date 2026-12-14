#include "scheduler.h"
#include "startup.h"

extern Thread gGameThread;
extern char *gDemoCutscene;

void run_initial_thread(void *arg)
{
    if (initialize_video_scheduler()) {
        /* The title thread's stack grows down from the demo name slot. */
        initialize_thread(&gGameThread, 2, run_title_loop, arg, &gDemoCutscene, 10);
        start_thread(&gGameThread);
        set_thread_priority(NULL, 1);
        for (;;) {}
    }
}
