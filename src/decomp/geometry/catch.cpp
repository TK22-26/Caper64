#include "chase.h"

namespace recovered {
using namespace chase;
namespace {

constexpr auto assets = global(0x800C0D88);
constexpr auto room = global(0x800B7960);
constexpr auto music = global(0x800B3280);
constexpr auto sound_data = global(0x800C15AC);
constexpr auto mark_test = revision(0x8005E480,0x8005E4D0);
constexpr auto show_part = revision(0x8005B394,0x8005B3E4);

struct Stack {
    unsigned count, top, pieces, frame, active;
};
constexpr Stack first{356, 392, 512, 332, 268};
constexpr Stack second{352, 396, 420, 336, 264};

bool catch_piece(Scene scene, Actor actor, Actor falling, Stack stack, uint32_t points) {
    auto [mem, cpu] = scene;
    const auto count = actor.base + stack.count;
    if (mem.u32(count) >= 12) return false;
    const auto top = actor.base + stack.top;
    scene.call(mark_test, falling.base, mem.u32(top), points, points + 16);
    if (!cpu.r2) return false;
    const auto next = mem.u32(actor.base + stack.pieces + mem.u32(count) * 4);
    mem.put32(top, next);
    scene.call(show_part, next, 1);
    mem.put32(count, mem.u32(count) + 1);
    scene.call(remove_object, falling.base);
    mem.put32(actor.base + stack.frame, 0);
    mem.put32(actor.base + stack.active, 1);
    scene.call(sound, actor.base, 0x36, 0, unit);
    return true;
}

bool bounce_piece(Scene scene, Actor actor, Actor falling, uint32_t points) {
    auto [mem, cpu] = scene;
    scene.call(mark_test, falling.base, mem.u32(actor.base + 412), points, points + 16);
    const bool hit_head = cpu.r2 != 0;
    if (!hit_head && !scene.touches(falling.base, actor.base, points)) return false;
    store(mem, points + 32, Vec3i{});
    mem.put32(cpu.r29 + 16, 0xffff);
    scene.call(revision(0x8005EA68,0x8005EAB8), points, falling.velocity(), points + 16, points + 32);
    if (!cpu.r2) return false;
    const auto v = integer_vector(mem, falling.velocity());
    const Vec3i reduced{v.x - (v.x >> 3), v.y - (v.y >> 3), v.z - (v.z >> 3)};
    store(mem, falling.velocity(), reduced);
    if (hit_head) {
        cpu.r3 = extend(reduced.z);
        mem.put32(actor.base + 328, 0);
        mem.put32(actor.base + 260, 1);
        scene.call(sound, actor.base, 0x39, 0, unit);
    } else {
        cpu.r3 = extend(v.z >> 3);
    }
    return true;
}

void position_catcher(Scene scene, uint32_t actor, uint32_t settings) {
    auto [mem,cpu] = scene;
    mem.put32(actor + 164, mem.u32(settings));
    for (unsigned axis : {0u, 4u, 8u}) {
        uint32_t value;
        if (axis == 4) value = mem.u32(settings + 24);
        else {
            const auto end = mem.u32(settings + 32 + axis);
            const auto start = mem.u32(settings + 20 + axis);
            value = start + int32_t(end - start) / 2;
        }
        mem.put32(actor + 272 + axis, value);
        mem.put32(actor + 12 + axis, value);
    }
    const auto rotation = integer_vector(mem, settings + 8);
    cpu.r3 = extend(rotation.y);
    store(mem, actor + 36, rotation);
    mem.put32(actor + 308, 0);
    mem.put32(actor + 312, 0);
    scene.call(distance, actor + 272, settings + 20, rotation.z);
    mem.put32(actor + 360, cpu.r2);
    store(mem, actor + 284, integer_vector(mem, settings + 20));
    store(mem, actor + 296, integer_vector(mem, settings + 32));
    const auto part = mem.u32(actor + 420);
    const auto left = mem.u32(actor + 496), right = mem.u32(actor + 508);
    cpu.r3 = extend(right);
    for (unsigned field : {352, 356, 264, 268, 260, 348, 324}) mem.put32(actor + field, 0);
    mem.put32(actor + 392, left);
    mem.put32(actor + 396, right);
    mem.put32(actor + 252, mem.u32(settings + 4));
    constexpr auto hide = revision(0x8005B32C,0x8005B37C);
    scene.call(hide, part, 0);
    scene.call(hide, mem.u32(actor + 512), 0);

    mem.put32(cpu.r29 + 16, 0);
    scene.call(animate, actor, actor + 400, mem.u32(actor + 364), 0);
    scene.call(revision(0x8005BC00,0x8005BC50), actor);
    if (!mem.u32(actor + 68)) scene.call(revision(0x8005B6D8,0x8005B728), actor);
    const auto y = mem.s32(mem.u32(actor + 496) + 200);
    const auto other = mem.u32(actor + 508);
    mem.put32(actor + 316, y / unit);
    mem.put32(actor + 320, mem.s32(other + 200) / unit);

    // Embed the thrower's placement and allowed landing area in this actor.
    store(mem, actor + 180, integer_vector(mem, mem.u32(settings + 52) + 40));
    store(mem, actor + 168, integer_vector(mem, mem.u32(settings + 52) + 16));
    store(mem, actor + 216, integer_vector(mem, settings + 20));
    store(mem, actor + 228, integer_vector(mem, settings + 32));
    store(mem, actor + 192, integer_vector(mem, mem.u32(settings + 44) + 40));
    store(mem, actor + 204, integer_vector(mem, mem.u32(settings + 48) + 40));
    mem.put32(actor + 240, global(0x80093668));
    mem.put32(actor + 244, global(0x80093674));
    mem.put32(actor + 248, actor);
    mem.put32(actor + 64, 1);
    cpu.r3 = 1;
}

} // namespace

void catch_target_height(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    const uint32_t actor = ctx->r4;
    ctx->r3 = extend(mem.u32(actor + 356));
    const bool lower = mem.u32(actor + 352) < uint32_t(ctx->r3);
    ctx->r2 = extend(mem.u32(actor + (lower ? 320 : 316)));
}

void begin_catch_fade(uint8_t* ram, recomp_context* ctx) {
    Scene{{ram, __func__}, *ctx}.fade(ctx->r5 + 184, 9);
}

void finish_catch_round(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 32, 16, 2};
    Scene scene{mem,*ctx};
    const uint32_t actor = ctx->r4, state = ctx->r5;
    mem.put32(mem.u32(global(0x800B3288)) + 64, 0);
    const auto owner = mem.u32(state + 88);
    mem.put32(global(0x800BB014), 0);
    mem.put32(owner + 64, 0);
    scene.call(revision(0x8005B420,0x8005B470));
    scene.call(0x800493BC, mem.u32(global(0x800BBA80)));
    scene.call(remove_object, actor);
    scene.call(remove_object, mem.u32(state + 92));
    if (const auto data = mem.u32(sound_data)) {
        scene.call(0x80039FBC, data, mem.u32(global(0x800C06C0)), 0);
        mem.put32(sound_data, 0);
    }
    if (const auto cue = mem.u32(global(0x800BFB80))) {
        scene.call(revision(0x80069B90,0x80069BE0), cue);
        mem.put32(music, ctx->r2);
    }
}

