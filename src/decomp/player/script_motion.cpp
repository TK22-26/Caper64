#include "script.hpp"

namespace recovered::player::script {
void Machine::approach() {
    call(engine(0x8005AEC0),{body,mem.u32(body+0x8C)});
    const Address surface=call(entry::findFloor,{mem.u32(world::floorMesh),body+actor::position});
    mem.put32(state+local::floor,surface);
    if(!surface) return;
    const Address archive=mem.u32(world::archive);
    const Word id=mem.u32(surface+floor::id);
    mem.put32(state+local::path,0);
    mem.put32(state+local::floorId,id);
    const Address clip=call(entry::findClip,{archive,pc+16});
    if(mem.u32(state+local::clip)!=clip) mem.put32(state+local::frame,0);
    mem.put32(state+local::clip,clip);
    mem.put32(state+local::step,1);
    mem.put32(state+local::loop,1);
    mem.put32(state+0x9C,u16(12));
    mem.put32(state+0xA0,u16(14));
    mem.put32(state+0x84,s8(3));
    mem.put32(state+0x88,s8(2));
    mem.put32(state+0x80,s8(1));
    const Word options=u32(4);
    mem.put32(state+0xC0,options);
    const Word distance=mem.u32(state+0xC0)&0xFFFFF;
    mem.put32(state+0x7C,Word(int32_t(options)>>20));
    mem.put32(state+0xC4,distance);
    mem.put32(state+0xC0,distance);
    mem.put32(body+actor::heading,mem.u32(body+actor::heading)&0xFFF);

    // Rotate the requested offset into the player's local frame, then aim at
    // that point along the shortest arc in the engine's 4096-unit circle.
    const Address angles=stack(0x330), target=stack(0x340), matrix=stack(0x350);
    const auto face=[&](Address heading) {
        mem.put32(angles,0);
        const Word yaw=mem.u32(heading);
        mem.put32(angles+8,0);
        mem.put32(angles+4,yaw);
        call(entry::rotate,{angles,matrix});
    };
    face(state+0xA0);
    mem.put32(target,0);
    mem.put32(target+4,0);
    mem.put32(target+8,mem.u32(state+0x9C));
    call(entry::transform,{matrix,target,target});
    face(playerBody()+actor::heading);
    call(entry::transform,{matrix,target,target});
    const Address player=playerBody();
    const Word x=mem.u32(target)+mem.u32(player+0x0C);
    const Word y=mem.u32(target+4);
    mem.put32(target,x);
    const Word height=mem.u32(player+0x10), dz=mem.u32(target+8);
    mem.put32(target+4,y+height);
    const Word z=dz+mem.u32(player+0x14);
    mem.put32(target+8,z);
    const Word yaw=call(entry::angle,{-mem.u32(body+0x14),mem.u32(body+0x0C),-z,x});
    const Word current=mem.u32(body+actor::heading)&0xFFF;
    const Word delta=(-yaw-current)&0xFFF;
    const Word frames=mem.u32(state+0x80);
    cpu.r4=extend(frames);
    cpu.r5=delta;
    mem.put32(state+0xB4,current<<12);
    mem.put32(state+0xB8,frames);
    const int divisor=mem.s32(state+0x80);
    if(!divisor) { do_break(delta>=2048 ? 0x80041BA4 : 0x80041BE8); return; }
    const int turn=delta>=2048 ? int(delta)-4096 : int(delta);
    mem.put32(state+0xB0,Word((turn*4096)/divisor));
    const Word delay=mem.u32(state+0x88);
    mem.put32(state+local::mode,2);
    mem.put32(state+0xBC,delay);
    mem.put32(state+0xA4,u16(8));
    const Word duration=u16(10);
    const Word hold=mem.u32(state+0xA4);
    mem.put32(state+0xA8,duration);
    if(hold) mem.put32(state+0xDC,0);
    else if(duration) {
        const int total=mem.s32(state+0xC4), ticks=mem.s32(state+0xA8);
        mem.put32(state+0xDC,1);
        mem.put32(state+0xC0,0);
        mem.put32(state+0xC8,Word(total/ticks));
    } else mem.put32(state+0xDC,2);
}

void Machine::offsetFromPlayer() {
    const Address player=playerBody();
    const Word radius=u16(2);
    const Address surface=call(0x80049290,{player});
    copyVector(mem,body+actor::angles,playerBody()+actor::angles);
    const Address origin=playerBody()+actor::position;
    const Word px=mem.u32(origin), py=mem.u32(origin+4), pz=mem.u32(origin+8);
    const Address position=body+actor::position;
    mem.put32(position,px);
    mem.put32(position+4,py);
    mem.put32(position+8,pz);

    const Address motion=stack(0x390), clipped=stack(0x3A0), turn=stack(0x3B0);
    const Address matrix=stack(0x3C0), contact=stack(0x400);
    mem.put32(turn,0);
    const Word heading=mem.u32(body+actor::heading);
    mem.put32(turn+8,0);
    mem.put32(turn+4,heading);
    mem.put32(turn+4,heading+(s8(1) ? -1024u : 1024u));
    cpu.r6=extend(pz);
    call(entry::rotate,{turn,matrix});
    mem.put32(turn,0);
    mem.put32(turn+4,0);
    mem.put32(turn+8,-radius<<12);
    call(entry::transformRun,{matrix,turn,motion});
    copyVector(mem,clipped,motion);
    const Address mesh=mem.u32(world::floorMesh);
    mem.put32(state+0x84,radius);
    call(engine(0x8006580C),{mesh,surface,contact,position,motion,clipped,radius,0});
    const Word dx=whole(mem.u32(clipped));
    mem.put32(position,mem.u32(position)+dx);
    const Word dz=whole(mem.u32(clipped+8)), z=mem.u32(position+8);
    const Address geometry=mem.u32(world::floorMesh);
    mem.put32(position+8,z+dz);
    call(engine(0x8006654C),{geometry,mem.u32(contact),position,position,radius});
    refreshActor(body);
    mem.put32(state+local::floor,call(entry::findFloor,{mem.u32(world::floorMesh),position}));
}
} // namespace recovered::player::script
