#include "common.h"
#include "resources.h"

u8 resource_name_hash(const char *name)
{
    u16 hash = 0xAA;
    u8 letter;

    while ((letter = (u8)*name++) != 0) {
        hash = letter ^ ((hash << 1) + (hash >> 7));
    }
    return hash;
}
