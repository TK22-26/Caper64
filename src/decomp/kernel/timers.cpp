#include "kernel.hpp"

namespace recovered {
using namespace kernel;
namespace {
constexpr Word interval=8, remaining=16, messageQueue=24, message=28;

// The hardware counter is 32-bit. Timers are 64-bit deltas between adjacent
// deadlines. Avoid reading the low word for a nonzero high word, as on N64.
bool still_pending(Frame& f,Word timer,Word elapsed) {
    auto& c=f.cpu;
    c.r7=extend(elapsed);
    c.r6=0;
    c.r3=extend(f.u32(timer+remaining));
    return c.r3 || f.u32(timer+remaining+4)>elapsed;
}
}

void initialize_timers(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    c->r2=extend(m.u32(timerRoot));
    c->r4=c->r5=0;
    m.put32(timeBase,0);
    m.put32(timeBase+4,0);
    m.put32(lastRetrace,0);
    m.put32(retraces,0);
    for (Word offset : {16,20,8,12,4,0,24,28})
        m.put32(c->r2+offset,offset<8 ? c->r2 : 0);
}

void read_system_time(uint8_t* ram,recomp_context* c) {
    Frame f(ram,c,40,__func__);
    f.push(5);
    f.call(disableIrq);
    c->r20=c->r2;
    f.call(readCount);
    c->r3=extend(f.u32(lastRetrace));
    const Word delta=Word(c->r2)-Word(c->r3);
    const auto baseTime=f.pair(timeBase);
    c->r18=extend(baseTime>>32);
    c->r19=extend(baseTime);
    c->r16=extend(delta);
    c->r4=c->r20;
    f.call(restoreIrq);
    const auto now=baseTime+delta;
    c->r3=extend(now);
    c->r4=Word(now)<delta;
    c->r2=extend(now>>32);
    f.pop(5);
}

void arm_timer_compare(uint8_t* ram,recomp_context* c) {
    Frame f(ram,c,40,__func__);
    f.save(32,c->r19); f.save(28,c->r18);
    f.save(36,c->r31); f.save(24,c->r16);
    c->r18=c->r4; c->r19=c->r5;
    if (!c->r18 && Word(c->r19)<468) c->r19=468;
    f.call(disableIrq);
    c->r16=c->r2;
    f.call(readCount);
    f.put32(lastCompare,c->r2);
    c->r5=c->r2;
    c->r4=extend(c->r19+c->r5);
    f.call(setCompare);
    c->r4=c->r16;
    f.call(restoreIrq);
    f.load(36,c->r31); f.load(32,c->r19);
    f.load(28,c->r18); f.load(24,c->r16);
    c->r29=extend(f.base+40);
}

void insert_timer(uint8_t* ram,recomp_context* c) {
    Frame f(ram,c,32,__func__);
    f.push(3);
    const Word timer=c->r4;
    c->r18=c->r4;
    f.call(disableIrq);
    c->r7=c->r2;
    Word head=f.u32(timerRoot);
    Word next=f.u32(head);
    auto delay=f.pair(timer+remaining);
    while (next!=head) {
        const Word high=f.u32(next+remaining);
        if (high>Word(delay>>32) ||
            (high==Word(delay>>32) && f.u32(next+remaining+4)>=Word(delay))) break;
        const auto segment=f.pair(next+remaining);
        c->r5=Word(delay)<Word(segment);
        delay-=segment;
        next=f.u32(next);
        head=f.u32(timerRoot);
    }
    c->r16=extend(delay>>32); c->r17=extend(delay);
    c->r6=extend(next);
    head=f.u32(timerRoot);
    f.putPair(timer+remaining,delay);
    if (next!=head) f.putPair(next+remaining,f.pair(next+remaining)-delay);
    f.put32(timer,next);
    f.put32(timer+4,f.u32(next+4));
    f.put32(f.u32(next+4),timer);
    f.put32(next+4,timer);
    c->r4=c->r7;
    f.call(restoreIrq);
    c->r2=c->r16; c->r3=c->r17;
    f.pop(3);
}

void schedule_timer(uint8_t* ram,recomp_context* c) {
    Frame f(ram,c,32,__func__);
    const auto repeat=f.pair(f.base+48);
    f.push(3);
    const Word timer=c->r4;
    c->r16=c->r4;
    f.putPair(timer,0);
    f.put32(timer+remaining,c->r6);
    f.put32(timer+remaining+4,c->r7);
    f.putPair(timer+interval,repeat);
    c->r4=extend(f.u32(f.base+56)); c->r5=extend(f.u32(f.base+60));
    if (!c->r6 && !c->r7) f.putPair(timer+remaining,repeat);
    f.put32(timer+messageQueue,c->r4);
    f.put32(timer+message,c->r5);
    f.call(disableIrq);
    c->r18=c->r2;
    const Word head=f.u32(timerRoot), first=f.u32(head);
    c->r3=extend(head);
    c->r4=extend(first);
    if (first!=head) {
        c->r17=c->r4;
        f.call(readCount);
        const Word elapsed=Word(c->r2)-f.u32(lastCompare);
        const auto left=still_pending(f,first,elapsed)?f.pair(first+remaining)-elapsed:1;
        c->r2=extend(left>>32); c->r3=extend(left);
        f.putPair(first+remaining,left);
    }
    c->r4=c->r16;
    f.call(insertTimer);
    const auto earliest=f.u32(f.u32(timerRoot));
    c->r2=extend(earliest);
    c->r4=extend(f.u32(earliest+remaining));
    c->r5=extend(f.u32(earliest+remaining+4));
    f.call(armCompare);
    c->r4=c->r18;
    f.call(restoreIrq);
    c->r2=0;
    f.pop(3);
}

void service_timer_interrupt(uint8_t* ram,recomp_context* c) {
    Frame f(ram,c,24,__func__);
    c->r3=extend(f.u32(timerRoot));
    f.push(1);
    c->r2=extend(f.u32(c->r3));
    if (c->r2!=c->r3) {
        for (;;) {
            c->r2=extend(f.u32(timerRoot));
            const Word timer=f.u32(c->r2);
            c->r16=extend(timer);
            if (c->r16==c->r2) {
                c->r4=0;
                f.call(setCompare);
                f.put32(lastCompare,0);
                break;
            }
            f.call(readCount);
            const Word elapsed=Word(c->r2)-f.u32(lastCompare);
            f.put32(lastCompare,c->r2);
            if (still_pending(f,timer,elapsed)) {
                const auto delay=f.pair(timer+remaining)-elapsed;
                c->r4=extend(delay>>32); c->r5=extend(delay);
                f.putPair(timer+remaining,delay);
                f.call(armCompare);
                break;
            }
            c->r3=extend(f.u32(timer+4));
            c->r2=extend(f.u32(timer));
            f.put32(c->r3,c->r2);
            c->r3=extend(f.u32(timer));
            c->r2=extend(f.u32(timer+4));
            f.put32(c->r3+4,c->r2);
            c->r4=extend(f.u32(timer+messageQueue));
            f.putPair(timer,0);
            if (c->r4) {
                c->r5=extend(f.u32(timer+message)); c->r6=0;
                f.call(revision(0x80076800,0x80076850));
            }
            if (f.u32(timer+interval) || f.u32(timer+interval+4)) {
                const auto repeat=f.pair(timer+interval);
                c->r2=extend(repeat>>32); c->r3=extend(repeat);
                c->r4=c->r16;
                f.putPair(timer+remaining,repeat);
                f.call(insertTimer);
            }
        }
    }
    f.pop(1);
}
} // namespace recovered
