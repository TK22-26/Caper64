#include "kernel.hpp"

namespace recovered {
using namespace kernel;
namespace {
constexpr Word stopped=1, ready=2, waiting=8;
void preempt(Frame& f) {
    auto& c=f.cpu;
    c.r4=extend(f.u32(running));
    if (!c.r4) {
        f.call(dispatch);
        return;
    }
    const auto first=f.u32(runQueue);
    const auto priority=f.s32(c.r4+4);
    c.r3=priority<f.s32(first+4);
    c.r2=ready;
    if (c.r3) {
        f.put16(c.r4+16,ready);
        c.r4=extend(runQueue);
        f.call(saveThread);
    }
}

void framebuffer(uint8_t* ram,recomp_context* c,Word slot) {
    Frame f(ram,c,24,__func__);
    f.push(1);
    f.call(disableIrq);
    c->r3=extend(f.u32(slot));
    c->r16=extend(f.u32(c->r3+4));
    c->r4=c->r2;
    f.call(restoreIrq);
    c->r2=c->r16;
    f.pop(1);
}
} // namespace
void current_framebuffer(uint8_t* ram,recomp_context* c) { framebuffer(ram,c,viCurrent); }
void pending_framebuffer(uint8_t* ram,recomp_context* c) { framebuffer(ram,c,viCurrent+4); }

void initialize_thread(uint8_t* ram,recomp_context* c) {
    Frame f(ram,c,24,__func__);
    f.push(1);
    const Word thread=c->r4;
    c->r16=extend(thread);
    const gpr arg=extend(c->r7);
    const gpr stack=extend(f.u32(f.base+40));
    c->r7=stack;
    f.putPair(thread+0x100,extend(revision(0x8007c310,0x8007c370)));
    f.put32(thread+0x118,0xff03);
    f.put32(thread+0x128,0x3f);
    f.put32(thread+20,c->r5);
    f.put32(thread,0);
    f.put32(thread+8,0);
    f.put32(thread+0x11c,c->r6);
    f.putPair(thread+0x38,arg);
    c->r4=0x01000800;
    f.put32(thread+0x12c,c->r4);
    f.put32(thread+24,0);
    f.put16(thread+16,stopped);
    f.put16(thread+18,0);
    f.put32(thread+4,f.u32(f.base+44));
    f.putPair(thread+0xf0,stack-16);
    f.call(disableIrq);
    c->r3=extend(f.u32(allThreads));
    c->r4=c->r2;
    f.put32(allThreads,thread);
    f.put32(thread+12,c->r3);
    f.call(restoreIrq);
    f.pop(1);
}
void get_thread_priority(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    if (!c->r4) c->r4=extend(m.u32(running));
    c->r2=extend(m.u32(c->r4+4));
}
void detach_thread(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    c->r2=extend(m.u32(c->r4));
    while (c->r2) {
        if (c->r2==c->r5) {
            c->r2=extend(m.u32(c->r2));
            m.put32(c->r4,c->r2);
            return;
        }
        c->r4=c->r2;
        c->r2=extend(m.u32(c->r4));
    }
}
void set_thread_priority(uint8_t* ram,recomp_context* c) {
    Frame f(ram,c,32,__func__);
    f.push(3);
    c->r16=c->r4; c->r17=c->r5;
    f.call(disableIrq);
    c->r18=c->r2;
    if (!c->r16) c->r16=extend(f.u32(running));
    const Word thread=c->r16;
    c->r2=extend(f.u32(thread+4));
    if (c->r2!=c->r17) {
        const auto active=f.u32(running);
        f.put32(thread+4,c->r17);
        if (thread!=active && f.u16(thread+16)!=stopped) {
            c->r4=extend(f.u32(thread+8)); c->r5=c->r16;
            f.call(revision(0x80077b20,0x80077b70));
            c->r4=extend(f.u32(thread+8)); c->r5=c->r16;
            f.call(enqueue);
        }
        preempt(f);
    }
    c->r4=c->r18;
    f.call(restoreIrq);
    f.pop(3);
}
void start_thread(uint8_t* ram,recomp_context* c) {
    Frame f(ram,c,32,__func__);
    f.push(3);
    const Word thread=c->r4;
    c->r16=c->r4;
    f.call(disableIrq);
    c->r3=f.u16(thread+16);
    c->r18=c->r2;
    if (c->r3==stopped || c->r3==waiting) {
        const Word queue=c->r3==stopped ? f.u32(thread+8) : 0;
        c->r5=c->r16;
        if (queue && queue!=runQueue) {
            c->r17=extend(runQueue);
            c->r4=extend(f.u32(thread+8));
            f.put16(thread+16,waiting);
            f.call(enqueue);
            c->r4=extend(f.u32(thread+8));
            f.call(revision(0x8007c17c,0x8007c1dc));
            c->r5=c->r2;
        } else f.put16(thread+16,ready);
        c->r4=extend(runQueue);
        f.call(enqueue);
    }
    preempt(f);
    c->r4=c->r18;
    f.call(restoreIrq);
    f.pop(3);
}
void yield_running_thread(uint8_t* ram,recomp_context* c) {
    Frame f(ram,c,24,__func__);
    f.push(1);
    f.call(disableIrq);
    c->r3=extend(f.u32(running));
    c->r4=extend(runQueue);
    c->r5=ready;
    c->r16=c->r2;
    f.put16(c->r3+16,ready);
    f.call(saveThread);
    c->r4=c->r16;
    f.call(restoreIrq);
    f.pop(1);
}
} // namespace recovered
