#include "guest_interrupts.hpp"
#include "boot_config.h"
#include <algorithm>
#include <cstddef>
#include <cstring>
#include <stdexcept>

namespace caper::os {

void TranslationBuffer::unmap_user_pages() {
    std::fill(pages.begin(), pages.end() - 1, Pair{});
}

void TranslationBuffer::map_debug_port() {
    // EntryLo bits 29..6 hold the physical page. The odd half is global
    // but invalid, so the next page still returns the TLB miss value.
    pages.back() = {0xc0000000u, (0x80000000u >> 6) | 0x17u, 1u};
}

uint32_t TranslationBuffer::probe(uint32_t address) const {
    for (const auto& page : pages) {
        if ((address & ~0x1fffu) != page.virtual_base) continue;
        const uint32_t low = (address & 0x1000u) ? page.odd : page.even;
        if (low & 2u) return ((low & 0x3fffffc0u) << 6) | (address & 0xfffu);
    }
    return 0xffffffffu;
}

namespace {
using Word = uint32_t;
gpr extend(Word value) { return static_cast<int32_t>(value); }

struct Guest {
    uint8_t* ram;
    Word read(Word address) const {
        return Word(scooby_memory_read(ram, extend(address), 4, "OS exception"));
    }
    void write(Word address, Word value) const {
        scooby_memory_write(ram, extend(address), 4, value, "OS exception");
    }
    void half(Word address, uint16_t value) const {
        scooby_memory_write(ram, extend(address), 2, value, "OS exception");
    }
    void pair(Word address, uint64_t value) const {
        scooby_memory_write(ram, extend(address), 8, value, "OS exception");
    }
    void call(Word address, recomp_context& cpu) const {
        get_function(int32_t(address))(ram, &cpu);
    }
    void enqueue(Word thread, recomp_context& cpu) const {
        cpu.r4 = extend(BOOT_RUN_QUEUE);
        cpu.r5 = extend(thread);
        call(BOOT_OS_ENQUEUE, cpu);
    }
};

// The saved thread layout omits zero and the two kernel registers.
// Copy through byte views to avoid indexing across named struct members.
void save_registers(Guest mem, Word thread, const recomp_context& cpu, const Exception& trap) {
    static_assert(offsetof(recomp_context, r31) == offsetof(recomp_context, r0) + 31 * sizeof(gpr));
    static_assert(offsetof(recomp_context, f31) == offsetof(recomp_context, f0) + 31 * sizeof(fpr));
    const auto* bytes = reinterpret_cast<const unsigned char*>(&cpu);
    auto slot = [&](size_t offset) {
        uint64_t value;
        std::memcpy(&value, bytes + offset, sizeof(value));
        return value;
    };
    const auto scratch = BOOT_EXCEPTION_SCRATCH;
    mem.pair(scratch + 0x20, cpu.r1);
    mem.write(scratch + 0x118, cpu.status_reg | 2u);
    mem.pair(scratch + 0x58, cpu.r8);
    mem.pair(scratch + 0x60, cpu.r9);
    mem.pair(scratch + 0x68, cpu.r10);
    mem.write(scratch + 0x18, 0);
    Word out = thread + 0x20;
    for (unsigned r = 1; r <= 31; ++r) {
        if (r == 26 || r == 27) continue;
        mem.pair(out, slot(offsetof(recomp_context, r0) + r * sizeof(gpr)));
        out += 8;
    }
    mem.pair(thread + 0x108, cpu.lo);
    mem.pair(thread + 0x110, cpu.hi);
    if (trap.pc) mem.write(thread + 0x11c, *trap.pc);
    if (mem.read(thread + 0x18)) {
        if (trap.fpcsr) mem.write(thread + 0x12c, *trap.fpcsr);
        for (unsigned i = 0; i < 16; ++i)
            mem.pair(thread + 0x130 + i * 8, slot(offsetof(recomp_context, f0) + 2 * i * sizeof(fpr)));
    }
}

// Event numbers are table indices. The assembly helper receives byte offsets.
enum class Event : Word {
    software0, software1, cartridge, counter, sp, si, ai, vi, pi, dp,
    breakpoint, sp_break, fault, thread_status, pre_nmi
};

class Handler {
    Guest mem;
    scooby::BootDevices& devices;
    Word thread;
    recomp_context work;
    void (*retrace)();

    void post(Event event) {
        work.r4 = 8u * Word(event);
        mem.call(BOOT_SEND_EVENT, work);
    }

    bool callback(Word slot, bool pass_result) {
        const auto target = mem.read(slot);
        if (!target) return false;
        work.r29 = extend(mem.read(slot + 4));
        if (pass_result) work.r4 = extend(Word(work.r2));
        mem.call(target, work);
        return work.r2 != 0;
    }

    void acknowledge(Word address, Word value) {
        if (!devices.write_word(address, value))
            throw std::runtime_error("OS interrupt acknowledgement rejected");
    }

    void service_rcp() {
        // MI_MASK gates the CPU interrupt line. Once in the handler the
        // cartridge inspects MI_INTR against the global RCP enable bits.
        const auto pending = devices.pending_interrupts() & (mem.read(BOOT_GLOBAL_MASK) >> 16);
        if (pending & 1) {
            const auto sp = devices.sp_status;
            acknowledge(0x04040010, 0x8008);
            post((sp & 0x300) ? Event::sp : Event::sp_break);
        }
        if (pending & 8) {
            if (retrace) retrace();
            acknowledge(0x04400010, 0);
            post(Event::vi);
        }
        if (pending & 4) {
            acknowledge(0x0450000c, 1);
            post(Event::ai);
        }
        if (pending & 2) {
            acknowledge(0x04800018, 0);
            post(Event::si);
        }
        if (pending & 16) {
            acknowledge(0x04600010, 2);
            if (!callback(BOOT_PI_CALLBACK, true)) post(Event::pi);
        }
        if (pending & 32) {
            acknowledge(0x04300000, 0x800);
            post(Event::dp);
        }
    }

