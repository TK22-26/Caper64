#include "pak.h"

namespace recovered {
using namespace pak;
namespace {

struct MenuPainter : Menu {
    uint32_t offset;
    unsigned alpha, red;

    uint32_t entry() const { return mem.u32(options) + offset; }
    uint32_t current() const {
        cpu.r3 = extend(entry());
        return uint32_t(cpu.r3);
    }
    uint32_t panel(uint32_t id) const {
        call(0x8004D580,id);
        return cpu.r2;
    }
    uint32_t green() const { return stack + 95; }
    uint32_t blue() const { return stack + 103; }
    uint32_t y() const { return stack + 76; }
    uint32_t highlight() const { return stack + 84; }
    bool selected(uint32_t item) const {
        return mem.u32(item + 8) || mem.u32(item + 12);
    }

    // Inactive entries are drawn first, then the selected and highlighted ones.
    bool visible() const {
        const auto item = current();
        if (!mem.u32(item)) return false;
        if (!mem.u32(stack + 68) && !selected(item)) return true;
        return mem.u32(stack + 68) == 1 && selected(current());
    }

    void opacity() {
        const auto item = entry();
        alpha = red = 255;
        mem.put8(blue(),255);
        mem.put8(green(),255);
        const auto flags = mem.u32(item + 84);
        if (flags & 8) {
            const auto value = mem.u32(item + 88);
            if (value < 255) {
                mem.put32(item + 88,value + 2);
                if (value + 2 > 255) mem.put32(item + 88,255);
            }
            alpha = mem.u32(entry() + 88);
        } else if ((flags & 2) || ((flags & 4) && mem.u32(item + 8))) {
            const auto time = mem.u32(clock_ticks);
            const auto wave = (time << 2) & 0x78;
            alpha = time & 0x20 ? 80 + wave : 200 - wave;
        } else {
            const auto fading = current();
            if (mem.u32(fading + 84) & 0x10) {
                auto value = mem.u32(fading + 88);
                if (value) {
                    if (value & 0x80000000) {
                        value += 30;
                        if (value > 0x800000ff) value = 255;
                    } else value = value < 30 ? 0 : value - 30;
                    mem.put32(entry() + 88,value);
                }
                alpha = mem.u32(entry() + 88) & 0x7fffffff;
            }
        }
        const auto reset = current();
        if ((mem.u32(reset + 84) & 4) && !mem.u32(reset + 8)) {
            mem.put32(reset + 88, 0);
            alpha = 255;
        }
    }

    void color(unsigned flags, bool text) {
        if (!mem.u32(highlight())) return;
        if (flags & 0x200) {
            mem.put8(green(),90);
            red = 90;
        } else if (flags & 0x400) {
            mem.put8(blue(),90);
            red = 90;
        } else {
            mem.put8(blue(),0);
            if (!text) mem.put8(green(),0);
        }
    }

    void sprite(uint32_t image, uint32_t x, uint32_t vertical, bool tinted,
                bool background = false, bool slider = false) const {
        constexpr int normal = 1024;
        mem.put32(stack + 16, normal);
        mem.put32(stack + 20, (mem.u32(image + 4) >> 1) & 1);
        const auto flags = mem.u32(image + 4);
        if (slider) cpu.r3 = flags & 1;
        mem.put32(stack + 24, flags & 1);
        mem.put32(stack + 28, 0);
        mem.put32(stack + 32, tinted ? red : 255);
        mem.put32(stack + 36, tinted ? mem.u8(green()) : 255);
        mem.put32(stack + 40, tinted ? mem.u8(blue()) : 255);
        mem.put32(stack + 44, background ? 255 : uint8_t(alpha));
        const auto pixels = mem.u32(image + 24);
        if (tinted) vertical = mem.u32(y());
        if (slider) vertical = mem.u32(vertical + 52);
        call(revision(0x80061F04,0x80061F54), pixels, x, vertical, normal);
    }

