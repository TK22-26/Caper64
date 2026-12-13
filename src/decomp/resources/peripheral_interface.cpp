#include "io.hpp"

namespace recovered {
namespace {
using namespace io;
constexpr Address pi_manager = revision(0x80090610,0x80090670);
constexpr Address pi_thread = revision(0x800B0890,0x800B08F0);
constexpr Address pi_interrupts = revision(0x800B1A40,0x800B1AA0);
constexpr Address pi_access = revision(0x800BB470,0x800BB4D0);
constexpr Address cartridge = revision(0x800BB098,0x800BB0F8);
constexpr Address device_list = pi_manager+28;
constexpr Address domain_cache = pi_manager+32;
constexpr Address new_cartridge = pi_manager+48;
constexpr Address access_created = pi_manager+64;
constexpr Address disable_interrupts = revision(0x8007C320,0x8007C380);
constexpr Address restore_interrupts = revision(0x8007C390,0x8007C3F0);
constexpr Address pi_raw_read = revision(0x8007C530,0x8007C590);
constexpr Address pi_raw_write = revision(0x8007C6A0,0x8007C700);
constexpr Address pi_regs = 0xa4600000;
constexpr Address pi_status = pi_regs+0x10;
// In the handle the timings are ordered latency, page size, release, pulse.
constexpr std::array<Address,4> timing_ports{pi_regs+0x14,pi_regs+0x1c,pi_regs+0x20,pi_regs+0x18};

void wait_for_pi(Memory m) {
    while (m.u32(pi_status)&3) {}
}

// A switch of device type within the same domain requires reprogramming
// only the timings that differ. Keep the previous handle as the cache.
void set_domain_timings(Frame& f,Address handle) {
    auto& c=f.cpu;
    const auto m=f.mem;
    const auto domain=m.u8(handle+9);
    const auto last=m.u32(domain_cache+4*domain);
    c.r6=domain;
    c.r5=extend(last);
    const auto type=m.u8(handle+4);
    c.r3=m.u8(last+4);
    if (c.r3==type) return;
    c.r3=extend(last);
    for (unsigned i=0;i<timing_ports.size();++i) {
        const auto previous=m.u8(last+5+i);
        const auto timing=m.u8(handle+5+i);
        c.r5=timing;
        if (previous!=timing) m.put32(timing_ports[i]+(domain ? 16 : 0),timing);
    }
    for (unsigned i=4;i<=8;++i) m.put8(last+i,m.u8(handle+i));
}

// Use conservative timings only while reading the timing word itself.
uint32_t read_timing_word(Memory m) {
    wait_for_pi(m);
    std::array<uint32_t,4> old;
    constexpr std::array<uint32_t,4> initial{255,0,3,255};
    for (unsigned i=0;i<old.size();++i) old[i]=m.u32(timing_ports[i]);
    const auto rom=m.u32(cartridge+12);
    for (unsigned i=0;i<old.size();++i) m.put32(timing_ports[i],initial[i]);
    const auto word=m.u32(rom|0xa0000000);
    for (unsigned i=0;i<old.size();++i) m.put32(timing_ports[i],old[i]);
    return word;
}

struct PiWorker {
    Frame& f;
    Memory m;
    const Address state;
    const Address request_slot;
    static constexpr Address disk_command=0x05000510;
    static constexpr Address disk_status=0x05000508;

    Address request() const { return m.u32(request_slot); }
    Address device() const { return m.u32(request()+20); }
    void acquire() const { f.call(receive,m.u32(state+16),f.sp+28,1); }
    void release() const { f.call(send,m.u32(state+16),0,0); }
    void wait_interrupt() const { f.call(receive,m.u32(state+12),f.sp+32,1); }
    void reply() const {
        const auto msg=request();
        f.call(send,m.u32(msg+4),msg,0);
    }
    Address disk_block(Address handle) const {
        const auto block=handle+44+36*m.u16(handle+26);
        f.cpu.r17=extend(block);
        return block;
    }

