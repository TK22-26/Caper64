// Guest code owns OS queues and priorities. The host provides memory,
// device transactions, a real-time clock and a stack for each guest thread.
#include "boot_host.h"
#include "boot_config.h"
#include "guest_interrupts.hpp"
#ifndef BOOT_EXCEPTION_ENTRY
#error "Refresh the cartridge layout with scripts.build --rom before building this host."
#endif
#include "language.hpp"
#include "scooby/boot_devices.hpp"
#include "scooby/joybus.hpp"
#include "scooby/frontend.hpp"
#include "scooby/game_exit.hpp"
#include "scooby/view.hpp"
#include "audio_bridge.h"
#include "graphics_host.h"
#include "audio_output.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <memory>
#include <string_view>
#include <thread>
#include <vector>
#ifndef _WIN32
#include <ucontext.h>
#endif

namespace {
using Clock = std::chrono::steady_clock;
constexpr uint32_t ram_size = 8 * 1024 * 1024;
std::vector<uint8_t> memory(ram_size);
std::vector<uint8_t> audio_identity;
std::unique_ptr<GraphicsHost> graphics;
AudioOutput audio_output;
scooby::frontend::Channel frontend;
uint64_t frontend_poll = 0;
int current_volume = -1;
uint32_t view_scale = scooby::view::unit;
scooby::BootDevices devices;
caper::os::TranslationBuffer translations;
std::unique_ptr<scooby::PakSession> pak_session;
std::unique_ptr<scooby::PakImage> pak;
scooby::Joybus controller;
uint64_t accesses = 0;
bool clock_running = false;
Clock::time_point clock_epoch;
Clock::time_point flush_at = Clock::time_point::max();
void poll_events();

// On Windows a nominal 1 ms sleep can cover almost a full video field.
// Late retraces leave the audio worker without time to refill the AI FIFO.
void wait_for_next_poll() {
#if defined(_WIN32) && defined(CREATE_WAITABLE_TIMER_HIGH_RESOLUTION)
    static const std::unique_ptr<void, decltype(&CloseHandle)> timer(
        CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,
                               TIMER_MODIFY_STATE | SYNCHRONIZE), CloseHandle);
    LARGE_INTEGER delay{};
    delay.QuadPart = -10'000; // One millisecond relative to now, in 100 ns units.
    if (timer && SetWaitableTimer(timer.get(), &delay, 0, nullptr, nullptr, FALSE) &&
        WaitForSingleObject(timer.get(), INFINITE) == WAIT_OBJECT_0) return;
#endif
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
}

uint64_t milliseconds() {
#ifdef _WIN32
    return GetTickCount64();
#else
    return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now().time_since_epoch()).count();
#endif
}

void poll_frontend() {
    const auto now = milliseconds();
    if (now - frontend_poll < 8) return;
    frontend_poll = now;
    if (Clock::now() >= flush_at) {
        pak->flush();
        flush_at = Clock::time_point::max();
    }
    auto update = [] {
        if (!frontend) return;
        if (scooby::frontend::read(frontend->stop))
            scooby_stop("user-exit", 0, "launcher");
        scooby::frontend::write(frontend->heartbeat, int32_t(milliseconds()));
    };
    update();
    auto pause_requested = [] {
        const auto sample = graphics->sample();
        if (sample.settings_valid) {
            caper::select_language(sample.language);
            if(pak) pak->set_backups(sample.backups!=0);
            view_scale = sample.wide_scale_q16;
            int volume = sample.muted ? 0 : int(sample.volume);
            if (current_volume != volume) {
                audio_output.set_volume(sample.volume, sample.muted != 0);
                current_volume = volume;
            }
        }
        if (sample.close_requested) scooby_stop("user-exit", 0, "window");
        return sample.pause_requested || (frontend && scooby::frontend::read(frontend->pause));
    };
    if (pause_requested()) {
        const auto began = Clock::now();
        audio_output.pause(true);
        if (frontend) {
            scooby::frontend::write(frontend->paused, 1);
            scooby::frontend::increment(frontend->pause_count);
        }
        if (pak) pak->flush();
        do {
            std::this_thread::sleep_for(std::chrono::milliseconds(8));
            update();
        } while (pause_requested());
        clock_epoch += Clock::now() - began;
        audio_output.pause(false);
        if (frontend) scooby::frontend::write(frontend->paused, 0);
    }
    if (!frontend) return;
    scooby::frontend::write(frontend->tasks, int32_t(graphics->tasks));
    scooby::frontend::write(frontend->presents, int32_t(graphics->presents));
    scooby::frontend::write(frontend->controller_polls, int32_t(controller.polls));
    scooby::frontend::write(frontend->pak_writes, int32_t(controller.pak_writes));
    scooby::frontend::write(frontend->audio_errors, int32_t(audio_output.errors));
}

