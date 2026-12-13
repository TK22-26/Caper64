#include "kernel.hpp"

namespace recovered {
using namespace kernel;

void save_thread_context(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    constexpr auto globalMask=revision(0x80091b70,0x80091bd0);
    const auto thread=m.u32(running);
    c->r5=extend(thread);
    auto store=[&](Word offset,uint64_t value){
        scooby_memory_write(ram,extend(thread+offset),8,value,__func__);
    };
    m.put32(thread+280,cop0_status_read(c)|2);
    store(152,c->r16); store(160,c->r17);
    store(168,c->r18); store(176,c->r19);
    store(184,c->r20); store(192,c->r21);
    store(200,c->r22); store(208,c->r23);
    store(232,c->r28); store(240,c->r29);
    store(248,c->r30); store(256,c->r31);
    m.put32(thread+284,c->r31);
    if (m.u32(thread+24)) {
        m.put32(thread+300,get_cop1_cs());
        store(384,c->f20.u64); store(392,c->f22.u64);
        store(400,c->f24.u64); store(408,c->f26.u64);
        store(416,c->f28.u64); store(424,c->f30.u64);
    }
    const auto status=m.u32(thread+280);
    if (status&0xff00) m.put32(thread+280,status|(~m.u32(globalMask)&0xff00));
    auto miMask=m.u32(0xa430000c);
    if (miMask) {
        const auto disabled=(~m.u32(globalMask)>>16)&63;
        miMask|=disabled&m.u32(thread+296);
    }
    m.put32(thread+296,miMask);
    if (c->r4) invoke(enqueue,ram,c);
    invoke(dispatch,ram,c);
}

// This two-instruction entry between the queue and dispatch routines
// consists entirely of a return and its empty delay slot on both revisions.
void scheduler_empty_return(uint8_t*,recomp_context*) {}
} // namespace recovered
