#include "score.hpp"

namespace recovered {
using namespace score;
namespace {
constexpr Word reset=revision(0x8006be0c,0x8006be5c);
constexpr Word choose=revision(0x8006bf48,0x8006bf98);

// Music and one-shot effects share a track pool. The first four tracks
// are reserved for music. Only lower-priority effects may be displaced.
void begin_effect(Frame& f,Word slot) {
    auto& c=f.cpu;
    c.r4=extend(slot);
    f.call(reset);
    const auto id=f.u32(globals+28);
    f.put16(slot+166,c.r20); f.put32(slot+120,c.r19);
    f.put16(slot+158,c.r21); f.put16(slot+176,c.r22);
    f.put32(slot+72,c.r18); f.put32(slot+68,id);
    c.r3=extend(f.u32(c.r19+16));
    f.put32(globals+28,id+1);
    if (c.r3) f.put32(slot+124,c.r3);
    c.r3=extend(f.u32(c.r19+8*Word(c.r20)+24));
    c.r2=extend(f.u32(slot+68));
    f.put32(slot+128,c.r3); f.put32(slot+4,c.r3);
}
void relocate_offsets(Frame& f,Word bank,Word list,int count) {
    for (int i=0;i<count;++i,list+=4) {
        const auto offset=f.u32(list);
        if (offset) f.put32(list,offset+bank);
    }
}
Word open_part(Frame& f,Word bank,int part) {
    auto& c=f.cpu;
    c.r4=extend(bank); c.r5=extend(part);
    f.call(choose);
    c.r3=extend(Word(c.r2)*trackSize);
    const auto slot=f.u32(tracks)+Word(c.r3);
    c.r4=c.r16=extend(slot);
    f.call(reset);
    const auto flags=f.u32(slot);
    f.put8(slot+0xd2,1);
    f.put32(slot+116,bank);
    f.put32(slot,flags|(part<0?3:1));
    if (part<0) c.r3=extend(flags|3);
    return slot;
}
}

void request_effect_track(uint8_t* ram,recomp_context* c) {
    Frame f(ram,c,__func__,56,8);
    c->r18=extend(f.u32(f.frame+72));
    c->r19=c->r4; c->r20=c->r5; c->r21=c->r6; c->r22=c->r7;
    const Word record=c->r19+Word(c->r20)*8;
    if (int32_t(c->r18)==-1) c->r18=extend(f.u32(record+28));
    auto count=f.s32(globals);
    c->r5=4; c->r4=extend(f.u32(extraTracks));
    c->r6=extend(c->r18+1);
    if (count>4) {
        c->r23=extend(record);
        c->r16=c->r4;
        do {
            c->r2=extend(f.u32(c->r16+4));
            if (!c->r2) {
                begin_effect(f,c->r16);
                f.finish();
                return;
            }
            const auto occupied=f.u32(c->r16+120);
            c->r5++;
            if (occupied) {
                c->r3=extend(f.u32(c->r16+72));
                if (int32_t(c->r3)<int32_t(c->r6)) {
                    c->r6=c->r3; c->r17=c->r16;
                }
            }
            count=f.s32(globals);
            c->r16=extend(c->r16+trackSize);
            c->r4=c->r16;
        } while(int32_t(c->r5)<count);
    }
    c->r2=0;
    if (int32_t(c->r6)<int32_t(c->r18)) begin_effect(f,c->r17);
    f.finish();
}
void start_music_sequence(uint8_t* ram,recomp_context* c) {
    Frame f(ram,c,__func__,80,7,48);
    const Word bank=c->r4;
    c->r18=c->r4;
    const auto relocated=f.u32(bank+40);
    const int parts=f.s32(bank+4);
    c->r20=extend(parts); c->r6=c->r18;
    if (!relocated) {
        f.put32(bank+40,1);
        relocate_offsets(f,bank,bank+12,7);
        for (Word offset:{12,16,20})
            relocate_offsets(f,bank,f.u32(bank+offset),parts);
    }
    c->r3=c->r21=extend(f.u32(globals+28));
    c->r2=extend(c->r3+1);
    f.put32(globals+28,c->r2);
    const Word conductor=open_part(f,bank,-1);
    const auto events=f.u32(bank+36);
    c->r19=0;
    f.put32(conductor+68,c->r21);
    f.put32(conductor+128,events); f.put32(conductor+4,events);
    if (parts>0) c->r22=1;
    for (;int32_t(c->r19)<parts;c->r19++) {
        c->r17=c->r19*4;
        auto partData=[&](Word at){return f.u32(f.u32(bank+at)+c->r17);};
        c->r2=extend(partData(12));
        if (!c->r2) continue;
        const Word part=open_part(f,bank,int(c->r19));
        const auto levels=partData(16);
        f.put32(part+140,levels); f.put32(part+56,levels);
        const auto pitch=partData(20);
        f.put32(part+136,pitch); f.put32(part+52,pitch);
        const auto stream=partData(12);
        f.put32(part+68,c->r21);
        f.put32(part+128,stream); f.put32(part+4,stream);
    }
    f.put32(globals+36,0);
    c->r2=c->r21;
    f.finish();
}

void read_gain_envelope(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    const Word t=c->r4;
    auto read=[&] { return m.u8(c->r5++); };
    c->r6=read();
    if (!c->r6) c->r6=1;
    m.put8(t+191,c->r6);
    m.put32(t+100,1024/c->r6);
    m.put8(t+192,read());
    double unity=0;
    for (int i=0;i<2;i++) {
        c->r6=read();
        if (!i) unity=constant(m,revision(0x80093fd0,0x80094030));
        const auto rate=unity/double(c->r6);
        const int start=m.u8(t+192+i);
        m.put8(t+198+i,c->r6);
        c->r3=read();
        m.put8(t+193+i,c->r3);
        m.putf(t+88+i*4,float(rate*(int(c->r3)-start)));
    }
    c->r6=m.u8(c->r5);
    c->f0.d=double(c->r6);
    c->r2=extend(c->r5+1);
    m.put8(t+200,c->r6);
    m.putf(t+96,float(unity/c->f0.d));
}
void set_music_tempo(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    const Word t=c->r4;
    const int bpm=m.u8(c->r5);
    c->r4=extend(m.u32(globals+16));
    if (!c->r4) { do_break(revision(0x8006c84c,0x8006c89c)); return; }
    const int period=(bpm*24576/120)/int32_t(c->r4);
    c->r7=extend(period);
    const auto step=int32_t(Word(period)*Word(m.s16(t+152)))>>7;
    c->r3=extend(m.u32(t+120));
    c->r5=extend(c->r5+1);
    if (c->r3) m.put16(t+156,period);
    else {
        const int count=m.s32(globals);
        c->r3=extend(m.u32(tracks));
        c->r6=0;
        if (count>0) {
            c->r4=extend(c->r3+156);
            for (;int(c->r6)<count;c->r6++,c->r4=extend(c->r4+trackSize)) {
                c->r3=extend(m.u32(c->r4-40));
                if (Word(c->r3)!=m.u32(t+116)) continue;
                m.put16(c->r4+12,period); m.put16(c->r4,step);
            }
        }
    }
    c->r2=c->r5;
}
} // namespace recovered
