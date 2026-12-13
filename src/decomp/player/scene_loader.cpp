#include "scene.hpp"

namespace recovered {
using namespace player;
namespace {
using namespace player::scene;

Address readRoomBlock(const Frame& frame,Address table,Word index) {
    const Address range = frame.mem.u32(table)+8*index;
    const Word start = frame.mem.u32(range), end = frame.mem.u32(range+4);
    return frame.call(readBlock,{start,end-start});
}

void loadMeterTextures(const Frame& frame) {
    const auto mem = frame.mem;
    constexpr Address names = data(0x800930A4);
    for(Word i=0; i<9; ++i) {
        const Address texture = frame.call(findTexture,{mem.u32(world::archive),names+12*i});
        const Address slot = i<8 ? data(0x80094850)+4*i : data(0x80094848);
        mem.put32(slot,texture);
    }
}

bool populateRoom(const Frame& frame,Word index) {
    const auto mem = frame.mem;
    if(!frame.call(0x8003D670)) return false;
    loadMeterTextures(frame);
    const Address start = frame.call(engine(0x800669CC),{mem.u32(geometry),entranceName});
    if(!start) return false;

    // Pass both triples as the player's initial pose. The entrance resolver
    // returns the position and orientation in two different structures.
    const Address pose = frame.sp+0x20;
    copyVector(mem,pose,start+0x28);
    frame.cpu.r3 = extend(copyVector(mem,pose+12,start+0x10));
    frame.cpu.r6 = extend(start);
    frame.call(0x8004B494,{pose});
    if(!frame.call(0x8003D814,{mem.u32(roomScript),data(0x80084A10)})) return false;

    if(!mem.u32(demo)) {
        const Address script = frame.call(0x80042608,{mem.u32(data(0x800C1548)),roomName});
        mem.put32(data(0x80094800),script);
        if(script) frame.call(0x800424EC,{script,0,roomStates+stateSize*index,0,0,0,0});
    }
    frame.call(release,{mem.u32(roomScript)});
    const Address layer = mem.u32(layers[2]);
    mem.put32(roomScript,0);
    const Address table = frame.call(engine(0x8005CFA8),{layer});
    mem.put32(layerIndex,table);
    return table!=0;
}
} // namespace

void bind_font_textures(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::ra});
    const Address families[] = {data(0x8009307C),data(0x80093084),data(0x80093090),data(0x80093098)};
    const Address bindings[] = {data(0x80084F30),data(0x800856B4),data(0x80085E38),data(0x800865BC)};
    for(unsigned i=0; i<4; ++i) {
        const auto texture = frame.call(findTexture,{frame.mem.u32(world::archive),families[i]});
        frame.mem.put32(bindings[i],texture);
        if(!texture) { ctx->r2=0; return; }
    }
    ctx->r2=1;
}

void reset_room_runtime(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x30,0x28,{Frame::ra});
    const auto mem = frame.mem;
    frame.call(engine(0x80077BB0));
    frame.call(engine(0x80068CC8),{Word(ctx->r3)});
    frame.call(engine(0x800636C0),{mem.u32(world::floorMesh)});
    const Address mesh = mem.u32(world::floorMesh);
    mem.put32(data(0x800B3238),4096);
    mem.put32(data(0x800C0664),4096);
    mem.put32(frame.sp+0x10,480);
    mem.put32(frame.sp+0x14,240);
    mem.put32(frameNumber,0);
    mem.put32(data(0x800B2DE0),0);
    for(Address layer:layers) mem.put32(layer,0);
    mem.put32(layerIndex,0);
    for(Address field:{data(0x800BAF84),data(0x800BAF90),data(0x800C1568),data(0x800BB110)})
        mem.put32(field,0);
    mem.put32(frame.sp+0x18,0);
    mem.put32(frame.sp+0x1C,0);
    mem.put32(frame.sp+0x20,world::projection);
    mem.put32(geometry,mesh);
    frame.call(entry::project,{0x2AA,0x1555,50,4096});
    for(unsigned i=0; i<18; ++i) mem.put32(data(0x800BBA54)-4*i,0);
    mem.put32(events,0);
    ctx->r3=extend(-1u);
    const Address preview = frame.call(0x80047A8C);
    mem.put32(data(0x800B3228),preview);
    if(preview) frame.call(0x8003D5C4);
    ctx->r2=preview!=0;
}

