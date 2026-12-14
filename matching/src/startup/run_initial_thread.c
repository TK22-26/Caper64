#include "scheduler.h"

void run_title_loop(void *argument);
extern Thread D_800C04F8;
extern char *D_800BFB20;

void run_initial_thread(void *arg)
{
    if (initialize_video_scheduler()) {
        /* The title thread's stack grows down from the demo name slot. */
        initialize_thread(&D_800C04F8, 2, run_title_loop, arg, &D_800BFB20, 10);
        start_thread(&D_800C04F8);
        set_thread_priority(NULL, 1);
        for (;;) {}
    }
}
