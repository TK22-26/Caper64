#include "script.hpp"

namespace recovered::player::script {
void Machine::loadModel(bool replacing) {
    const Address slot=state+0x124;
    const Address previous=mem.u32(slot);
    cpu.r4=extend(previous);
    if(previous) {
        call(engine(0x8005A92C),{previous});
        call(engine(0x8005ABE0),{mem.u32(slot)});
    }
    if(!replacing) {
        if(previous) {
            mem.put32(slot,0);
            wakeActor(body);
        }
        return;
    }
    const Address model=call(entry::findModel,{mem.u32(world::archive),pc+8});
    cpu.r5=extend(body);
    if(!model) return;
    const Word attached=call(entry::attachModel,{mem.u32(world::archive),body,model,slot,0});
    cpu.r4=extend(body);
    if(!attached) return;
    mem.put32(state+0xD0,s16(2)*4);
    mem.put32(state+0xD4,s16(4)*4);
    mem.put32(state+0xCC,s16(6)*4);
    wakeActor(body);
}

void Machine::groupById(Word op) {
    Address item=call(0x8003F510,{u16(2)});
    while(item) {
        switch(op) {
        case 128: {
            const Word prior=mem.u32(item+0x17C);
            cpu.r3=extend(prior);
            if(prior!=3) {
                mem.put32(item+0x184,prior);
                mem.put32(item+0x17C,3);
                if(item==body) stop();
            }
            break;
        }
        case 129:
            if(mem.u32(item+0x17C)==3) mem.put32(item+0x17C,mem.u32(item+0x184));
            break;
        case 130: case 131: mem.put32(item+0x40,op-130); break;
        case 132: {
            if(item==body) stop();
            const Address next=mem.u32(item+0x84);
            call(entry::releaseActor,{item});
            item=next;
            continue;
        }
        case 135: mem.put32(item+0x108,1); break;
        }
        item=mem.u32(item+0x84);
    }
}

void Machine::setMeter() {
    constexpr Address speed[]={data(0x800BAFC4),data(0x800BB9BC),data(0x800C0D8C),data(0x800BFB24)};
    constexpr Address low[]={data(0x800C0B40),data(0x800B3338),data(0x800BAF5C),data(0x800BB050)};
    constexpr Address high[]={data(0x800BBA0C),data(0x800C0DB8),data(0x800B3150),data(0x800C0861)};
    constexpr Address tint[]={data(0x800B58F4),data(0x800C08F8),data(0x800C0860),data(0x800C0650)};
    constexpr Address current[]={data(0x800BAF9C),data(0x800BB9B5),data(0x800C0DA8),data(0x800B5812)};
    uint8_t steps[4], maximum[4];
    for(unsigned i=0; i<4; ++i) {
        steps[i]=mem.u8(pc+4+i);
        mem.put8(speed[i],steps[i]);
    }
    for(unsigned i=0; i<4; ++i) mem.put8(low[i],mem.u8(pc+8+i));
    for(unsigned i=0; i<4; ++i) {
        maximum[i]=mem.u8(pc+12+i);
        mem.put8(high[i],maximum[i]);
    }
    for(unsigned i=0; i<4; ++i) mem.put8(tint[i],mem.u8(pc+16+i));
    for(unsigned i=0; i<4; ++i) mem.put8(current[i],maximum[i]);
    for(unsigned i=0; i<4; ++i)
        if(steps[i]) mem.put8(current[i],uint8_t(maximum[i]+1));
    cpu.r4=maximum[0]; cpu.r5=maximum[1]; cpu.r6=maximum[2]; cpu.r7=maximum[3];
}

void Machine::extendedAction(Word op) {
    Word bytes=4;
    switch(op) {
    case 118: case 119:
        if(attached) loadModel(op==118);
        if(op==118) bytes=24;
        break;
    case 120: case 121:
        if(op==120 || state) {
            const Word number=call(randomIndex,{s16(2)});
            const Word offset=s8(1)*2;
            const Address base=op==120 ? mem.u32(variables) : state+local::variables;
            if(op==120) cpu.r4=extend(base);
            mem.put16(base+offset,uint16_t(number));
        }
        break;
    case 122: {
        const Address point=call(namedPoint,{mem.u32(scene::geometry),pc+4});
        cpu.r7=extend(point);
        if(point) {
            copyVector(mem,playerBody()+actor::angles,point+0x10);
            cpu.r5=extend(transferPosition(mem,playerBody()+actor::scale,point+0x1C).z);
            const Address player=playerBody();
            const Address move=mem.u32(player+0x98);
            cpu.r4=extend(player);
            if(move) call(move,{player,point+0x28});
            call(0x800493BC,{move ? playerBody() : player});
        }
        bytes=20;
        break;
    }
    case 123: pathForPlayer(); bytes=20; break;
    case 124: {
        const Word count=s8(1);
        call(0x80048064);
        const Address values=pc+4+count*16;
        call(0x800480B4,{count,pc+4,values});
        bytes=4+16*count+((count+3)&~3u);
        break;
    }
    case 125: if(attached) approach(); bytes=32; break;
    case 126:
        if(attached) {
            for(Word field:{local::clip,local::path,local::mode,local::floorId})
                mem.put32(state+field,0);
        }
        break;
    case 127: if(state) mem.put32(state+0x78,u16(2)); break;
    case 128: case 129: case 130: case 131: case 132: case 135: groupById(op); break;
    case 133: if(attached) offsetFromPlayer(); break;
    case 134:
        call(copyString,{data(0x800BB818)+s8(1)*16,pc+4});
        bytes=20;
        break;
    case 136: setMeter(); bytes=20; break;
    case 137:
        call(0x80049600,{playerBody(),s16(2)});
        if(state && body) call(engine(0x8005AEC0),{body,mem.u32(body+0x8C)});
        pauseAt(4);
        stop();
        break;
    case 138:
        mem.put32(scene::events,1);
        mem.put32(scene::finishRoom,1);
        mem.put32(scene::exitEpisode,1);
        {
            const Word chapter=s8(1);
            stop();
            mem.put32(scene::episode,chapter);
        }
        break;
    case 139: if(state) mem.put32(state+local::floorId,s8(1)); break;
    case 140:
        if(state) {
            const Address model=mem.u32(state+0x124);
            cpu.r4=extend(model);
            if(model) {
                call(engine(0x8005A92C),{model});
                const Word joint=s16(2);
                const Address object=mem.u32(state+0x124);
                call(engine(0x8005A894),{body,mem.u32(state+local::joints+joint*4),object});
                wakeActor(body);
            }
        }
        break;
    case 141: // Face the player
        cpu.r4=0;
        if(body) {
            const Address player=playerBody();
            const Word dx=mem.u32(player+0x0C)-mem.u32(body+0x0C);
            mem.put32(stack(0x40C),0);
            mem.put32(stack(0x408),dx);
            const Word dz=mem.u32(player+0x14)-mem.u32(body+0x14);
            mem.put32(stack(0x410),dz);
            const Word heading=call(entry::angle,{0,0,-dz,dx});
            mem.put32(body+actor::heading,Word(int16_t(heading)));
            refreshActor(body);
        }
        break;
    case 142: if(state) mem.put32(state+0x74,u16(2)); break;
    case 143: if(state) mem.put32(state+0x8C,s8(1)); break;
    case 144: case 145:
        cpu.r4=extend(pc);
        if(attached) call(0x8003F548,{pc,body,state,op==144 ? playerBody() : mem.u32(stack(0x488))});
        bytes=24;
        break;
    case 146:
        call(copyString,{previousRoom,scene::roomName});
        call(copyString,{scene::roomName,pc+4});
        call(copyString,{scene::entranceName,pc+20});
        bytes=36;
        break;
    case 147:
        mem.put32(data(0x800BB040),s16(2));
        call(copyString,{data(0x800B2F78),pc+4});
        mem.put32(data(0x800B2DE0),call(scene::findTexture,{mem.u32(world::archive),pc+4}));
        bytes=20;
        break;
    case 148: if(attached) playSong(true); break;
    case 149: case 150: {
        const Address vector=body+(op==149 ? actor::angles : actor::position);
        for(unsigned i=0; i<3; ++i) {
            const Word delta=s16(2+2*i), value=mem.u32(vector+4*i);
            if(i==2) mem.put32(body+actor::transformValid,0);
            mem.put32(vector+4*i,value+delta);
        }
        if(op==150) mem.put32(state+local::floor,0);
        bytes=8;
        break;
    }
    case 151:
        mem.put32(data(0x800BAFA4),1);
        mem.put32(data(0x800BB054),0);
        mem.put32(scene::events,1);
        mem.put32(scene::exitEpisode,1);
        mem.put32(data(0x800BB088),1);
        break;
    case 152:
        if(attached) {
            mem.put32(state+0x94,0xBFF+128*call(randomIndex,{8}));
            const Word value=mem.u32(state+0x94);
            mem.put32(state+0x90,128);
            mem.put32(body+0xA0,value);
        }
        break;
    // Both jump-table slots share the four-byte skip at 0x80041014.
    case 153: case 154: break;
    case 155: bytes+=s8(1); break;
    }
    pc+=bytes;
}
} // namespace recovered::player::script
