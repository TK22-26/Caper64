#pragma once
#include "resource_calls.hpp"

namespace recovered::music {
using namespace resources;

// The first four tracks run sequence commands only. Hardware voices are
// indexed from the fifth track, with one 28-byte record per voice.
constexpr Address track_count=revision(0x800B0604,0x800B0664);
constexpr Address voices=track_count+4;
constexpr Address tracks=track_count+8;
constexpr Address voiced_tracks=track_count+12;
constexpr Address refresh=track_count+16;
constexpr Address interval=track_count+20;
constexpr Address master_volume=track_count+24;
constexpr Address next_bank=track_count+36;
constexpr Address pointer_bank=track_count+40;
constexpr Address mode_override=track_count+44;
constexpr Address output_mode=track_count+48;
constexpr Address effects=track_count+52;
constexpr Address next_effects=track_count+56;
constexpr Address callback=track_count+60;
constexpr Address queue_head=track_count+64;
constexpr Address queue_tail=track_count+68;
constexpr Address capacity=track_count+72;
constexpr Address commands=track_count+76;
constexpr Address opcode_table=revision(0x80090060,0x800900C0);

constexpr unsigned track_size=0x13c;
constexpr unsigned voice_size=28;
constexpr unsigned control_tracks=4;
constexpr Address allocate=revision(0x8006E1BC,0x8006E20C);
constexpr Address song_start=revision(0x8006C3A0,0x8006C3F0);
constexpr Address effect_start=revision(0x8006C1F8,0x8006C248);
constexpr Address enqueue=revision(0x8006A8B4,0x8006A904);
constexpr Address resume=revision(0x8006A568,0x8006A5B8);
constexpr Address update_pan=revision(0x8006B874,0x8006B8C4);
constexpr Address update_volume=revision(0x8006B938,0x8006B988);
constexpr Address start_voice=revision(0x8006B1CC,0x8006B21C);
constexpr Address set_mix=revision(0x80070920,0x80070970);
constexpr Address release_voice=revision(0x80070C20,0x80070C70);

struct Track {
    Memory m;
    Address base;
    uint32_t flags() const {return m.u32(base);}
    Address stream() const {return m.u32(base+4);}
    void stream(Address at) const {m.put32(base+4,at);}
    uint32_t handle() const {return m.u32(base+0x44);}
    Address song() const {return m.u32(base+0x74);}
    Address bank() const {return m.u32(base+0x78);}
    void advance() {base+=track_size;}
};
} // namespace recovered::music
