#include "bridge.hpp"
namespace recovered {
void bind_audio_table(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    m.put8(uint32_t(c->r4)+28,6);
    c->r2=extend(revision(0x80090188,0x800901e8));
    m.put32(uint32_t(c->r4)+32,c->r2);
}
static void max_field(uint8_t* ram,recomp_context* c,unsigned offset) {
    Memory m{ram,__func__};
    uint32_t entry=revision(0x80090314,0x80090374);
    c->r3=extend(entry);
    int32_t maximum=0;
    while (m.u32(entry)) {
        const auto record=m.u32(entry);
        const int32_t value=m.s32(record+offset);
        c->r3=extend(value);
        if (value>maximum) maximum=value;
        entry+=4;
    }
    c->r2=extend(maximum);
}
void largest_audio_first_field(uint8_t* ram,recomp_context* c) { max_field(ram,c,0); }
void largest_audio_second_field(uint8_t* ram,recomp_context* c) { max_field(ram,c,4); }
void audio_callback_address(uint8_t*,recomp_context* c) { c->r2=extend(revision(0x8006daf0,0x8006db40)); }
void set_audio_worker(uint8_t* ram,recomp_context* c) {
    Memory{ram,__func__}.put32(revision(0x800b06a0,0x800b0700),c->r4);
}
} // namespace recovered