void advance_clock() {
    if (!clock_running) return;
    poll_frontend();
    const auto nanos = uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(
        Clock::now() - clock_epoch).count());
    devices.advance((nanos / 64) * 3 + (nanos % 64) * 3 / 64);
}

void require(bool ok, const char* reason) {
    if (!ok) throw std::runtime_error(reason);
}

gpr reg(uint32_t value) { return static_cast<gpr>(static_cast<int32_t>(value)); }
uint32_t address(uint64_t wide, unsigned size, const char* source) {
    const uint32_t value = uint32_t(wide);
    if (wide != value && wide != reg(value)) scooby_stop("noncanonical-address", wide, source);
    if ((value & 0xE0000000) != 0x80000000 && (value & 0xE0000000) != 0xA0000000)
        scooby_stop("unimplemented-address-space", value, source);
    if ((size != 1 && size != 2 && size != 4 && size != 8) || value % size)
        scooby_stop("misaligned-access", value, source);
    return value & 0x1FFFFFFF;
}
uint32_t word(uint32_t at) { return uint32_t(scooby_memory_read(memory.data(), reg(at), 4, "host")); }
void word(uint32_t at, uint32_t value) { scooby_memory_write(memory.data(), reg(at), 4, value, "host"); }
void state(uint32_t thread, unsigned value) { scooby_memory_write(memory.data(), reg(thread + 0x10), 2, value, "thread state"); }
void status(CpuContext& c, uint32_t value) {
    c.status_reg = value; c.mips3_float_mode = (value >> 26) & 1;
}
// The first dispatch suspends the bootstrap stack until shutdown. Resume it
// before releasing the guest stacks so that teardown never frees its own stack.
constexpr size_t stack_size = 1024 * 1024;
int exit_result = EXIT_FAILURE;
#ifdef _WIN32
void* bootstrap = nullptr;
#else
ucontext_t bootstrap{};
#endif
struct Thread {
    uint32_t address = 0, entry = 0;
    CpuContext ctx{};
    bool handling_events = false;
#ifdef _WIN32
    void* fiber = nullptr;
    ~Thread() { if (fiber) DeleteFiber(fiber); }
#else
    ucontext_t fiber{};
    std::unique_ptr<uint8_t[]> stack;
#endif
};
std::map<uint32_t, std::unique_ptr<Thread>> threads;
Thread* current = nullptr;

