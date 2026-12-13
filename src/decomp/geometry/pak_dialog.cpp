#include "pak.h"

namespace recovered {
using namespace pak;
namespace {

// A dialog has six fixed rows followed by up to four responses. Empty
// response slots and disabled choices are skipped when moving the cursor.
struct PakDialog : Menu {
    uint32_t record;
    static constexpr auto face = global(0x8008660C);
    static constexpr auto width = revision(0x800677C8,0x80067818);
    static constexpr auto length = revision(0x80076480,0x800764D0);
    static constexpr auto draw = revision(0x80067ED0,0x80067F20);

    uint32_t response(unsigned i) const { return mem.u32(record + 48 + 4*i); }
    bool enabled(unsigned i) const {
        return response(i) && !(mem.u32(record + 20) & (1u << (i & 31)));
    }
    uint32_t monitoring() const { return stack + 68; }
    uint32_t result() const { return stack + 76; }
    uint32_t cursor() const { return stack + 84; }
    uint32_t column() const { return stack + 92; }
    uint32_t initial_status() const { return stack + 100; }
    uint32_t last_status() const { return stack + 108; }

    void setup() {
        constexpr auto records = global(0x80087310);
        mem.put32(monitoring(),cpu.r5);
        mem.put32(result(),0);
        record = records;
        while (mem.u32(record) != uint32_t(cpu.r4)) record += 64;
        auto choice = mem.u32(record + 8);
        mem.put32(cursor(),choice);
        const auto first = response(choice);
        const auto start = mem.u32(cursor());
        if (!first || (mem.u32(record + 20) & (1u << (choice & 31)))) {
            do {
                choice = mem.u32(cursor()) + 1;
                if (int32_t(choice) >= 4) choice = 0;
                mem.put32(cursor(),choice);
            } while (choice != start && !enabled(choice));
        }
        cpu.r5 = 1;
        cpu.r6 = extend(records);
        if (mem.u32(monitoring())) {
            call(0x8004D7B0);
            mem.put32(initial_status(),cpu.r2);
            if (!cpu.r2) {
                call(0x8004D858);
                mem.put32(initial_status(),cpu.r2);
            }
        } else {
            mem.put32(initial_status(),0);
            mem.put32(last_status(),0);
        }
    }

    void move(int direction) const {
        auto i = mem.u32(cursor());
        cpu.r4 = 1;
        do {
            i = (i + direction) & 3;
            if (enabled(i)) {
                mem.put32(cursor(),i);
                return;
            }
        } while (i != mem.u32(cursor()));
    }

    bool pressed(unsigned mask) const {
        return (mem.u16(input) & mask) && !(mem.u16(old_input) & mask);
    }

    void poll_input() const {
        call(connected,0,1);
        if (!cpu.r2) return;
        const auto left = do_lwl(mem.ram,cpu.r2,0,extend(input));
        const auto word = do_lwr(mem.ram,left,3,extend(input));
        cpu.r3 = extend(mem.s16(input + 4));
        do_swl(mem.ram,0,extend(old_input),word);
        do_swr(mem.ram,3,extend(old_input),word);
        mem.put16(old_input + 4,cpu.r3);
        call(read_pad,input,1,old_input);
        if (mem.u32(result())) return;
        if (mem.u32(monitoring())) {
            if ((mem.u32(clock_ticks) & 3) == 3) {
                call(0x8004D858);
                mem.put32(last_status(),cpu.r2);
            } else mem.put32(last_status(),mem.u32(initial_status()));
        }
        const auto status = mem.u32(last_status());
        if (status != mem.u32(initial_status())) {
            if (mem.u32(active_menu) == 1) call(0x8004D8F4);
            mem.put32(result(),response(mem.u32(record + 4)));
            return;
        }
        if (pressed(0x800) || (mem.s8(input+3) > 64 && mem.s8(old_input+3) < 64)) move(-1);
        if (pressed(0x400) || (mem.s8(input+3) < -64 && mem.s8(old_input+3) >= -63)) move(1);
        if (pressed(0x4000)) mem.put32(result(),response(mem.u32(record + 12)));
        if (pressed(0x8000)) mem.put32(result(),response(mem.u32(cursor())));
    }

    void clear() const {
        call(revision(0x80060D4C,0x80060D9C),viewport,1);
        call(revision(0x80062CDC,0x80062D2C),viewport,0,0);
        const auto rectangle = stack + 48;
        mem.put16(rectangle + 4,480);
        mem.put16(rectangle + 6,240);
        mem.put16(rectangle + 2,0);
        mem.put16(rectangle,0);
        mem.put32(stack + 16,255);
        call(revision(0x80062A64,0x80062AB4),rectangle,0,0,0);
    }

    struct Ink { unsigned red,green,blue,alpha; };
    void style(uint32_t count,Ink ink) const {
        mem.put32(stack+16,count);
        mem.put32(stack+20,ink.red);
        mem.put32(stack+24,ink.green);
        mem.put32(stack+28,ink.blue);
        mem.put32(stack+32,ink.alpha);
    }

