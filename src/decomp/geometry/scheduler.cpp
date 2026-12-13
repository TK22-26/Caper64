#include "display.h"

namespace recovered {
using namespace geometry;
namespace {

constexpr auto receive_message = revision(0x800766D0,0x80076720);
constexpr auto send_message = revision(0x80076800,0x80076850);
constexpr auto interrupt_mask = revision(0x80071320,0x80071370);
constexpr auto on_retrace = revision(0x80076FCC,0x8007701C);
constexpr auto sp_done = revision(0x800770CC,0x8007711C);
constexpr auto dp_done = revision(0x800771BC,0x8007720C);
constexpr auto finish_task = revision(0x800772A0,0x800772F0);
constexpr auto schedule = revision(0x8007748C,0x800774DC);
constexpr auto dispatch = revision(0x80077384,0x800773D4);
constexpr auto retrace_event = 0x29A, sp_event = 0x29B, dp_event = 0x29C, shutdown_event = 0x29D;

constexpr unsigned sp = 2, dp = 1, both = sp | dp;
constexpr unsigned yield_requested = 0x10, yielded = 0x20;

struct Scheduler : Calls {
    uint32_t base;

    uint32_t events() const { return base + 64; }
    uint32_t commands() const { return base + 120; }
    uint32_t clients() const { return base + 608; }
    uint32_t audio() const { return base + 612; }
    uint32_t graphics() const { return base + 616; }
    uint32_t audio_tail() const { return base + 620; }
    uint32_t graphics_tail() const { return base + 624; }
    uint32_t current_sp() const { return base + 628; }
    uint32_t current_dp() const { return base + 632; }
    uint32_t retraces() const { return base + 636; }
    uint32_t audio_pending() const { return base + 640; }

    void run_ready(uint32_t slots, uint32_t signal_task) const {
        const auto display_task = mem.u32(current_dp());
        cpu.r3 = extend(display_task);
        const unsigned idle = (signal_task ? 0 : sp) | (display_task ? 0 : dp);
        call(schedule, base, slots, slots + 4, idle);
        if (cpu.r2 != idle) {
            const auto signal = mem.u32(slots);
            call(dispatch, base, signal, mem.u32(slots + 4));
        }
    }

    void complete(uint32_t task, uint32_t bit, uint32_t flags) const {
        cpu.r3 = extend(~bit);
        mem.put32(task + 4, flags & ~bit);
        call(finish_task, base, task);
    }

    bool frame_available() const {
        call(revision(0x80078150,0x800781A0));
        const auto current = cpu.r2;
        call(revision(0x80078190,0x800781E0));
        return cpu.r2 == current;
    }

    void dequeue_graphics(bool expose_next) const {
        const auto next = mem.u32(mem.u32(graphics()));
        if (expose_next) cpu.r3 = extend(next);
        mem.put32(graphics(), next);
        if (!next) mem.put32(graphics_tail(), 0);
    }

