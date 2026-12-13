#include "bridge.hpp"
#include <cmath>

namespace recovered {
void guest_physical_address(uint8_t* ram,recomp_context* c) {
    Memory mem{ram,__func__};
    const uint32_t frame=uint32_t(c->r29)-24;
    c->r29=extend(frame);
    mem.put32(frame+16,c->r31);
    const uint32_t address=c->r4;
    constexpr uint32_t mask=0x1fffffff;
    c->r3=mask;
    if ((address&0xc0000000)==0x80000000) c->r2=address&mask;
    else invoke(revision(0x80078090,0x800780e0),ram,c);
    c->r31=extend(mem.u32(frame+16));
    c->r29=extend(frame+24);
}
void square_root(uint8_t*,recomp_context* c) {
    c->f0.fl=std::sqrt(c->f12.fl);
}

// Retain the signed comparison and independent unsigned terminator read.
void find_string_byte(uint8_t* ram,recomp_context* c) {
    Memory mem{ram,__func__};
    const int8_t wanted=int8_t(c->r5);
    uint32_t cursor=c->r4;
    c->r3=mem.u8(cursor);
    int8_t byte=mem.s8(cursor);
    while (byte!=wanted && c->r3) {
        byte=mem.s8(++cursor);
        c->r3=mem.u8(cursor);
    }
    c->r2=byte==wanted ? extend(cursor) : 0;
}
void string_length(uint8_t* ram,recomp_context* c) {
    Memory mem{ram,__func__};
    uint32_t cursor=c->r4;
    while (mem.u8(cursor)) ++cursor;
    c->r3=extend(cursor);
    c->r2=extend(cursor-uint32_t(c->r4));
}
void copy_bytes(uint8_t* ram,recomp_context* c) {
    Memory mem{ram,__func__};
    const uint32_t dst=c->r4, src=c->r5, size=c->r6;
    for (uint32_t i=0;i<size;i++) mem.put8(dst+i,mem.u8(src+i));
    c->r2=extend(dst);
    c->r3=extend(dst+size);
    if (size) { c->r5=extend(src+size); c->r6=0; }
}
void format_string_write(uint8_t* ram,recomp_context* c) {
    Memory mem{ram,__func__};
    const uint32_t frame=uint32_t(c->r29)-32;
    c->r29=extend(frame);
    mem.put32(frame+20,c->r17);
    mem.put32(frame+16,c->r16);
    mem.put32(frame+24,c->r31);
    c->r17=extend(c->r4);
    c->r16=extend(c->r6);
    invoke(revision(0x800764a4,0x800764f4),ram,c);
    c->r2=extend(c->r17+c->r16);
    c->r31=extend(mem.u32(frame+24));
    c->r17=extend(mem.u32(frame+20));
    c->r16=extend(mem.u32(frame+16));
    c->r29=extend(frame+32);
}
void create_message_queue(uint8_t* ram,recomp_context* c) {
    Memory mem{ram,__func__};
    const uint32_t queue=c->r4;
    mem.put32(queue,BOOT_THREAD_TAIL);
    mem.put32(queue+4,BOOT_THREAD_TAIL);
    mem.put32(queue+8,0);     // count
    mem.put32(queue+12,0);    // first occupied slot
    mem.put32(queue+16,c->r6);
    mem.put32(queue+20,c->r5);
    c->r2=extend(BOOT_THREAD_TAIL);
}
} // namespace recovered
