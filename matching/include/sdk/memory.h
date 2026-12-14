#ifndef CAPER_SDK_MEMORY_H
#define CAPER_SDK_MEMORY_H

#include "common.h"

void clear_bytes(void *buffer, s32 size);
void copy_memory_blocks(const void *src, void *dst, s32 count);
s32 compare_memory_blocks(const void *a, const void *b, s32 count);

#endif
