#include "common.h"
#include "sdk/controllers.h"

void parse_pad_input(PadInput *input)
{
    u8 *data = (u8 *)&gPadCommandBuffer;
    s32 i;
    PadRead reply;

    for (i = 0; i < gPadCount; i++, data += sizeof(reply), input++) {
        reply = *(PadRead *)data;
        input->error = PAD_ERROR(reply);
        if (input->error == 0) {
            input->buttons = reply.buttons;
            input->x = reply.x;
            input->y = reply.y;
        }
    }
}