    void disk_reset(Address handle,Address block) const {
        f.call(pi_raw_write,handle,disk_command,m.u32(handle+36)|0x10000000);
        auto msg=request();
        const auto control=m.u32(handle+36);
        f.call(pi_raw_write,m.u32(msg+20),disk_command,control);
        f.call(pi_raw_read,device(),disk_status,f.sp+36);
        f.cpu.r5=0x05000000;
        if (m.u32(f.sp+36)&0x02000000) {
            msg=request();
            const auto acknowledge=m.u32(handle+36);
            f.call(pi_raw_write,m.u32(msg+20),disk_command,acknowledge|0x01000000);
        }
        f.cpu.r3=extend(pi_status);
        m.put32(block,4);
        m.put32(pi_status,2);
        f.call(revision(0x8007C3B0,0x8007C410),0x100c01);
    }

    void transfer_disk(Address handle) const {
        auto& c=f.cpu;
        const auto block=disk_block(handle);
        m.put32(handle+28,~0u);
        c.r3=m.u16(handle+24);
        if (c.r3!=3) {
            const auto data=m.u32(block+4);
            c.r3=extend(m.u32(block+12));
            m.put32(block+4,data-uint32_t(c.r3));
        }
        // Track reads may yield a second completion after the first block.
        bool second=(m.u16(handle+24)==2 && !m.u32(device()+20));
        c.r19=second;
        acquire();
        f.call(revision(0x8007C3F0,0x8007C450),0x100401);
        const auto msg=request();
        const auto control=m.u32(handle+36);
        c.r3=extend(control);
        f.call(pi_raw_write,m.u32(msg+20),disk_command,control|0x80000000);
        for (;;) {
            wait_interrupt();
            handle=device();
            c.r16=extend(handle);
            const auto done=disk_block(handle);
            const auto status=m.u32(done);
            c.r3=extend(status);
            if (status==29) disk_reset(handle,done);
            reply();
            if (!second) break;
            second=false;
            c.r19=0;
            if (m.u32(device()+44)) break;
        }
        release();
        if (m.u16(device()+26)==1) f.call(revision(0x80077B60,0x80077BB0));
    }

    void dispatch(Address msg) const {
        auto& c=f.cpu;
        const auto type=m.u16(msg);
        c.r3=extend(type-10u);
        switch (type) {
        case 10: // Loopback message, no transfer or semaphore.
            reply();
            c.r2=extend(~0u);
            return;
        case 11: case 12: { // Raw read / write
            acquire();
            msg=request();
            const auto offset=m.u32(msg+12), data=m.u32(msg+8), size=m.u32(msg+16);
            f.call(m.u32(state+20),type-11,offset,data,size);
            break;
        }
        case 15: case 16: { // Read / write using a device handle
            acquire();
            msg=request();
            c.r3=extend(m.u32(msg+16));
            m.put32(f.sp+16,uint32_t(c.r3));
            const auto handle=m.u32(msg+20), offset=m.u32(msg+12), data=m.u32(msg+8);
            f.call(m.u32(state+24),handle,type-15,offset,data);
            break;
        }
        default:
            c.r2=extend(~0u);
            return;
        }
        if (c.r2==0) {
            wait_interrupt();
            reply();
            release();
        }
    }