    // After startup the three context-sensitive responses share one label.
    uint32_t label(uint32_t text,bool started) const {
        if (started && (text == global(0x80087218) || text == global(0x8008723C)
                      || text == global(0x80087254))) return global(0x800872F8);
        return text;
    }

    void body() const {
        for (unsigned i = 0; i < 6; ++i) {
            const auto row = record + 24 + i*4;
            cpu.r5 = extend(mem.u32(row));
            if (!cpu.r5) continue;
            call(width,face);
            cpu.r4 = extend(mem.u32(row));
            mem.put32(column(),int32_t(480 - uint32_t(cpu.r2)) / 2);
            call(length);
            style(cpu.r2,{180,180,255,255});
            cpu.r7 = extend(mem.u32(row));
            call(draw,face,mem.u32(column()),40 + i*15);
        }
    }

    void measure_choices() const {
        int widest = 0;
        cpu.r6 = 1;
        for (unsigned i = 0; i < 4; ++i) {
            const auto text = response(i);
            if (!text || (mem.u32(record+20) & (1u << i))) continue;
            const auto caption = label(text,mem.u32(startup_done) != 0);
            mem.put32(stack+112,cpu.r6);
            call(width,face,caption);
            cpu.r6 = extend(mem.u32(stack+112));
            if (int32_t(cpu.r2) > widest) widest = int32_t(cpu.r2);
        }
        mem.put32(column(),(440 - widest) / 2);
    }

    Ink bullet(unsigned i,unsigned letter) const {
        constexpr auto bullet_template = global(0x80093CD0);
        auto first = do_lwl(mem.ram,1,0,extend(bullet_template));
        auto word = do_lwr(mem.ram,first,3,extend(bullet_template));
        do_swl(mem.ram,56,extend(stack),word);
        do_swr(mem.ram,59,extend(stack),word);
        const auto selected = mem.u32(cursor());
        mem.put8(stack+57,'A'+letter);
        if (selected != i) return {196,196,196,255};
        auto time = mem.u32(clock_ticks);
        auto wave = (time << 2) & 0x78;
        return {196,196,0,time & 32 ? 80 + wave : 200 - wave};
    }

    void choices() const {
        uint32_t row = record;
        unsigned letter = 0;
        for (unsigned i = 0; i < 4; ++i,row+=4) {
            if (!mem.u32(row+48) || (mem.u32(record+20) & (1u << i))) continue;
            const auto color = bullet(i,letter);
            auto x = mem.u32(column());
            const auto y = 145 + 15 * letter++;
            style(3,color);
            mem.put32(stack+116,row);
            call(draw,face,x,y,stack+56);
            row = mem.u32(stack+116);
            const bool started = mem.u32(startup_done) != 0;
            const auto caption = label(mem.u32(row+48),started);
            mem.put32(stack+116,row);
            call(length,caption);
            x = mem.u32(column());
            style(cpu.r2,color);
            call(draw,face,x+24,y,caption);
            row = mem.u32(stack+116);
        }
    }

    void render() const {
        if (mem.s32(frames_queued) > 0) return;
        clear();
        body();
        measure_choices();
        choices();
        cpu.r5 = 50;
        if (mem.u32(record+16) & 2) {
            style(16,{90,196,90,255});
            call(draw,face,50,220,global(0x80093CD4));
        }
        cpu.r5 = 300;
        if (mem.u32(record+16) & 1) {
            style(18,{90,90,196,255});
            call(draw,face,300,220,global(0x80093CE8));
        }
        call(revision(0x80061284,0x800612D4),events);
        mem.put32(frames_queued,mem.u32(frames_queued) + 1);
    }

    void refresh() const {
        call(revision(0x80078AE0,0x80078B30),1);
        call(revision(0x800553C0,0x800553E8),global(0x800C0E20));
    }

    void run() const {
        constexpr auto receive = revision(0x800766D0,0x80076720);
        const auto message = stack + 40;
        mem.put32(frames_queued,0);
        refresh();
        do {
            call(receive,events,message,0);
        } while (int32_t(cpu.r2) == -1);

        while (!mem.u32(result()) || mem.s32(frames_queued) > 0) {
            call(receive,events,message,1);
            const int type = mem.s16(mem.u32(message));
            switch (type) {
            case 1:
                cpu.r4 = 0;
                if (mem.u32(clock_ticks) & 1) {
                    poll_input();
                    render();
                }
                mem.put32(clock_ticks,mem.u32(clock_ticks)+1);
                break;
            case 2: mem.put32(frames_queued,mem.u32(frames_queued)-1); break;
            case 3:
                call(revision(0x80069FA8,0x80069FF8),3,0);
                mem.put32(frames_queued,mem.u32(frames_queued)+3);
                break;
            default: break;
            }
        }
        refresh();
        cpu.r2 = extend(mem.u32(result()));
        cpu.r3 = 2;
        mem.put32(frames_queued,0);
        mem.put32(menu_mode,2);
    }
};

} // namespace

void show_pak_dialog(uint8_t* ram,recomp_context* ctx) {
    Memory mem{ram,__func__};
    SavedFrame frame{mem,*ctx,160,120,9};
    PakDialog prompt{{{mem,*ctx},frame.base},0};
    prompt.setup();
    prompt.run();
}

} // namespace recovered
