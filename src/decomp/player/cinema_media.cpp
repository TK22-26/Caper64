#include "cinema.hpp"

namespace recovered::player::cinema {
void Track::animation(bool loop) {
    const Address key=name(pc()+4);
    const Address clip=call(entry::findClip,{mem.u32(world::archive),key});
    write(local::clip,clip);
    if(!clip) { wait(Phase::ready); return; }
    const Address record=pc();
    write(local::speed,Word(mem.s8(record+1)));
    write(local::frame,Word(mem.s16(record+2)));
    const Word requested=read(local::frame);
    cpu.r3=extend(requested);
    write(local::loop,loop);
    const auto last=[&] { return mem.u32(read(local::clip))-1; };
    switch(int32_t(requested)) {
    case -1: write(local::frame,int32_t(read(local::speed))<0 ? last() : 0); break;
    case -2: write(local::frame,call(randomIndex,{last()})); break;
    case -3: write(local::frame,last()/2); break;
    }
    mem.put32(body+actor::transformValid,0);
    wait(loop ? Phase::looping : Phase::play);
}

void Track::applyPose() {
    const Address key=name(pc()+4);
    const Address clip=call(entry::findClip,{mem.u32(world::archive),key});
    cpu.r5=extend(clip);
    if(!clip) return;
    const Word desired=Word(mem.s8(pc()+1));
    const Word pose=desired==Word(-1) ? mem.u32(clip)-1 : desired;
    call(engine(0x8005F590),{state+local::joints,clip,pose});
    mem.put32(body+actor::transformValid,0);
}

void Track::walk() {
    const Address key=pc()+8;
    const Address clip=call(entry::findClip,{mem.u32(world::archive),key});
    write(local::clip,clip);
    if(!clip) { write(local::phase,Word(Phase::ready)); return; }
    const Address name=pc()+24;
    const Address target=call(namedPoint,{mem.u32(scene::geometry),name});
    cpu.r4=extend(body+actor::position);
    if(!target) { write(local::phase,Word(Phase::ready)); return; }

    write(local::fixedPosition,mem.u32(body+0x0C)<<12);
    const Word y=mem.u32(body+0x10);
    const Address command=pc();
    write(local::fixedPosition+4,y<<12);
    const Word z=mem.u32(body+0x14);
    write(local::speed,1);
    write(local::frame,0);
    write(local::loop,1);
    write(local::fixedPosition+8,z<<12);
    mem.put32(body+actor::transformValid,0);
    const Address to=target+0x28;
    const int distance=int32_t(call(engine(0x80056D5C),{body+actor::position,to})<<12);
    const int speed=mem.s32(command+4);
    if(!speed) { do_break(0x800453D8); return; }
    // Preserve both guest overflow traps without invoking signed C++ overflow.
    if(distance==INT32_MIN && speed==-1) { do_break(0x800453F0); return; }
    const int frames=distance/speed;
    if(!frames) { do_break(0x8004540C); return; }
    if(distance==INT32_MIN && frames==-1) { do_break(0x80045424); return; }
    const Word step=Word(distance/frames);
    write(0x6C,Word(frames));
    cpu.r3=extend(Word(frames));
    const Address direction=stack(0x28), matrix=stack(0x38);
    mem.put32(direction,0);
    const Word heading=call(entry::angle,{-mem.u32(body+20),mem.u32(body+12),
                                          -mem.u32(to+8),mem.u32(to)});
    const Word yaw=Word(-int16_t(heading));
    mem.put32(body+actor::heading,yaw);
    mem.put32(direction+4,yaw);
    mem.put32(direction+8,0);
    call(entry::rotate,{direction,matrix});
    mem.put32(direction,0);
    mem.put32(direction+4,0);
    mem.put32(direction+8,-step);
    call(entry::transformRun,{matrix,direction,body+actor::velocity});
    wait(Phase::walk);
}

void Track::fade() {
    constexpr Address ticks=data(0x800B2DE4), alpha=data(0x800BFB08);
    const bool running=mem.u32(ticks)!=0;
    Address record=pc();
    Word start=running ? mem.u8(alpha) : 0;
    if(running && start==mem.u8(record+4)) {
        mem.put32(ticks,0);
        cpu.r3=extend(record);
        cpu.r5=start;
    } else {
        const int duration=mem.s8(record+2);
        const Address red=pc(), green=pc();
        mem.put32(ticks,Word(duration));
        mem.put8(data(0x800BAF80),mem.u8(red+5));
        const uint8_t g=mem.u8(green+6);
        const Address blue=pc();
        mem.put8(data(0x800C0B42),g);
        const uint8_t b=mem.u8(blue+7);
        record=pc();
        mem.put8(data(0x800BB10C),b);
        if(!running) {
            const uint8_t value=mem.u8(record+1);
            record=pc();
            mem.put8(alpha,value);
            start=mem.u8(record+1);
        }
        const int delta=int32_t((Word(mem.u8(record+4))-start)<<16);
        if(!duration) { do_break(0x800455E8); return; }
        cpu.r4=extend(Word(duration));
        cpu.r5=start;
        cpu.r3=extend(start<<16);
        mem.put32(data(0x800B2F64),start<<16);
        mem.put32(data(0x800BB038),Word(delta/duration));
    }
    if(mem.s8(pc()+3)) wait(Phase::fade);
}

void Track::zoom() {
    const bool skip=skipping();
    const Address record=pc();
    cpu.r3=extend(record);
    if(!skip) {
        constexpr Address zoom=data(0x800BB7D8);
        write(0x64,mem.u8(record+1));
        const Word target=mem.u8(record+2);
        write(0x68,target);
        const Word current=mem.u32(zoom), time=read(0x64);
        if(!time) { do_break(0x800456C0); return; }
        write(0x68,Word(int32_t((target-current)<<16)/int32_t(time)));
        const Word start=mem.u32(zoom)<<16;
        cpu.r3=extend(start);
        wait(Phase::zoom);
        write(0x60,start);
    } else {
        constexpr Address lens=world::lens;
        cpu.r3=240;
        call(entry::project,{mem.u32(lens),0x1555,mem.u32(lens+4),mem.u32(lens+8),
                             480,240,0,0,world::projection});
        paused=true;
    }
}
} // namespace recovered::player::cinema
