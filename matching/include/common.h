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

/* The compiler recognizes abs and sqrtf as built-ins. */
s32 abs(s32 value);
f32 sqrtf(f32 value);
u64 unsigned_long_quotient(u64 numerator, u64 denominator);

void swap_records(u32 size, u8 *a, u8 *b);
void sort_records(u8 *base, u32 count, u32 size, s32 (*compare)(void *, void *));
void set_random_seed(u32 seed);
s32 random_below(s32 limit);

extern u32 gRandomState;

#endif
