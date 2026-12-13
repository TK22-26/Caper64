#include "script.hpp"

namespace recovered::player::script {
void Machine::pauseAt(Word bytes) const {
    if(!state) return;
    mem.put32(state+local::resume,pc+bytes);
    mem.put32(state+local::resumePending,1);
}

void Machine::execute() {
    mem.put32(trigger,Word(cpu.r7));
    if(state && mem.u32(state+local::resumePending)) {
        pc=mem.u32(state+local::resume);
        mem.put32(state+local::resumePending,0);
    }
    mem.put32(result,0);
    mem.put32(stopped,0);
    do {
        const Word op=u8(0);
        cpu.r3=op;
        if(op==0 || op==1) {
            stop();
            if(op==1) mem.put32(result,s8(1));
        } else if(op<=58) {
            pc+=branch(op);
        } else if(op<=71) {
            writeVariable(op);
            pc+=4;
        } else if(op<=98) actorAction(op);
        else if(op<=117) sceneAction(op);
        else if(op<=155) extendedAction(op);
        // Neither revision advances pc for values outside its 156-entry table.
    } while(!mem.u32(stopped));
    cpu.r2=extend(mem.u32(result));
}

void Machine::wakeActor(Address actor) {
    mem.put32(actor+0x44,0);
    call(engine(0x8005B6D8),{actor});
    call(entry::enableActor,{actor});
}

void Machine::refreshActor(Address actor) {
    mem.put32(actor+0x44,0);
    call(engine(0x8005B6D8),{actor});
    call(engine(0x8005BA94),{actor});
    mem.put32(actor+0x48,0);
    call(engine(0x8005BA94),{actor});
}

void Machine::actorAction(Word op) {
    switch(op) {
    case 72: // Despawn this object and end its script
        if(body) { call(entry::releaseActor,{body}); stop(); }
        pc+=4;
        break;
    case 73: case 75: case 77: {
        Address item=call(namedActor,{pc+4});
        while(item) {
            if(op==73) {
                if(item==body) stop();
                const Address next=mem.u32(item+0x84);
                call(entry::releaseActor,{item});
                item=next;
            } else {
                mem.put32(item+0x40,op==75);
                item=mem.u32(item+0x84);
            }
        }
        pc+=20;
        break;
    }
    case 74: case 76:
        if(body) mem.put32(body+0x40,op==74);
        pc+=4;
        break;
    case 78: case 79:
        if(attached) call(engine(0x8005B32C),{mem.u32(state+local::joints+4*s8(1)),op-78});
        pc+=4;
        break;
    case 80:
        call(entry::playSound,{body,s16(2),0,4096});
        pc+=4;
        break;
    case 81: case 82: // Replace or stop a persistent emitter
        if(state && (op==81 || attached)) {
            const Address emitter=mem.u32(state+local::sound);
            cpu.r4=extend(emitter);
            if(emitter) {
                call(0x80039B3C,{emitter});
                mem.put32(state+local::sound,0);
            }
            if(op==81) {
                if(s8(1)) mem.put32(state+local::sound,call(0x80039384,{s16(2)}));
                else if(body) mem.put32(state+local::sound,call(0x80039438,{body,s16(2)}));
            }
        }
        pc+=4;
        break;
    case 83: if(attached) playClip(); pc+=20; break;
    case 84: if(attached) mem.put32(state+local::clip,0); pc+=4; break;
    case 85: if(attached) poseClip(); pc+=20; break;
    case 86:
        call(copyString,{previousRoom,scene::roomName});
        call(copyString,{scene::roomName,pc+4});
        call(copyString,{scene::entranceName,pc+20});
        mem.put32(scene::events,1);
        mem.put32(scene::finishRoom,1);
        pc+=36;
        break;
    case 87:
        if(state && call(0x80044D38,{pc+4})) {
            if(body) call(engine(0x8005AEC0),{body,mem.u32(body+0x8C)});
            stop();
            pauseAt(20);
        }
        pc+=20;
        break;
    case 88:
        call(0x8004951C,{playerBody(),s8(1),s16(2)});
        pc+=4;
        break;
    case 89:
        if(body) call(engine(0x8005AEC0),{body,mem.u32(body+0x8C)});
        call(0x80049494,{s8(1)});
        pc+=4;
        break;
    case 90: {
        const Address item=call(namedActor,{pc+4});
        if(item) {
            call(0x800496B0,{playerBody(),item});
            pauseAt(20);
            stop();
        }
        pc+=20;
        break;
    }
    case 91: case 92: case 93: {
        constexpr Address changeInventory[]={0x80047BD8,0x80047C88,0x80047D68};
        call(changeInventory[op-91],{pc+4});
        pc+=20;
        break;
    }
    case 94: {
        const Word index=mem.u32(selectedItem);
        cpu.r4=extend(index*16);
        if(index!=Word(-1)) call(0x80047C88,{mem.u32(data(0x800BFAC8))+16*index});
        pc+=4;
        break;
    }
    case 95: case 96: placeByPoint(op==95); pc+=op==95 ? 36 : 20; break;
    case 97: case 98: placeByPath(op==97); pc+=op==97 ? 36 : 20; break;
    }
}
} // namespace recovered::player::script

namespace recovered {
void execute_event_script(uint8_t* ram,recomp_context* ctx) {
    using namespace player;
    Frame frame(ram,ctx,__func__,0x470,0x438,{Frame::s3,Frame::s5,Frame::s4,Frame::ra,Frame::fp,
                                             Frame::s7,Frame::s6,Frame::s2,Frame::s1,Frame::s0});
    FloatingFrame save(frame,0x460,2);
    script::Machine(frame).execute();
}
} // namespace recovered