void resolve_catch_contact(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 96, 72, 4};
    const Actor actor{uint32_t(ctx->r4)}, falling{uint32_t(ctx->r5)};
    Scene scene{mem,*ctx};
    const auto points = frame.base + 24;
    if (catch_piece(scene, actor, falling, first, points) ||
        catch_piece(scene, actor, falling, second, points)) {
        ctx->r2 = 0;
        return;
    }
    ctx->r2 = bounce_piece(scene, actor, falling, points);
}

void filter_catch_contact(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 24, 16, 0};
    ctx->r3 = extend(mem.u32(ctx->r5 + 4));
    ctx->r2 = 0;
    if (ctx->r3 == 10) invoke(0x8004BDF4, ram, ctx);
}

void spawn_catcher(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 48, 32, 3};
    Scene scene{mem,*ctx};
    const uint32_t settings = ctx->r4;
    scene.call(revision(0x8005FF48,0x8005FF98), mem.u32(assets), mem.u32(settings + 56));
    const uint32_t model = ctx->r2;
    if (!model) return;
    mem.put32(frame.base + 16, 0);
    mem.put32(frame.base + 20, 0);
    mem.put32(frame.base + 24, 236 + 4 * mem.u32(model));
    scene.call(revision(0x8005AF7C,0x8005AFCC), global(0x800BBB18), 8, 0x8004C078, 0x8004C04C);
    const uint32_t actor = ctx->r2;
    if (!actor) return;
    mem.put32(frame.base + 16, 0);
    scene.call(revision(0x80060590,0x800605E0), mem.u32(assets), actor, model, actor + 400);
    if (ctx->r2) {
        for (unsigned offset : {60, 68, 72, 76, 80, 84, 64}) {
            scene.call(revision(0x80060218,0x80060268), mem.u32(assets), mem.u32(settings + offset));
            mem.put32(actor + offset + 304, ctx->r2);
            if (!ctx->r2) break;
        }
    }
    if (!ctx->r2) {
        scene.call(remove_object, actor);
        ctx->r2 = 0;
        return;
    }
    position_catcher(scene, actor, settings);
    ctx->r2 = extend(actor);
}

