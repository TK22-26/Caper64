#include "script.hpp"

namespace recovered::player::script {
namespace {
void clearMotion(Memory mem,Address state) {
    for(Word field:{local::path,local::mode,local::floorId}) mem.put32(state+field,0);
}
double divisor(Memory mem,Address table) {
    return std::bit_cast<double>(uint64_t(load_doubleword(mem.ram,extend(table),0)));
}
}

void Machine::playClip() {
    const Address clip=call(entry::findClip,{mem.u32(world::archive),pc+4});
    mem.put32(state+local::clip,clip);
    if(!clip) return;
    clearMotion(mem,state);
    mem.put32(state+local::frame,s8(1));
    const Word speed=s8(2), requested=mem.u32(state+local::frame);
    mem.put32(state+local::step,speed);
    mem.put32(state+local::loop,s8(3));
    const auto last=[&] { return mem.u32(mem.u32(state+local::clip))-1; };
    switch(int32_t(requested)) {
    case -1: mem.put32(state+local::frame,mem.s32(state+local::step)<0 ? last() : 0); break;
    case -2: mem.put32(state+local::frame,call(randomIndex,{last()})); break;
    case -3: mem.put32(state+local::frame,last()/2); break;
    }
}

void Machine::poseClip() {
    const Address clip=call(entry::findClip,{mem.u32(world::archive),pc+4});
    cpu.r5=extend(clip);
    if(!clip) return;
    mem.put32(state+local::clip,0);
    clearMotion(mem,state);
    const Word pose=s8(1);
    call(engine(0x8005F590),{state+local::joints,clip,pose==Word(-1) ? mem.u32(clip)-1 : pose});
    refreshActor(body);
}

void Machine::placeByPoint(bool named) {
    if(!named && !attached) return;
    Address actor=named ? call(namedActor,{pc+4}) : body;
    if(!actor) return;
    const Address point=call(namedPoint,{mem.u32(scene::geometry),pc+(named ? 20 : 4)});
    if(!named) cpu.r6=extend(point);
    if(!point) return;
    if(!named) {
        mem.put32(state+local::clip,0);
        clearMotion(mem,state);
    }
    do {
        copyVector(mem,actor+0x0C,point+0x28);
        copyVector(mem,actor+0x24,point+0x10);
        copyVector(mem,actor+0x30,point+0x1C);
        refreshActor(actor);
        actor=named ? mem.u32(actor+0x84) : 0;
    } while(actor);
    if(!named) mem.put32(state+local::floor,0);
}

Word Machine::pathIndex(Address path,Word requested,bool resume) {
    cpu.r6=extend(requested);
    if(requested==Word(-1)) {
        const Word count=mem.u32(path+4);
        return count-((mem.u32(path)&1) ? 1 : 3);
    }
    if(requested==Word(-2)) {
        const bool closed=(mem.u32(path)&1)!=0;
        const Word index=call(randomIndex,{mem.u32(path+4)-(closed ? 1 : 3)});
        return closed ? index : index+1;
    }
    if(resume && requested==Word(-3)) return mem.u32(state+0x104);
    if(mem.u32(path)&1) return requested;
    const Word count=mem.u32(path+4);
    return int32_t(requested+1)<int32_t(count) ? requested+1 : 1;
}

void Machine::placeByPath(bool named) {
    if(!named && !attached) return;
    const Address target=named ? call(namedActor,{pc+4}) : body;
    if(!target) return;
    const Address path=call(0x80042608,{mem.u32(pathTable),pc+(named ? 20 : 4)});
    if(!path) return;
    if(!named) {
        mem.put32(state+local::clip,0);
        clearMotion(mem,state);
    }
    const Word fraction=u16(2);
    cpu.f0.d=double(float(fraction))/divisor(mem,data(named ? 0x80093390 : 0x80093398));
    const float progress=float(cpu.f0.d);
    const Word index=pathIndex(path,s8(1),false);
    const Address track=stack(named ? 0x168 : 0x1B8), position=track-16, angles=track-32;
    cpu.f0.fl=0.1f;
    call(engine(0x80067418),{track,path,index,std::bit_cast<Word>(progress),
                             1,0,std::bit_cast<Word>(0.1f),0,1});
    call(engine(0x80067008),{track,position,angles});
    cpu.r17=extend(target);
    do {
        const Address actor=Word(cpu.r17);
        mem.put32(actor+0x28,mem.u32(angles+4));
        for(unsigned i=0; i<3; ++i) {
            cpu.f0.fl=mem.f32(position+4*i);
            mem.put32(actor+0x0C+4*i,Word(TRUNC_W_S(cpu.f0.fl)));
        }
        refreshActor(actor);
        // At 0x80040CC8 the named path repeats on the same saved register.
        // Neither supplied revision follows the next-match link here.
    } while(named && cpu.r17);
    if(!named) mem.put32(state+local::floor,0);
}

void Machine::pathForPlayer() {
    const Address path=call(0x80042608,{mem.u32(pathTable),pc+4});
    if(!path) return;
    const Word fraction=u16(2);
    cpu.f0.d=double(float(fraction))/divisor(mem,data(0x800933A8));
    const float progress=float(cpu.f0.d);
    const Word index=pathIndex(path,s8(1),false);
    const Address track=stack(0x300), position=track-16, angles=track-32;
    cpu.f0.fl=0.1f;
    call(engine(0x80067418),{track,path,index,std::bit_cast<Word>(progress),
                             1,0,std::bit_cast<Word>(0.1f),0,1});
    call(engine(0x80067008),{track,position,angles});
    const Address player=playerBody();
    mem.put32(player+actor::heading,mem.u32(angles+4));
    mem.put32(angles,Word(TRUNC_W_S(mem.f32(position))));
    cpu.f0.fl=mem.f32(position+4);
    const float z=mem.f32(position+8);
    const Address current=playerBody();
    mem.put32(angles+4,Word(TRUNC_W_S(cpu.f0.fl)));
    cpu.f0.u32l=Word(TRUNC_W_S(z));
    mem.put32(angles+8,cpu.f0.u32l);
    const Address move=mem.u32(current+0x98);
    cpu.r4=extend(current);
    if(move) call(move,{current,angles});
    call(0x800493BC,{playerBody()});
}

void Machine::advancePath() {
    const Address clip=call(entry::findClip,{mem.u32(world::archive),pc+28});
    const Address paths=mem.u32(pathTable);
    mem.put32(state+local::clip,clip);
    const Address path=call(0x80042608,{paths,pc+12});
    if(!path) return;
    const Address point=call(namedPoint,{mem.u32(scene::geometry),pc+44});
    cpu.r6=extend(point);
    if(point) copyVector(mem,state+0x54,point+0x28);
    else clearVector(mem,state+0x54);

    const Word options=u32(8);
    const Address active=mem.u32(state+local::clip);
    const Word requested=Word(int32_t(options)>>24);
    cpu.r5=extend(requested);
    const Address cursor=state+local::frame;
    if(active) {
        switch(int32_t(requested)) {
        case -1: mem.put32(cursor,mem.s32(state+local::step)<0 ? mem.u32(active)-1 : 0); break;
        case -2: mem.put32(cursor,call(randomIndex,{mem.u32(active)-1})); break;
        case -3: mem.put32(cursor,(mem.u32(active)-1)/2); break;
        case -4:
            if(mem.u32(cursor)>=mem.u32(active)) mem.put32(cursor,0);
            break;
        default: {
            const Address clipNow=mem.u32(state+local::clip);
            mem.put32(cursor,requested);
            if(requested>=mem.u32(clipNow)) mem.put32(cursor,0);
            break;
        }
        }
    }
    const Word speed=s8(6);
    mem.put32(state+local::loop,1);
    mem.put32(state+local::step,speed);
    const int position=mem.s8(pc+7);
    cpu.f0.fl=float(options&0xFFFFFF);
    const float rate=cpu.f0.fl/4096.0f;
    float progress;
    if(position<0) progress=mem.f32(state+0xF4);
    else {
        cpu.f0.d=double(float(position))/divisor(mem,data(0x800933A0));
        progress=float(cpu.f0.d);
    }
    const Word index=pathIndex(path,s8(1),true);
    call(engine(0x80067418),{state+local::path,path,index,std::bit_cast<Word>(progress),
                             s8(2),s8(3),std::bit_cast<Word>(rate),s8(4),s8(5)});
    mem.put32(state+0x68,0);
    mem.put32(state+local::completed,0);
    mem.put32(state+local::floor,0);
}
} // namespace recovered::player::script
