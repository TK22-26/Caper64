#pragma once

#include "checked_memory.h"

#include <cfenv>
#include <cmath>
#include <cstdint>

// The recovered code and interrupt handler share the guest register file.
// Layout adapted from N64Recomp's recomp.h (MIT, third_party/n64recomp).
using gpr = uint64_t;

union fpr {
    double d;
    float fl;
    uint32_t u32l;
    uint64_t u64;
};

struct CpuContext {
    gpr r0,  r1,  r2,  r3,  r4,  r5,  r6,  r7,
        r8,  r9,  r10, r11, r12, r13, r14, r15,
        r16, r17, r18, r19, r20, r21, r22, r23,
        r24, r25, r26, r27, r28, r29, r30, r31;
    fpr f0,  f1,  f2,  f3,  f4,  f5,  f6,  f7,
        f8,  f9,  f10, f11, f12, f13, f14, f15,
        f16, f17, f18, f19, f20, f21, f22, f23,
        f24, f25, f26, f27, f28, f29, f30, f31;
    uint64_t hi, lo;
    uint32_t status_reg;
    bool mips3_float_mode;
};

using GuestRoutine = void(uint8_t*, CpuContext*);

extern "C" {
GuestRoutine* get_function(int32_t address);
void cop0_status_write(CpuContext*, gpr);
gpr cop0_status_read(CpuContext*);
void do_break(uint32_t address);
void pause_self(uint8_t* ram);
}

inline uint32_t get_cop1_cs() {
    switch (std::fegetround()) {
        case FE_TOWARDZERO: return 1;
        case FE_UPWARD:     return 2;
        case FE_DOWNWARD:   return 3;
        default:            return 0;
    }
}

inline void set_cop1_cs(uint32_t value) {
    constexpr int modes[] = {FE_TONEAREST, FE_TOWARDZERO, FE_UPWARD, FE_DOWNWARD};
    std::fesetround(modes[value & 3]);
}

inline int32_t TRUNC_W_S(float value) { return static_cast<int32_t>(value); }
inline int32_t TRUNC_W_D(double value) { return static_cast<int32_t>(value); }

// Retain the paired word reads and their interrupt polling order.
inline uint64_t load_doubleword(uint8_t* ram, gpr base, gpr offset) {
    const gpr at = base + offset;
    scooby_checked_address(ram, at, 8, 0, __func__);
    const auto low = uint32_t(scooby_memory_read(ram, at + 4, 4, __func__));
    const auto high = uint32_t(scooby_memory_read(ram, at, 4, __func__));
    return (uint64_t(high) << 32) | low;
}

// Big-endian unaligned word pairs merge only the bytes selected by the
// address. A MIPS word load sign-extends the result to the full register.
inline gpr do_lwl(uint8_t* ram, gpr prior, gpr offset, gpr base) {
    const auto at = base + offset;
    const auto shift = (at & 3) * 8;
    const auto word = uint32_t(scooby_memory_read(ram, at & ~gpr(3), 4, __func__));
    return int32_t((word << shift) | (uint32_t(prior) & ~(UINT32_MAX << shift)));
}

inline gpr do_lwr(uint8_t* ram, gpr prior, gpr offset, gpr base) {
    const auto at = base + offset;
    const auto shift = 24 - (at & 3) * 8;
    const auto word = uint32_t(scooby_memory_read(ram, at & ~gpr(3), 4, __func__));
    return int32_t((word >> shift) | (uint32_t(prior) & ~(UINT32_MAX >> shift)));
}

inline void do_swl(uint8_t* ram, gpr offset, gpr base, gpr value) {
    const auto at = base + offset;
    const auto shift = (at & 3) * 8;
    const auto word = at & ~gpr(3);
    const auto prior = uint32_t(scooby_memory_read(ram, word, 4, __func__));
    scooby_memory_write(ram, word, 4, (prior & ~(UINT32_MAX >> shift)) | (uint32_t(value) >> shift), __func__);
}

inline void do_swr(uint8_t* ram, gpr offset, gpr base, gpr value) {
    const auto at = base + offset;
    const auto shift = 24 - (at & 3) * 8;
    const auto word = at & ~gpr(3);
    const auto prior = uint32_t(scooby_memory_read(ram, word, 4, __func__));
    scooby_memory_write(ram, word, 4, (prior & ~(UINT32_MAX << shift)) | (uint32_t(value) << shift), __func__);
}