    void run() const {
        auto& c=f.cpu;
        c.r18=extend(state);
        c.r20=2;
        c.r21=1;
        m.put32(request_slot,0);
        for (;;) {
            f.call(receive,m.u32(state+8),request_slot,1);
            const auto msg=request();
            const auto handle=m.u32(msg+20);
            c.r16=extend(handle);
            if (handle && m.u8(handle+4)==2 && m.u32(handle+20)<2) transfer_disk(handle);
            else dispatch(handle ? request() : msg);
        }
    }
};
} // namespace

void pi_initialize_manager(uint8_t* ram,recomp_context* ctx) {
    Frame f{ram,ctx,__func__,56,24,6};
    const auto m=f.mem;
    const auto priority=int32_t(ctx->r4);
    const auto commands=uint32_t(ctx->r5);
    ctx->r2=extend(m.u32(pi_manager));
    if (ctx->r2) return;
    f.call(create_queue,commands,ctx->r6,ctx->r7);
    f.call(create_queue,pi_interrupts,pi_interrupts+24,1);
    if (!m.u32(access_created)) f.call(revision(0x80071D20,0x80071D70));
    f.call(subscribe,8,pi_interrupts,0x22222222);
    const auto old=int32_t(f.call(revision(0x80077910,0x80077960),0));
    ctx->r3=extend(old);
    constexpr auto set_priority=revision(0x80077930,0x80077980);
    if (old<priority) f.call(set_priority,0,priority);
    const auto mask=f.call(disable_interrupts);
    m.put32(pi_manager,1);
    m.put32(pi_manager+16,pi_access);
    m.put32(pi_manager+20,revision(0x8007C440,0x8007C4A0));
    m.put32(pi_manager+24,revision(0x80071550,0x800715A0));
    m.put32(pi_manager+4,pi_thread);
    m.put32(pi_manager+8,commands);
    m.put32(pi_manager+12,pi_interrupts);
    ctx->r3=extend(pi_interrupts);
    spawn(f,pi_thread,0,revision(0x80071960,0x800719B0),pi_manager,pi_interrupts,priority);
    f.call(restore_interrupts,mask);
    ctx->r2=extend(~0u);
    if (old<priority && old!=-1) f.call(set_priority,0,old);
}

void pi_start_dma(uint8_t* ram,recomp_context* ctx) {
    Frame f{ram,ctx,__func__,40,16,4};
    const auto m=f.mem;
    const auto handle=uint32_t(ctx->r4), direction=uint32_t(ctx->r5);
    const auto offset=uint32_t(ctx->r6), data=uint32_t(ctx->r7);
    wait_for_pi(m);
    const auto size=m.u32(f.sp+56);
    set_domain_timings(f,handle);
    const auto physical=f.call(revision(0x80076190,0x800761E0),data);
    m.put32(pi_regs,physical);
    m.put32(pi_regs+4,(m.u32(handle+12)|offset)&0x1fffffff);
    Address trigger=pi_regs;
    if (direction<2) {
        trigger+=direction ? 8 : 12;
        m.put32(trigger,size-1);
        ctx->r2=0;
    } else ctx->r2=extend(~0u);
    ctx->r3=extend(trigger);
}

void pi_submit_request(uint8_t* ram,recomp_context* ctx) {
    Memory m{ram,__func__};
    const auto active=m.u32(pi_manager);
    Frame f{ram,ctx,__func__,24,16,1};
    if (!active) {
        ctx->r2=extend(~0u);
        return;
    }
    const auto msg=uint32_t(ctx->r5);
    m.put32(msg+20,uint32_t(ctx->r4));
    m.put16(msg,ctx->r6 ? 16 : 15);
    const auto priority=m.u8(msg+2);
    ctx->r3=priority;
    const auto queue=f.call(revision(0x8007C510,0x8007C570));
    constexpr auto jam=revision(0x80076590,0x800765E0);
    f.call(priority==1 ? jam : send,queue,msg,0);
}

void pi_initialize_cartridge(uint8_t* ram,recomp_context* ctx) {
    Frame f{ram,ctx,__func__,32,16,2};
    const auto m=f.mem;
    f.call(revision(0x80071D74,0x80071DC4));
    if (m.u32(new_cartridge)) {
        m.put32(new_cartridge,0);
        m.put8(cartridge+4,0);
        m.put32(cartridge+12,0xb0000000);
        m.put8(cartridge+9,0);
        m.put32(cartridge+16,0);
        f.call(revision(0x800763A0,0x800763F0),cartridge+20,96);
        const auto word=read_timing_word(m);
        m.put8(cartridge+6,(word>>16)&15);
        m.put8(cartridge+5,uint8_t(word));
        m.put8(cartridge+7,(word>>20)&15);
        m.put8(cartridge+8,uint8_t(word>>8));
        ctx->r3=extend(word>>8);
        const auto mask=f.call(disable_interrupts,255,timing_ports[3],timing_ports[2],timing_ports[1]);
        const auto head=m.u32(device_list);
        ctx->r3=extend(head);
        m.put32(device_list,cartridge);
        m.put32(cartridge,head);
        f.call(restore_interrupts,mask);
    }
    f.call(revision(0x80071DE0,0x80071E30));
    ctx->r2=extend(cartridge);
}

void pi_device_worker(uint8_t* ram,recomp_context* ctx) {
    Frame f{ram,ctx,__func__,72,40,6};
    f.permanent=true;
    PiWorker{f,f.mem,uint32_t(ctx->r4),f.sp+24}.run();
}
} // namespace recovered
