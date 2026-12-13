#include "pak.h"

namespace recovered {
using namespace pak;
namespace {

struct PageLoop : Menu {
    uint32_t page;
    bool changing = false;
    bool timed_out = false;

    static bool title(uint32_t id) { return id == 2 || id == 3; }
    bool initialize() const {
        call(0x8004ECD8);
        return cpu.r2 != 0;
    }

    void change_page() {
        if (!changing || mem.s32(frames_queued) > 0) return;
        const bool entering = title(mem.u32(active_menu));
        if (entering || title(page)) {
            cpu.r4 = extend(mem.u32(global(0x800C0DD0)));
            cpu.r5 = entering ? 128 : 0;
            if (cpu.r4) call(revision(0x8006A200,0x8006A250));
        }
        changing = false;
        call(0x8004F230);
        page = mem.u32(active_menu);
        if (!initialize()) mem.put32(active_menu,0);
    }

    void poll_input() {
        call(connected,0,1);
        if (!cpu.r2) return;
        const auto left = do_lwl(mem.ram,cpu.r2,0,extend(input));
        const auto word = do_lwr(mem.ram,left,3,extend(input));
        cpu.r3 = extend(mem.s16(input + 4));
        do_swl(mem.ram,0,extend(old_input),word);
        do_swr(mem.ram,3,extend(old_input),word);
        mem.put16(old_input + 4,cpu.r3);
        call(read_pad,input);
        call(0x8004FB7C,input,old_input);
        if (!cpu.r2) return;
        call(0x8004DBDC,cpu.r2);
        const uint32_t requested = cpu.r2;
        cpu.r3 = extend(requested);
        mem.put32(active_menu,requested);
        if (page == requested) return;
        // The high bit requests a reload even if the page number is unchanged.
        changing = true;
        mem.put32(active_menu,requested & 0x7fffffffu);
    }

    void render() const {
        if (mem.s32(frames_queued) > 0) return;
        call(revision(0x80060D4C,0x80060D9C),viewport,1);
        call(revision(0x80062CDC,0x80062D2C),viewport,0,0);
        call(0x8004F304);
        call(revision(0x80061284,0x800612D4),events);
        mem.put32(frames_queued,mem.u32(frames_queued) + 1);
    }

    void retrace() {
        if (!changing && mem.u32(active_menu) && (mem.u32(clock_ticks) & 1)) {
            const auto queued = mem.u32(frames_queued);
            cpu.r4 = 0;
            if (!queued) {
                poll_input();
                render();
            }
        }
        const auto tick = mem.u32(clock_ticks);
        const auto idle = mem.u32(idle_ticks);
        cpu.r4 = extend(idle);
        cpu.r3 = title(mem.u32(active_menu));
        mem.put32(clock_ticks,tick + 1);
        mem.put32(idle_ticks,idle + 1);
        if (cpu.r3 && int32_t(idle + 1) > 900) {
            mem.put32(active_menu,0);
            timed_out = true;
        }
    }

    void run() {
        constexpr auto receive = revision(0x800766D0,0x80076720);
        const auto message = stack + 16;
        do {
            call(receive,events,message,0);
        } while (int32_t(cpu.r2) == -1);

        while (mem.u32(active_menu) || mem.s32(frames_queued) > 0) {
            change_page();
            call(receive,events,message,1);
            const int type = mem.s16(mem.u32(message));
            cpu.r3 = extend(type);
            switch (type) {
            case 1: retrace(); break;
            case 2: mem.put32(frames_queued,mem.u32(frames_queued) - 1); break;
            case 3:
                call(revision(0x80069FA8,0x80069FF8),3,0);
                mem.put32(frames_queued,mem.u32(frames_queued) + 3);
                break;
            default: break;
            }
        }
        call(0x8004F230);
    }
};

} // namespace

void run_menu_pages(uint8_t* ram,recomp_context* ctx) {
    Memory mem{ram,__func__};
    SavedFrame frame{mem,*ctx,48,24,5};
    constexpr uint32_t start_pages[] = {5,2,1};
    const uint32_t mode = ctx->r4;
    PageLoop loop{{{mem,*ctx},frame.base},uint32_t(ctx->r18)};
    mem.put32(frames_queued,0);
    mem.put32(idle_ticks,0);
    if (mode < 3) {
        loop.page = start_pages[mode];
        mem.put32(active_menu,loop.page);
    }
    mem.put32(previous_menu,mode);
    if (loop.initialize()) loop.run();
    mem.put32(frames_queued,0);
    ctx->r2 = loop.timed_out;
}

void open_options_menu(uint8_t* ram,recomp_context* ctx) {
    Memory mem{ram,__func__};
    SavedFrame frame{mem,*ctx,24,16,0};
    Calls menu{mem,*ctx};
    menu.call(play_sound,0,206,0,4096);
    menu.call(0x8004FEF4,0);
}

void open_title_menu(uint8_t* ram,recomp_context* ctx) {
    Memory mem{ram,__func__};
    SavedFrame frame{mem,*ctx,24,16,0};
    Calls{mem,*ctx}.call(0x8004FEF4,1);
}

} // namespace recovered