    unsigned select(uint32_t signal, uint32_t display, unsigned available) const {
        const bool pending = mem.u32(audio_pending()) != 0;
        const auto video = mem.u32(graphics());
        const auto sound = mem.u32(audio());
        cpu.r3 = extend(sound);
        if (pending && (available & sp)) {
            if (video && (mem.u32(video + 8) & 0x10)) {
                mem.put32(signal, video);
            } else {
                mem.put32(signal, sound);
                const auto head = mem.u32(audio());
                mem.put32(audio_pending(), 0);
                const auto next = mem.u32(head);
                cpu.r3 = extend(next);
                mem.put32(audio(), next);
                if (!next) mem.put32(audio_tail(), 0);
            }
            return available & ~sp;
        }
        if (!video || !frame_available()) return available;
        const unsigned kind = mem.u32(video + 8) & 7;
        cpu.r3 = extend(kind - 1);
        switch (kind) {
        case 3: {
            // A yielded task can resume on the SP while its DP work continues.
            // A fresh combined task must wait until both processors are idle.
            if (mem.u32(video + 4) & yielded) {
                cpu.r3 = extend(~sp);
                if (!(available & sp)) break;
                mem.put32(signal, video);
                available &= ~sp;
                if (mem.u32(video + 4) & dp) {
                    mem.put32(display, video);
                    available &= ~dp;
                }
            } else {
                if (available != both) break;
                mem.put32(display, video);
                mem.put32(signal, video);
                available = 0;
            }
            dequeue_graphics(false);
            break;
        }
        case 2: case 6: case 7: {
            const auto state = mem.u32(video + 4);
            cpu.r3 = extend(state);
            if (state & sp) {
                if (available & sp) {
                    mem.put32(signal, video);
                    available &= ~sp;
                }
            } else if ((state & dp) && (available & dp)) {
                mem.put32(display, video);
                dequeue_graphics(true);
                available &= ~dp;
            }
            break;
        }
        }
        return available;
    }
};

} // namespace

void create_frame_scheduler(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 56, 24, 6};
    Scheduler queue{{mem,*ctx}, uint32_t(ctx->r4)};
    const uint32_t stack = ctx->r5, priority = ctx->r6;
    const auto mode = uint8_t(ctx->r7);
    mem.put16(queue.base, 1);
    for (auto pointer : {queue.current_sp(), queue.current_dp(), queue.clients(), queue.retraces(),
                         queue.audio(), queue.graphics(), queue.audio_tail(), queue.graphics_tail()})
        mem.put32(pointer, 0);
    mem.put16(queue.base + 32, 4);
    const auto interval = mem.u8(frame.base + 75);
    constexpr auto init_queue = revision(0x80076560,0x800765B0);
    queue.call(init_queue, queue.events(), queue.base + 88, 8);
    queue.call(init_queue, queue.commands(), queue.base + 144, 8);
    queue.call(revision(0x800781D0,0x80078220), 254);
    queue.call(revision(0x80078570,0x800785C0), global(0x80090A20) + mode * 80);
    queue.call(revision(0x80078AE0,0x80078B30), 1);
    constexpr auto listen = revision(0x80076930,0x80076980);
    queue.call(listen, 4, queue.events(), sp_event);
    queue.call(listen, 9, queue.events(), dp_event);
    queue.call(listen, 14, queue.events(), shutdown_event);
    queue.call(revision(0x80078510,0x80078560), queue.events(), retrace_event, interval);
    const auto thread = queue.base + 176;
    mem.put32(frame.base + 16, stack);
    mem.put32(frame.base + 20, priority);
    queue.call(revision(0x80077840,0x80077890), thread, 4, revision(0x80076EC8,0x80076F18), queue.base);
    queue.call(revision(0x80077A00,0x80077A50), thread);
}

void add_scheduler_client(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 32, 16, 3};
    Scheduler queue{{mem,*ctx}, uint32_t(ctx->r4)};
    const uint32_t client = ctx->r5, messages = ctx->r6;
    queue.call(interrupt_mask, 1);
    mem.put32(client + 4, messages);
    ctx->r3 = extend(mem.u32(queue.clients()));
    mem.put32(client, ctx->r3);
    mem.put32(queue.clients(), client);
    queue.call(interrupt_mask, ctx->r2);
}

void remove_scheduler_client(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 40, 16, 4};
    Scheduler queue{{mem,*ctx}, uint32_t(ctx->r4)};
    const uint32_t client = ctx->r5;
    uint32_t link = queue.clients(), cursor = mem.u32(link);
    queue.call(interrupt_mask, 1);
    const auto previous = ctx->r2;
    while (cursor) {
        const auto next = mem.u32(cursor);
        if (cursor == client) {
            mem.put32(link, next);
            break;
        }
        link = cursor;
        cursor = next;
    }
    queue.call(interrupt_mask, previous);
}

void scheduler_command_queue(uint8_t*, recomp_context* ctx) {
    ctx->r2 = extend(ctx->r4 + 120);
}