void release_room_actors(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::ra});
    const auto mem = frame.mem;
    if(const Address table = mem.u32(layerIndex)) {
        frame.call(engine(0x8005CF24),{table});
        mem.put32(layerIndex,0);
    }
    for(Address layer:layers) frame.call(engine(0x8005B2D0),{layer});
    mem.put32(world::activeCamera,0);
    ctx->r3=1;
    ctx->r2=extend(world::activeCamera+4);
}

void spawn_room_actors(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x40,0x18,{Frame::s7,Frame::ra,Frame::fp,Frame::s6,Frame::s5,
                                          Frame::s4,Frame::s3,Frame::s2,Frame::s1,Frame::s0});
    const auto mem = frame.mem;
    const Spawns list(mem,Word(ctx->r4));
    const Address factories = Word(ctx->r5);
    const auto chapter = Episode::current(mem);
    const Word count = mem.u32(list.header);
    const Word index = mem.u32(room);
    const Address starts = mem.u32(chapter.pickupStarts());
    mem.put32(data(0x800BB978),3);
    Word nextPickup = mem.u32(starts+4*index);
    ctx->r3 = extend(starts+4*index);
    ctx->r6 = extend(list.header);
    for(Word i=0; i<count; ++i) {
        const Address row = list.record(i);
        if(mem.u32(row+Spawns::type)==Spawns::pickup)
            mem.put32(row+Spawns::pickupNumber,nextPickup++);
        if(!frame.call(entry::findModel,{mem.u32(world::archive),row})) continue;
        const Address build = mem.u32(factories+4*mem.u32(row+Spawns::type));
        frame.call(build,{row});
    }
    ctx->r2=1;
}

void populate_room(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x48,0x40,{Frame::s0,Frame::ra});
    ctx->r2=populateRoom(frame,Word(ctx->r4));
}

void index_episode_pickups(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x30,0x20,{Frame::ra,Frame::s1,Frame::s0});
    const auto mem = frame.mem;
    Word total=0, chapter=mem.u32(episode);
    for(Word i=0; i<mem.u32(Episode(chapter).rooms()); ++i) {
        const Address script = readRoomBlock(frame,Episode(chapter).scripts(),i);
        mem.put32(roomScript,script);
        ctx->r5=extend(script);
        ctx->r6=0;
        if(script) {
            const Spawns list(mem,script);
            const Address starts = mem.u32(Episode::current(mem).pickupStarts());
            const Word count = mem.u32(list.header);
            mem.put32(starts+4*i,total);
            for(Word j=0; j<count; ++j)
                if(mem.u32(list.record(j)+Spawns::type)==Spawns::pickup) ++total;
            ctx->r5=extend(list.record(count));
            ctx->r6=extend(count);
            frame.call(release,{mem.u32(roomScript)});
            mem.put32(roomScript,0);
        }
        chapter=mem.u32(episode);
    }
    ctx->r3 = extend(chapter);
    ctx->r2 = frame.call(0x8003F44C,{total})!=0;
}

void load_room_blocks(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::ra,Frame::s0});
    const auto mem = frame.mem;
    const Word index = Word(ctx->r4);
    const auto current = [&] {
        const Word chapter=mem.u32(episode);
        ctx->r3=extend(chapter);
        return Episode(chapter);
    };
    const Address mesh = readRoomBlock(frame,current().meshes(),index);
    mem.put32(world::floorMesh,mesh);
    if(!mesh) { ctx->r2=0; return; }
    const Address script = readRoomBlock(frame,current().scripts(),index);
    mem.put32(roomScript,script);
    if(!script) frame.call(release,{mem.u32(world::floorMesh)});
    ctx->r2=script!=0;
}

void release_room_blocks(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::ra});
    for(Address slot:{roomScript,world::floorMesh}) {
        if(const Address block = frame.mem.u32(slot)) {
            frame.call(release,{block});
            frame.mem.put32(slot,0);
        }
    }
}

void enter_room(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::ra});
    frame.mem.put32(room,Word(ctx->r4));
    if(!frame.call(0x8003DCE0)) { ctx->r2=0; return; }
    const bool ok=frame.call(0x8003D950,{frame.mem.u32(room)})!=0;
    if(!ok) frame.call(0x8003DD98);
    ctx->r2=ok;
}
} // namespace recovered
