#include "bridge.hpp"

namespace recovered {
namespace {
constexpr auto readStatus = revision(0x8007d8e0,0x8007d940);
constexpr auto writeStatus = revision(0x8007d8f0,0x8007d950);
constexpr auto isBusy = revision(0x8007d8c0,0x8007d920);

void issue_command(uint8_t* ram,recomp_context* c,uint32_t command,bool wait) {
    Memory m{ram,__func__};
    const auto frame=uint32_t(c->r29)-24;
    c->r29=extend(frame);
    m.put32(frame+16,c->r31);
    if (wait) do { invoke(isBusy,ram,c); } while (c->r2);
    c->r4=command;
    invoke(writeStatus,ram,c);
    c->r31=extend(m.u32(frame+16));
    c->r29=extend(frame+24);
}
} // namespace
void resume_signal_processor(uint8_t* ram,recomp_context* c) { issue_command(ram,c,0x125,true); }
void request_task_yield(uint8_t* ram,recomp_context* c) { issue_command(ram,c,0x400,false); }
void task_yielded(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    const auto frame=uint32_t(c->r29)-24;
    c->r29=extend(frame);
    m.put32(frame+16,c->r16);
    m.put32(frame+20,c->r31);
    c->r16=extend(c->r4);
    invoke(readStatus,ram,c);
    const bool yielded=c->r2&0x100;
    if (c->r2&0x80) {
        const auto flags=uint32_t(c->r16)+4;
        const auto old=m.u32(flags);
        c->r3=extend(~2u);
        m.put32(flags,(old|uint32_t(yielded))&~2u);
    }
    c->r4=c->r2=yielded;
    c->r31=extend(m.u32(frame+20));
    c->r16=extend(m.u32(frame+16));
    c->r29=extend(frame+24);
}
} // namespace recovered
