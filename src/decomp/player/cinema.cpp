#include "cinema.hpp"

namespace recovered::player::cinema {
void Track::advance(Word bytes) const {
    const Address next=pc()+bytes;
    write(local::script,next);
    cpu.r2=extend(next);
}

void Track::wait(Phase phase) {
    write(local::phase,Word(phase));
    paused=true;
}

Address Track::name(Address key) const {
    const int id=mem.s8(key);
    cpu.r3=extend(Word(id));
    return id<0 ? data(0x800BB818)+16*Word(-id) : key;
}

void Track::execute() {
    mem.put32(stack(0xDC),state+local::path);
    do {
        const Word op=mem.u8(pc());
        cpu.r3=op;
        // For unknown opcodes the original dispatch leaves the cursor in place.
        command(op);
    } while(!paused);
}

void Track::command(Word op) {
    switch(op) {
    case 0: {
        const Address next=pc()+4;
        wait(Phase::done);
        write(local::script,next);
        cpu.r2=extend(next);
        break;
    }
    case 1:
        if(!skipping()) {
            const Word duration=Word(mem.s16(pc()+2));
            wait(Phase::hold);
            write(local::counter,duration);
            cpu.r3=extend(duration);
        }
        advance(4);
        break;
    case 2: case 38:
        if(!skipping()) animation(op==38);
        advance(20);
        break;
    case 3:
        if(!skipping()) applyPose();
        advance(20);
        break;
    case 4:
        cpu.r4=extend(body);
        if(!skipping()) {
            const Word voice=call(entry::playSound,{body,Word(mem.s16(pc()+2)),0,4096});
            write(local::sound,voice);
            if(voice && mem.s8(pc()+1)) wait(Phase::audio);
        }
        advance(4);
        break;
    case 5:
        if(!skipping()) {
            const Address key=name(pc()+4);
            const Address camera=call(engine(0x80066938),{mem.u32(scene::geometry),key});
            if(camera) call(0x80044404,{read(local::director),camera});
        }
        advance(20);
        break;
    case 6: {
        const Address key=name(pc()+4);
        const Address point=call(namedPoint,{mem.u32(scene::geometry),key});
        cpu.r6=extend(point);
        if(point) setActorPose(body,point+0x10,point+0x1C,point+0x28);
        advance(20);
        break;
    }
    case 7:
        if(!skipping()) wait(Phase::synchronize);
        advance(4);
        break;
    case 8:
        if(!skipping()) walk();
        advance(40);
        break;
    case 9: {
        const Address record=pc();
        cpu.r4=extend(record);
        for(unsigned i=0; i<3; ++i) {
            const Address field=body+actor::angles+4*i;
            const Word value=mem.u32(field)+Word(mem.s16(record+2+2*i));
            if(i==2) mem.put32(body+actor::transformValid,0);
            mem.put32(field,value);
        }
        advance(8);
        break;
    }
    case 10: if(!skipping()) fade(); advance(8); break;
    case 11: case 12: mem.put32(body+0x40,op-11); advance(4); break;
    case 13: call(0x80044390,{read(local::director)}); advance(4); break;
    case 14: zoom(); advance(4); break;
    case 15: case 16: if(!skipping()) dialogue(op==16); advance(56); break;
    case 17: startPath(); advance(64); break;
    case 18: samplePath(); advance(20); break;
    case 19: if(!skipping()) shadow(); advance(24); break;
    case 20: case 21:
        if(!skipping()) mem.put32(data(op==20 ? 0x800B3238 : 0x800C0664),mem.u16(pc()+2));
        advance(4);
        break;
    case 22:
        copyVector(mem,body+actor::position,playerBody()+actor::position);
        cpu.r5=extend(transferPosition(mem,body+actor::angles,playerBody()+actor::angles).z);
        mem.put32(body+actor::transformValid,0);
        advance(4);
        break;
    case 23: case 24:
        if(!skipping()) sharedItem(op==23);
        advance(op==23 ? 36 : 52);
        break;
    case 25: {
        const Address record=pc();
        const Address point=call(namedPoint,{mem.u32(scene::geometry),record+4});
        cpu.r7=extend(point);
        if(point) {
            copyVector(mem,playerBody()+actor::angles,point+0x10);
            cpu.r5=extend(transferPosition(mem,playerBody()+actor::scale,point+0x1C).z);
            const Address player=playerBody(), place=mem.u32(player+0x98);
            cpu.r4=extend(player);
            if(place) call(place,{player,point+0x28});
        }
        advance(20);
        break;
    }
    case 26: case 32: copyToActors(op==26); advance(op==26 ? 36 : 20); break;
    case 27: case 28:
        call(engine(0x8005B32C),{read(local::joints+4*Word(mem.s16(pc()+2))),op-27});
        advance(4);
        break;
    case 29:
        if(!skipping()) {
            const Address command=pc();
            call(engine(0x80055668),{Word(mem.s8(command+1)),mem.u16(command+2),
                                     mem.u16(command+4),mem.u16(command+6)});
        }
        advance(8);
        break;
    case 30:
        if(!skipping()) {
            const Address model=read(local::shadow), record=pc();
            cpu.r4=extend(model);
            if(model) {
                call(engine(0x8005A92C),{model});
                const Word bone=Word(mem.s16(record+2));
                const Address object=read(local::shadow);
                call(engine(0x8005A894),{body,read(local::joints+4*bone),object});
                call(entry::enableActor,{body});
                mem.put32(body+actor::transformValid,0);
                call(engine(0x8005B6D8),{body});
            }
        }
        advance(4);
        break;
    case 31: copyToPlayer(); advance(4); break;
    case 33: case 34: {
        const Address record=pc(), next=pc()+4;
        const Word value=op==33 ? Word(mem.s8(record+1)) : mem.u16(record+2);
        write(local::script,next);
        write(op==33 ? 0x44 : 0x8C,value);
        break;
    }
    case 35: {
        const Address other=call(0x8003F4A4,{pc()+4});
        cpu.r6=extend(other);
        if(other) setActorPose(body,other+0x24,other+0x30,other+0x0C);
        advance(20);
        break;
    }
    case 36: song(); advance(4); break;
    case 37: {
        const Address spec=pc(), archive=mem.u32(world::archive), key=pc()+4;
        mem.put32(data(0x800BB040),Word(mem.s16(spec+2)));
        const Address texture=call(scene::findTexture,{archive,key});
        const Address next=pc()+20;
        mem.put32(data(0x800B2DE0),texture);
        write(local::script,next);
        break;
    }
    }
}
} // namespace recovered::player::cinema

namespace recovered {
void execute_cutscene_track(uint8_t* ram,recomp_context* ctx) {
    using namespace player;
    Frame frame(ram,ctx,__func__,0x118,0xE8,{Frame::s4,Frame::s2,Frame::s5,Frame::s6,Frame::s7,
                                           Frame::fp,Frame::ra,Frame::s3,Frame::s1,Frame::s0});
    FloatingFrame save(frame,0x110,1);
    cinema::Track(frame).execute();
}
} // namespace recovered