    uint32_t slider(uint32_t x) const {
        auto thumb = panel(mem.u32(entry() + 44));
        if (!thumb) return x;
        const auto selection = current();
        if (selected(selection)) {
            if (const auto chosen = panel(mem.u32(selection + 48))) thumb = chosen;
        }
        const auto item = entry();
        const auto end = mem.u32(item + 60), begin = mem.u32(item + 56);
        const auto range = int32_t((end - begin) * mem.u32(item + 64));
        x = begin + range / 100;
        sprite(thumb,x,item,false,false,true);
        return x;
    }

    void label(uint32_t text, uint32_t x) {
        call(revision(0x80076480,0x800764D0),text);
        const uint32_t length = cpu.r2;
        const auto flags = mem.u32(entry() + 84);
        cpu.r3 = extend(flags);
        const auto letters = global(flags & 0x40 ? 0x8008660C : flags & 0x20 ? 0x80084F80 : 0x80085704);
        color(flags,true);
        mem.put32(stack + 20, red);
        const auto g = mem.u8(green());
        const auto baseline = mem.u32(y());
        mem.put32(stack + 24, g);
        const auto b = mem.u8(blue());
        mem.put32(stack + 16, length);
        mem.put32(stack + 28, b);
        mem.put32(stack + 32, uint8_t(alpha));
        call(revision(0x80067ED0,0x80067F20),letters,x,baseline,text);
    }

    void draw() {
        opacity();
        const auto base = mem.u32(entry() + 20);
        mem.put32(highlight(),0);
        auto image = panel(base);
        const auto text = image ? mem.u32(image + 28) : 0;
        if (text) image = 0;
        const auto item = entry();
        const auto top = mem.u32(item + 28);
        auto x = mem.u32(item + 24);
        mem.put32(y(),top);
        const bool chosen = mem.u32(item + 8) != 0;
        auto original_y = mem.u32(y());
        if (chosen || mem.u32(item + 12)) {
            const auto focus = mem.u32(item + 32);
            if (focus == 0xffffffffu) mem.put32(highlight(),1);
            else if (!text && focus) {
                const auto lower = image, original_x = x;
                image = panel(focus);
                const auto highlighted = entry();
                original_y = mem.u32(y());
                x = mem.u32(highlighted + 36);
                cpu.r3 = extend(mem.u32(highlighted + 40));
                mem.put32(y(),cpu.r3);
                if (lower) sprite(lower,original_x,original_y,false,true);
            }
        }
        const auto flags = mem.u32(entry() + 84);
        if (flags & 0x100) {
            red /= 3;
            const auto g = mem.u8(green()) / 3;
            const auto b = mem.u8(blue()) / 3;
            cpu.r3 = g;
            cpu.r5 = 170;
            mem.put8(green(),g);
            mem.put8(blue(),b);
        }
        if (image) {
            color(flags,false);
            sprite(image,x,0,true);
        }
        x = slider(x);
        if (text) label(text,x);
    }
};

} // namespace

void draw_menu_page(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem,*ctx,152,112,9};
    MenuPainter painter{{{mem,*ctx},frame.base},0,255,255};
    if (mem.u32(menu_mode)) {
        const auto rectangle = frame.base + 48;
        mem.put16(rectangle + 4,480);
        mem.put16(rectangle + 6,240);
        mem.put16(rectangle + 2,0);
        mem.put16(rectangle,0);
        mem.put32(frame.base + 16,255);
        painter.call(revision(0x80062A64,0x80062AB4), rectangle,0,0,0);
        ctx->r2 = extend(mem.u32(menu_mode) - 1);
        mem.put32(menu_mode,ctx->r2);
        return;
    }
    ctx->r2 = 0;
    if (!mem.u32(panels) || !mem.u32(options)) return;
    const auto pass = frame.base + 68, index = frame.base + 60;
    mem.put32(pass,0);
    unsigned next;
    do {
        const auto count = mem.u32(option_count);
        mem.put32(index,0);
        if (count) {
            painter.offset = 0;
            for (;;) {
                if (painter.visible()) painter.draw();
                const auto i = mem.u32(index) + 1;
                const auto end = mem.u32(option_count);
                painter.offset += option_stride;
                mem.put32(index,i);
                if (i >= end) break;
            }
        }
        next = mem.u32(pass) + 1;
        mem.put32(pass,next);
    } while (int32_t(next) < 2);
    ctx->r2 = 0;
}

} // namespace recovered
