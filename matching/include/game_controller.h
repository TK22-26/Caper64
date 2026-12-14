#ifndef CAPER_GAME_CONTROLLER_H
#define CAPER_GAME_CONTROLLER_H

#include "common.h"
#include "sdk/controllers.h"

typedef PadInput RoomPad;

/* The game copies complete controller records, including the status byte
 * and the final alignment byte. Input tests read the first port. */
typedef char PadInputSizeCheck[sizeof(PadInput) == 6 ? 1 : -1];
extern PadInput gPad, gPrevPad;
extern PadInput gControllerInputs[4];
extern s32 gActivePadCount;

s32 controller_initialize(s32 *count, s32 priority);
s32 controller_copy_input(PadInput *destination);

void controller_lock_serial(void);
MessageQueue *controller_serial_queue(void);
void controller_unlock_serial(void);

void controller_post_command(s32 port, u32 command, void *buffer, u32 size);
void scan_button_codes(u16 *current, u16 *previous);

#endif
