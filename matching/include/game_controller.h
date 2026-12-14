#ifndef CAPER_GAME_CONTROLLER_H
#define CAPER_GAME_CONTROLLER_H

#include "common.h"
#include "sdk/controllers.h"

/* The game copies complete controller records, including the status byte
 * and the final alignment byte. Input tests read the first port. */
typedef char PadInputSizeCheck[sizeof(PadInput) == 6 ? 1 : -1];
extern PadInput D_800BFB50, D_800BAFC0;
extern PadInput D_80095B08[4];
extern s32 D_80095B30;

s32 controller_initialize(s32 *count, s32 priority);
s32 controller_copy_input(PadInput *destination);

#endif
