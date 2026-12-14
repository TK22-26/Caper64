#include "common.h"
#include "sdk/controllers.h"

void read_pad_status(PadStatus *status)
{
    u8 connected;

    parse_pad_status(&connected, status);
}
