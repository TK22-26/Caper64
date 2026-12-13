#include "mix_buffers.hpp"

namespace recovered::player::mix {
namespace {
struct DelayLine : Mixer {
    using Mixer::Mixer;

    // Each section owns eight parameters. Offsets are in signed sample
    // positions. Modulation depth is proportional to the distance between taps.
    void change(Address effect,Word parameter,Address value) const {
        const int number=int32_t(parameter-2);
        const Word section=Word(number/8), field=Word(number%8);
        const Word setting=mem.u32(value);
        cpu.r3=extend(Word(number));
        if(field>=8) return;
        const auto offset=section*tap::size;
        double rate=0;
        if(field==5) {
            const float hertz=float(int32_t(setting))/1000.0f;
            const int frequency=mem.s32(base()+bus::rate);
            rate=(double(hertz)+double(hertz))/double(frequency);
        }
        const Address table=mem.u32(effect+delay::sections), tapBase=table+offset;
        cpu.r3=extend(table);
        switch(field) {
        case 0: case 1:
            mem.put32(tapBase+4*field,setting&~7u);
            cpu.r3=extend(tapBase);
            break;
        case 2: mem.put16(tapBase+tap::feedBack,uint16_t(setting)); break;
        case 3: mem.put16(tapBase+tap::feedForward,uint16_t(setting)); break;
        case 4: mem.put16(tapBase+tap::gain,uint16_t(setting)); break;
        case 5:
            cpu.f0.d=rate;
            cpu.f0.fl=float(rate);
            mem.putf(tapBase+tap::rate,cpu.f0.fl);
            break;
        case 6: {
            const double units=constant(data(0x800940F0));
            const Word distance=mem.u32(tapBase+tap::output)-mem.u32(tapBase+tap::input);
            double span=double(int32_t(distance));
            cpu.r3=extend(distance);
            if(int32_t(distance)<0) span+=constant(data(0x800940F8));
            cpu.f0.d=double(float(int32_t(setting)))/units*span;
            cpu.f0.fl=float(cpu.f0.d);
            mem.putf(tapBase+tap::depth,cpu.f0.fl);
            break;
        }
        case 7: {
            cpu.r3=extend(tapBase);
            if(const Address filter=mem.u32(tapBase+tap::filter)) {
                mem.put16(filter,uint16_t(setting));
                const Address tap=mem.u32(effect+delay::sections)+offset;
                call(engine(0x800720A0),{mem.u32(tap+mix::tap::filter),offset,setting,field});
            }
            break;
        }
        }
        cpu.r2=0;
    }

    // Delay data is a circular buffer in RDRAM. Split a block straddling
    // the end into two DMA commands while keeping the signal contiguous
    // in the RSP's internal sample buffer.
    Address transfer(bool save,Address effect,Address address,Word buffer,Word count,Address list) const {
        const Word span=2*mem.u32(effect+delay::length);
        const Address first=mem.u32(effect+delay::base), end=first+span;
        if(address<first) address+=span;
        const Word bytes=2*count;
        cpu.r5=extend(end);
        cpu.r7=extend(save ? list : bytes);
        const auto emit=[&](Address source,Word at,Word length) {
            const Word opcode=save ? 0x06000000 : 0x04000000;
            mem.put32(list,opcode|((length&0xFFF)<<12)|(at&0xFFF));
            mem.put32(list+4,call(physical,{source}));
            list+=8;
        };
        if(address+bytes>end) {
            const Word left=(end-address)&~1u;
            cpu.r3=extend(0x04000000|((left&0xFFF)<<12)|(buffer&0xFFF));
            if(save) cpu.r3=extend(0x06000000|((left&0xFFF)<<12)|(buffer&0xFFF));
            emit(address,buffer,left);
            emit(mem.u32(effect+delay::base),buffer+left,(address+bytes-end)&~1u);
        } else {
            if(save) cpu.r3=extend(0x06170000);
            else {
                cpu.r3=0x04000000|(buffer&0xFFF);
                cpu.r5=0x04000000;
            }
            emit(address,buffer,bytes);
        }
        return list;
    }

