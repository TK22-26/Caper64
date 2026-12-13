#include "mixer.hpp"

namespace recovered {
using namespace mixer;
namespace {
constexpr Word decodeAdpcm=revision(0x8006f944,0x8006f994);
constexpr Word loadBook=0x0b000000, moveSamples=0x0a000000, clearSamples=0x02000000;
constexpr Word samplesPerFrame=16, bytesPerFrame=9;

Word positive(Word value) { return int32_t(value)<0 ? 0 : value; }

// Source frames hold 16 samples in 9 bytes. The decoder leaves a partial
// frame in DMEM, so the next read starts partway through that frame.
struct Decoder {
    Call& f;
    recomp_context& c;
    Word voice, offset, commands;
    void emit(Word count,Word bytes,Word out,Word flags) {
        c.r4=extend(commands); c.r5=extend(voice);
        c.r6=extend(count); c.r7=extend(bytes);
        f.put32(f.base+20,0);
        f.put32(f.base+16,int16_t(out));
        c.r2=extend(f.u32(voice+56)|flags);
        f.put32(f.base+24,c.r2);
        f.call(decodeAdpcm);
        commands=Word(c.r2);
    }
    void skip_history() {
        const auto position=f.u32(voice+52);
        const auto start=f.u16(offset);
        f.put16(offset,start+(position?position*2:32));
    }
    void repeating() {
        emit(c.r6,c.r7,f.s16(offset),0);
        skip_history();
        const auto partial=f.u32(voice+20)&15;
        const auto loopStart=f.u32(voice+20);
        const auto firstFrame=(f.u32(voice+20)>>4)+1;
        f.put32(voice+52,partial);
        const auto wave=f.u32(voice+32);
        const auto data=f.u32(wave);
        f.put32(voice+48,loopStart);
        f.put32(voice+60,data+firstFrame*bytesPerFrame);
        c.r19=extend(f.s16(offset));
        c.r22=0;
        while (int32_t(c.r17)<int32_t(c.r20)) {
            const Word scratch=(Word(c.r19)+(Word(c.r18)+1)*32+16)&~31u;
            c.r21=extend(scratch);
            c.r19=extend(c.r19+2*c.r17);
            const auto repeats=f.u32(voice+28);
            c.r20=extend(c.r20-c.r17);
            if (repeats && repeats!=~0u) f.put32(voice+28,repeats-1);
            const auto end=f.u32(voice+24);
            const auto length=end-f.u32(voice+20);
            c.r17=extend(Word(c.r20)<length?Word(c.r20):length);
            const auto count=positive(Word(c.r17)+f.u32(voice+52)-samplesPerFrame);
            c.r18=(count+15)>>4;
            emit(count,Word(c.r18)*bytesPerFrame,scratch,2);
            const auto pos=f.u32(voice+52);
            c.r5=extend(commands); c.r6=0xffffff;
            c.r4=extend((Word(c.r19)<<16)|((Word(c.r17)*2)&65535));
            f.put32(commands+4,c.r4);
            c.r3=moveSamples|((scratch+2*pos)&0xffffff);
            f.put32(commands,c.r3);
            commands+=8;
        }
        const auto already=f.u32(voice+48);
        const auto index=f.u32(voice+52);
        f.put32(voice+48,already+c.r20);
        const auto cursor=f.u32(voice+60);
        f.put32(voice+52,(c.r20+index)&15);
        c.r3=extend(c.r18*bytesPerFrame);
        c.r4=extend(cursor+c.r3);
        f.put32(voice+60,c.r4);
    }
    void one_shot() {
        const auto wave=f.u32(voice+32);
        const auto cursor=f.u32(voice+60);
        const auto base=f.u32(wave);
        const auto limit=base+f.u32(wave+4);
        const Word bytes=c.r7, excess=positive(cursor+bytes-limit);
        const auto total=Word(c.r18)*samplesPerFrame;
        c.r17=extend(total);
        const Word available=total+Word(c.r22);
        Word silence=(excess/bytesPerFrame)*samplesPerFrame;
        if (int32_t(available)<int32_t(silence)) silence=available;
        c.r19=extend(silence);
        const bool audible=int32_t(silence&~15u)<int32_t(c.r20);
        if (audible) {
            emit(total-silence,bytes-excess,f.s16(offset),0);
            c.r30=1;
            skip_history();
            const auto position=f.u32(voice+48);
            const auto index=f.u32(voice+52);
            f.put32(voice+48,position+c.r20);
            c.r3=extend(f.u32(voice+60)+bytes);
            f.put32(voice+52,(c.r20+index)&15);
            f.put32(voice+60,c.r3);
        } else {
            const auto current=f.u32(voice+60);
            c.r3=extend(bytes);
            f.put32(voice+52,0);
            f.put32(voice+60,current+bytes);
        }
        if (silence) {
            f.put32(voice+52,0);
            c.r6=audible?extend((available-silence)*2):0;
            c.r5=extend(commands);
            c.r4=0xffffff;
            const auto start=f.s16(offset);
            f.put32(commands+4,silence*2);
            c.r3=clearSamples;
            f.put32(commands,c.r3|((Word(c.r6)+Word(start))&0xffffff));
            commands+=8;
        }
    }
};
}
void pull_adpcm_samples(uint8_t* ram,recomp_context* c) {
    Call f(ram,c,__func__,88,9,48);
    const Word voice=c->r4;
    Decoder reader{f,*c,voice,Word(c->r5),Word(c->r7)};
    c->r21=c->r5; c->r20=c->r6; c->r30=0;
    c->r5=c->r7; c->r16=c->r4;
    if (c->r20) {
        f.put32(reader.commands,loadBook|(f.u32(voice+36)&0xffffff));
        const auto book=f.u32(f.u32(voice+32)+16);
        f.put32(reader.commands+4,(book+8)&0x1fffffff);
        reader.commands+=8;
        const auto cursor=f.u32(voice+48);
        const auto end=f.u32(voice+24);
        const bool loop=end<Word(c->r20+cursor) && f.u32(voice+28)!=0;
        c->r23=0;
        c->r17=loop ? extend(end-cursor) : c->r20;
        const auto index=f.u32(voice+52);
        c->r22=index?extend(16-index):0;
        c->r6=positive(Word(c->r17-c->r22));
        c->r18=(c->r6+15)>>4;
        c->r7=c->r18*bytesPerFrame;
        if (loop) reader.repeating();
        else reader.one_shot();
    }
    c->r2=extend(reader.commands);
    f.finish();
}
} // namespace recovered
