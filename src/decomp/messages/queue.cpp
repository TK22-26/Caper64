#include "bridge.hpp"
#include <array>

namespace recovered {
namespace {
constexpr auto suspendThread = revision(0x8007c02c,0x8007c08c);
constexpr auto popThread = revision(0x8007c17c,0x8007c1dc);
constexpr auto startThread = revision(0x80077a00,0x80077a50);
constexpr auto disableInterrupts = revision(0x8007c320,0x8007c380);
constexpr auto restoreInterrupts = revision(0x8007c390,0x8007c3f0);
constexpr auto createQueue = revision(0x80076560,0x800765b0);
constexpr auto send = revision(0x80076800,0x80076850);
constexpr auto receive = revision(0x800766d0,0x80076720);
constexpr auto serialLock = revision(0x800c1550,0x800c15b0);
constexpr auto serialSlot = revision(0x800b1ab0,0x800b1b10);
constexpr auto serialReady = revision(0x80090960,0x800909c0);

// Preserve the guest frame because a blocking send or receive can switch
// to another host fiber. The queue storage and cursor stay in guest RAM.
struct Frame {
    Memory mem;
    recomp_context& cpu;
    uint32_t base, size;
    const std::array<gpr*,6> saved;
    Frame(uint8_t* ram,recomp_context* c,uint32_t bytes,const char* source)
      :mem{ram,source},cpu(*c),base(uint32_t(c->r29)-bytes),size(bytes),
       saved{&c->r16,&c->r17,&c->r18,&c->r19,&c->r20,&c->r21} {
        c->r29=extend(base);
    }
    void save(unsigned i) { mem.put32(base+16+4*i,*saved[i]); }
    void saveReturn(unsigned offset) { mem.put32(base+offset,cpu.r31); }
    void restore(unsigned count,unsigned raOffset) {
        cpu.r31=extend(mem.u32(base+raOffset));
        while (count) {
            --count;
            *saved[count]=extend(mem.u32(base+16+4*count));
        }
        cpu.r29=extend(base+size);
    }
    void call(uint32_t target) { invoke(target,mem.ram,&cpu); }
    void call(uint32_t target,uint32_t a) {
        cpu.r4=extend(a);
        call(target);
    }
    void call(uint32_t target,uint32_t a,uint32_t b,uint32_t c) {
        cpu.r5=extend(b); cpu.r6=extend(c);
        call(target,a);
    }
};
struct Queue {
    Frame& frame;
    uint32_t base;
    enum : uint32_t { readers=0, writers=4, count=8, first=12, capacity=16, slots=20 };
    uint32_t load(unsigned field) const { return frame.mem.u32(base+field); }
    void store(unsigned field,uint32_t value) const { frame.mem.put32(base+field,value); }
    void wait(unsigned list) const {
        const auto thread=frame.mem.u32(BOOT_RUNNING_THREAD);
        frame.mem.put16(thread+16,8);
        frame.call(suspendThread,base+list);
    }
    void notify(unsigned list,uint32_t firstThread) const {
        if (frame.mem.u32(firstThread)) {
            frame.call(popThread,base+list);
            frame.call(startThread,frame.cpu.r2);
        }
    }
};

void post(uint8_t* ram,recomp_context* c,bool front) {
    Frame frame(ram,c,48,__func__);
    frame.save(0); frame.save(5); frame.save(2);
    frame.saveReturn(40); frame.save(4); frame.save(3); frame.save(1);
    const Queue q{frame,uint32_t(c->r4)};
    const uint32_t message=c->r5, blocking=c->r6;
    c->r16=extend(q.base); c->r21=extend(message); c->r18=extend(blocking);
    frame.call(disableInterrupts);
    const uint32_t interrupts=c->r2;
    c->r17=extend(interrupts);
    const int32_t used=q.load(Queue::count);
    const int32_t limit=q.load(Queue::capacity);
    c->r3=used<limit;
    bool available=used<limit;
    while (!available && blocking==1) {
        c->r20=1; c->r19=8;
        q.wait(Queue::writers);
        const int32_t now=q.load(Queue::count);
        const int32_t size=q.load(Queue::capacity);
        available=now<size;
        c->r3=extend(size);
    }
    if (available) {
        const auto head=q.load(Queue::first);
        uint32_t position;
        if (front) {
            const auto size=q.load(Queue::capacity);
            position=(head+size-1)%size;
        } else {
            const auto filled=q.load(Queue::count);
            position=(head+filled)%q.load(Queue::capacity);
        }
        const auto base=q.load(Queue::slots);
        if (front) q.store(Queue::first,position);
        frame.mem.put32(base+4*position,message);
        const auto total=q.load(Queue::count);
        const auto reader=q.load(Queue::readers);
        c->r3=extend(reader);
        q.store(Queue::count,total+1);
        q.notify(Queue::readers,reader);
    }
    frame.call(restoreInterrupts,interrupts);
    c->r2=available ? 0 : extend(-1u);
    frame.restore(6,40);
}
} // namespace

void send_message(uint8_t* ram,recomp_context* c) { post(ram,c,false); }
void jam_message(uint8_t* ram,recomp_context* c) { post(ram,c,true); }

void receive_message(uint8_t* ram,recomp_context* c) {
    Frame frame(ram,c,40,__func__);
    frame.save(0); frame.save(4); frame.save(1); frame.saveReturn(36); frame.save(3); frame.save(2);
    const Queue q{frame,uint32_t(c->r4)};
    const uint32_t destination=c->r5;
    const bool blocking=c->r6!=0;
    c->r16=extend(q.base); c->r20=extend(destination); c->r17=extend(c->r6);
    frame.call(disableInterrupts);
    const uint32_t interrupts=c->r2;
    c->r18=extend(interrupts);
    uint32_t used=q.load(Queue::count);
    c->r3=extend(used);
    while (!used && blocking) {
        c->r19=8;
        q.wait(Queue::readers);
        used=q.load(Queue::count);
    }
    if (used) {
        if (destination) {
            const auto index=q.load(Queue::first);
            const auto data=q.load(Queue::slots);
            frame.mem.put32(destination,frame.mem.u32(data+index*4));
        }
        const auto index=q.load(Queue::first);
        const auto next=(index+1)%q.load(Queue::capacity);
        const auto count=q.load(Queue::count);
        const auto writer=q.load(Queue::writers);
        c->r3=extend(writer);
        q.store(Queue::count,count-1);
        q.store(Queue::first,next);
        q.notify(Queue::writers,writer);
    }
    frame.call(restoreInterrupts,interrupts);
    c->r2=used?0:extend(-1u);
    frame.restore(5,36);
}

void register_event(uint8_t* ram,recomp_context* c) {
    Frame frame(ram,c,40,__func__);
    frame.save(0); frame.save(1); frame.save(2); frame.saveReturn(32); frame.save(3);
    const uint32_t event=c->r4, queue=c->r5, message=c->r6;
    frame.call(disableInterrupts);
    const uint32_t interrupts=c->r2, entry=BOOT_EVENT_TABLE+8*event;
    c->r3=extend(entry);
    frame.mem.put32(entry,queue);
    frame.mem.put32(entry+4,message);
    if (event==14) {
        constexpr auto pending=revision(0x80091b6c,0x80091bcc);
        constexpr auto sent=revision(0x80090940,0x800909a0);
        if (frame.mem.u32(pending) && !frame.mem.u32(sent)) frame.call(send,queue,message,0);
        frame.mem.put32(sent,1);
    }
    frame.call(restoreInterrupts,interrupts);
    frame.restore(4,32);
}

static void init_serial_queue(Frame& f) {
    f.mem.put32(serialReady,1);
    f.call(createQueue,serialLock,serialSlot,1);
    f.call(send,serialLock,0,0);
}
void create_serial_lock(uint8_t* ram,recomp_context* c) {
    Frame f(ram,c,24,__func__);
    f.save(0); f.saveReturn(20);
    c->r16=extend(serialLock);
    init_serial_queue(f);
    f.restore(1,20);
}
void acquire_serial_lock(uint8_t* ram,recomp_context* c) {
    Frame f(ram,c,32,__func__);
    const bool ready=f.mem.u32(serialReady)!=0;
    f.saveReturn(24);
    if (!ready) init_serial_queue(f);
    f.call(receive,serialLock,f.base+16,1);
    f.restore(0,24);
}
void release_serial_lock(uint8_t* ram,recomp_context* c) {
    Frame f(ram,c,24,__func__);
    f.saveReturn(16);
    f.call(send,serialLock,0,0);
    f.restore(0,16);
}
} // namespace recovered