    Address loadTap(Address effect,Address section,Word buffer,Address list) const {
        const Address cursor=effect+delay::cursor;
        if(!mem.u32(section+tap::resampler)) {
            const Word lag=mem.u32(section+tap::output);
            return call(engine(0x80070380),{effect,mem.u32(cursor)-2*lag,buffer,samples,list});
        }
        const int span=int32_t(mem.u32(section+tap::output)-mem.u32(section+tap::input));
        call(engine(0x800750EC),{section,samples});
        const float delta=cpu.f0.fl/float(span)*32768.0f;
        cpu.f0.d=double(float(TRUNC_W_S(delta))/32768.0f);
        const float ratio=float(constant(data(0x80094100))-cpu.f0.d);
        const Address resampler=mem.u32(section+tap::resampler);
        const float desired=mem.f32(resampler+0x20)+ratio*float(samples);
        const Word count=Word(TRUNC_W_S(desired));
        cpu.f0.fl=desired-float(int32_t(count));
        mem.putf(resampler+0x20,cpu.f0.fl);

        const Word lag=mem.u32(section+tap::offset)-mem.u32(section+tap::output);
        const Address source=mem.u32(cursor)+2*lag;
        const Word leading=(source&7)>>1;
        const Address aligned=source-2*leading;
        list=call(engine(0x80070380),{effect,aligned,0x2E0,count+leading,list});
        const Address state=mem.u32(section+tap::resampler);
        cpu.f0.u32l=Word(TRUNC_W_S(ratio*32768.0f));
        const Word pitch=cpu.f0.u32l&0xFFFF;
        const Word pointer=call(physical,{mem.u32(state+0x14)})&0xFFFFFF;
        mem.put32(list,0x05000000|pointer);
        const Word flags=mem.u32(mem.u32(section+tap::resampler)+0x24);
        const Word channel=(buffer>>8)&3;
        cpu.r3=channel;
        mem.put32(list+4,(flags<<30)|(pitch<<14)|((0x2E0|2*leading)<<2)|channel);
        mem.put32(mem.u32(section+tap::resampler)+0x24,0);
        mem.put32(section+tap::offset,mem.u32(section+tap::offset)+count-samples);
        return list+8;
    }

    Address lowPass(Address filter,Word samples,Address list) const {
        mem.put32(list,0x0B000020);
        mem.put32(list+4,call(physical,{filter+8}));
        const Word flags=mem.u8(filter+0x2F), gain=mem.u16(filter+2);
        mem.put32(list+8,0x0E000000|(flags<<16)|gain);
        const Word address=call(physical,{mem.u32(filter+0x28)});
        mem.put32(list+12,((samples>>8)<<24)|(address&0xFFFFFF));
        mem.put32(filter+0x2C,0);
        cpu.r3=extend(list+16);
        return list+16;
    }
};
}
} // namespace recovered::player::mix

namespace recovered {
using namespace player;

void set_delay_parameter(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::ra});
    mix::DelayLine(frame).change(Word(ctx->r4),Word(ctx->r5),Word(ctx->r6));
    ctx->r2=0;
}
void load_delay_samples(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x30,0x10,{Frame::s4,Frame::s5,Frame::s6,Frame::ra,
                                            Frame::s3,Frame::s2,Frame::s1,Frame::s0});
    ctx->r2=extend(mix::DelayLine(frame).transfer(false,Word(ctx->r4),Word(ctx->r5),Word(ctx->r6),
                                                  Word(ctx->r7),frame.mem.u32(frame.sp+0x40)));
}
void save_delay_samples(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x30,0x10,{Frame::s6,Frame::s5,Frame::s4,Frame::ra,
                                            Frame::s3,Frame::s2,Frame::s1,Frame::s0});
    ctx->r2=extend(mix::DelayLine(frame).transfer(true,Word(ctx->r4),Word(ctx->r5),Word(ctx->r6),
                                                  mix::samples,Word(ctx->r7)));
}
void resample_delay_tap(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x48,0x18,{Frame::s1,Frame::s3,Frame::s5,Frame::ra,
                                            Frame::s4,Frame::s2,Frame::s0});
    FloatingFrame saved(frame,0x38,2);
    ctx->r2=extend(mix::DelayLine(frame).loadTap(Word(ctx->r4),Word(ctx->r5),Word(ctx->r6),Word(ctx->r7)));
}
void emit_low_pass_filter(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x20,0x10,{Frame::s2,Frame::s1,Frame::s0,Frame::ra});
    ctx->r2=extend(mix::DelayLine(frame).lowPass(Word(ctx->r4),Word(ctx->r5),Word(ctx->r6)));
}
} // namespace recovered
