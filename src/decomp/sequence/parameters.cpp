#include "score.hpp"

namespace recovered {
using namespace score;
namespace {
constexpr Word curveScale=revision(0x80093fd8,0x80094038);
constexpr Word library=revision(0x80090600,0x80090660);
constexpr Word engine=revision(0x800c0b48,0x800c0ba8);
constexpr Word presets=revision(0x80090310,0x80090370);
constexpr Word worker=globals+156;
constexpr Word client=worker+4;
constexpr Word receive=revision(0x800766d0,0x80076720);

void vibrato(uint8_t* ram,recomp_context* c,bool down) {
    Memory m{ram,__func__};
    const Word t=c->r4, stream=c->r5;
    m.put8(t+0xb6,m.u8(stream));
    m.put8(t+0xd5,m.u8(stream+1));
    if (down) {
        const auto period=m.u8(t+0xd5);
        const auto rate=constant(m,curveScale+16)/period;
        const float depth=m.u8(stream+2);
        c->f0.d=-double(depth)/constant(m,curveScale+24);
        c->f0.fl=float(c->f0.d);
        m.putf(t+0xdc,float(rate)); m.putf(t+32,c->f0.fl);
    } else {
        const float depth=m.u8(stream+2);
        const auto amount=depth/constant(m,curveScale);
        const float period=m.u8(t+0xd5);
        const double rate=constant(m,curveScale+8);
        c->f0.d=period;
        m.putf(t+32,float(amount)); m.putf(t+0xdc,float(rate/period));
    }
    c->r5=extend(stream+2); c->r2=extend(stream+3);
}
}
void vibrato_up(uint8_t* ram,recomp_context* c) { vibrato(ram,c,false); }
void vibrato_down(uint8_t* ram,recomp_context* c) { vibrato(ram,c,true); }
void retune_track(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    c->r3=extend(m.s8(c->r5));
    c->f0.d=double(int32_t(c->r3))/constant(m,curveScale+32);
    const float previous=m.f32(c->r4+144);
    const float base=m.f32(c->r4+48)-previous;
    c->f0.fl=float(c->f0.d);
    c->r2=c->r5=extend(c->r5+1);
    m.putf(c->r4+144,c->f0.fl);
    m.putf(c->r4+48,base+c->f0.fl);
}
void scale_pitch_curve(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    const float value=m.u8(c->r5);
    c->f0.d=double(value)*constant(m,curveScale+40);
    const auto pitch=m.f32(c->r4+112);
    c->f0.fl=float(c->f0.d);
    c->r2=extend(c->r5+1);
    m.putf(c->r4+108,c->f0.fl); m.putf(c->r4+36,c->f0.fl*pitch);
}
void spawn_child_track(uint8_t* ram,recomp_context* c) {
    Frame f(ram,c,__func__,48,2,32);
    const Word parent=c->r4;
    c->r16=c->r4; c->r17=c->r5;
    c->r5=f.u8(c->r17++);
    if (c->r5&128) {
        c->r3=f.u8(c->r17++);
        c->r5=((c->r5&127)<<8)+c->r3;
    }
    const auto priority=f.u32(parent+72)+1;
    c->r6=extend(f.s16(parent+158)); c->r7=extend(f.s16(parent+176));
    f.put32(parent+72,priority);
    f.put32(f.frame+16,priority);
    c->r4=extend(f.u32(parent+120));
    f.call(revision(0x8006c1f8,0x8006c248));
    c->r3=extend(f.u32(parent+72)-1);
    c->r5=c->r2;
    f.put32(parent+72,c->r3);
    if (c->r5) {
        const auto count=f.s32(globals);
        c->r3=extend(f.u32(tracks));
        c->r4=0;
        if (count>0) {
            c->r6=count;
            c->r3=extend(c->r3+124);
            for (;int32_t(c->r4)<count;c->r4++,c->r3=extend(c->r3+trackSize)) {
                if (f.u32(c->r3-56)!=Word(c->r5)) continue;
                f.put32(c->r3-56,f.u32(parent+68));
                f.put32(c->r3,f.u32(parent+124));
            }
        }
    }
    c->r2=c->r17;
    f.finish();
}

void initialize_effect_engine(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    c->r2=extend(m.u32(library));
    Frame f(ram,c,__func__,24,1);
    c->r16=c->r5;
    if (!c->r2) {
        c->r2=extend(f.u32(library+4));
        f.put32(library,c->r4);
        if (!c->r2) {
            c->r4=c->r16;
            f.call(revision(0x8006d7a0,0x8006d7f0));
            c->r2=extend(f.u32(library));
            f.put32(engine,c->r2); f.put32(library+4,c->r2);
            c->r4=c->r16;
            f.call(revision(0x8006d0b8,0x8006d108));
        }
    }
    f.finish();
}
void allocate_bus_delay(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    const auto state=m.u32(library+4);
    Frame f(ram,c,__func__,24,1);
    c->r16=extend(Word(int16_t(c->r4))*4);
    c->r2=extend(f.u32(state+52));
    c->r4=extend(c->r2+c->r16+36);
    f.call(revision(0x8006d378,0x8006d3c8));
    c->r16=extend(f.u32(f.u32(library+4)+52)+c->r16);
    c->r2=extend(f.u32(c->r16+36));
    f.finish();
}
void select_effect_preset(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    const auto count=m.s32(presets);
    Frame f(ram,c,__func__,24,0);
    if (int32_t(c->r4)<count) {
        c->r2=extend(c->r4*4);
        c->r4=extend(f.u32(presets+4+c->r2));
        f.call(revision(0x8006d4c0,0x8006d510));
        c->r2=extend(f.u32(engine));
        c->r6=extend(f.u32(c->r2+52));
        c->r4=extend(f.u32(c->r6+32));
        c->r5=1;
        f.call(revision(0x80074954,0x800749a4));
        c->r2=0;
    } else c->r2=1;
    f.finish();
}

void resolve_sample_address(uint8_t* ram,recomp_context* c) {
    Frame f(ram,c,__func__,24,1);
    c->r16=c->r4;
    f.call(revision(0x8006db5c,0x8006dbac));
    c->r5=c->r2; c->r3=extend(0xff000000);
    c->r4=c->r16;
    if (c->r5) {
        if ((c->r16&c->r3)==c->r3)
            c->r16=extend((c->r16&0xffffff)+0x140000);
        const auto data=f.u32(c->r5+16);
        c->r2=extend(f.u32(c->r5+12));
        c->r4=extend(data+c->r16-c->r2);
    }
    f.call(revision(0x80076190,0x800761e0));
    f.finish();
}
void subscribe_audio_worker(uint8_t* ram,recomp_context* c) {
    Frame f(ram,c,__func__,24,0);
    c->r4=88;
    f.call(revision(0x8006e1bc,0x8006e20c));
    f.put32(client,c->r2);
    c->r4=extend(c->r2+8); c->r5=extend(c->r2+32); c->r6=4;
    constexpr auto create=revision(0x80076560,0x800765b0);
    f.call(create);
    const auto queues=f.u32(client);
    c->r4=extend(queues+48); c->r5=extend(queues+72); c->r6=4;
    f.call(create);
    c->r5=extend(f.u32(client));
    c->r4=extend(f.u32(worker));
    c->r6=extend(c->r5+8);
    f.call(revision(0x80076dd8,0x80076e28));
    f.finish();
}
void wait_for_audio_frame(uint8_t* ram,recomp_context* c) {
    Frame f(ram,c,__func__,32,1,24);
    c->r16=1;
    do {
        c->r4=extend(f.u32(client)+8);
        c->r5=extend(f.frame+16); c->r6=1;
        f.call(receive);
        c->r4=extend(f.u32(client)+8);
        c->r5=0; c->r6=0;
        f.call(receive);
        c->r2=extend(f.s16(f.u32(f.frame+16)));
    } while(c->r2!=1);
    f.finish();
}
} // namespace recovered
