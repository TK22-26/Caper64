#include "bridge.hpp"
#include <array>

namespace recovered {
namespace {
constexpr uint32_t rsp=0xa4040000, pc=0xa4080000, display=0xa4100000;
constexpr uint32_t audio=0xa4500000, cart=0xa4600000, serial=0xa4800000;
constexpr uint32_t physicalAddress=revision(0x80076190,0x800761e0);
constexpr auto error=extend(-1u);

// These wrappers run alongside code that still follows the guest ABI.
// Retain stack-visible spills and reloads across calls into the original host.
struct Frame {
    Memory mem;
    recomp_context& cpu;
    uint32_t size, base;
    Frame(uint8_t* ram, recomp_context* c, uint32_t bytes, const char* from)
        :mem{ram,from},cpu(*c),size(bytes),base(uint32_t(c->r29)-bytes) {
        cpu.r29=extend(base);
    }
    void save(unsigned offset,gpr reg) const { mem.put32(base+offset,reg); }
    gpr restore(unsigned offset) const { return extend(mem.u32(base+offset)); }
    void call(uint32_t target) const { invoke(target,mem.ram,&cpu); }
    void finish() const { cpu.r29=extend(base+size); }
};
void change_mask(uint8_t* ram,recomp_context* c,bool add) {
    Frame frame(ram,c,24,__func__);
    frame.save(16,c->r16);
    frame.save(20,c->r31);
    c->r16=extend(c->r4);
    frame.call(revision(0x8007c320,0x8007c380));
    const uint32_t previous=frame.mem.u32(BOOT_GLOBAL_MASK);
    const uint32_t mask=c->r16;
    // Reset cannot clear the always-on interrupt bits.
    const uint32_t next=add ? previous|mask : previous&(~mask|0x401);
    frame.mem.put32(BOOT_GLOBAL_MASK,next);
    c->r3=extend(next);
    c->r4=extend(c->r2);
    frame.call(revision(0x8007c390,0x8007c3f0));
    c->r31=frame.restore(20);
    c->r16=frame.restore(16);
    frame.finish();
}
void serial_access(uint8_t* ram,recomp_context* c,bool write) {
    Frame frame(ram,c,32,__func__);
    frame.save(16,c->r16);
    frame.save(20,c->r17);
    frame.save(24,c->r31);
    c->r16=extend(c->r4); c->r17=extend(c->r5);
    frame.call(revision(0x8007f500,0x8007f560));
    if (c->r2) c->r2=error;
    else {
        const uint32_t uncached=uint32_t(c->r16)|0xa0000000;
        if (write) frame.mem.put32(uncached,c->r17);
        else {
            c->r3=extend(frame.mem.u32(uncached));
            frame.mem.put32(c->r17,c->r3);
        }
        c->r2=0;
    }
    c->r31=frame.restore(24);
    c->r17=frame.restore(20);
    c->r16=frame.restore(16);
    frame.finish();
}
} // namespace

void read_cpu_status(uint8_t*,recomp_context* c) { c->r2=cop0_status_read(c); }
void set_cpu_status(uint8_t*,recomp_context* c) { cop0_status_write(c,c->r4); }
void exchange_fp_control(uint8_t*,recomp_context* c) {
    c->r2=get_cop1_cs();
    set_cop1_cs(c->r4);
}
void disable_interrupts(uint8_t* ram,recomp_context* c) {
    Memory mem{ram,__func__};
    const auto before=mem.u32(BOOT_GLOBAL_MASK)&0xff00;
    const auto status=cop0_status_read(c);
    cop0_status_write(c,status&~gpr(1));
    c->r2=status&1;
    const auto after=mem.u32(BOOT_GLOBAL_MASK)&0xff00;
    if (before!=after) {
        // Interrupt delivery can change the mask before the CPU write takes effect.
        const auto runningStatus=mem.u32(BOOT_RUNNING_THREAD+0x118);
        cop0_status_write(c,extend(runningStatus&(0xffff00fe|after)));
    }
}
void restore_interrupts(uint8_t*,recomp_context* c) {
    cop0_status_write(c,cop0_status_read(c)|c->r4);
}
void enable_interrupt_mask(uint8_t* ram,recomp_context* c) { change_mask(ram,c,true); }
void clear_interrupt_mask(uint8_t* ram,recomp_context* c) { change_mask(ram,c,false); }

void read_rsp_status(uint8_t* ram,recomp_context* c) {
    c->r2=extend(Memory{ram,__func__}.u32(rsp+16));
}
void write_rsp_status(uint8_t* ram,recomp_context* c) {
    c->r2=extend(rsp+16);
    Memory{ram,__func__}.put32(rsp+16,c->r4);
}
void set_rsp_pc(uint8_t* ram,recomp_context* c) {
    Memory mem{ram,__func__};
    if (!(mem.u32(rsp+16)&1)) { c->r2=error; return; }
    mem.put32(pc,c->r4);
    c->r2=0;
}
void reset_rsp_pc(uint8_t* ram,recomp_context* c) {
    Frame frame(ram,c,24,__func__);
    frame.save(16,c->r31);
    c->r4=0;
    frame.call(revision(0x8007d900,0x8007d960));
    c->r31=frame.restore(16);
    frame.finish();
}

void audio_queue_full(uint8_t* ram,recomp_context* c) { c->r2=Memory{ram,__func__}.s32(audio+12)<0; }
void display_list_busy(uint8_t* ram,recomp_context* c) { c->r2=bool(Memory{ram,__func__}.u32(display+12)&0x100); }
void serial_busy(uint8_t* ram,recomp_context* c) { c->r2=bool(Memory{ram,__func__}.u32(serial+24)&3); }
void rsp_transfer_busy(uint8_t* ram,recomp_context* c) { c->r2=bool(Memory{ram,__func__}.u32(rsp+16)&0x1c); }
void serial_read(uint8_t* ram,recomp_context* c) { serial_access(ram,c,false); }
void serial_write(uint8_t* ram,recomp_context* c) { serial_access(ram,c,true); }

void read_pi_timings(uint8_t* ram,recomp_context* c) {
    Memory mem{ram,__func__};
    struct Timings { uint32_t latency, pulse, page, release; };
    auto read=[&](uint32_t at) {
        return Timings{mem.u32(at),mem.u32(at+4),mem.u32(at+8),mem.u32(at+12)};
    };
    const auto a=read(cart+0x14), b=read(cart+0x24);
    mem.put8(BOOT_DOMAIN1,7);
    mem.put8(BOOT_DOMAIN2,7);
    auto store=[&](uint32_t dest,Timings t) {
        mem.put8(dest+1,t.latency);
        mem.put8(dest+4,t.pulse);
        mem.put8(dest+2,t.page);
        mem.put8(dest+3,t.release);
    };
    store(BOOT_DOMAIN1,a);
    store(BOOT_DOMAIN2,b);
    c->r2=7;
    c->r3=extend(b.page);
}

void start_rsp_transfer(uint8_t* ram,recomp_context* c) {
    Frame frame(ram,c,40,__func__);
    frame.save(24,c->r18); frame.save(16,c->r16); frame.save(20,c->r17);
    frame.save(28,c->r19); frame.save(32,c->r31);
    const uint32_t direction=c->r4, local=c->r5, buffer=c->r6, bytes=c->r7;
    frame.call(revision(0x8007d8c0,0x8007d920));
    if (c->r2) c->r2=error;
    else {
        c->r4=extend(buffer);
        frame.mem.put32(rsp,local);
        frame.call(physicalAddress);
        frame.mem.put32(rsp+4,c->r2);
        c->r3=extend(rsp+(direction?8:12));
        frame.mem.put32(c->r3,bytes-1);
        c->r2=0;
    }
    c->r31=frame.restore(32);
    c->r19=frame.restore(28); c->r18=frame.restore(24);
    c->r17=frame.restore(20); c->r16=frame.restore(16);
    frame.finish();
}
void start_pi_transfer(uint8_t* ram,recomp_context* c) {
    Frame frame(ram,c,32,__func__);
    frame.save(16,c->r16); frame.save(20,c->r17);
    frame.save(28,c->r31); frame.save(24,c->r18);
    const uint32_t direction=c->r4, offset=c->r5, bytes=c->r7;
    c->r4=extend(c->r6);
    while (frame.mem.u32(cart+16)&3) c->r3=extend(cart+16);
    frame.call(physicalAddress);
    const auto base=frame.mem.u32(0x80000308);
    frame.mem.put32(cart,c->r2);
    frame.mem.put32(cart+4,(base|offset)&0x1fffffff);
    if (direction<=1) {
        c->r3=extend(cart+(direction?8:12));
        frame.mem.put32(c->r3,bytes-1);
        c->r2=0;
    } else {
        c->r3=extend(cart);
        c->r2=error;
    }
    c->r31=frame.restore(28); c->r18=frame.restore(24);
    c->r17=frame.restore(20); c->r16=frame.restore(16);
    frame.finish();
}
void submit_display_list(uint8_t* ram,recomp_context* c) {
    Frame frame(ram,c,32,__func__);
    frame.save(16,c->r16); frame.save(24,c->r19);
    frame.save(20,c->r18); frame.save(28,c->r31);
    const uint32_t buffer=c->r4, bytes=c->r7;
    frame.call(revision(0x8007f4e0,0x8007f540));
    if (c->r2) c->r2=error;
    else {
        frame.mem.put32(display+12,1);
        while (frame.mem.u32(display+12)&1) {}
        c->r4=extend(buffer);
        frame.call(physicalAddress);
        c->r4=extend(buffer);
        frame.mem.put32(display,c->r2);
        frame.call(physicalAddress);
        c->r3=extend(bytes+uint32_t(c->r2));
        frame.mem.put32(display+4,c->r3);
        c->r2=0;
    }
    c->r31=frame.restore(28); c->r19=frame.restore(24);
    c->r18=frame.restore(20); c->r16=frame.restore(16);
    frame.finish();
}
} // namespace recovered
