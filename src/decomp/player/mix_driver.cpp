#include "mix_buffers.hpp"

namespace recovered {
using namespace player;
namespace {
struct Driver : mix::Mixer {
    using Mixer::Mixer;
    void initialize(Address settings) const {
        using namespace mix;
        const Address mixer=base();
        const Address heap=mem.u32(settings+0x14);
        mem.put32(mixer+bus::players,0);
        const Word maximum=mem.u32(settings+4);
        mem.put32(mixer+bus::clock,0);
        mem.put32(mixer+bus::nextUpdate,0);
        mem.put32(mixer+bus::voices,maximum);
        const Word frequency=mem.u32(settings+0x18);
        mem.put32(mixer+bus::blockSize,samples);
        mem.put32(mixer+bus::rate,frequency);
        const Address dma=mem.u32(settings+0x10);
        mem.put32(mixer+0x4C,1);
        mem.put32(mixer+bus::destination,0);
        mem.put32(mixer+bus::newDMA,dma);
        const auto allocate=[&](Word count,Word size) {
            return call(heapAlloc,{0,0,heap,count,size});
        };
        const Address aux=allocate(1,0x44), driver=base();
        mem.put32(driver+bus::aux,aux);
        mem.put32(aux+0x14,0);
        const Address busState=mem.u32(driver+bus::aux);
        mem.put32(busState+0x18,mem.u32(settings+4));
        const Address sources=allocate(mem.u32(settings+4),4);
        mem.put32(mem.u32(base()+bus::aux)+0x1C,sources);
        const Address output=allocate(1,0x14);
        mem.put32(base()+bus::output,output);
        if(mem.u8(settings+0x1C)) {
            const Address effect=call(engine(0x80071250),{0,settings,heap});
            const Address current=base();
            mem.put32(mem.u32(current+bus::aux)+0x20,effect);
            mem.put32(mem.u32(current+bus::output)+4,engine(0x8006FC70));
        } else mem.put32(output+4,engine(0x8006E3E0));
        const Address live=base();
        for(Word offset:{4u,8u,20u,24u,12u,16u}) mem.put32(live+offset,0);

        Address voice=allocate(mem.u32(settings+4),0x8C);
        for(int i=0;i<mem.s32(settings+4);++i,voice+=0x8C) {
            call(insert,{voice,base()+bus::freeList});
            const Address current=base();
            mem.put32(voice+8,0);
            call(engine(0x8006E86C),{voice,mem.u32(current+bus::newDMA),heap});
            const Address sourceList=mem.u32(base()+bus::aux);
            const Word index=mem.u32(sourceList+0x14);
            const Address list=mem.u32(sourceList+0x1C);
            mem.put32(sourceList+0x14,index+1);
            mem.put32(list+4*index,voice);
        }
        Address node=allocate(mem.u32(settings+8),0x1C);
        const Address latest=base();
        mem.put32(latest+bus::updates,0);
        const int nodes=mem.s32(settings+8);
        cpu.r3=extend(Word(nodes));
        if(nodes>0) {
            for(int i=0;;) {
                mem.put32(node,mem.u32(latest+bus::updates));
                mem.put32(latest+bus::updates,node);
                node+=0x1C;
                if(++i>=mem.s32(settings+8)) break;
            }
            cpu.r3=extend(node);
        }
        const Address complete=base();
        mem.put32(complete+bus::heap,heap);
        cpu.r2=extend(complete);
    }

    Address buildFrame(Address list,Address count,Address samples,int frames) const {
        using namespace mix;
        const Address driver=base();
        const Address player=mem.u32(driver+bus::players);
        if(!player) { mem.put32(count,0); return list; }
        // Process every scheduled player callback that precedes the end
        // of this audio frame. Parameter updates use 16-sample alignment.
        Word due=mem.u32(player+0x10), clock=mem.u32(driver+bus::clock);
        while(int32_t(due-clock)<frames) {
            mem.put32(base()+bus::nextUpdate,due&~15u);
            const Word microseconds=call(mem.u32(player+8),{player});
            const Word delay=call(engine(0x80071154),{microseconds});
            due=mem.u32(player+0x10);
            const Address now=base();
            due+=delay;
            mem.put32(player+0x10,due);
            clock=mem.u32(now+bus::clock);
        }
        const Address live=base();
        const Word aligned=mem.u32(live+bus::nextUpdate)&~15u;
        mem.put32(live+bus::nextUpdate,aligned);
        cpu.r3=extend(aligned);
        cpu.r4=extend(Word(-16));
        Address cursor=list;
        while(frames>0) {
            const Address current=base();
            int chunk=mem.s32(current+bus::blockSize);
            if(frames<chunk) chunk=frames;
            const Word begin=mem.u32(current+bus::clock);
            mem.put32(current+bus::destination,samples);
            cursor=call(engine(0x80071200),{begin,cursor});
            const Address mixer=base();
            const Word next=mem.u32(mixer+bus::clock)+Word(chunk);
            samples+=4*Word(chunk);
            frames-=chunk;
            cpu.r4=extend(mixer);
            cpu.r3=extend(next);
            mem.put32(mixer+bus::clock,next);
        }
        mem.put32(count,Word(int32_t(cursor-list)>>3));
        call(engine(0x800710BC));
        return cursor;
    }
};
}

void create_mixer_driver(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x40,0x28,{Frame::s2,Frame::ra,Frame::s3,Frame::s1,Frame::s0});
    Driver(frame).initialize(Word(ctx->r4));
}
void build_mixer_frame(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x30,0x10,{Frame::s5,Frame::s6,Frame::s1,Frame::ra,
                                             Frame::s4,Frame::s3,Frame::s2,Frame::s0});
    ctx->r2=extend(Driver(frame).buildFrame(Word(ctx->r4),Word(ctx->r5),Word(ctx->r6),int32_t(ctx->r7)));
}
} // namespace recovered
