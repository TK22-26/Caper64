#include "bridge.hpp"

namespace recovered {
namespace {
using Word=uint32_t;
constexpr Word voiceTable=revision(0x800b0608,0x800b0668);
constexpr Word pitchScale=revision(0x80093f40,0x80093fa0);

struct Note : Memory {
    recomp_context& cpu;
    Word track, frame;
    unsigned size;
    Note(uint8_t* ram,recomp_context* c,unsigned bytes)
        :Memory{ram,"note"},cpu(*c),track(c->r4),frame(Word(c->r29)-bytes),size(bytes) {
        cpu.r29=extend(frame);
        put32(frame+16,cpu.r16);
        if (size==32) put32(frame+20,cpu.r17);
        put32(frame+(size==24?20:24),cpu.r31);
    }
    void select(Word index) {
        cpu.r2=extend(u32(voiceTable));
        cpu.r4=extend(cpu.r2+28*index);
    }
    void finish() {
        cpu.r31=extend(u32(frame+(size==24?20:24)));
        if (size==32) cpu.r17=extend(u32(frame+20));
        cpu.r16=extend(u32(frame+16));
        cpu.r29=extend(frame+size);
    }
};
}
void key_on_track(uint8_t* ram,recomp_context* c) {
    Note f(ram,c,32);
    c->r17=c->r4; c->r16=c->r5;
    if (f.u8(f.track+0xc9)) {
        f.select(c->r16);
        invoke(revision(0x80070c20,0x80070c70),ram,c);
    }
    f.put8(f.track+0xc9,1);
    f.select(c->r16);
    c->r5=extend(f.u32(f.track+8));
    invoke(revision(0x80070b90,0x80070be0),ram,c);
    f.put32(f.track+8,0);
    f.finish();
}
void update_track_mix(uint8_t* ram,recomp_context* c) {
    Note f(ram,c,32);
    const Word track=f.track;
    c->r16=c->r4; c->r17=c->r5;
    Word volume=f.u8(track+0xbc);
    volume*=f.u8(track+0xc4);
    volume*=f.u8(track+0xbb);
    volume*=f.s16(track+0x9e);
    volume>>=13;
    if (volume>32767) volume=32767;
    const auto master=f.u16(voiceTable+(f.u32(track+0x78)?20:22));
    volume=(volume*master)>>15;
    const auto fade=f.u32(track+16);
    c->r3=extend(fade);
    if (fade!=~0u) {
        const auto duration=f.u32(track+28);
        if (!duration) { do_break(revision(0x8006b300,0x8006b350)); return; }
        c->r3=extend(volume*fade);
        volume=Word(c->r3)/duration;
    }
    if (volume!=f.u16(track+0xa0)) {
        f.put16(track+0xa0,volume);
        f.select(c->r17);
        c->r5=extend(int16_t(volume));
        c->r6=extend(f.u32(voiceTable+16));
        invoke(revision(0x80070ae0,0x80070b30),ram,c);
    }
    const int pan=f.u8(track+0xbd);
    const auto scaled=Word((pan*f.s16(track+0xb0))>>7);
    c->r3=f.u8(track+0xbe);
    c->r2=extend(scaled);
    c->r4=c->r5=scaled&127;
    if (c->r4!=c->r3) {
        f.put8(track+0xbe,c->r5);
        f.select(c->r17);
        invoke(revision(0x800709c0,0x80070a10),ram,c);
    }
    f.finish();
}
void update_track_pitch(uint8_t* ram,recomp_context* c) {
    Note f(ram,c,24);
    const auto track=f.track;
    c->r16=c->r5;
    c->r2=c->r3=f.u8(track+0xb8);
    float note=f.f32(track+44);
    if (c->r3) {
        c->r5=f.u16(track+0xaa);
        c->r2=c->r3<c->r5;
        if (!c->r2) {
            const float from=f.f32(track+76);
            note=from+((note-from)/float(c->r3))*float(c->r5);
        }
        f.putf(track+80,note);
    }
    note+=std::bit_cast<float>(Word(c->r6))+f.f32(track+36);
    c->f0.fl=f.f32(track+40);
    if (c->f0.fl!=note) {
        c->f0.u64=load_doubleword(ram,extend(pitchScale),0);
        c->f12.d=double(note)*c->f0.d;
        f.putf(track+40,note);
        c->f12.fl=float(c->f12.d);
        invoke(revision(0x8006ba4c,0x8006ba9c),ram,c);
        auto ratio=c->f0.fl;
        const auto limit=std::bit_cast<double>(load_doubleword(ram,extend(pitchScale+8),0));
        c->f0.d=ratio;
        if (limit<ratio) ratio=2.f;
        f.select(c->r16);
        c->r5=extend(std::bit_cast<Word>(ratio));
        invoke(revision(0x80070a50,0x80070aa0),ram,c);
    }
    f.finish();
}
void begin_envelope(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    const Word t=c->r4;
    c->r5=c->r4;
    Word release;
    if (m.u16(t+0x9a)==32767) release=m.u32(t+64)+0x7fffffff;
    else if (const auto hold=m.u16(t+0xb2)) release=m.u32(t+64)+(hold<<8);
    else {
        const auto lead=m.u16(t+0xb4);
        release=m.u32(t+60)-(lead<<8);
    }
    m.put32(t+84,release);
    c->r2=m.u8(t+0xc0); c->r4=m.u8(t+0xbf); c->r3=1;
    m.put8(t+0xc3,1); m.put8(t+0xc4,c->r2); m.put8(t+0xc5,c->r4);
}
void tick_envelope(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    const Word t=c->r4;
    constexpr Word phase=0xc3, gain=0xc4;
    c->r5=c->r4;
    const auto release=m.u32(t+84);
    if (int32_t(release-m.u32(t+12))<0 && m.u8(t+phase)<4) {
        const auto last=m.u8(t+gain);
        m.put8(t+phase,4); m.put8(t+0xc5,1); m.put8(t+0xcd,last);
    }
    const auto stage=m.u8(t+phase);
    c->r6=c->r3=stage;
    m.put8(t+0xc5,m.u8(t+0xbf));
    c->r2=stage<3?1:4;
    if (stage!=1 && stage!=2 && stage!=4) return;
    const auto now=m.u32(t+12);
    auto ticks=(now-m.u32(t+(stage==4?84:64)))>>8;
    if (stage==2) ticks-=m.u8(t+0xc6);
    c->r4=extend(m.u32(t+100));
    const auto elapsed=(ticks*Word(c->r4))>>10;
    c->r3=elapsed<m.u8(t+(stage==1?0xc6:stage==2?0xc7:0xc8));
    if (!c->r3) {
        c->r2=stage+1;
        if (stage!=4) c->r3=m.u8(t+0xc0+stage);
        m.put8(t+phase,c->r2); m.put8(t+gain,c->r3);
        return;
    }
    const auto slope=m.f32(t+(stage==1?88:stage==2?92:96));
    c->f0.fl=slope*float(elapsed);
    const auto base=m.u8(t+(stage==1?0xc0:stage==2?0xc1:0xcd));
    if (stage==4) c->f0.fl*=float(base);
    c->r3=extend(TRUNC_W_S(c->f0.fl));
    c->r2=extend(stage==4?base-c->r3:base+c->r3);
    m.put8(t+gain,c->r2);
}
void tick_pan_sweep(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    const Word t=c->r4;
    c->r6=m.u8(t+0xd4); c->r7=1;
    do {
        const auto total=m.u8(t+0xd9)+Word(c->r6);
        m.put32(t+0x94,m.u32(t+0x94)+256);
        c->r5=total;
        if (total<64) m.put8(t+0xd9,total);
        else {
            const bool down=m.u8(t+0xda)!=0;
            m.put8(t+0xd9,total&63);
            c->r5=total>>6;
            const uint8_t pan=m.u8(t+0xbd)+(down?-c->r5:c->r5);
            m.put8(t+0xbd,pan);
            if (pan>=128 || (down&&!pan)) {
                m.put8(t+0xbd,down?0:127);
                m.put8(t+0xda,!down);
            }
        }
        const auto time=m.u32(t+0x94);
        c->r3=extend(m.u32(t+12));
        c->r2=extend(time-c->r3);
    } while(int32_t(c->r2)<0);
}
void tick_pitch_switch(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    const Word t=c->r4;
    const uint8_t countdown=m.u8(t+0xd0)-1;
    m.put8(t+0xd0,countdown);
    if (!countdown) {
        if (!m.s8(t+0xd1)) {
            const auto shift=m.u8(t+0xd8);
            c->r3=m.u8(t+0xce);
            m.put8(t+0xd1,shift); m.put8(t+0xd0,c->r3);
        } else {
            const auto delay=m.u8(t+0xcf);
            m.put8(t+0xd1,0); m.put8(t+0xd0,delay);
        }
    }
    c->r2=extend(m.s8(t+0xd1));
    c->f0.fl=float(int32_t(c->r2));
}
void track_vibrato(uint8_t* ram,recomp_context* c) {
    Note f(ram,c,24);
    c->r16=c->r4;
    const auto age=f.u16(f.track+0xaa);
    c->r2=f.u8(f.track+0xb6);
    const int elapsed=age-int(c->r2);
    c->r3=extend(elapsed);
    c->f0.fl=0;
    if (elapsed>0) {
        c->f0.fl=f.f32(f.track+0xdc);
        c->f12.fl=float(elapsed)*c->f0.fl;
        invoke(revision(0x80076200,0x80076250),ram,c);
        c->f0.fl*=f.f32(f.track+32);
        f.putf(f.track+104,c->f0.fl);
    }
    f.finish();
}

// A stream entry packs its value in seven bits. A set high bit adds a
// variable-length duration, with two ticks implicit in an extended entry.
static void advance_curve(uint8_t* ram,recomp_context* c,bool pitch) {
    Memory m{ram,__func__};
    const Word t=c->r4, cursor=t+(pitch?52:56), wait=t+(pitch?0xa4:0xa2), time=t+(pitch?24:20);
    double center=0;
    if (pitch) {
        c->r5=c->r4; c->r6=1;
        center=std::bit_cast<double>(load_doubleword(ram,extend(pitchScale+16),0));
    } else { c->r6=c->r4; c->r7=1; }
    auto take=[&] {
        const auto ptr=m.u32(cursor);
        m.put32(cursor,ptr+1);
        return m.u8(ptr);
    };
    do {
        const uint16_t left=m.u16(wait)-1;
        const auto next=m.u32(time)+256;
        m.put16(wait,left); m.put32(time,next);
        if (!left) {
            const auto sample=take();
            if (pitch) {
                c->r4=sample;
                c->f0.d=double(sample&127)-center;
                c->f0.fl=float(c->f0.d);
                const auto value=c->f0.fl*m.f32(t+108);
                if (!(sample&128)) m.put16(wait,1);
                m.putf(t+112,c->f0.fl); m.putf(t+36,value);
            } else {
                c->r5=sample;
                m.put8(t+0xbc,sample&127);
                if (!(sample&128)) m.put16(wait,1);
            }
            if (sample&128) {
                const auto first=take();
                if (!pitch) c->r5=first;
                Word duration=first;
                if (first&128) {
                    c->r4=extend(m.u32(cursor));
                    duration=(first&127)<<8;
                    m.put16(wait,duration);
                    m.put32(cursor,c->r4+1);
                    duration+=m.u8(c->r4);
                }
                m.put16(wait,duration+2);
            }
        }
        const auto end=m.u32(time);
        c->r3=extend(m.u32(t+12));
        c->r2=extend(end-c->r3);
    } while (int32_t(c->r2)<0);
}
void tick_level_curve(uint8_t* ram,recomp_context* c) { advance_curve(ram,c,false); }
void tick_pitch_curve(uint8_t* ram,recomp_context* c) { advance_curve(ram,c,true); }
} // namespace recovered
