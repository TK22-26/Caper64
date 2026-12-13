#include "cinema.hpp"

namespace recovered::player::cinema {
void Track::setActorPose(Address target,Address rotation,Address scale,Address position) {
    copyVector(mem,target+actor::position,position);
    copyVector(mem,target+actor::angles,rotation);
    copyVector(mem,target+actor::scale,scale);
    mem.put32(target+actor::transformValid,0);
}

void Track::copyToActors(bool usePoint) {
    Address position=body+actor::position, rotation=body+actor::angles, scale=body+actor::scale;
    if(usePoint) {
        const Address key=name(pc()+20);
        const Address source=call(namedPoint,{mem.u32(scene::geometry),key});
        if(!source) return;
        position=source+0x28;
        rotation=source+0x10;
        scale=source+0x1C;
    }
    Address target=call(0x8003F4A4,{pc()+4});
    while(target) {
        const Address move=mem.u32(target+0x98);
        if(move) call(move,{target,position});
        else copyVector(mem,target+actor::position,position);
        copyVector(mem,target+actor::angles,rotation);
        copyVector(mem,target+actor::scale,scale);
        mem.put32(target+actor::transformValid,0);
        if(!usePoint) {
            call(engine(0x8005B6D8),{target});
            call(engine(0x8005BA94),{target});
            mem.put32(target+0x48,0);
            call(engine(0x8005BA94),{target});
        }
        target=mem.u32(target+0x84);
    }
}

void Track::copyToPlayer() {
    copyVector(mem,playerBody()+actor::angles,body+actor::angles);
    cpu.r5=extend(transferPosition(mem,playerBody()+actor::scale,body+actor::scale).z);
    const Address player=playerBody();
    if(const Address move=mem.u32(player+0x98)) call(move,{player,body+actor::position});
    mem.put32(playerBody()+actor::transformValid,0);
    const Address current=playerBody();
    if(!mem.u32(current+actor::transformValid)) call(engine(0x8005B6D8),{current});
    call(engine(0x8005BA94),{playerBody()});
    mem.put32(playerBody()+0x48,0);
    call(engine(0x8005BA94),{playerBody()});
}

void Track::shadow() {
    const Address previous=read(local::shadow), command=pc();
    cpu.r4=extend(previous);
    if(previous) {
        call(engine(0x8005A92C),{previous});
        call(engine(0x8005ABE0),{read(local::shadow)});
    }
    const Address label=pc()+8;
    const Address model=call(entry::findModel,{mem.u32(world::archive),label});
    cpu.r5=extend(body);
    if(!model) return;
    const Word attached=call(entry::attachModel,{mem.u32(world::archive),body,model,state+local::shadow,0});
    cpu.r4=extend(body);
    if(!attached) return;
    for(unsigned i=0;i<3;++i) write(0x90+4*i,4*Word(mem.s16(command+2+2*i)));
    call(entry::enableActor,{body});
    call(0x80044F10,{body,state});
}

// The item starts at the giver and moves to a point in front of the camera
// over six ticks. The record either contains the item name or selects it
// through the current inventory slot.
void Track::sharedItem(bool fromInventory) {
    constexpr Address itemIndex=data(0x800B790C), names=data(0x800BFAC8);
    constexpr Address camera=data(0x800C0268), depth=data(0x800BB7EC);
    if(fromInventory && mem.s32(itemIndex)<0) return;
    for(Word field:{0x18u,0x1Cu}) {
        const Address actor=call(0x80044D80,{pc()+(field==0x18 ? 4 : 20)});
        write(field,actor);
        if(!actor) return;
    }
    const auto itemName=[&] {
        if(!fromInventory) return pc()+36;
        const Word index=mem.u32(itemIndex);
        return mem.u32(names)+16*index;
    };
    const Address item=call(0x80044DEC,{itemName()});
    write(0x14,item);
    if(!item) return;

    const Address giver=read(0x18), object=read(0x14);
    const Address label=fromInventory ? 0 : pc()+36;
    mem.put32(object+0x0C,mem.u32(giver+0x0C));
    const Address source=read(0x18);
    const Word halfHeight=mem.u32(source+0x3C)/2;
    mem.put32(read(0x14)+0x10,mem.u32(source+0x10)+halfHeight);
    const Address hold=read(0x18), held=read(0x14);
    const Word slot=fromInventory ? mem.u32(itemIndex) : 0;
    mem.put32(held+0x14,mem.u32(hold+0x14));

    const Address target=stack(fromInventory ? 0xA8 : 0xB8);
    mem.put32(target,0);
    mem.put32(target+4,0);
    const Address model=read(0x14);
    const Address key=fromInventory ? mem.u32(names)+16*slot : label;
    const Word offset=mem.u32(depth), size=mem.u32(model+0x3C);
    mem.put32(data(0x800B5818),key);
    mem.put32(target+8,-(offset+size));
    call(engine(0x800577F0),{mem.u32(camera),target,target,fromInventory ? size : key});
    const Address matrix=mem.u32(camera);
    Word x=0;
    for(unsigned i=0;i<3;++i) {
        const Word delta=Word(mem.s32(matrix+0x30+4*i)/4096);
        const Word value=mem.u32(target+4*i)+delta;
        mem.put32(target+4*i,value);
        if(!i) x=value;
    }
    for(unsigned i=0;i<3;++i) {
        const Address now=read(0x14);
        const Word value=i ? mem.u32(target+4*i) : x;
        const Word step=Word(int32_t((value-mem.u32(now+0x0C+4*i))<<12)/6);
        if(i==2) {
            write(0xA0,2);
            write(0x54,6);
            wait(Phase::showItem);
            cpu.r3=extend(step);
        }
        write(0x48+4*i,step);
    }
}
} // namespace recovered::player::cinema
