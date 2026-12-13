#include "mix_buffers.hpp"

namespace recovered {
using namespace player;
namespace {
struct Reverb : mix::Mixer {
    using Mixer::Mixer;

    Address process() const {
        using namespace mix;
        const Address aux=mem.u32(base()+bus::aux);
        const Address effect=mem.u32(aux+0x20);
        Address list=call(engine(0x8006E3E0));
        constexpr Word mixCmd=0x0C000000, dry=0x7C0, wet=0x930;
        Word input=0, output=bufferBytes;
        command(list,mixCmd|0xDA83,(dry<<16)|dry);
        command(list,mixCmd|0x5A82,(wet<<16)|dry);
        list=call(engine(0x800704A8),{effect,mem.u32(effect+delay::cursor),dry,list});
        command(list,0x02000000|wet,bufferBytes);

        Address prior=0;
        const auto save=[&](Address address,Word buffer) {
            return call(engine(0x800704A8),{effect,address,buffer,list});
        };
        for(Word index=0;index<mem.u8(effect+delay::count);++index) {
            const Address section=mem.u32(effect+delay::sections)+tap::size*index;
            const Word from=mem.u32(section+tap::input), cursor=mem.u32(effect+delay::cursor);
            const Word to=mem.u32(section+tap::output);
            const Address source=cursor-2*from, destination=cursor-2*to;
            if(source==prior) {
                const Word previous=input;
                input=output;
                output=previous;
            } else list=call(engine(0x80070380),{effect,source,input,samples,list});
            list=call(engine(0x80070170),{effect,section,output,list});
            if(const Word forward=mem.u16(section+tap::feedForward)) {
                command(list,mixCmd|forward,(input<<16)|output);
                if(!mem.u32(section+tap::resampler) && !mem.u32(section+tap::filter))
                    list=save(destination,output);
            }
            if(const Word feedback=mem.u16(section+tap::feedBack)) {
                command(list,mixCmd|feedback,(output<<16)|input);
                list=save(source,input);
            }
            if(const Address filter=mem.u32(section+tap::filter))
                list=call(engine(0x800705C0),{filter,output,list});
            if(!mem.u32(section+tap::resampler)) list=save(destination,output);
            if(const Word gain=mem.u16(section+tap::gain)) command(list,mixCmd|gain,(output<<16)|wet);
            const Word lag=mem.u32(section+tap::output);
            prior=mem.u32(effect+delay::cursor)+2*lag;
        }
        const Word next=mem.u32(effect+delay::cursor)+bufferBytes;
        const Word capacity=2*mem.u32(effect+delay::length);
        const Address first=mem.u32(effect+delay::base);
        mem.put32(effect+delay::cursor,next);
        if(next>first+capacity) mem.put32(effect+delay::cursor,next-capacity);
        cpu.r3=0x0A000000|wet;
        command(list,Word(cpu.r3),(dry<<16)|bufferBytes);
        return list;
    }
};
}

void mix_delay_sections(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x60,0x38,{Frame::s5,Frame::ra,Frame::fp,Frame::s7,Frame::s6,
                                            Frame::s4,Frame::s3,Frame::s2,Frame::s1,Frame::s0});
    ctx->r2=extend(Reverb(frame).process());
}
} // namespace recovered
