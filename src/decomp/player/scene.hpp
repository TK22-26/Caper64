#pragma once
#include "player.hpp"

namespace recovered::player::scene {
constexpr Address data(Address usa10) { return revision(usa10,usa10+0x60); }
constexpr Address engine(Address usa10) { return revision(usa10,usa10+0x50); }
constexpr Address release = 0x80054D9C, allocate = 0x80054D34, copy = 0x80054B88;
constexpr Address readBlock = engine(0x80068C70), findTexture = engine(0x8005FBC8);
constexpr Address episode = data(0x800BB970), room = data(0x800BB060);
constexpr Address roomName = data(0x800C0D78), entranceName = data(0x800BAFC8);
constexpr Address roomScript = data(0x800BAFB0), geometry = data(0x800B7900);
constexpr Address layers[] = {data(0x800C01DC),world::actorList,data(0x800C020C),data(0x800BAFD8)};
constexpr Address layerIndex = data(0x800B2F90);
constexpr Address roomStates = data(0x800B9920);
constexpr Word stateSize = 0x128, roomCount = 19;
constexpr Address demo = data(0x800BB468), exitEpisode = data(0x800BBAAC);
constexpr Address finishRoom = data(0x800BFD48), retryRoom = data(0x800BB988);
constexpr Address screenMode = data(0x800BAFB4);
constexpr Address frameNumber = data(0x800C0270), elapsed = data(0x800BBA08);
constexpr Address events = data(0x800BFB28);
constexpr Address pickupBits = data(0x80094894), savedBits = data(0x80094890);
constexpr Address pickupBytes = data(0x80094898);

struct Episode {
    Address base;
    explicit Episode(Word index) : base(data(0x80086B68)+20*index) {}
    static Episode current(Memory mem) { return Episode(mem.u32(episode)); }
    Address scripts() const { return base; }
    Address meshes() const { return base+4; }
    Address pickupStarts() const { return base+8; }
    Address rooms() const { return base+12; }
    Address names() const { return base+16; }
};

struct Spawns {
    Address header;
    Spawns(Memory mem,Address script) : header(script+0x14+12*mem.u32(script)) {}
    Address record(Word index) const { return header+4+0xF8*index; }
    static constexpr Word type = 0x30, pickupNumber = 0x38, pickup = 2;
};
} // namespace recovered::player::scene