void start_catch_round(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 136, 104, 7};
    Scene scene{mem,*ctx};
    const uint32_t owner = ctx->r4, first_mark = ctx->r6, second_mark = ctx->r7;
    const auto slot = mem.u32(frame.base + 164);
    const auto config = frame.base + 16;
    scene.call(revision(0x80066938,0x80066988), mem.u32(room));
    mem.put32(config, ctx->r2);
    if (!ctx->r2) return;
    auto lookup = [&](auto name) -> uint32_t {
        scene.call(revision(0x800669CC,0x80066A1C), mem.u32(room), name);
        return ctx->r2;
    };
    const auto left = lookup(first_mark);
    if (!left) return;
    const auto right = lookup(second_mark);
    if (!right) return;
    const auto target = lookup(mem.u32(frame.base + 160));
    if (!target) return;
    const auto low = lookup(mem.u32(frame.base + 152));
    if (!low) return;
    const auto high = lookup(mem.u32(frame.base + 156));
    if (!high) return;
    store(mem, config + 20, integer_vector(mem, left + 40));
    store(mem, config + 32, integer_vector(mem, right + 40));
    const auto rotation = integer_vector(mem, left + 16);
    ctx->r3 = extend(rotation.y);
    store(mem, config + 8, rotation);
    unsigned resource = 0;
    for (unsigned offset : {56, 60, 68, 72, 76, 80, 84, 64})
        mem.put32(config + offset, global(0x80093680) + 12 * resource++);
    mem.put32(config + 52, target);
    mem.put32(config + 44, low);
    mem.put32(config + 48, high);
    mem.put32(config + 4, owner);
    scene.call(0x8004CE9C, config, ctx->r5, high);
    if (!ctx->r2) return;
    if (auto playing = mem.u32(music)) {
        scene.call(revision(0x8006A0F4,0x8006A144), playing, 0);
        mem.put32(music, 0);
    }
    const auto entry = global(0x80086630) + slot * 8;
    const auto start = mem.u32(entry);
    scene.call(revision(0x80068C70,0x80068CC0), start, mem.u32(entry + 4) - start);
    mem.put32(sound_data, ctx->r2);
    ctx->r2 = ctx->r2 != 0;
}

} // namespace recovered
