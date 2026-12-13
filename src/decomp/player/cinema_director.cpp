#include "cinema.hpp"
#include "script.hpp"

namespace recovered::player::cinema {
namespace {
constexpr Address companion=data(0x800B3228), sideActors=data(0x800BBA40);
constexpr Address endEpisode=data(0x800BB468), active=data(0x800BAF90);
constexpr Address started=data(0x800C1568);

// Every cast member can block the director. A looping animation is treated
// as ready for both a synchronization barrier and the end of the scene.
struct Director {
    const Frame& frame;
    Memory mem;
    recomp_context& cpu;
    const Address body, state;
    Director(const Frame& owner)
        : frame(owner),mem(owner.mem),cpu(owner.cpu),body(Word(cpu.r4)),state(body+actor::state) {}
    Word count() const {return mem.u32(mem.u32(state));}
    Address slot(Word i) const {return state+0x54+4*i;}
    Address at(Word i) const {return mem.u32(slot(i));}

    void hideCast() {
        const Address player=mem.u32(world::playerBody), dog=mem.u32(companion);
        mem.put32(player+0x40,1); mem.put32(dog+0x40,1);
        for(Address body=mem.u32(sideActors);body;body=mem.u32(body+0x68)) {
            if(mem.u32(body+0x108)) {
                mem.put32(body+0x40,1);
                mem.put32(body+0x108,0);
            }
            cpu.r4=1;
        }
        cpu.r3=0;
        mem.put32(state+0x50,0);
    }

    void finish() {
        const Address player=mem.u32(world::playerBody), dog=mem.u32(companion);
        cpu.r3=extend(dog);
        mem.put32(player+0x40,0);
        mem.put32(dog+0x40,0);
        frame.call(engine(0x8005B420));
        frame.call(0x800493BC,{mem.u32(world::playerBody)});
        for(Word i=0;i<count();++i) frame.call(entry::releaseActor,{at(i)});
        const bool done=mem.u32(endEpisode)!=0;
        mem.put32(active,0);
        mem.put32(started,0);
        if(done) {
            mem.put32(endEpisode,0);
            mem.put32(data(0x800BB054),0);
            mem.put32(scene::events,1);
            mem.put32(scene::exitEpisode,1);
            mem.put32(data(0x800BB088),1);
            mem.put32(data(0x800BFD48),1);
        }
        frame.call(entry::releaseActor,{body});
    }

    // Evaluate the final point immediately, but defer applying the end
    // position until the screen has faded to black.
    void sampleEnd(Address track,Address index) {
        const Address path=mem.u32(track+local::path);
        if(!(mem.u32(path)&1)) {
            const Word n=mem.u32(path+4);
            if(mem.s32(track+local::lastPoint)>=int32_t(n-2)) mem.put32(track+local::lastPoint,n-3);
        }
        const Word direction=mem.u32(track+0xCC);
        cpu.f0.fl=mem.f32(track+0xB4);
        const Word pitch=mem.u32(track+0xC4), yaw=mem.u32(track+0xC0);
        const Address cursor=track+local::path;
        frame.call(engine(0x80067418),{cursor,mem.u32(cursor),mem.u32(track+local::lastPoint),
                   mem.u32(track+0x10),direction,0,cpu.f0.u32l,pitch,yaw});
        const Address position=frame.sp+0x38, angles=frame.sp+0x28;
        frame.call(engine(0x80067008),{cursor,position,angles});
        mem.put32(mem.u32(index)+actor::heading,mem.u32(angles+4));
        for(unsigned axis=0;axis<3;++axis) {
            cpu.f0.fl=mem.f32(position+4*axis);
            const Address value=track+local::origin+4*axis;
            const Word origin=mem.u32(value);
            mem.put32(value,origin+Word(TRUNC_W_S(cpu.f0.fl)));
        }
    }

    void skip() {
        const Address scene=mem.u32(state);
        mem.put32(state+0x48,1);
        Word n=mem.u32(scene);
        mem.put32(player::scene::screenMode,0);
        for(Word i=0;i<n;++i,n=count()) {
            const Address current=at(i), track=current+actor::state;
            if(mem.u32(track+local::phase)==Word(Phase::path)) sampleEnd(track,slot(i));
            else {
                mem.put32(track+local::origin,mem.u32(current+actor::position));
                mem.put32(track+local::origin+4,mem.u32(at(i)+actor::position+4));
                mem.put32(track+local::origin+8,mem.u32(at(i)+actor::position+8));
            }
            const Address first=mem.u32(track+local::sound);
            mem.put32(track+local::phase,Word(Phase::skip));
            mem.put32(track+0xA0,5);
            if(first) frame.call(engine(0x8006A0F4),{first,0});
            if(const Address second=mem.u32(track+0x88)) frame.call(engine(0x8006A0F4),{second,0});
        }
        const Word alpha=mem.u8(script::fadeAlpha);
        cpu.r2=12;
        if(alpha==255) {
            cpu.r3=255;
            mem.put32(script::fadeTicks,0);
        } else {
            const Word step=((255-alpha)<<16)/12;
            cpu.r3=extend(step);
            mem.put32(script::fadeTicks,12);
            mem.put8(data(0x800BB10C),0); mem.put8(data(0x800C0B42),0); mem.put8(data(0x800BAF80),0);
            mem.put32(data(0x800BB038),step);
        }
    }

    void advance() {
        cpu.r2=extend(mem.u32(body+actor::suspended));
        if(cpu.r2) return;
        cpu.r6=cpu.r7=1;
        if(mem.u32(state+0x50) && !mem.u32(script::fadeTicks)) hideCast();
        const Word total=count();
        bool finished=true, synchronized=true;
        for(Word i=0;i<total;++i) {
            const Phase phase=Phase(mem.u32(at(i)+0x148));
            const bool looping=phase==Phase::looping;
            cpu.r3=(phase==Phase::done || looping);
            cpu.r4=looping;
            finished &= cpu.r3!=0;
            synchronized &= phase==Phase::synchronize || looping;
        }
        cpu.r6=finished;
        cpu.r7=synchronized;
        if(total) cpu.r5=extend(state+4*total);
        if(synchronized) {
            for(Word i=0;i<count();++i) {
                const Address track=at(i);
                cpu.r3=extend(track);
                cpu.r4=extend(state+4*i+4);
                cpu.r5=1;
                cpu.r7=Word(Phase::looping);
                if(mem.u32(track+0x148)!=Word(Phase::looping)) mem.put32(track+0x148,Word(Phase::ready));
            }
        }
        if(finished) {finish(); return;}
        cpu.r2=extend(mem.u32(state+0x48));
        if(cpu.r2) return;
        cpu.r2=extend(mem.u32(endEpisode));
        if(cpu.r2) return;
        cpu.r2=mem.u16(world::pad)&0x1000;
        if(!cpu.r2) return;
        cpu.r2=mem.u16(world::previousButtons)&0x1000;
        cpu.r3=1;
        if(!cpu.r2) skip();
    }
};
}
} // namespace recovered::player::cinema

namespace recovered {
void advance_cutscene_director(uint8_t* ram,recomp_context* ctx) {
    using namespace player;
    Frame frame(ram,ctx,__func__,0x80,0x68,{Frame::s1,Frame::ra,Frame::s4,Frame::s3,Frame::s2,Frame::s0});
    cinema::Director(frame).advance();
}
} // namespace recovered