// The scheduler thread has a permanent frame. Keep its live event constants
// and client pointer in the saved registers when a blocking receive suspends it.
void scheduler_event_loop(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    Scheduler queue{{mem,*ctx}, uint32_t(ctx->r4)};
    const uint32_t stack = ctx->r29 - 56;
    ctx->r29 = extend(stack);
    const gpr saved[] = {ctx->r16,ctx->r17,ctx->r18,ctx->r19,ctx->r20,ctx->r21,ctx->r31};
    for (unsigned i = 0; i < 7; ++i) mem.put32(stack + 24 + 4*i, saved[i]);
    ctx->r17 = extend(queue.base);
    ctx->r18 = shutdown_event;
    ctx->r19 = dp_event;
    ctx->r20 = retrace_event;
    ctx->r21 = sp_event;
    for (;;) {
        queue.call(receive_message, queue.events(), stack + 16, 1);
        const auto event = mem.u32(stack + 16);
        ctx->r3 = extend(event);
        ctx->r2 = int32_t(event) < dp_event;
        switch (event) {
        case retrace_event: queue.call(on_retrace, queue.base); break;
        case sp_event: queue.call(sp_done, queue.base); break;
        case dp_event: queue.call(dp_done, queue.base); break;
        case shutdown_event:
            ctx->r16 = extend(mem.u32(queue.clients()));
            while (ctx->r16) {
                queue.call(send_message, mem.u32(ctx->r16 + 4), queue.base + 32, 0);
                ctx->r16 = extend(mem.u32(ctx->r16));
            }
            break;
        }
    }
}

void scheduler_retrace(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 48, 32, 2};
    Scheduler queue{{mem,*ctx}, uint32_t(ctx->r4)};
    const auto count = mem.u32(queue.retraces());
    mem.put32(frame.base + 20, 0);
    mem.put32(frame.base + 24, 0);
    mem.put32(queue.retraces(), count + 1);
    for (;;) {
        queue.call(receive_message, queue.commands(), frame.base + 16, 0);
        if (int32_t(ctx->r2) == -1) break;
        queue.call(revision(0x8007732C,0x8007737C), queue.base, mem.u32(frame.base + 16));
    }
    const auto pending = mem.u32(queue.audio_pending());
    const auto current = mem.u32(queue.current_sp());
    if (pending && current) queue.call(revision(0x80077454,0x800774A4), queue.base);
    else queue.run_ready(frame.base + 20, current);
    for (auto client = mem.u32(queue.clients()); client; client = mem.u32(client))
        queue.call(send_message, mem.u32(client + 4), queue.base, 0);
}

void scheduler_sp_done(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 40, 24, 2};
    Scheduler queue{{mem,*ctx}, uint32_t(ctx->r4)};
    const auto task = mem.u32(queue.current_sp());
    mem.put32(queue.current_sp(), 0);
    const auto flags = mem.u32(task + 4);
    mem.put32(frame.base + 16, 0);
    mem.put32(frame.base + 20, 0);
    if (flags & yield_requested) queue.call(revision(0x80076C40,0x80076C90), task + 16);
    if ((flags & yield_requested) && ctx->r2) {
        const auto current = mem.u32(task + 4);
        ctx->r3 = mem.u32(task + 8) & 7;
        mem.put32(task + 4, current | yielded);
        if (ctx->r3 == 3) {
            mem.put32(task, mem.u32(queue.graphics()));
            const auto tail = mem.u32(queue.graphics_tail());
            mem.put32(queue.graphics(), task);
            if (!tail) mem.put32(queue.graphics_tail(), task);
        }
    } else {
        queue.complete(task, sp, mem.u32(task + 4));
    }
    queue.run_ready(frame.base + 16, mem.u32(queue.current_sp()));
}

void scheduler_dp_done(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 40, 24, 2};
    Scheduler queue{{mem,*ctx}, uint32_t(ctx->r4)};
    const auto task = mem.u32(queue.current_dp());
    mem.put32(frame.base + 16, 0);
    mem.put32(frame.base + 20, 0);
    mem.put32(queue.current_dp(), 0);
    queue.complete(task, dp, mem.u32(task + 4));
    queue.run_ready(frame.base + 16, mem.u32(queue.current_sp()));
}

void scheduler_ready_frame(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem,*ctx,32,16,2};
    Scheduler queue{{mem,*ctx}, uint32_t(ctx->r4)};
    ctx->r2 = queue.base && queue.frame_available() ? extend(queue.base) : 0;
}

