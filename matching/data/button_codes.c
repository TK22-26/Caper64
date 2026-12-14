#include "game_controller.h"

/* The input sequences themselves come from the cartridge. Their lengths
 * determine the position of each sequence and the cursor limit below. */
extern struct {
    u32 flag0[10], flag1[10], flag2[12], flag3[11], flag4[12];
    u32 nextEpisode[12], flag6[14], courage[14];
} gButtonSequences;

#define BUTTON_CODE(keys, action) \
    { sizeof(gButtonSequences.keys) / sizeof(u32), 0, gButtonSequences.keys, action }

ButtonCode gButtonCodes[8] = {
    BUTTON_CODE(flag0, toggle_button_code),
    BUTTON_CODE(flag1, toggle_button_code),
    BUTTON_CODE(flag2, toggle_button_code),
    BUTTON_CODE(flag3, toggle_button_code),
    BUTTON_CODE(flag4, toggle_button_code),
    BUTTON_CODE(nextEpisode, advance_episode),
    BUTTON_CODE(flag6, toggle_button_code),
    BUTTON_CODE(courage, toggle_courage_boost),
};
