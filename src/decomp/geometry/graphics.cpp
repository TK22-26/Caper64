#include "display.h"
#include "frame_events.hpp"

namespace recovered {
using namespace geometry;
namespace {

void emit_light(Memory mem, uint32_t command, uint32_t light, unsigned slot) {
    mem.put32(display_head, command + 8);
    const uint32_t offset = (slot * 3 + 3) & 0xff;
    mem.put32(command, light_address | (offset << 8));
    mem.put32(command + 4, light - 0x80000000u);
}

} // namespace

void emit_scene_lighting(uint8_t* ram, CpuContext* ctx) {
    Memory mem{ram, __func__};
    const uint32_t ambient = ctx->r4, sources = ctx->r5;
    const uint32_t count = ctx->r6 ? ctx->r6 : 1;
    const auto head = mem.u32(display_head);
    mem.put32(global(0x800BFB7C), count);
    mem.put32(global(0x800B5874), ambient);
    mem.put32(global(0x800BB0EC), sources);

    // The original advances the command cursor separately for each word
    // pair, including both geometry-mode commands around the pipe sync.
    for (unsigned offset = 8; offset <= 32; offset += 8) mem.put32(display_head, head + offset);
    mem.put32(head, set_geometry);
    mem.put32(head + 4, lighting);
    mem.put32(head + 8, pipe_sync);
    mem.put32(head + 12, 0);
    mem.put32(head + 16, set_geometry);
    mem.put32(head + 20, lighting);
    mem.put32(head + 24, light_count);
    mem.put32(head + 28, count * 24);
    for (uint32_t i = 0; i < count; ++i) {
        emit_light(mem, mem.u32(display_head), sources + 16*i, i + 1);
    }
    const auto tail = mem.u32(display_head);
    emit_light(mem, tail, ambient, count + 1);
    mem.put32(display_head, tail + 16);
    mem.put32(tail + 8, pipe_sync);
    mem.put32(tail + 12, 0);
    ctx->r2 = extend(pipe_sync);
    ctx->r3 = extend(count + 1);
}

void allocate_graphics_buffers(uint8_t* ram, CpuContext* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 24, 16, 1};
    constexpr auto shared = global(0x800B0634);
    constexpr auto first_pair = global(0x800BB2A4), second_pair = global(0x800BFDA0);
    auto allocate = [&](uint32_t bytes, uint32_t slot) {
        ctx->r4 = bytes;
        invoke(0x80054CAC, ram, ctx);
        mem.put32(slot, ctx->r2);
        return uint32_t(ctx->r2);
    };
    auto release = [&](uint32_t slot) {
        ctx->r4 = extend(mem.u32(slot));
        invoke(0x80054D9C, ram, ctx);
    };
    if (!allocate(0x40000, shared)) return;
    const auto first = allocate(0x17E20, first_pair);
    ctx->r3 = extend(first);
    if (!first) {
        release(shared);
        ctx->r2 = 0;
        return;
    }
    mem.put32(first_pair + 4, first + 0xBF10);
    const auto second = allocate(0x1A900, second_pair);
    ctx->r6 = extend(second);
    if (!second) {
        ctx->r5 = extend(0x80380000);
        release(first_pair);
        release(shared);
        ctx->r2 = 0;
        return;
    }
    mem.put32(second_pair + 4, second + 0xD480);

    auto pair = [&](uint32_t slot, uint32_t data, uint32_t stride) {
        mem.put32(slot, data);
        mem.put32(slot + 4, data + stride);
    };
    pair(global(0x800BB0B8), global(0x800AE620), 0x400);
    pair(global(0x800AEE20), global(0x800AEE30), 0xC00);
    pair(global(0x800ADC04), global(0x800ADC10), 0x400);
    pair(global(0x800AE414), global(0x800AE420), 0x200);
    mem.put32(global(0x800BB4F4), 480);
    mem.put32(global(0x800BB174), 240);
    mem.put32(global(0x800BB000), 10);
    mem.put32(global(0x800BFB6C), 0x8038F800);
    mem.put32(global(0x800BFB70), 0x803C7C00);
    mem.put32(global(0x800BAF80), 0);
    mem.put32(global(0x800BB4C4), 0);
    mem.put32(global(0x800B2FD0), 1000);
    ctx->r3 = 1000;
    ctx->r2 = 1;
}

