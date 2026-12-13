#include "script.hpp"

namespace recovered::player::script {
void Machine::stopSong() {
    const Address music=mem.u32(activeSong);
    cpu.r4=extend(music);
    if(!music) return;
    call(0x80039FBC,{music,mem.u32(songHandle),0});
    mem.put32(activeSong,0);
    mem.put32(songHandle,0);
    mem.put32(songNumber,Word(-1));
}

void Machine::playSong(bool ambient) {
    const Address slot=ambient ? state : activeSong;
    const Address old=mem.u32(slot);
    const Word id=s8(1);
    if(old) {
        call(0x80039FBC,{old,mem.u32(ambient ? state+0x98 : songHandle),0});
        mem.put32(slot,0);
        if(!ambient) {
            mem.put32(songHandle,0);
            mem.put32(songNumber,Word(-1));
        }
    }
    const Address range=data(0x800865D0)+8*id;
    const Word length=mem.u32(range+4)-mem.u32(range);
    const Address buffer=call(0x80054CF0,{length});
    mem.put32(slot,buffer);
    if(!ambient) cpu.r5=extend(buffer);
    if(!buffer) return;
    const Address start=mem.u32(range);
    call(0x80054A40,{start,buffer,mem.u32(range+4)-start});
    if(ambient) mem.put32(state+0x98,call(engine(0x80069B90),{mem.u32(slot)}));
    else {
        call(0x8003A150,{mem.u32(slot),songHandle});
        mem.put32(songHandle,0);
        mem.put32(songNumber,id);
    }
}

void Machine::fade() {
    const bool running=mem.u32(fadeTicks)!=0;
    Word start=0;
    if(running) {
        start=mem.u8(fadeAlpha);
        cpu.r4=start;
        if(start==u8(4)) { mem.put32(fadeTicks,0); return; }
    }
    const Word duration=s16(2);
    mem.put32(fadeTicks,duration);
    mem.put8(data(0x800BAF80),uint8_t(u8(5)));
    mem.put8(data(0x800C0B42),uint8_t(u8(6)));
    mem.put8(data(0x800BB10C),uint8_t(u8(7)));
    if(!running) {
        mem.put8(fadeAlpha,uint8_t(u8(1)));
        start=u8(1);
        cpu.r4=start;
    }
    const int delta=int32_t((u8(4)-start)<<16);
    if(!duration) { do_break(0x8004118C); return; }
    mem.put32(data(0x800B2F64),start<<16);
    mem.put32(data(0x800BB038),Word(delta/int32_t(duration)));
}

void Machine::spawnActor() {
    const Address spawn=stack(0x1E8);
    call(copyString,{spawn,pc+4});
    call(copyString,{spawn+0x20,pc+20});
    clearVector(mem,spawn+0x5C);
    for(unsigned i=0; i<3; ++i) mem.put32(spawn+0x68+4*i,4096);
    clearVector(mem,spawn+0x74);
    call(0x80044150,{spawn});
}

void Machine::showDialogue() {
    constexpr Address message=data(0x800BB490);
    const Word r=u8(1), portraitY=s16(14), top=s16(18), width=s16(20), height=s16(22);
    mem.put8(data(0x800B7908),uint8_t(r));
    mem.put8(data(0x800C0B41),uint8_t(u8(2)));
    mem.put8(data(0x800B5811),uint8_t(u8(3)));
    mem.put8(data(0x800B5810),uint8_t(u8(9)));
    mem.put8(data(0x800BB698),uint8_t(u8(4)));
    mem.put8(data(0x800BB044),uint8_t(u8(5)));
    mem.put8(data(0x800B2F94),uint8_t(u8(6)));
    mem.put8(data(0x800BB090),uint8_t(u8(7)));
    mem.put32(data(0x800BAFBC),u8(8));
    mem.put32(data(0x800BFB2C),u8(10));
    const Word portraitX=s16(12), left=s16(16);
    mem.put32(data(0x800B2F6C),portraitY);
    mem.put32(data(0x800BAF7C),top);
    mem.put32(data(0x800B2F98),width);
    mem.put32(data(0x800BFB30),height);
    mem.put32(data(0x800BFAC4),left);
    mem.put32(data(0x800BFB38),portraitX);
    const int id=mem.s8(pc+24);
    cpu.r3=extend(id<0 ? data(0x800BB818) : Word(id));
    const Address key=id<0 ? data(0x800BB818)+16*Word(-id) : pc+24;
    cpu.r6=extend(portraitY);
    cpu.r7=extend(portraitX);
    const Address portrait=call(scene::findTexture,{mem.u32(world::archive),pc+40});
    const Address bank=mem.u32(data(0x800C026C));
    mem.put32(data(0x800BB984),portrait);
    const Address text=call(0x80042608,{bank,key});
    mem.put32(message,text);
    if(!text) return;
    pauseAt(56);
    call(0x8003BE30);
    mem.put32(scene::screenMode,3);
    mem.put32(state+local::mode,1);
    call(engine(0x8005B3E8),{body,12});
    call(engine(0x8005B3E8),{0,4});
    stop();
}

void Machine::sceneAction(Word op) {
    switch(op) {
    case 99: playSong(false); pc+=4; break;
    case 100: stopSong(); pc+=4; break;
    case 101: case 102: {
        const bool full=op==101;
        const Word bytes=full ? 100 : 4;
        if(!full) mem.put32(playerBody()+0x40,1);
        call(engine(0x8005B3E8),{0,12});
        call(engine(0x8005B3E8),{0,4});
        if(full) call(0x8004D238,{playerBody(),pc+4,pc+20,pc+36,pc+52,pc+68,pc+84,s8(1)});
        else call(0x8005351C,{playerBody(),s8(1)});
        pauseAt(bytes);
        stop();
        pc+=bytes;
        break;
    }
    case 103: mem.put32(result,s8(1)); pc+=4; break;
    case 104: case 105: call(op==104 ? 0x80049768 : 0x800497D4,{playerBody()}); pc+=4; break;
    case 106: call(0x8003F1EC); pc+=4; break;
    case 107:
        stop();
        mem.put32(scene::events,1);
        mem.put32(scene::finishRoom,1);
        mem.put32(scene::retryRoom,1);
        pc+=4;
        break;
    case 108:
        if(body) {
            const Address camera=call(engine(0x80066938),{mem.u32(scene::geometry),pc+4});
            if(camera) call(entry::updateCamera,{playerBody(),camera});
        }
        pc+=20;
        break;
    case 109: pc+=8; break;
    case 110: fade(); pc+=8; break;
    case 111: case 112: mem.put32(playerBody()+0x40,op-111); pc+=4; break;
    case 113: case 114: {
        const Address player=playerBody();
        mem.put32(data(op==113 ? 0x800B3238 : 0x800C0664),u16(2));
        call(0x800495D4,{player});
        pc+=4;
        break;
    }
    case 115: spawnActor(); pc+=36; break;
    case 116: if(attached) advancePath(); pc+=60; break;
    case 117: if(state) showDialogue(); pc+=56; break;
    }
}
} // namespace recovered::player::script