#ifdef _WIN32
void WINAPI thread_entry(void*) try {
#else
void thread_entry() try {
#endif
    auto* thread = current;
    require(thread && word(BOOT_RUNNING_THREAD) == thread->address, "wrong initial fiber");
    get_function(int32_t(thread->entry))(memory.data(), &thread->ctx);
    scooby_stop("unimplemented-thread-return", thread->entry, "thread_entry");
} catch (const std::exception& error) {
    std::fprintf(stderr, "%s\n", error.what());
    scooby_stop("guest-thread-error", 0, "thread_entry");
}

void dispatch() {
    Thread* previous = current;
    const auto head = word(BOOT_RUN_QUEUE);
    if (!head || head == BOOT_THREAD_TAIL) scooby_stop("no-runnable-thread", head, "dispatch");
    CpuContext scratch{};
    scratch.r4 = reg(BOOT_RUN_QUEUE);
    get_function(int32_t(BOOT_OS_POP))(memory.data(), &scratch);
    const auto next_address = uint32_t(scratch.r2);
    if (!threads.contains(next_address)) {
        auto thread = std::make_unique<Thread>();
        thread->address = next_address;
        thread->entry = word(next_address + 0x11C);
        thread->ctx.r4 = reg(word(next_address + 0x3C));
        thread->ctx.r29 = reg(word(next_address + 0xF4));
        thread->ctx.r31 = reg(word(next_address + 0x104));
        status(thread->ctx, word(next_address + 0x118) & ~2u);
#ifdef _WIN32
        thread->fiber = CreateFiberEx(64 * 1024, stack_size, FIBER_FLAG_FLOAT_SWITCH, thread_entry, nullptr);
        require(thread->fiber != nullptr, "cannot create guest fiber");
#else
        require(getcontext(&thread->fiber) == 0, "cannot capture guest context");
        thread->stack.reset(new uint8_t[stack_size]);
        thread->fiber.uc_stack.ss_sp = thread->stack.get();
        thread->fiber.uc_stack.ss_size = stack_size;
        thread->fiber.uc_stack.ss_flags = 0;
        thread->fiber.uc_link = &bootstrap;
        makecontext(&thread->fiber, thread_entry, 0);
#endif
        threads.emplace(next_address, std::move(thread));
    }
    auto* next = threads.at(next_address).get();
    word(BOOT_RUNNING_THREAD, next_address); state(next_address, 4);
    const auto global_mask = word(BOOT_GLOBAL_MASK);
    const auto saved_status = word(next_address + 0x118);
    status(next->ctx, ((saved_status & ~0xFF00u) | (saved_status & global_mask & 0xFF00)) & ~2u);
    devices.mi_mask = word(next_address + 0x128) & (global_mask >> 16) & 0x3F;
    if (next == previous) return;
    current = next;
#ifdef _WIN32
    SwitchToFiber(next->fiber);
#else
    if (swapcontext(previous ? &previous->fiber : &bootstrap, &next->fiber) != 0) {
        current = previous;
        throw std::runtime_error("cannot switch guest context");
    }
#endif
    if (!previous) std::exit(exit_result);
    require(current == previous, "resumed wrong guest fiber");
}

void enqueue(uint32_t list, uint32_t thread) {
    CpuContext scratch{}; scratch.r4 = reg(list); scratch.r5 = reg(thread);
    get_function(int32_t(BOOT_OS_ENQUEUE))(memory.data(), &scratch);
}
void save_masks(Thread& thread) {
    const auto global_mask = word(BOOT_GLOBAL_MASK);
    auto value = thread.ctx.status_reg | 2;
    if (value & 0xFF00) value |= (~global_mask) & 0xFF00;
    word(thread.address + 0x118, value);
    auto mask = devices.mi_mask;
    if (mask) mask |= ((~global_mask >> 16) & 0x3F) & word(thread.address + 0x128);
    word(thread.address + 0x128, mask);
}
void video_retrace() {
    if (!graphics || !graphics->tasks) return;
    try { graphics->update(devices.vi.data()); }
    catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        scooby_stop("renderer-present-error", 0, "video_retrace");
    }
}

void interrupt_entry(uint8_t* ram, CpuContext* ctx) {
    auto* interrupted = current;
    require(interrupted && ctx == &interrupted->ctx && ram == memory.data(),
            "interrupt outside the current thread");
    if (interrupted->handling_events) return;
    // The global mask load, register saves and queue operations are all
    // checked guest accesses. Suppress recursive polling until dispatch.
    struct InterruptScope {
        Thread& thread;
        explicit InterruptScope(Thread& t) : thread(t) { thread.handling_events = true; }
        ~InterruptScope() { thread.handling_events = false; }
    } scope(*interrupted);
    caper::os::Exception trap{devices.cpu_cause()};
    if (!(trap.cause & ctx->status_reg & word(BOOT_GLOBAL_MASK) & 0xff00)) return;
    require(word(BOOT_RUNNING_THREAD) == interrupted->address, "wrong interrupted thread");
    const auto saved = *ctx;
    status(*ctx, saved.status_reg & ~3u);
    caper::os::handle_exception(ram, devices, interrupted->address, saved, trap, video_retrace);
    // The original handler always dispatches. If the head is unchanged,
    // dispatch restores its masks and returns without switching stacks.
    dispatch();
    require(current == interrupted, "interrupt returned to wrong thread");
}

void poll_events() {
    if (current && current->handling_events) return;
    advance_clock();
    if (!current) return;
    auto& cpu = current->ctx;
    if (!(cpu.status_reg & 1) || (cpu.status_reg & 6)) return;
    if (!(devices.cpu_cause() & cpu.status_reg & 0xff00u)) return;
    get_function(int32_t(BOOT_EXCEPTION_ENTRY))(memory.data(), &cpu);
}
} // namespace

