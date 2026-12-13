#include "bridge.hpp"
#include <initializer_list>

namespace recovered {
namespace {
// Command records are byte packed. The cursor returned to the dispatcher is
// a guest address. Field names reflect known consumers in the voice mixer.
// Unclassified flags retain their record offsets until their uses are known.
struct Track {
    Memory m;
    recomp_context& c;
    uint32_t voice, cursor;
    Track(uint8_t* ram,recomp_context* ctx)
        :m{ram,"track"},c(*ctx),voice(ctx->r4),cursor(ctx->r5) {}

    enum Offset : unsigned {
        noteLength=0xac, instrument=0xae, note=0xb9, level=0xbc, pan=0xbd,
        panStep=0xd4, loopDepth=0xdb, pending=0xd2, curve=0x84
    };
    uint8_t take() { return m.u8(cursor++); }
    uint16_t take16() {
        const unsigned high=take();
        return (high<<8)|take();
    }
    uint16_t takePacked() {
        const auto first=take();
        if (!(first&0x80)) return first;
        c.r3=take();
        return ((first&0x7f)<<8)|uint32_t(c.r3);
    }
    void finish() const { c.r2=extend(cursor); }
    void byte(unsigned field,uint8_t value) const { m.put8(voice+field,value); finish(); }
    void set(unsigned field) { byte(field,take()); }
    void varied(unsigned field) {
        const uint32_t frame=uint32_t(c.r29)-32;
        c.r29=extend(frame);
        m.put32(frame+20,c.r17); m.put32(frame+16,c.r16); m.put32(frame+24,c.r31);
        c.r17=extend(voice);
        c.r4=take();
        c.r16=extend(cursor);
        invoke(revision(0x8006bd78,0x8006bdc8),m.ram,&c);
        const uint32_t variation=c.r2;
        m.put8(voice+field,variation);
        c.r4=take();
        c.r3=extend(variation+c.r4);
        m.put8(voice+field,c.r3);
        c.r31=extend(m.u32(frame+24)); c.r17=extend(m.u32(frame+20)); c.r16=extend(m.u32(frame+16));
        c.r29=extend(frame+32);
        finish();
    }
};
}

void clear_track(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    for (unsigned field : {0x38u,0x34u,0x74u,0x78u,0x44u,8u}) m.put32(uint32_t(c->r4)+field,0);
    c->r2=0;
}
void change_voice_flags(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    const int32_t voices=m.s32(revision(0x800b0604,0x800b0664));
    uint32_t voice=m.u32(revision(0x800b060c,0x800b066c));
    for (int32_t i=0;i<voices;++i,voice+=0x13c) {
        if (m.u32(voice+0x44)==uint32_t(c->r4))
            m.put32(voice,(m.u32(voice)&uint32_t(c->r5))|uint32_t(c->r6));
    }
    c->r2=voices<=0?extend(voices):0;
    c->r3=extend(voice);
}
void reset_pan_sweep(uint8_t* ram,recomp_context* c) {
    Track t(ram,c);
    c->r3=extend(t.m.u32(t.voice+0x40));
    c->r2=t.m.u8(t.voice+Track::pan)&0x40;
    t.m.put8(t.voice+0xd9,0);
    t.m.put32(t.voice+0x94,c->r3);
    t.m.put8(t.voice+0xda,c->r2);
}
void track_instrument(uint8_t* ram,recomp_context* c) {
    Track t(ram,c);
    const auto id=t.takePacked();
    t.m.put16(t.voice+Track::instrument,id);
    t.finish();
}
void track_length(uint8_t* ram,recomp_context* c) {
    Track t(ram,c);
    c->r3=t.takePacked();
    t.m.put16(t.voice+Track::noteLength,c->r3);
    t.finish();
}
void track_clear_length(uint8_t* ram,recomp_context* c) {
    Track t(ram,c);
    t.m.put16(t.voice+Track::noteLength,0);
    t.finish();
}
void track_hold_pitch(uint8_t* ram,recomp_context* c) {
    Track t(ram,c);
    const auto hold=t.take();
    t.m.put8(t.voice+0xb8,hold);
    if (hold) {
        c->f0.u32l=t.m.u32(t.voice+0x2c);
        t.m.put32(t.voice+0x50,c->f0.u32l);
    }
    t.finish();
}
void track_release_pitch(uint8_t* ram,recomp_context* c) { Track(ram,c).byte(0xb8,0); }
void track_small_offset(uint8_t* ram,recomp_context* c) {
    Track t(ram,c);
    const auto offset=t.take();
    t.m.put16(t.voice+0xb2,0);
    t.m.put16(t.voice+0xb4,offset);
    t.finish();
}
void track_large_offset(uint8_t* ram,recomp_context* c) {
    Track t(ram,c);
    const auto offset=t.take16();
    t.m.put16(t.voice+0xb4,0);
    t.m.put16(t.voice+0xb2,offset);
    c->r3=offset&0xff00;
    t.finish();
}
void track_clear_modulation(uint8_t* ram,recomp_context* c) {
    Track t(ram,c);
    t.m.put8(t.voice+0xd5,0);
    t.m.put32(t.voice+0x68,0);
    t.finish();
}
void track_mark_note(uint8_t* ram,recomp_context* c) { Track(ram,c).byte(0xb7,1); }
void track_note(uint8_t* ram,recomp_context* c) { Track(ram,c).set(Track::note); }
void track_mark_parameter(uint8_t* ram,recomp_context* c) { Track(ram,c).byte(0xba,1); }
void track_enable_d6(uint8_t* ram,recomp_context* c) { Track(ram,c).byte(0xd6,1); }
void track_disable_d6(uint8_t* ram,recomp_context* c) { Track(ram,c).byte(0xd6,0); }
void track_enable_d7(uint8_t* ram,recomp_context* c) { Track(ram,c).byte(0xd7,1); }
void track_disable_d7(uint8_t* ram,recomp_context* c) { Track(ram,c).byte(0xd7,0); }
void track_loop_start(uint8_t* ram,recomp_context* c) {
    Track t(ram,c);
    const auto index=t.m.u8(t.voice+Track::loopDepth);
    const auto count=t.take();
    // The loop stack is laid out as parallel arrays of four slots.
    const auto words=t.voice+4*index, halves=t.voice+2*index, bytes=t.voice+index;
    t.m.put8(bytes+0x120,count);
    t.m.put32(words+0xe0,t.cursor);
    t.m.put32(words+0xf0,t.m.u32(t.voice+0x38));
    t.m.put32(words+0x100,t.m.u32(t.voice+0x34));
    t.m.put8(bytes+0x124,t.m.u8(t.voice+Track::level));
    c->f0.u32l=t.m.u32(t.voice+0x70);
    t.m.put32(words+0x128,c->f0.u32l);
    t.m.put16(halves+0x110,t.m.u16(t.voice+0xa2));
    t.m.put16(halves+0x118,t.m.u16(t.voice+0xa4));
    c->r3=t.m.u8(t.voice+Track::loopDepth)+1;
    t.m.put8(t.voice+Track::loopDepth,c->r3);
    t.finish();
}
void track_sweep_settings(uint8_t* ram,recomp_context* c) {
    Track t(ram,c);
    t.m.put8(t.voice+0xd8,t.take());
    t.m.put8(t.voice+0xce,t.take());
    t.m.put8(t.voice+0xcf,t.take());
    t.finish();
}
void track_stop_sweep(uint8_t* ram,recomp_context* c) { Track(ram,c).byte(0xce,0); }
void track_enable_override(uint8_t* ram,recomp_context* c) { Track(ram,c).byte(Track::pending,1); }
void track_disable_override(uint8_t* ram,recomp_context* c) { Track(ram,c).byte(Track::pending,0); }
void track_override_value(uint8_t* ram,recomp_context* c) {
    Track t(ram,c); const auto value=t.take();
    t.m.put8(t.voice+Track::pending,0);
    t.byte(0xd3,value);
}
void track_pan(uint8_t* ram,recomp_context* c) {
    Track t(ram,c);
    t.byte(Track::pan,t.take()>>1);
}
void track_skip_pair(uint8_t*,recomp_context* c) { c->r2=extend(c->r5+2); }
void track_skip_byte(uint8_t*,recomp_context* c) { c->r2=extend(c->r5+1); }
void track_select_curve(uint8_t* ram,recomp_context* c) {
    Track t(ram,c);
    const auto index=t.takePacked();
    const auto bank=t.m.u32(t.voice+0x74);
    const auto table=t.m.u32(bank+0x1c);
    c->r3=6*index;
    t.m.put32(t.voice+Track::curve,table+6*index);
    t.finish();
}
void track_clear_curve(uint8_t* ram,recomp_context* c) {
    Track t(ram,c); t.m.put32(t.voice+Track::curve,0); t.finish();
}
void track_jump(uint8_t* ram,recomp_context* c) {
    Track t(ram,c);
    const auto destination=t.take16();
    const auto first=t.take16();
    const auto firstBase=t.m.u32(t.voice+0x8c);
    t.m.put16(t.voice+0xa2,1);
    t.m.put32(t.voice+0x38,firstBase+first);
    const auto second=t.take16();
    const auto secondBase=t.m.u32(t.voice+0x88);
    t.m.put16(t.voice+0xa4,1);
    const auto base=t.m.u32(t.voice+0x80);
    c->r3=extend(secondBase+second);
    t.m.put32(t.voice+0x34,c->r3);
    c->r2=extend(base+destination);
}
void track_parameter_ca(uint8_t* ram,recomp_context* c) { Track(ram,c).set(0xca); }
void track_vary_note(uint8_t* ram,recomp_context* c) { Track(ram,c).varied(Track::note); }
void track_vary_level(uint8_t* ram,recomp_context* c) { Track(ram,c).varied(Track::level); }
void track_vary_pan(uint8_t* ram,recomp_context* c) { Track(ram,c).varied(Track::pan); }
void track_level(uint8_t* ram,recomp_context* c) { Track(ram,c).set(Track::level); }
void track_pan_step(uint8_t* ram,recomp_context* c) { Track(ram,c).set(Track::panStep); }
void track_effect_index(uint8_t* ram,recomp_context* c) {
    Track t(ram,c);
    const auto frame=uint32_t(c->r29)-24; c->r29=extend(frame);
    t.m.put32(frame+16,c->r16); t.m.put32(frame+20,c->r31);
    c->r4=t.take(); c->r16=extend(t.cursor);
    c->r3=extend(t.m.u32(revision(0x800b0630,0x800b0690)));
    if (c->r3==1) invoke(revision(0x8006d840,0x8006d890),ram,c);
    t.finish();
    c->r31=extend(t.m.u32(frame+20)); c->r16=extend(t.m.u32(frame+16));
    c->r29=extend(frame+24);
}
void track_emit_event(uint8_t* ram,recomp_context* c) {
    Track t(ram,c);
    const auto frame=uint32_t(c->r29)-24; c->r29=extend(frame);
    t.m.put32(frame+16,c->r16); t.m.put32(frame+20,c->r31);
    c->r5=t.take();
    if (t.take()&0x80) ++t.cursor;
    c->r16=extend(t.cursor);
    c->r3=2;
    if ((t.m.u32(t.voice)&3)==2) {
        const auto callback=t.m.u32(revision(0x800b0640,0x800b06a0));
        if (callback) {
            c->r4=extend(t.m.u32(t.voice+0x44));
            invoke(callback,ram,c);
        }
    }
    t.finish();
    c->r31=extend(t.m.u32(frame+20)); c->r16=extend(t.m.u32(frame+16));
    c->r29=extend(frame+24);
}
} // namespace recovered