void bind_viewport(uint8_t* ram, CpuContext* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 32, 16, 2};
    const uint32_t camera = ctx->r4;
    constexpr auto viewport_head = global(0x800AE410), matrix_head = global(0x800BBA20);
    const auto viewport = mem.u32(viewport_head);
    mem.put16(viewport, mem.u32(camera + 68) * 2);
    mem.put16(viewport + 6, 0);
    mem.put16(viewport + 2, mem.u32(camera + 72) * 2);
    mem.put16(viewport + 8, 2 * (2 * mem.u32(camera + 76) + mem.u32(camera + 68)));
    mem.put32(global(0x800C0DE8), camera);
    mem.put16(viewport + 14, 0);
    mem.put16(viewport + 10, 2 * (2 * mem.u32(camera + 80) + mem.u32(camera + 72)));
    const bool reduced_depth = ctx->r5 != 0, near_layer = reduced_depth && ctx->r6 != 0;
    mem.put16(viewport + 4, near_layer ? 155 : reduced_depth ? 255 : 511);
    mem.put16(viewport + 12, near_layer ? 100 : 511);

    auto coordinate = [](uint32_t value) {
        return uint32_t(truncate_word(float(int32_t(value)) * 4.0f)) & 0xfff;
    };
    const auto left = coordinate(mem.u32(camera + 76));
    const auto top = coordinate(mem.u32(camera + 80));
    const auto head = mem.u32(display_head);
    mem.put32(head, 0xED000000 | (left << 12) | top);
    const auto right = coordinate(mem.u32(camera + 76) + mem.u32(camera + 68));
    const auto bottom = mem.u32(camera + 72) + mem.u32(camera + 80);
    mem.put32(display_head, head + 8);
    const auto data = mem.u32(viewport_head);
    mem.put32(display_head, head + 16);
    mem.put32(head + 8, 0xDC080008);
    ctx->f0.fl = float(int32_t(bottom)) * 4;
    ctx->r4 = extend(camera);
    ctx->r5 = extend(mem.u32(matrix_head));
    ctx->r6 = extend(head);
    ctx->r7 = extend(0xDC080008);
    mem.put32(viewport_head, data + 16);
    mem.put32(head + 12, data - 0x80000000u);
    ctx->r3 = coordinate(bottom);
    mem.put32(head + 4, (right << 12) | ctx->r3);
    invoke(revision(0x80057F60,0x80057FB0), ram, ctx);

    const auto tail = mem.u32(display_head), matrix = mem.u32(matrix_head);
    mem.put32(tail, 0xDA380007);
    mem.put32(tail + 4, matrix - 0x80000000u);
    mem.put32(tail + 8, 0xDB0E0000);
    const auto normalization = mem.u32(camera + 64);
    for (unsigned offset : {8u,16u,24u}) mem.put32(display_head, tail + offset);
    mem.put32(matrix_head, matrix + 64);
    mem.put32(tail + 16, pipe_sync);
    mem.put32(tail + 20, 0);
    mem.put32(tail + 12, normalization);
    ctx->r2 = extend(pipe_sync);
    ctx->r3 = extend(tail);
}

void emit_colored_rectangle(uint8_t* ram, CpuContext* ctx) {
    Memory mem{ram, __func__};
    const auto stack = uint32_t(ctx->r29);
    mem.put32(stack - 16, ctx->r16);
    mem.put32(stack - 12, ctx->r17);
    mem.put32(stack - 8, ctx->r18);
    const auto color = rgba(mem.u8(stack + 19), mem.u8(stack + 23),
                            mem.u8(stack + 27), mem.u8(stack + 31));
    DisplayList dl{mem};
    ctx->r3 = extend(dl.next);
    dl.sync();
    dl.emit(cycle_type);
    dl.emit(primitive_color, color);
    dl.emit(render_mode, 0x00504340);
    dl.emit(0xFCFFFFFF, 0xFFFDF6FB);
    dl.emit(texture_off);
    dl.sync();
    dl.emit(fill_color, 0x10001);
    dl.emit(fill_rect | rectangle_xy(ctx->r4 + ctx->r6, ctx->r5 + ctx->r7),
            rectangle_xy(ctx->r4, ctx->r5));
    dl.sync();
    ctx->r2 = extend(dl.next);
    ctx->r18 = extend(mem.u32(stack - 8));
    ctx->r17 = extend(mem.u32(stack - 12));
    ctx->r16 = extend(mem.u32(stack - 16));
}