    void service_interrupts(Exception& trap, Word pending) {
        // The two unused high interrupt lines are consumed without posting.
        // Remaining priorities follow the cartridge's two dispatch tables.
        if (pending & 0x8000) {
            devices.set_compare(devices.compare());
            post(Event::counter);
        }
        if (pending & 0x1000) {
            const auto disable = [&](Word target) {
                mem.write(target + 0x118, mem.read(target + 0x118) & ~0x1000u);
            };
            disable(thread);
            if (!mem.read(BOOT_PRE_NMI)) {
                mem.write(BOOT_PRE_NMI, 1);
                post(Event::pre_nmi);
                disable(mem.read(BOOT_RUN_QUEUE));
            }
            return;
        }
        if (pending & 0x800) {
            if (callback(BOOT_CART_CALLBACK, false)) return;
            post(Event::cartridge);
        }
        if (pending & 0x400) service_rcp();
        if (pending & 0x200) {
            trap.cause &= ~0x200u;
            post(Event::software1);
        }
        if (pending & 0x100) {
            trap.cause &= ~0x100u;
            post(Event::software0);
        }
    }

    void resume_first() {
        mem.write(thread, mem.read(BOOT_RUN_QUEUE));
        mem.write(BOOT_RUN_QUEUE, thread);
    }

public:
    Handler(Guest memory, scooby::BootDevices& hw, Word running,
            const recomp_context& cpu, void (*on_video)())
        : mem(memory), devices(hw), thread(running), work(cpu), retrace(on_video) {
        work.f_odd = work.mips3_float_mode ? &work.f1.u32l : &work.f0.u32h;
        work.status_reg &= ~3u;
    }

    void enter(const recomp_context& cpu, Exception& trap) {
        save_registers(mem, thread, cpu, trap);
        const auto global = mem.read(BOOT_GLOBAL_MASK);
        Word saved = cpu.status_reg | 2u;
        if (saved & 0xff00) saved |= ~global & 0xff00;
        mem.write(thread + 0x118, saved);
        Word mask = devices.mi_mask;
        if (mask) mask |= (~global >> 16) & 0x3f & mem.read(thread + 0x128);
        mem.write(thread + 0x128, mask);
        mem.write(thread + 0x120, trap.cause);
        mem.half(thread + 0x10, 2);

        const auto code = trap.cause & 0x7c;
        if (code == 0) {
            service_interrupts(trap, trap.cause & cpu.status_reg & global & 0xff00);
        } else if (code == 0x24) {
            mem.half(thread + 0x12, 1);
            post(Event::breakpoint);
        } else if (code == 0x2c && ((trap.cause >> 28) & 3) == 1) {
            // This continuation follows the message helper in the image.
            // A first floating-point use resumes the interrupted thread.
            mem.write(thread + 0x18, 1);
            mem.write(thread + 0x118, saved | 0x20000000u);
            resume_first();
            return;
        } else {
            mem.write(BOOT_FAULTED_THREAD, thread);
            mem.half(thread + 0x10, 1);
            mem.half(thread + 0x12, 2);
            mem.write(thread + 0x124, trap.bad_address);
            post(Event::fault);
            return;
        }

        const auto head = mem.read(BOOT_RUN_QUEUE);
        if (int32_t(mem.read(thread + 4)) < int32_t(mem.read(head + 4)))
            mem.enqueue(thread, work);
        else
            resume_first();
    }
};
} // namespace

void send_event(uint8_t* ram, recomp_context& cpu) {
    const Guest mem{ram};
    const auto offset = Word(cpu.r4);
    if (offset % 8 || offset >= 16 * 8)
        throw std::runtime_error("Invalid OS event table offset");
    cpu.r18 = cpu.r31;
    const auto slot = BOOT_EVENT_TABLE + offset;
    const auto queue = mem.read(slot);
    if (!queue) return;
    const auto used = mem.read(queue + 8), capacity = mem.read(queue + 16);
    // Interrupt delivery never blocks, even with a zero-length queue.
    if (int32_t(used) >= int32_t(capacity)) return;
    const auto first = mem.read(queue + 12);
    // Only corrupt queue metadata can reach these two guest BREAKs.
    // Check before division so host arithmetic cannot fault first.
    if (!capacity) { do_break(BOOT_SEND_EVENT + 0x44); return; }
    if (capacity == 0xffffffffu && first + used == 0x80000000u) {
        do_break(BOOT_SEND_EVENT + 0x5c);
        return;
    }
    if (first >= capacity || int32_t(used) < 0 || int32_t(first + used) < 0)
        throw std::runtime_error("Invalid OS event queue");
    const auto index = (first + used) % capacity;
    mem.write(mem.read(queue + 20) + index * 4, mem.read(slot + 4));
    mem.write(queue + 8, used + 1);

    // A list whose head has no successor contains only the terminal node.
    if (!mem.read(mem.read(queue))) return;
    cpu.r4 = extend(queue);
    mem.call(BOOT_OS_POP, cpu);
    mem.enqueue(Word(cpu.r2), cpu);
}

void handle_exception(uint8_t* ram, scooby::BootDevices& devices, Word running,
                      const recomp_context& interrupted, Exception& exception,
                      void (*video_retrace)()) {
    if (!running || running == BOOT_THREAD_TAIL)
        throw std::runtime_error("OS exception without a running thread");
    Handler({ram}, devices, running, interrupted, video_retrace).enter(interrupted, exception);
}

} // namespace caper::os
