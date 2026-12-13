#include "bridge.hpp"

namespace recovered {
namespace {
constexpr uint64_t join(gpr high, gpr low) {
    return (high<<32) | uint32_t(low);
}
void split(uint64_t n, gpr& high, gpr& low) {
    high=extend(n>>32);
    low=extend(n);
}
constexpr uint32_t narrowDivide=revision(0x8007fd44,0x8007fda4);
constexpr uint32_t wideDivide=revision(0x8007fc48,0x8007fca8);
} // namespace

// The two unsigned helpers have different, non-standard remainder registers.
// Their callers in this library read those registers explicitly.
void divide_long_by_word(uint8_t*,recomp_context* c) {
    const uint64_t dividend=join(c->r4,c->r5);
    const uint32_t divisor=c->r7;
    if (!divisor) { do_break(revision(0x8007fd50,0x8007fdb0)); return; }
    split(dividend/divisor,c->r2,c->r3);
    c->r9=extend(dividend%divisor);
}

void divide_long_by_wide(uint8_t*,recomp_context* c) {
    uint64_t remaining=join(c->r4,c->r5);
    uint64_t divisor=join(c->r6,c->r7);
    // Called only when the high word of the divisor is nonzero. Retain the
    // strict comparison during alignment, including exact powers of two.
    uint32_t quotient=0;
    if (remaining>=divisor) {
        uint32_t bit=1;
        while (divisor < (uint64_t(1)<<63) && (divisor<<1)<remaining) {
            divisor<<=1;
            bit<<=1;
        }
        do {
            if (remaining>=divisor) {
                remaining-=divisor;
                quotient|=bit;
            }
            divisor>>=1;
            bit>>=1;
        } while (bit);
    }
    split(remaining,c->r4,c->r5);
    c->r2=0;
    c->r3=extend(quotient);
}

void unsigned_long_quotient(uint8_t* ram,recomp_context* c) {
    invoke(c->r6 ? wideDivide : narrowDivide,ram,c);
}

void unsigned_long_remainder(uint8_t* ram,recomp_context* c) {
    const bool wide=c->r6!=0;
    invoke(wide ? wideDivide : narrowDivide,ram,c);
    c->r2=wide ? extend(c->r4) : 0;
    c->r3=extend(wide ? c->r5 : c->r9);
}

void signed_long_quotient(uint8_t* ram,recomp_context* c) {
    const uint64_t dividend=join(c->r4,c->r5), divisor=join(c->r6,c->r7);
    if (dividend>>63) split(-dividend,c->r4,c->r5);
    if (divisor>>63) split(-divisor,c->r6,c->r7);
    const bool negative=(dividend^divisor)>>63;
    c->r3=negative ? extend(0x80000000) : 0;
    if (!negative) {
        invoke(revision(0x8007ff80,0x8007ffe0),ram,c);
        return;
    }
    invoke(c->r6 ? wideDivide : narrowDivide,ram,c);
    split(-join(c->r2,c->r3),c->r2,c->r3);
}
} // namespace recovered
