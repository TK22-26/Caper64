#include "scene.hpp"

namespace recovered {
using namespace player;
namespace {
using namespace player::scene;
constexpr Address saveArea = data(0x800C0940);
constexpr Address flags = data(0x80094880), progress = data(0x8009488C), inventory = data(0x80094874);
constexpr Address tailHeader = data(0x800C0B44), tailBytes = data(0x800B32B0), tailData = data(0x800B58FC);
constexpr Address fxVolume = data(0x80086E7C), musicVolume = data(0x80086E80);
constexpr Address copyName = revision(0x8007FA30,0x8007FA90);

enum class Direction { save, restore };
struct Transfer {
    const Frame& frame;
    Direction direction;

    void block(Address live,Address saved,Word size) const {
        if(direction==Direction::save) frame.call(copy,{live,saved,size});
        else frame.call(copy,{saved,live,size});
    }
    void name(Address live,Address saved) const {
        // The string function uses destination first, unlike the block copy.
        if(direction==Direction::save) frame.call(copyName,{saved,live});
        else frame.call(copyName,{live,saved});
    }

    // The packed save has a fixed header followed by one bit per collectible
    // and a second block whose length is supplied by the episode.
    void packed() const {
        const auto mem = frame.mem;
        block(episode,saveArea,4);
        const Address seconds = frame.sp+0x10;
        if(direction==Direction::save) {
            const Word ticks = mem.u32(elapsed);
            frame.cpu.r3 = extend(ticks);
            frame.cpu.r7 = extend(Word((uint64_t(ticks)*0x88888889u)>>32));
            mem.put32(seconds,ticks/60);
        }
        block(seconds,saveArea+4,4);
        if(direction==Direction::restore) {
            const Word time = mem.u32(seconds);
            frame.cpu.r3 = extend(time);
            mem.put32(elapsed,60*time);
        }
        block(world::controlStyle,saveArea+8,4);
        block(fxVolume,saveArea+12,4);
        block(musicVolume,saveArea+16,4);
        if(direction==Direction::restore) {
            frame.call(engine(0x80069B64),{2,327*mem.u32(musicVolume)});
            frame.call(engine(0x80069B64),{1,327*mem.u32(fxVolume)});
        }
        block(world::courage,saveArea+0x14,4);
        block(roomName,saveArea+0x18,16);
        block(entranceName,saveArea+0x28,16);
        block(flags,saveArea+0x38,8);
        block(mem.u32(progress),saveArea+0x40,16);
        block(mem.u32(inventory),saveArea+0x50,32);
        block(pickupBytes,saveArea+0x70,4);
        block(mem.u32(pickupBits),saveArea+0x74,mem.u32(pickupBytes));
        const Address tail = saveArea+0x74+mem.u32(pickupBytes);
        block(tailHeader,tail,4);
        block(tailBytes,tail+4,4);
        block(mem.u32(tailData),tail+8,mem.u32(tailBytes));
    }

    void checkpoint() const {
        const auto mem = frame.mem;
        constexpr Address savedCourage = data(0x800BB9B8);
        if(direction==Direction::save) mem.put32(savedCourage,mem.u32(world::courage));
        else mem.put32(world::courage,mem.u32(savedCourage));
        name(roomName,data(0x800BB960));
        name(entranceName,data(0x800C01F8));
        block(flags,flags-8,8);
        block(mem.u32(progress),mem.u32(progress-4),16);
        block(mem.u32(inventory),mem.u32(inventory-4),32);
        block(mem.u32(pickupBits),mem.u32(savedBits),mem.u32(pickupBytes));
        block(data(0x800B2DE8),data(0x800BB118),stateSize);
        block(roomStates,data(0x800C1580),roomCount*stateSize);
        frame.call(direction==Direction::save ? 0x80047B00 : 0x80047B4C);
        if(direction==Direction::restore) frame.call(0x8003DE4C);
    }
};

struct PickupBit {
    Address byte;
    Word mask;
    PickupBit(Memory mem,Word n) : byte(mem.u32(pickupBits)+n/8), mask(1u<<(n%8)) {}
};
} // namespace

void read_save_episode(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::ra});
    frame.call(copy,{saveArea,episode,4});
}

void unpack_episode_save(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x28,0x18,{Frame::s0,Frame::ra,Frame::s1});
    Transfer{frame,Direction::restore}.packed();
    frame.call(0x8003DE4C);
}

void pack_episode_save(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x28,0x18,{Frame::ra,Frame::s1,Frame::s0});
    frame.call(0x8003F1EC);
    Transfer{frame,Direction::save}.packed();
    ctx->r2=extend(saveArea);
}

void episode_save_size(uint8_t* ram,recomp_context* ctx) {
    Memory mem{ram,__func__};
    const Word bytes = mem.u32(pickupBytes), tail = mem.u32(tailBytes);
    ctx->r2=extend(0x7C+bytes+tail);
    ctx->r3=extend(tail);
}

void save_episode_checkpoint(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::ra});
    Transfer{frame,Direction::save}.checkpoint();
}

void restore_episode_checkpoint(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::ra});
    Transfer{frame,Direction::restore}.checkpoint();
}

void pickup_available(uint8_t* ram,recomp_context* ctx) {
    Memory mem{ram,__func__};
    const PickupBit bit(mem,Word(ctx->r4));
    ctx->r2=(mem.u8(bit.byte)&bit.mask)==0;
    ctx->r3=bit.mask;
}

void mark_pickup_collected(uint8_t* ram,recomp_context* ctx) {
    Memory mem{ram,__func__};
    const PickupBit bit(mem,Word(ctx->r4));
    const Word updated=mem.u8(bit.byte)|bit.mask;
    mem.put8(bit.byte,uint8_t(updated));
    ctx->r2=bit.mask;
    ctx->r3=updated;
}

void release_pickup_bits(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::ra});
    frame.call(release,{frame.mem.u32(savedBits)});
    frame.call(release,{frame.mem.u32(pickupBits)});
}

void allocate_pickup_bits(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::ra});
    const Word bytes = (Word(ctx->r4)+7)/8;
    frame.mem.put32(pickupBytes,bytes);
    const Address live = frame.call(allocate,{bytes});
    frame.mem.put32(pickupBits,live);
    if(!live) { ctx->r2=0; return; }
    const Address saved = frame.call(allocate,{frame.mem.u32(pickupBytes)});
    frame.mem.put32(savedBits,saved);
    ctx->r2=saved!=0;
}
} // namespace recovered
