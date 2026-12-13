#include "mixer.hpp"

namespace recovered {
namespace {
constexpr auto synth = revision(0x80090920,0x80090980);
constexpr auto timing = revision(0x80094390,0x800943f0);

void change_driver(uint8_t* ram,recomp_context* c,bool open) {
    Memory m{ram,__func__};
    c->r2=extend(m.u32(synth));
    const uint32_t frame=uint32_t(c->r29)-24;
    c->r29=extend(frame);
    m.put32(frame+16,c->r31);
    if (open && !c->r2) {
        m.put32(synth,c->r4);
        invoke(revision(0x800753d0,0x80075420),ram,c);
    } else if (!open && c->r2) {
        invoke(revision(0x80075a10,0x80075a60),ram,c);
        m.put32(synth,0);
    }
    c->r31=extend(m.u32(frame+16));
    c->r29=extend(frame+24);
}

// A voice is moved between two intrusive lists. The driver stores a sentinel
// for its free list at +4, and one for voices awaiting recycling at +20.
void move_voices(uint8_t* ram,recomp_context* c,bool recycle) {
    Memory m{ram,__func__};
    const uint32_t frame=uint32_t(c->r29)-32, driver=c->r4;
    c->r29=extend(frame);
    m.put32(frame+20,c->r17);
    m.put32(frame+16,c->r16);
    m.put32(frame+24,c->r31);
    c->r17=extend(driver);
    c->r16=recycle ? extend(m.u32(driver+20)) : extend(c->r5);
    while (c->r16 || !recycle) {
        c->r4=c->r16;
        invoke(revision(0x800752cc,0x8007531c),ram,c);
        c->r4=c->r16;
        c->r5=extend(driver+(recycle ? 4 : 20));
        invoke(revision(0x800752ac,0x800752fc),ram,c);
        if (!recycle) break;
        c->r16=extend(m.u32(driver+20));
    }
    c->r31=extend(m.u32(frame+24));
    c->r17=extend(m.u32(frame+20));
    c->r16=extend(m.u32(frame+16));
    c->r29=extend(frame+32);
}

void samples(uint8_t* ram,recomp_context* c,bool align,bool useMixer=false) {
    Memory m{ram,__func__};
    const auto constants=(useMixer?mixer::constants:timing)+(align ? 16u : 0u);
    const auto rate=useMixer?m.u32(mixer::driver)+64:uint32_t(c->r4)+68;
    const float ticks=float(int32_t(useMixer?c->r4:c->r5))*float(m.s32(rate));
    auto constant=[ram](uint32_t at) {
        return std::bit_cast<double>(load_doubleword(ram,extend(at),0));
    };
    c->f0.d=double(ticks)/constant(constants)+constant(constants+8);
    c->f0.fl=float(c->f0.d);
    const auto count=extend(TRUNC_W_S(c->f0.fl));
    c->r2=count;
    if (align) {
        c->r3=count;
        c->r2=count&~gpr(15);
    }
}
} // namespace

void set_filter_parameter(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    if (c->r5==1) m.put32(c->r4,c->r6);
    if (c->r5==6) m.put32(c->r4+20,c->r6);
    c->r2=0;
}
void initialize_synth(uint8_t* ram,recomp_context* c) { change_driver(ram,c,true); }
void close_synth(uint8_t* ram,recomp_context* c) { change_driver(ram,c,false); }
void insert_audio_link(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    const uint32_t node=c->r4, prev=c->r5;
    const auto next=m.u32(prev);
    m.put32(node+4,prev);
    m.put32(node,next);
    c->r2=extend(m.u32(prev));
    if (c->r2) m.put32(c->r2+4,node);
    m.put32(prev,node);
}
void remove_audio_link(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    const uint32_t node=c->r4;
    const auto next=m.u32(node);
    if (next) {
        c->r2=extend(m.u32(node+4));
        m.put32(next+4,c->r2);
    }
    c->r3=extend(m.u32(node+4));
    if (c->r3) {
        c->r2=extend(m.u32(node));
        m.put32(c->r3,c->r2);
    }
}
void initialize_audio_heap(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    const uint32_t heap=c->r4, base=c->r5;
    c->r3=16-(base&15);
    m.put32(heap,(base+15)&~15u);
    c->r2=extend(m.u32(heap));
    m.put32(heap+8,c->r6);
    m.put32(heap+12,0);
    m.put32(heap+4,c->r2);
}
void allocate_audio_block(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    const uint32_t heap=c->r6, stride=m.u32(c->r29+16);
    const uint32_t bytes=(stride*uint32_t(c->r7)+15)&~15u;
    const auto limit=m.u32(heap+8);
    c->r3=extend(limit);
    const uint32_t end=m.u32(heap)+limit, free=m.u32(heap+4);
    c->r7=extend(bytes);
    c->r5=extend(free);
    c->r4=extend(free+bytes);
    c->r2=0;
    if (free+bytes<=end) {
        c->r2=c->r5;
        m.put32(heap+4,c->r4);
    }
}
void copy_audio_bytes(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    c->r3=0;
    for (int i=0;i<int32_t(c->r6);i++) {
        m.put8(c->r5+i,m.u8(c->r4+i));
        c->r3=i+1;
        c->r2=0;
    }
    c->r4=extend(c->r4+c->r3);
    c->r5=extend(c->r5+c->r3);
}

static void take_update(uint8_t* ram,recomp_context* c,uint32_t slot) {
    Memory m{ram,__func__};
    c->r4=extend(m.u32(slot));
    const auto node=m.u32(c->r4+44);
    if (node) {
        m.put32(c->r4+44,m.u32(node));
        m.put32(node,0);
    }
    c->r2=c->r3=extend(node);
}
static void return_update(uint8_t* ram,recomp_context* c,uint32_t slot) {
    Memory m{ram,__func__};
    c->r3=extend(m.u32(slot));
    c->r2=extend(m.u32(c->r3+44));
    m.put32(c->r4,c->r2);
    m.put32(c->r3+44,c->r4);
}
void take_audio_update(uint8_t* ram,recomp_context* c) { take_update(ram,c,synth); }
void release_audio_update(uint8_t* ram,recomp_context* c) { return_update(ram,c,synth); }
void reserve_mixer_update(uint8_t* ram,recomp_context* c) { take_update(ram,c,mixer::driver); }
void return_mixer_update(uint8_t* ram,recomp_context* c) { return_update(ram,c,mixer::driver); }
void mixer_samples(uint8_t* ram,recomp_context* c) { samples(ram,c,false,true); }
void aligned_mixer_samples(uint8_t* ram,recomp_context* c) { samples(ram,c,true,true); }
void recycle_voices(uint8_t* ram,recomp_context* c) { move_voices(ram,c,true); }
void retire_voice(uint8_t* ram,recomp_context* c) { move_voices(ram,c,false); }
void duration_in_samples(uint8_t* ram,recomp_context* c) { samples(ram,c,false); }
void aligned_sample_duration(uint8_t* ram,recomp_context* c) { samples(ram,c,true); }

void next_player_time(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    const uint32_t driver=c->r4, slot=c->r5;
    m.put32(slot,0);
    int32_t shortest=INT32_MAX;
    for (auto player=m.u32(driver);player;player=m.u32(player)) {
        const auto due=m.u32(player+16);
        c->r3=extend(m.u32(driver+32));
        if (int32_t(due-uint32_t(c->r3))<shortest) {
            m.put32(slot,player);
            c->r3=extend(m.u32(player+16));
            shortest=int32_t(uint32_t(c->r3)-m.u32(driver+32));
        }
    }
    c->r6=0;
    c->r7=extend(shortest);
    c->r2=extend(m.u32(m.u32(slot)+16));
}
void clear_audio_players(uint8_t* ram,recomp_context* c) {
    Memory{ram,__func__}.put32(c->r4,0);
}
void create_effect_filter(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    const uint32_t frame=uint32_t(c->r29)-32, driver=c->r4;
    c->r29=extend(frame);
    m.put32(frame+20,c->r17);
    m.put32(frame+16,c->r16);
    m.put32(frame+24,c->r31);
    c->r2=extend(int16_t(c->r5));
    c->r16=extend(uint32_t(c->r2)*76);
    c->r17=extend(driver);
    auto bus=[&]{ return m.u32(driver+52)+uint32_t(c->r16); };
    c->r5=c->r6; c->r6=c->r7;
    c->r4=extend(bus()+32);
    invoke(revision(0x80072144,0x80072194),ram,c);
    c->r6=extend(bus());
    c->r4=extend(c->r6+32); c->r5=1;
    invoke(revision(0x80074954,0x800749a4),ram,c);
    c->r6=extend(bus()+32);
    c->r4=extend(m.u32(driver+48)); c->r5=2;
    invoke(revision(0x80074300,0x80074350),ram,c);
    c->r2=extend(bus()+32);
    c->r31=extend(m.u32(frame+24));
    c->r17=extend(m.u32(frame+20));
    c->r16=extend(m.u32(frame+16));
    c->r29=extend(frame+32);
}
} // namespace recovered