extern "C" [[noreturn]] void scooby_stop(const char* category, uint64_t at, const char* source) {
    clock_running = false;
    exit_result = std::strcmp(category, "user-exit") == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
    if (exit_result != EXIT_SUCCESS)
        std::fprintf(stderr, "%s at 0x%llx in %s\n", category, static_cast<unsigned long long>(at), source);
    if (pak) {
        try { pak->flush(); }
        catch (const std::exception& error) {
            std::fprintf(stderr, "Controller Pak flush failed: %s\n", error.what());
            exit_result = EXIT_FAILURE;
        }
    }
    audio_output.close();
    if (graphics) {
        try { graphics->close(); }
        catch (const std::exception& error) {
            std::fprintf(stderr, "Renderer shutdown failed: %s\n", error.what());
            exit_result = EXIT_FAILURE;
        }
    }
    if (!current) std::exit(exit_result);
#ifdef _WIN32
    SwitchToFiber(bootstrap);
#else
    setcontext(&bootstrap);
#endif
    std::_Exit(EXIT_FAILURE);
}

extern "C" uint8_t* scooby_checked_address(uint8_t* rdram, uint64_t wide, unsigned size, unsigned swap, const char* source) {
    const auto physical = address(wide, size, source);
    if (physical > ram_size || size > ram_size - physical) scooby_stop("unimplemented-memory-or-device", wide, source);
    if (swap != (size == 1 ? 3u : size == 2 ? 2u : 0u)) scooby_stop("invalid-memory-ABI", wide, source);
    ++accesses;
    if (clock_running && (accesses % 4096) == 0) poll_events();
    return rdram + (physical ^ swap);
}
extern "C" uint32_t scooby_scene_limit(uint32_t camera, uint32_t tangent) {
    return scooby::view::scene_limit(camera, tangent, view_scale, BOOT_ROM_REVISION);
}

