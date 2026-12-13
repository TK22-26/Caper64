#include "bridge.hpp"

namespace recovered {
// The queue is a forward list ending in a lower-priority sentinel. The new
// thread must be placed after *all* equal-priority waiters, preserving FIFO.
void enqueue_thread(uint8_t* ram,recomp_context* c) {
    Memory mem{ram,__func__};
    const uint32_t head=c->r4, thread=c->r5;
    uint32_t link=head;
    uint32_t current=mem.u32(link);
    const int32_t priority=mem.s32(thread+4);
    while (mem.s32(current+4)>=priority) {
        link=current;
        current=mem.u32(link);
    }
    const auto next=mem.u32(link);
    mem.put32(thread,next);
    mem.put32(link,thread);
    mem.put32(thread+8,head);
}
void pop_thread(uint8_t* ram,recomp_context* c) {
    Memory mem{ram,__func__};
    const uint32_t head=c->r4;
    const auto first=mem.u32(head);
    const auto next=mem.u32(first);
    mem.put32(head,next);
    c->r2=extend(first);
}

void active_callback_value(uint8_t* ram,recomp_context* c) {
    Memory mem{ram,__func__};
    constexpr auto slot=revision(0x80090610,0x80090670);
    c->r3=extend(mem.u32(slot));
    c->r2=c->r3 ? extend(mem.u32(slot+8)) : 0;
}
void current_vi_context(uint8_t* ram,recomp_context* c) {
    Memory mem{ram,__func__};
    c->r2=extend(mem.u32(revision(0x80091c60,0x80091cc0)));
}

// Decompose an IEEE double in guest storage for formatted output. This
// helper has four status codes, and leaves denormalized fractions intact.
void unpack_double(uint8_t* ram,recomp_context* c) {
    Memory mem{ram,__func__};
    const uint32_t exponentOut=c->r4, value=c->r5;
    const uint16_t top=mem.u16(value);
    const unsigned exponent=(top>>4)&0x7ff;
    c->r3=top;
    if (exponent==0x7ff) {
        mem.put16(exponentOut,0);
        const bool nan=(mem.u16(value)&15)||mem.u16(value+2)||mem.u16(value+4)||mem.u16(value+6);
        c->r2=nan?2:1;
    } else if (exponent) {
        mem.put16(value,(top&0x800f)|0x3ff0);
        const int32_t power=int32_t(exponent)-1022;
        mem.put16(exponentOut,power);
        c->r2=extend(-1u);
        c->r3=extend(power);
    } else {
        mem.put16(exponentOut,0);
        c->r2=0;
    }
}
} // namespace recovered