void emit_rectangle_bounds(uint8_t* ram, CpuContext* ctx) {
    Memory mem{ram, __func__};
    const uint32_t bounds = ctx->r4;
    DisplayList setup{mem};
    const auto alpha = mem.u8(ctx->r29 + 19);
    setup.sync();
    setup.emit(0xD9FCF9FE);
    if (alpha == 255) {
        setup.emit(cycle_type, 0x300000);
        setup.emit(0xFCFFFFFF, 0xFFFE793C);
        setup.emit(render_mode);
        setup.emit(fill_color, solid_pair(ctx->r5, ctx->r6, ctx->r7));
    } else {
        setup.emit(cycle_type);
        setup.emit(primitive_color, rgba(ctx->r5,ctx->r6,ctx->r7,alpha));
        setup.emit(0xFCFFFFFF, 0xFFFDF6FB);
        setup.emit(render_mode, 0x00504240);
        setup.emit(fill_color, 0x10001);
    }
    DisplayList dl{mem};
    dl.emit(texture_off);
    dl.sync();
    const auto right = mem.s16(bounds) + mem.s16(bounds + 4);
    const auto bottom = mem.s16(bounds + 2) + mem.s16(bounds + 6);
    const auto corner = rectangle_xy(mem.u16(bounds), mem.u16(bounds + 2));
    dl.emit(fill_rect | rectangle_xy(right, bottom), corner);
    dl.sync();
    ctx->r2 = extend(dl.next);
    ctx->r3 = extend(corner);
}

void clear_scene_buffers(uint8_t* ram, CpuContext* ctx) {
    Memory mem{ram, __func__};
    const uint32_t camera = ctx->r4;
    DisplayList dl{mem};
    const auto index = mem.u32(frame_index);
    constexpr uint32_t full_screen = fill_rect | (479u << 14) | (239u << 2);
    constexpr uint32_t color_image = 0xFF1001DF;
    dl.emit(cycle_type, 0x300000);
    dl.emit(render_mode);
    dl.emit(color_image, 0x400);
    dl.emit(fill_color, 0xFFFCFFFC);
    dl.emit(full_screen);
    dl.sync();
    dl.emit(color_image, mem.u32(color_buffers + 4 * index) - 0x80000000u);
    if (ctx->r5) {
        const auto top = mem.u32(camera + 80);
        if (top != 0) {
            dl.emit(fill_color, 0x10001);
            dl.emit(fill_rect | rectangle_xy(479, top - 1));
            dl.sync();
        }
        // The lower limit uses the word at +76, including when the two
        // viewport offsets differ. This is also used by the inner fill.
        const auto bottom = mem.u32(camera + 76) + mem.u32(camera + 72);
        if (bottom != 240) {
            DisplayList lower{mem};
            lower.emit(fill_color, 0x10001);
            lower.emit(full_screen, rectangle_xy(0, bottom));
            lower.sync();
        }
        const auto inner_top = mem.u32(camera + 80);
        const auto inner_end = mem.u32(camera + 76) + mem.u32(camera + 72);
        DisplayList interior{mem};
        const auto color = solid_pair(mem.u8(global(0x800B328C)), mem.u8(global(0x800C02C0)),
                                      mem.u8(global(0x800B329C)));
        interior.emit(fill_color, color);
        interior.emit(fill_rect | rectangle_xy(479, inner_end - 1), rectangle_xy(0, inner_top));
    }
    DisplayList end{mem};
    ctx->r2 = extend(end.next);
    ctx->r3 = extend(pipe_sync);
    end.sync();
}