extern "C" uint64_t scooby_memory_read(uint8_t* rdram, uint64_t wide, unsigned size, const char* source) {
    const auto physical = address(wide, size, source);
    if (physical < ram_size) {
        auto* pointer = scooby_checked_address(rdram, wide, size, size == 1 ? 3 : size == 2 ? 2 : 0, source);
        if (size == 1) return *pointer;
        if (size == 2) { uint16_t value; std::memcpy(&value, pointer, 2); return value; }
        if (size == 4) { uint32_t value; std::memcpy(&value, pointer, 4); return value; }
        uint32_t hi, lo; std::memcpy(&hi, pointer, 4); std::memcpy(&lo, pointer + 4, 4);
        return (uint64_t(hi) << 32) | lo;
    }
    uint32_t value = 0;
    if (clock_running) poll_events();
    if (size != 4 || !devices.read_word(physical, value)) scooby_stop("unimplemented-device-read", uint32_t(wide), source);
    return value;
}
extern "C" void scooby_memory_write(uint8_t* rdram, uint64_t wide, unsigned size, uint64_t value, const char* source) {
    const auto physical = address(wide, size, source);
    if (physical < ram_size) {
        auto* pointer = scooby_checked_address(rdram, wide, size, size == 1 ? 3 : size == 2 ? 2 : 0, source);
        if (size == 1) *pointer = uint8_t(value);
        else if (size == 2) { const auto data = uint16_t(value); std::memcpy(pointer, &data, 2); }
        else if (size == 4) { const auto data = uint32_t(value); std::memcpy(pointer, &data, 4); }
        else { const auto hi = uint32_t(value >> 32), lo = uint32_t(value); std::memcpy(pointer, &hi, 4); std::memcpy(pointer + 4, &lo, 4); }
        return;
    }
    if (clock_running) advance_clock();
    if (size != 4 || !devices.write_word(physical, uint32_t(value))) scooby_stop("unimplemented-device-write", uint32_t(wide), source);
    if (devices.rsp_started) {
        uint32_t task_type = 0;
        for (unsigned i = 0; i < 4; ++i) task_type = (task_type << 8) | devices.rsp_memory[0xFC0 + i];
        if(task_type==1 && graphics) {
            try { graphics->run(devices.rsp_memory.data(),devices.vi.data()); }
            catch(const std::exception& error) { std::fprintf(stderr,"%s\n",error.what()); scooby_stop("renderer-task-error",task_type,source); }
            devices.rsp_started=false; devices.sp_status|=0x203;
            devices.mi_interrupts|=graphics->last.interrupts & ((devices.sp_status&64)?33u:32u);
            return;
        }
        if (task_type != 2) scooby_stop("rsp-task-ready", task_type, source);
        try {
            execute_audio(devices, memory, audio_identity);
        } catch (const std::exception& error) {
            std::fprintf(stderr, "%s\n", error.what()); scooby_stop("audio-execution-error", task_type, source);
        }
    }
}
extern "C" GuestRoutine* get_function(int32_t target) {
    const auto value = uint32_t(target);
    auto found = std::lower_bound(scooby_functions, scooby_functions + scooby_function_count, value,
        [](const ScoobyFunction& entry, uint32_t at) { return entry.address < at; });
    if (found == scooby_functions + scooby_function_count || found->address != value)
        scooby_stop("unresolved-indirect-target", value, "get_function");
    return found->function;
}
extern "C" void scooby_pi_submission(uint32_t descriptor, uint32_t caller, int32_t result) {
    if (result)
        std::fprintf(stderr, "PI submission failed (caller=%08X result=%d descriptor=%08X)\n",
                     caller, result, descriptor);
}
extern "C" void scooby_boot_hook(uint8_t* rdram, CpuContext* ctx, unsigned kind, uint32_t target) {
    if (kind == 1) return; // The host RAM is coherent.
    if (kind == 3) { translations.unmap_user_pages(); return; }
    if (kind == 4) { translations.map_debug_port(); return; }
    if (kind == 2) {
        if (ctx->r4 & 3) scooby_stop("unimplemented-watchpoint", ctx->r4, "watchlo");
        return;
    }
    if (kind == 5) { ctx->r2 = reg(devices.cpu_cause()); return; }
    if (kind == 6) { dispatch(); return; }
    if (kind == 7) {
        require(current && &current->ctx == ctx && word(BOOT_RUNNING_THREAD) == current->address,
                "yield outside current thread");
        require(!(ctx->status_reg & 1), "yield with interrupts enabled");
        save_masks(*current);
        if (ctx->r4) {
            enqueue(uint32_t(ctx->r4), current->address);
        }
        dispatch(); return;
    }
    if (kind == 8) { poll_events(); ctx->r2 = reg(uint32_t(devices.ticks())); return; }
    if (kind == 9) { advance_clock(); devices.set_compare(uint32_t(ctx->r4)); return; }
    if (kind == 10) { ctx->r2 = reg(translations.probe(uint32_t(ctx->r4))); return; }
    if (kind == 11) { interrupt_entry(rdram, ctx); return; }
    if (kind == 12) { caper::os::send_event(rdram, *ctx); return; }
    scooby_stop("unimplemented-CPU-timing", target, "scooby_boot_hook");
}
extern "C" void cop0_status_write(CpuContext* ctx, gpr value) { status(*ctx, uint32_t(value)); if (clock_running) poll_events(); }
extern "C" gpr cop0_status_read(CpuContext* ctx) { return reg(ctx->status_reg); }
extern "C" void do_break(uint32_t pc) { scooby_stop("guest-break", pc, "do_break"); }
extern "C" void pause_self(uint8_t*) {
    require(current && current->entry == 0x80038860, "unreviewed infinite loop");
    for (;;) {
        poll_events();
        // Dispatch the normal SI completion interrupt before sleeping again.
        if (devices.complete_idle_pak_dma()) continue;
        wait_for_next_poll();
    }
}

