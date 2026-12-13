#include "script.hpp"

namespace recovered::player::script {
namespace {
bool compare(Word relation,int32_t x,int32_t y) {
    switch(relation) {
    case 0: return x==y;
    case 1: return x!=y;
    case 2: return x>y;
    case 3: return x<y;
    case 4: return x>=y;
    default: return x<=y;
    }
}
} // namespace

bool Machine::facing(bool fromPlayer) {
    if(!body) return false;
    const Address delta=stack(fromPlayer ? 0xA8 : 0xF8), matrix=delta+16;
    const Address viewer=fromPlayer ? playerBody() : body;
    mem.put32(delta,0);
    const Word yaw=mem.u32(viewer+actor::heading);
    mem.put32(delta+8,0);
    mem.put32(delta+4,yaw);
    call(entry::rotate,{delta,matrix});
    const Address player=playerBody();
    const Address to=fromPlayer ? body : player, from=fromPlayer ? player : body;
    const Word dx=mem.u32(to+12)-mem.u32(from+12);
    mem.put32(delta+4,0);
    mem.put32(delta,dx);
    mem.put32(delta+8,mem.u32(to+20)-mem.u32(from+20));
    call(engine(0x80056CB0),{matrix,delta,delta});
    const int angle=call(entry::angle,{0,0,-mem.u32(delta+8),mem.u32(delta)})&0xFFF;
    const int half=int16_t(u16(2))/2;
    cpu.r4=angle;
    return angle<half || angle>((-half)&0xFFF);
}

Word Machine::branch(Word op) {
    const Word jump=u8(1);
    if(op==2) return jump*4;
    if(op<9) {
        const Word offset=s8(2), mask=u8(3);
        if(op>=5 && !state) return 4;
        const Address base=op<5 ? mem.u32(flags) : op<7 ? state+local::bits : episodeFlags;
        if(op<5) { cpu.r4=extend(offset); cpu.r5=jump; }
        const bool present=(mem.u8(base+offset)&mask)!=0;
        return present==bool(op&1) ? 4 : jump*4;
    }
    if(op<=20) {
        const bool perActor=op>=15;
        if(perActor && !state) return jump*4;
        const Word offset=2*s8(2);
        const Address base=perActor ? state+local::variables : mem.u32(variables);
        if(!perActor) cpu.r4=jump;
        const int x=mem.s16(base+offset), y=mem.s16(pc+4);
        return compare((op-9)%6,x,y) ? 8 : jump*4;
    }
    const bool pass=test(op);
    const bool longRecord=(op>=30 && op<=33) || (op>=40 && op<=43);
    return pass ? (longRecord ? 20 : 4) : jump*4;
}

bool Machine::test(Word op) {
    switch(op) {
    case 21: { // Fresh button press
        const Word buttons=mem.u16(world::pad), mask=u16(2);
        cpu.r4=mask;
        return (buttons&mask) && !(mem.u16(world::previousButtons)&mask);
    }
    case 22: case 23: case 24: case 25: { // Planar or 3D distance to player
        if(!body || mem.u32(body+0x40)) return false;
        const Address start=stack(0x28+32*(op-22));
        const auto project=[&](Address out,Address actor) {
            const Word x=mem.u32(actor+12);
            if(op<24) mem.put32(out+4,0);
            mem.put32(out,x);
            if(op>=24) mem.put32(out+4,mem.u32(actor+16));
            mem.put32(out+8,mem.u32(actor+20));
        };
        project(start,playerBody());
        project(start+16,body);
        const int distance=int32_t(call(engine(0x80056D5C),{start,start+16}));
        const int threshold=mem.s16(pc+2);
        return op&1 ? distance>threshold : distance<threshold;
    }
    case 26: return state && !mem.u32(state+local::clip);
    case 27: {
        if(!state) return false;
        Word expected=s16(2);
        if(expected==Word(-1)) expected=mem.u32(mem.u32(state+local::clip))-1;
        return mem.u32(state+local::frame)==expected;
    }
    case 28: case 29: return mem.u32(trigger)==op-27;
    case 30: case 31: case 32: case 33: {
        constexpr Address inventoryTests[]={0x80047E3C,0x80047FAC,0x80047EF4,0x80047B98};
        return call(inventoryTests[op-30],{pc+4})!=0;
    }
    case 34: return !mem.u32(world::courage);
    case 35: case 36: return facing(op==35);
    case 37: return state && mem.u32(state+local::completed);
    case 38: case 39: return mem.u32(stack(0x480))==(op==38 ? 1u : Word(-1));
    case 40: case 41: return !call(compareString,{op==40 ? previousRoom : scene::roomName,pc+4});
    case 42: return u16(2)==mem.u32(stack(0x484));
    case 43: {
        const Address player=playerBody();
        const Word id=u16(2);
        return mem.u32(call(0x80049290,{player})+floor::id)==id;
    }
    case 44: case 45: case 46: {
        const Word contact=call(0x800493AC,{playerBody()});
        return op==46 ? contact-1<2 : contact==op-43;
    }
    case 47: case 48: case 49: { // All items in group absent, held or spent
        Address item=mem.u32(inventory);
        const Address end=item+mem.u32(inventorySize);
        bool match=true;
        while(match && int32_t(item)<int32_t(end)) {
            const Word flags=mem.u8(item++);
            cpu.r4=flags;
            if((flags&0xF0)==u16(2)) match=(flags&15)==op-47;
        }
        cpu.r5=extend(item);
        cpu.r6=match;
        cpu.r7=extend(end);
        return match;
    }
    case 50: {
        const Word active=mem.u32(selectedItem);
        return int32_t(active)>=0 && (mem.u8(mem.u32(inventory)+active)&0xF0)==u16(2);
    }
    case 51: return mem.s32(selectedItem)>=0;
    case 52: return call(0x800493B4,{playerBody()})==8;
    case 53: return call(0x800495C8,{playerBody()})!=0;
    case 54: case 55: {
        const Word expected=s8(2);
        cpu.r4=extend(expected);
        return op==54 ? mem.u32(songNumber)!=expected : mem.u32(world::courage)==expected;
    }
    case 56: return !mem.u32(activeSong) || !call(engine(0x8006A1A8),{mem.u32(songHandle)});
    case 57: return !mem.u32(fadeTicks);
    case 58: return mem.u32(data(0x80086D7C)+4*s8(2))!=0;
    default: return false;
    }
}

void Machine::writeVariable(Word op) {
    if(op<=67) {
        if(!state && op>=62) return;
        const Word offset=s8(2), mask=u8(3);
        const Address base=op<62 ? mem.u32(flags) : op<65 ? state+local::bits : episodeFlags;
        cpu.r4=extend(op<65 ? mask : offset);
        const Word old=mem.u8(base+offset);
        const Word action=(op-59)%3;
        mem.put8(base+offset,uint8_t(action==0 ? old|mask : action==1 ? old&mask : old^mask));
    } else {
        const bool perActor=op>=70;
        if(perActor && !state) return;
        const Word offset=2*s8(1);
        const Address base=perActor ? state+local::variables : mem.u32(variables);
        const Word value=u16(2);
        if(op!=70) cpu.r4=value;
        const Word old=(op&1) ? mem.u16(base+offset) : 0;
        mem.put16(base+offset,uint16_t(old+value));
    }
}
} // namespace recovered::player::script