void begin_scene_list(uint8_t* ram, CpuContext* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 24, 16, 1};
    const auto offset = 4 * mem.u32(frame_index);
    const auto code = global(0x8008FF10) + 8 * mem.u32(microcode);
    const auto axes = mem.u32(lookat_buffers + offset);
    const auto viewport = mem.u32(viewport_buffers + offset);
    const auto matrices = mem.u32(matrix_buffers + offset);
    DisplayList initial{mem, mem.u32(display_buffers + offset)};
    ctx->r3 = extend(initial.next);
    ctx->r7 = extend(mem.u32(code + 4));
    ctx->r6 = extend(mem.u32(code));
    initial.emit(0xE1000000, ctx->r7);
    initial.emit(0xDD0007FF, ctx->r6);
    initial.emit(call_list, global(0x8FF20));
    mem.put32(global(0x800BB9E0), 0);
    mem.put32(global(0x800C06AC), 0);
    mem.put32(lookat_cursor, axes);
    mem.put32(global(0x800AE410), viewport);
    mem.put32(matrix_cursor, matrices);
    invoke(revision(0x80060AC0,0x80060B10), ram, ctx);

    const auto far_fog = mem.u32(global(0x800B2FD0)), near_fog = mem.u32(global(0x800BB000));
    const int32_t span = far_fog - near_fog;
    if (!span) {
        do_break(revision(0x80060E60,0x80060EB0));
        return;
    }
    const uint32_t factor = 128000 / span;
    const int32_t bias = int32_t((500u - near_fog) << 8);
    if (span == -1 && bias == INT32_MIN) {
        do_break(revision(0x80060EB0,0x80060F00));
        return;
    }
    DisplayList dl{mem};
    const auto environment = rgba(mem.u8(global(0x800C15D0)), mem.u8(global(0x800BAFEC)),
                                  mem.u8(global(0x800BB0B1)), 255);
    const auto blue = mem.u8(global(0x800B329C));
    const auto fog = rgba(mem.u8(global(0x800B328C)), mem.u8(global(0x800C02C0)), blue, 255);
    dl.emit(call_list, global(0x8FFD0));
    dl.emit(set_geometry, 0x10000);
    dl.sync();
    dl.emit(0xF9000000, 0xFFFFFFFF);
    dl.emit(0xFB000000, environment);
    dl.emit(0xF8000000, fog);
    dl.emit(0xDB080000, (factor << 16) | uint16_t(bias / span));
    dl.sync();
    dl.emit(0xD9FEFFFF);
    dl.sync();
    ctx->r2 = extend(mem.u32(frame_index));
    ctx->r3 = blue << 8;
}

void emit_model_list(uint8_t* ram, CpuContext* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 56, 48, 1};
    const uint32_t model = ctx->r4, list = ctx->r5;
    DisplayList start{mem};
    start.emit(0xDB060008, mem.u32(mem.u32(model + 68)) & 0xffffff);
    if (mem.u32(model + 132) & 8) {
        auto count = [&] { return mem.u16(mem.u32(model + 136) + 48); };
        for (unsigned i = 0; i < count(); ++i) {
            DisplayList segment{mem};
            const auto pointer = mem.u32(mem.u32(model + 140) + 4*i);
            segment.emit(0xDB060000 | ((16 + 4*i) & 0xffff), pointer & 0xffffff);
        }
    }
    if (mem.u32(model + 132) & 0x40) {
        const auto divisor = read_double(mem, global(0x80093F60));
        auto coordinate = [&](uint32_t address) {
            return double(float(mem.s32(address))) / divisor;
        };
        constexpr auto eye = global(0x800BB9A8);
        ctx->r5 = extend(std::bit_cast<uint32_t>(float(coordinate(eye))));
        ctx->r6 = extend(std::bit_cast<uint32_t>(float(coordinate(eye + 4))));
        ctx->r7 = extend(std::bit_cast<uint32_t>(float(coordinate(eye + 8))));
        for (unsigned axis : {0u,4u,8u}) {
            ctx->f0.d = coordinate(model + 196 + axis);
            ctx->f0.fl = float(ctx->f0.d);
            mem.putf(frame.base + 16 + axis, ctx->f0.fl);
        }
        store(mem, frame.base + 28, Vec3f{0,1,0});
        ctx->r4 = extend(mem.u32(lookat_cursor));
        invoke(revision(0x800564E0,0x80056530), ram, ctx);
        DisplayList reflection{mem};
        const auto axes = mem.u32(lookat_cursor);
        reflection.emit(light_address, axes);
        reflection.emit(light_address | 0x300, axes + 16);
        mem.put32(lookat_cursor, axes + 32);
    }
    DisplayList dl{mem};
    ctx->r3 = extend(dl.next);
    ctx->r2 = extend(list - 0x80000000u);
    dl.sync();
    dl.emit(call_list, ctx->r2);
}

