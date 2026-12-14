#include "common.h"
#include "sdk/hardware.h"

void write_rsp_status(u32 value)
{
    SP_STATUS = value;
}
