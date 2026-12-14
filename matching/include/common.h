#ifndef CAPER_N64_COMMON_H
#define CAPER_N64_COMMON_H

/* Cartridge C uses the big-endian 32-bit MIPS ABI, including 32-bit pointers. */
typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;
typedef signed long long s64;
typedef unsigned long long u64;
typedef float f32;
typedef double f64;

#ifndef NULL
#define NULL ((void *)0)
#endif

#if REVISION != 10 && REVISION != 11
#error Supply REVISION=10 or REVISION=11 for the US cartridge
#endif

#endif
