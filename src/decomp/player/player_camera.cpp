#include "player.hpp"

namespace recovered {
using namespace player;

void default_player_contact(uint8_t*, recomp_context* ctx) {
    ctx->r2 = 0;
}

void dispatch_player_contact(uint8_t* ram, recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::ra});
    const Address body = Word(ctx->r4);
    const Address other = Word(ctx->r5);
    const Address callback = frame.mem.u32(other+actor::contact);
    ctx->r2 = extend(body);
    ctx->r3 = extend(callback);
    if(callback) frame.call(callback,{other,body});
    else frame.call(entry::defaultContact);
}

void set_player_camera(uint8_t* ram, recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x20,0x10,{Frame::s0,Frame::s1,Frame::s2,Frame::ra});
    const Address body = Word(ctx->r4);
    const Address shot = Word(ctx->r5);
    const Address view = body+actor::state+state::camera;
    ctx->r16 = extend(body);
    ctx->r17 = extend(shot);
    ctx->r18 = extend(view);

    frame.mem.put32(world::activeCamera,view);
    frame.call(revision(0x80055DDC,0x80055E2C),{view,shot+0x10,shot+0x1C,shot+0x28});
    frame.call(revision(0x80062F1C,0x80062F6C),{
        frame.mem.u32(shot+0x34),frame.mem.u32(shot+0x38),frame.mem.u32(shot+0x3C),world::projection});
    frame.call(0x80049844,{body,shot});
    frame.call(0x80039F78,{body+actor::position});
    frame.call(0x80039F9C,{view});
}

namespace {
struct FloorMove {
    const Frame& frame;
    Memory mem;
    Address body, data;
    Address velocity, cellResult;

    void sweep() const {
        frame.cpu.r3 = extend(copyVector(mem,velocity,body+actor::velocity));
        mem.put32(frame.sp+0x10,velocity);
        mem.put32(frame.sp+0x14,body+actor::velocity);
        mem.put32(frame.sp+0x18,70);
        mem.put32(frame.sp+0x1C,0);
        const Address current = mem.u32(data+state::floor);
        const Address mesh = mem.u32(world::floorMesh);
        frame.call(revision(0x8006580C,0x8006585C),{mesh,current,cellResult,body+actor::position});

        // Keep the response in Q12 for the next update. World coordinates
        // truncate each component toward zero before snapping to floor height.
        copyVector(mem,body+actor::velocity,velocity);
        mem.put32(data+state::floor,mem.u32(cellResult));
        for(Word i=0; i<12; i+=4) {
            const Address coord = body+actor::position+i;
            const Word delta = whole(mem.u32(velocity+i));
            frame.cpu.r3 = extend(delta);
            mem.put32(coord,mem.u32(coord)+delta);
        }
        const Word elevation = frame.call(revision(0x80064E78,0x80064EC8),
                                          {mem.u32(data+state::floor),body+actor::position});
        frame.cpu.r4 = extend(mem.u32(cellResult));
        mem.put32(body+actor::position+4,elevation);
    }

    void signal(Address target, int change) const {
        mem.put32(frame.sp+0x10,Word(change));
        const Word id = mem.u32(mem.u32(cellResult)+floor::id);
        mem.put32(frame.sp+0x18,0);
        mem.put32(frame.sp+0x14,id);
        if(change<0) target = mem.u32(data+state::trigger);
        frame.call(0x80042520,{target,0,0,0});
    }

    void updateTrigger() const {
        Address next = 0;
        if(frame.call(revision(0x80076480,0x800764D0))) {
            const Address table = mem.u32(revision(0x800C1548,0x800C15A8));
            next = frame.call(0x80042608,{table,mem.u32(cellResult)});
            frame.cpu.r17 = extend(next);
        }
        const Address previous = mem.u32(data+state::trigger);
        if(!next) {
            frame.cpu.r2 = extend(-1u);
            if(previous) {
                signal(previous,-1);
                mem.put32(data+state::trigger,0);
            }
        } else if(next==previous) {
            signal(next,0);
        } else {
            if(previous) signal(previous,-1);
            signal(next,1);
            mem.put32(data+state::trigger,next);
        }
    }

    void updateView() const {
        auto& cpu = frame.cpu;
        const Address cell = mem.u32(cellResult);
        cpu.r3 = extend(cell);
        cpu.r2 = extend(mem.u32(cell+floor::camera));
        if(!cpu.r2) return;
        cpu.r2 = extend(mem.u32(data+state::action));
        if(cpu.r2) return;

        mem.put32(world::activeCamera,data+state::camera);
        const Address shot = mem.u32(cell+floor::camera);
        copyVector(mem,data+state::eye,shot+0x10);
        const Address current = mem.u32(mem.u32(cellResult)+floor::camera);
        const Word yaw = Player::viewYaw(frame,current);
        const Address updated = mem.u32(cellResult);
        cpu.r3 = extend(updated);
        mem.put32(data+state::cameraYaw,yaw);
        frame.call(entry::updateCamera,{body,mem.u32(updated+floor::camera)});
    }
};
} // namespace

void move_player_on_floor(uint8_t* ram, recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x50,0x38,{Frame::s2,Frame::s0,Frame::s3,Frame::ra,Frame::s1});
    const Address body = Word(ctx->r4);
    const Address data = Word(ctx->r5);
    const bool updateCamera = Word(ctx->r6)!=0;
    ctx->r16 = extend(data);
    ctx->r17 = extend(body+actor::position);
    ctx->r18 = extend(body);
    ctx->r19 = extend(Word(ctx->r6));
    FloorMove move{frame,frame.mem,body,data,frame.sp+0x20,frame.sp+0x30};
    move.sweep();
    move.updateTrigger();
    if(updateCamera) move.updateView();
    frame.mem.put32(body+actor::transformValid,0);
}
} // namespace recovered