#ifdef _WIN32
int wmain(int argc, wchar_t** argv) try {
#else
int main(int argc, char** argv) try {
#endif
    require(argc == 4 && std::filesystem::path(argv[1]) == "--boot",
            "Usage: caper-game --boot <canonical ROM> <Controller Pak>");
    std::vector<uint8_t> rom(16 * 1024 * 1024);
    std::ifstream input(std::filesystem::path(argv[2]), std::ios::binary);
    input.read(reinterpret_cast<char*>(rom.data()), rom.size());
    // The launcher has already normalized and hashed the player's ROM. Also
    // reject accidental cross-revision launches before touching a save file.
    require(input.gcount() == std::streamsize(rom.size()) && input.peek() == EOF &&
            rom[0] == 0x80 && rom[1] == 0x37 && rom[2] == 0x12 && rom[3] == 0x40 &&
            std::memcmp(rom.data() + 0x3B, "NSYE", 4) == 0 && rom[0x3F] == BOOT_ROM_REVISION,
            "Wrong ROM format, region or revision for this runtime");
    audio_identity.assign(rom.begin()+BOOT_AUDIO_ROM_START,rom.begin()+BOOT_AUDIO_ROM_START+BOOT_AUDIO_TEXT_SIZE);
    for (uint32_t at = 0x1000; at < BOOT_LOADED_END; ++at) memory[(0x37800 + at) ^ 3] = rom[at];
    for (const auto& setting : boot_words) word(setting[0], setting[1]);
    std::copy(std::begin(boot_pi_domains), std::end(boot_pi_domains), devices.pi_domains.begin());
    frontend.open_environment();
    const char* option = std::getenv("CAPER64_RENDERER_API");
    const auto api = option ? std::string_view(option) : "257";
#ifdef _WIN32
    require(api == "257", "This build requires Vulkan");
    const auto renderer_path = scooby::frontend::environment_value(L"CAPER64_RENDERER");
    const auto* library = renderer_path.c_str();
#else
    require(api == "257", "This platform requires Vulkan");
    const auto* library = std::getenv("CAPER64_RENDERER");
#endif
    require(library && std::filesystem::path(library).is_absolute(), "Renderer path is missing or relative");
    caper::load_language(std::filesystem::path(library).parent_path().parent_path(),
                         frontend.snapshot().language,rom,memory);
    pak_session = std::make_unique<scooby::PakSession>(argv[3]);
    pak = std::make_unique<scooby::PakImage>(argv[3]);
    controller = scooby::Joybus(pak.get());
    pak->set_backups(frontend.snapshot().backups);
    try {
        graphics = std::make_unique<GraphicsHost>(library, memory.data(), rom.data(), 257u, caper::language_mask());
    } catch (const std::exception& error) {
        std::fprintf(stderr, "Graphics startup failed: %s\n", error.what());
        return scooby::graphics_startup_failed;
    }
    devices.attach_rdram(memory);
    devices.attach_rom(rom);
    // Guest CPU work runs at native speed, while Count follows wall time.
    // Delaying ROM data by emulated PI cycles lets the audio builder reuse a
    // cache entry before its new samples arrive. Finish each accepted transfer
    // here; the original PI manager still receives/acknowledges its interrupt
    // through the normal scheduler. Count and VI pacing remain independent.
    devices.pi_dma_timing=scooby::BootDevices::PiDmaTiming::Immediate;
    devices.audio_sample = [](uint32_t sample) {
        audio_output.push(sample, devices.ai_dacrate);
    };
    devices.pif_transfer = [](auto& bytes, bool write) {
        if (write) return controller.configure(bytes);
        const auto sample = graphics->sample();
        controller.buttons = sample.buttons;
        controller.stick_x = sample.stick_x;
        controller.stick_y = sample.stick_y;
        const auto writes = controller.pak_writes;
        const auto ok = controller.run(bytes);
        // Coalesce a burst of 32-byte writes before replacing the disk image.
        if (controller.pak_writes != writes) flush_at = Clock::now() + std::chrono::milliseconds(250);
        return ok;
    };
    devices.pif_read_delay = [] { return controller.read_delay_ticks(); };
    clock_epoch = Clock::now();
    clock_running = true;
#ifdef _WIN32
    bootstrap = ConvertThreadToFiberEx(nullptr, FIBER_FLAG_FLOAT_SWITCH);
    require(bootstrap != nullptr, "cannot create bootstrap fiber");
#endif
    CpuContext ctx{}; status(ctx, 0);
    get_function(int32_t(0x80038800))(memory.data(), &ctx);
    scooby_stop("unexpected-bootstrap-return", 0x80038800, "main");
} catch (const std::exception& error) {
    std::fprintf(stderr, "%s\n", error.what());
    scooby_stop("device-protocol-error", 0, "main");
}
