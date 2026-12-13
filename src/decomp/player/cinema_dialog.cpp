#include "cinema.hpp"
#include "script.hpp"

namespace recovered::player::cinema {
void Track::dialogue(bool listClues) {
    constexpr Address message=data(0x800BB490), buffer=data(0x800948A0);
    constexpr Address newline=data(0x800933D0), append=revision(0x8007F870,0x8007F8D0);
    const Address style=pc();
    // The color and placement fields use the same script layout for a
    // speech bubble and for the list assembled from the current inventory.
    constexpr Address channels[]{
        data(0x800B7908),data(0x800C0B41),data(0x800B5811),data(0x800BB698),
        data(0x800BB044),data(0x800B2F94),data(0x800BB090),data(0x800B5810)
    };
    for(unsigned i:{0u,1u,2u,7u,3u,4u,5u,6u})
        mem.put8(channels[i],mem.u8(style+(i==7 ? 9 : i+1)));
    mem.put32(data(0x800BAFBC),mem.u8(style+8));
    const Address layout=pc();
    const Word flags=mem.u8(style+10), y=Word(mem.s16(layout+14));
    mem.put32(data(0x800BFB2C),flags);
    const Word x=Word(mem.s16(layout+12)), left=Word(mem.s16(layout+16));
    const Word top=Word(mem.s16(layout+18)), width=Word(mem.s16(layout+20)), height=Word(mem.s16(layout+22));
    mem.put32(data(0x800B2F6C),y);
    mem.put32(data(0x800BFAC4),left);
    mem.put32(data(0x800BAF7C),top);
    mem.put32(data(0x800B2F98),width);
    mem.put32(data(0x800BFB38),x);
    mem.put32(data(0x800BFB30),height);
    const Address record=pc(), key=name(record+24);
    cpu.r6=extend(y);
    cpu.r7=extend(x);
    const Address portrait=call(scene::findTexture,{mem.u32(world::archive),record+40});
    const Address bank=mem.u32(data(0x800C026C));
    mem.put32(data(0x800BB984),portrait);
    const Address text=call(0x80042608,{bank,key});
    if(!listClues) mem.put32(message,text);
    if(!text) return;
    if(listClues) {
        call(script::copyString,{buffer,text});
        call(append,{buffer,newline});
        bool any=false;
        for(int i=0;i<mem.s32(script::inventorySize);++i) {
            const Word item=mem.u8(mem.u32(script::inventory)+Word(i));
            cpu.r4=item;
            cpu.r3=(item>>4)==2 || (item>>4)==3;
            if(!cpu.r3) continue;
            cpu.r5=16*Word(i);
            if((item&15)!=2) continue;
            const Address label=mem.u32(data(0x800BFAC8))+16*Word(i);
            const Address clue=call(0x80042608,{mem.u32(data(0x800B33EC)),label});
            if(!clue) continue;
            call(append,{buffer,clue});
            call(append,{buffer,newline});
            any=true;
        }
        if(!any) return;
        mem.put32(message,buffer);
    }
    call(0x8003BE30);
    wait(Phase::dialogue);
    mem.put32(scene::screenMode,3);
}

void Track::song() {
    const Address spec=pc();
    const Address music=mem.u32(script::activeSong);
    const Word id=Word(mem.s8(spec+1));
    if(music) {
        call(0x80039FBC,{music,mem.u32(script::songHandle),0});
        mem.put32(script::activeSong,0);
        mem.put32(script::songHandle,0);
        mem.put32(script::songNumber,Word(-1));
    }
    const Address range=data(0x800865D0)+8*id;
    const Word length=mem.u32(range+4)-mem.u32(range);
    const Address buffer=call(0x80054CF0,{length});
    mem.put32(script::activeSong,buffer);
    cpu.r5=extend(buffer);
    if(buffer) {
        const Address start=mem.u32(range);
        call(0x80054A40,{start,buffer,mem.u32(range+4)-start});
        call(0x8003A150,{mem.u32(script::activeSong),script::songHandle});
        mem.put32(script::songHandle,0);
        mem.put32(script::songNumber,id);
    }
}
} // namespace recovered::player::cinema