void complete_scheduler_task(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem,*ctx,24,16,1};
    const uint32_t task = ctx->r5;
    Calls os{mem,*ctx};
    ctx->r2 = 0;
    if (mem.u32(task + 4) & both) return;
    const auto queue = mem.u32(task + 80);
    os.call(send_message, queue, mem.u32(task + 84), 1);
    const auto type = mem.u32(task + 16);
    ctx->r3 = 0x60;
    if (type == 1 && (mem.u32(task + 8) & 0x60) == 0x60) {
        constexpr auto first_frame = global(0x800909BC);
        if (mem.u32(first_frame)) {
            os.call(revision(0x80078AE0,0x80078B30), 0);
            mem.put32(first_frame, 0);
        }
        os.call(revision(0x80078780,0x800787D0), mem.u32(task + 12));
    }
    ctx->r2 = 1;
}

void enqueue_scheduler_task(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    Scheduler queue{{mem,*ctx}, uint32_t(ctx->r4)};
    const uint32_t task = ctx->r5;
    ctx->r3 = extend(mem.u32(task + 16));
    const bool audio = ctx->r3 == 2;
    const auto tail = audio ? queue.audio_tail() : queue.graphics_tail();
    const auto head = audio ? queue.audio() : queue.graphics();
    const auto last = mem.u32(tail);
    mem.put32(last ? last : head, task);
    mem.put32(tail, task);
    if (audio) mem.put32(queue.audio_pending(), 1);
    const auto requirements = mem.u32(task + 8);
    mem.put32(task, 0);
    ctx->r2 = requirements & both;
    mem.put32(task + 4, ctx->r2);
}

void dispatch_scheduler_tasks(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem,*ctx,40,16,4};
    Scheduler queue{{mem,*ctx}, uint32_t(ctx->r4)};
    const uint32_t signal = ctx->r5, display = ctx->r6;
    if (signal) {
        if (mem.u32(signal + 16) == 2) queue.call(revision(0x80075B70,0x80075BC0));
        ctx->r3 = extend(~(yield_requested | yielded));
        mem.put32(signal + 4, mem.u32(signal + 4) & ~(yield_requested | yielded));
        queue.call(revision(0x800769E0,0x80076A30), signal + 16);
        queue.call(revision(0x80076BEC,0x80076C3C), signal + 16);
        mem.put32(queue.current_sp(), signal);
        if (signal == display) mem.put32(queue.current_dp(), display);
    }
    ctx->r2 = display != signal;
    ctx->r3 = display && display != signal;
    if (ctx->r3) {
        const auto size = mem.u32(display + 60);
        const auto buffer = mem.u32(display + 56);
        const auto high = mem.u32(size);
        queue.call(revision(0x8007D7B0,0x8007D810), buffer, ctx->r5, high, mem.u32(size + 4));
        ctx->r2 = 1;
        mem.put32(global(0x800909B4), 1);
        mem.put32(global(0x800909B8), 0);
        mem.put32(queue.current_dp(), display);
    }
}

void yield_scheduler_graphics(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem,*ctx,24,16,0};
    ctx->r4 = extend(mem.u32(ctx->r4 + 628));
    ctx->r3 = extend(mem.u32(ctx->r4 + 16));
    ctx->r2 = 1;
    if (ctx->r3 == 1) {
        ctx->r2 = extend(mem.u32(ctx->r4 + 4) | yield_requested);
        mem.put32(ctx->r4 + 4, ctx->r2);
        invoke(revision(0x80076C20,0x80076C70), ram, ctx);
    }
}

void choose_scheduler_tasks(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem,*ctx,48,16,7};
    Scheduler queue{{mem,*ctx}, uint32_t(ctx->r4)};
    const uint32_t signal = ctx->r5, display = ctx->r6, free = ctx->r7;
    const auto remaining = queue.select(signal, display, free);
    if (remaining == free) ctx->r2 = extend(free);
    else queue.call(schedule, queue.base, signal, display, remaining);
}

} // namespace recovered
