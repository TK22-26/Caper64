#include "bridge.hpp"
#include <array>

namespace recovered {
void clear_bss_and_enter(uint8_t* ram, recomp_context* c) {
    Memory mem{ram,__func__};
    constexpr auto start = revision(0x80094690,0x800946f0);
    constexpr auto end = revision(0x800c2b80,0x800c2be0);
    for (auto at=start; at<end; at+=4) mem.put32(at,0);
    constexpr uint32_t startup = 0x800388e0;
    c->r8 = extend(end);
    c->r9 = 0;
    c->r10 = extend(startup);
    c->r29 = extend(revision(0x800b37f0,0x800b3850));
    invoke(startup,ram,c);
}

void divide_with_remainder(uint8_t* ram, recomp_context* c) {
    Memory mem{ram,__func__};
    const int32_t dividend = c->r5, divisor = c->r6;
    if (!divisor) { do_break(revision(0x8007f52c,0x8007f58c)); return; }
    if (dividend == INT32_MIN && divisor == -1) { do_break(revision(0x8007f544,0x8007f5a4)); return; }
    const uint32_t pair = uint32_t(c->r29)-8;
    const int32_t quotient = dividend/divisor;
    const int32_t remainder = dividend%divisor;
    mem.put32(pair,quotient);
    mem.put32(pair+4,remainder);
    // The guest library applies this additional correction even on targets
    // whose signed divide already truncates toward zero.
    if (quotient < 0 && remainder > 0) {
        mem.put32(pair,quotient+1);
        mem.put32(pair+4,uint32_t(remainder)-uint32_t(divisor));
    }
    const auto q = mem.u32(pair);
    const auto rem = mem.u32(pair+4);
    mem.put32(c->r4,q);
    mem.put32(uint32_t(c->r4)+4,rem);
    c->r2 = extend(c->r4);
    c->r3 = extend(rem);
}

void multiply_long(uint8_t*, recomp_context* c) {
    // This compiler helper receives the low half of each factor first.
    const uint64_t a = (c->r5 << 32) | uint32_t(c->r4);
    const uint64_t b = (c->r7 << 32) | uint32_t(c->r6);
    const uint64_t product = a*b;
    c->r2 = extend(product >> 32);
    c->r3 = extend(product);
}

void swap_records(uint8_t* ram, recomp_context* c) {
    Memory mem{ram,__func__};
    const uint32_t length = c->r4;
    uint32_t first = c->r5, second = c->r6;
    for (uint32_t i=0;i<length;++i) {
        const auto left = mem.u8(first+i);
        const auto right = mem.u8(second+i);
        mem.put8(first+i,right);
        mem.put8(second+i,left);
        c->r2 = right;
        c->r3 = left;
    }
    if (length) {
        c->r4 = 0;
        c->r5 = extend(first+length);
        c->r6 = extend(second+length);
    }
}

void sort_records(uint8_t* ram, recomp_context* c) {
    Memory mem{ram,__func__};
    const uint32_t base=c->r4, count=c->r5, stride=c->r6, compare=c->r7;
    const uint32_t frame=uint32_t(c->r29)-56;
    const std::array<gpr*,10> saved{&c->r16,&c->r17,&c->r18,&c->r19,&c->r20,
                                    &c->r21,&c->r22,&c->r23,&c->r30,&c->r31};
    c->r29 = extend(frame);
    for (int i=9;i>=0;--i) mem.put32(frame+16+4*i,*saved[i]);

    auto exchange_if_greater = [&](uint32_t current,uint32_t next) {
        c->r4=extend(current);
        c->r5=extend(next);
        invoke(compare,ram,c);
        c->r4=extend(stride);
        if (int32_t(c->r2)<=0) return false;
        c->r5=extend(current);
        c->r6=extend(next);
        invoke(revision(0x8007f6e0,0x8007f740),ram,c);
        return true;
    };
    if (count<2) c->r2=1;
    else if (count==2) exchange_if_greater(base,base+stride);
    else {
        // Shell sort using the descending gaps 2^n - 1.
        uint32_t gap=1;
        while (gap<count) gap=gap*2+1;
        const uint32_t end=base+count*stride;
        while ((gap>>=1)!=0) {
            const uint32_t distance=gap*stride;
            for (uint32_t pos=base+distance;pos<end;pos+=stride) {
                uint32_t current=pos-distance;
                for (;;) {
                    c->r3 = current<end;
                    if (current<base || current>=end || !exchange_if_greater(current,current+distance)) break;
                    current-=distance;
                }
            }
        }
        c->r2=0;
    }
    for (int i=9;i>=0;--i) *saved[i]=extend(mem.u32(frame+16+4*i));
    c->r29=extend(frame+56);
}
} // namespace recovered