void submit_scene_list(uint8_t* ram, CpuContext* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 24, 16, 0};
    const uint32_t head = mem.u32(display_head), index = mem.u32(frame_index);
    const auto offset = index * 4, task_offset = index * 112;
    constexpr auto tasks = global(0x800C14C8);
    const auto task = tasks + task_offset;
    const auto completion = global(0x800B0630) + 2*index;

    mem.put32(head, 0xE9000000);
    mem.put32(head + 4, 0);
    mem.put32(head + 8, 0xDF000000);
    mem.put32(head + 12, 0);
    const auto start = mem.u32(display_buffers + offset);
    const auto matrices = mem.u32(matrix_buffers + offset);
    const auto axes = mem.u32(lookat_buffers + offset);
    mem.put16(completion, 2);
    mem.put32(task + 64, mem.u32(display_buffers + offset));
    const auto data = mem.u32(display_buffers + offset);
    mem.put32(display_head, head + 8);

    // The RSP task begins sixteen bytes into the scheduler record.
    mem.put32(task + 16, 1);
    mem.put32(task + 20, 4);
    mem.put32(task + 24, global(0x80080040));
    const auto code = global(0x8008FF10) + 8 * mem.u32(microcode);
    const auto end = head + 16;
    mem.put32(display_head, end);
    mem.put32(task + 28, 0xd0);
    // The task stores a shifted byte difference. The statistics beside
    // it use ordinary counts of commands, matrices and reflected axes.
    const auto data_size = (end - data) << 3;
    mem.put32(task + 68, data_size);
    mem.put32(global(0x800C0234), (end - start) >> 3);
    mem.put32(task + 32, mem.u32(code));
    const auto matrix_end = mem.u32(matrix_cursor), axes_end = mem.u32(lookat_cursor);
    const auto code_data = mem.u32(code + 4);
    mem.put32(global(0x800B2FC8), (matrix_end - matrices) >> 6);
    mem.put32(task + 44, 0x800);
    mem.put32(task + 40, code_data);
    const auto work = mem.u32(global(0x800BB0B8) + offset);
    mem.put32(global(0x800BFB78), (axes_end - axes) >> 5);
    mem.put32(task + 48, work);
    mem.put32(task + 52, 0x400);
    const auto output = mem.u32(global(0x800B0634));
    mem.put32(task + 56, output);
    mem.put32(task + 60, output + 0x40000);
    const auto yield_buffer = mem.u32(global(0x800AEE20) + offset);
    mem.put32(task + 76, 0xC00);
    mem.put32(task + 8, 0x67);
    mem.put32(task + 80, ctx->r4);
    mem.put32(task + 84, completion);
    mem.put32(task + 72, yield_buffer);
    mem.put32(task, 0);
    mem.put32(task + 12, mem.u32(color_buffers + offset));

    ctx->r3 = extend(yield_buffer);
    ctx->r5 = extend(task_offset);
    ctx->r6 = extend(code_data);
    ctx->r7 = extend(data_size);
    invoke(revision(0x80075B70,0x80075BC0), ram, ctx);
    ctx->r4 = extend(global(0x800C0E20));
    invoke(revision(0x800553B8,0x800553E0), ram, ctx);
    ctx->r3 = extend(mem.u32(frame_index));
    ctx->r4 = ctx->r2;
    ctx->r5 = extend(tasks + uint32_t(ctx->r3) * 112);
    ctx->r6 = 1;
    caper::timing::notify(caper::timing::Event::submit, start);
    invoke(revision(0x80076800,0x80076850), ram, ctx);
    ctx->r2 = extend(mem.u32(frame_index) ^ 1);
    mem.put32(frame_index, ctx->r2);
}

} // namespace recovered
