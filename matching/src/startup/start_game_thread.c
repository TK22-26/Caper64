#include "common.h"
#include "sdk/kernel.h"
#include "sdk/hardware.h"
#include "startup.h"

extern Thread gInitialThread;
extern s32 gInitialPadCount;

void start_game_thread(void)
{
    initialize_console();
    /* The controller count lies just above the initial thread's stack. */
    initialize_thread(&gInitialThread, 1, run_initial_thread, NULL, &gInitialPadCount, 10);
    start_thread(&gInitialThread);
}
