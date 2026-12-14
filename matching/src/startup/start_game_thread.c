#include "common.h"
#include "sdk/kernel.h"

void initialize_console(void);
void run_initial_thread(void *arg);
extern Thread D_800C0BD8;
extern s32 D_800C0230;

void start_game_thread(void)
{
    initialize_console();
    /* The controller count lies just above the initial thread's stack. */
    initialize_thread(&D_800C0BD8, 1, run_initial_thread, NULL, &D_800C0230, 10);
    start_thread(&D_800C0BD8);
}
