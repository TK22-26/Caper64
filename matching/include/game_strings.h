#ifndef CAPER_GAME_STRINGS_H
#define CAPER_GAME_STRINGS_H

#include "common.h"

s32 compare_strings(const char *first, const char *second);
char *copy_string(char *destination, const char *source);
char *append_string(char *destination, const char *source);
u32 string_length(const char *text);
s32 format_to_string(char *destination, const char *format, ...);

char *copy_string_limit(char *destination, const char *source, u32 count);

#endif
