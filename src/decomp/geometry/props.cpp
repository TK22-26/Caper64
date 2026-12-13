#include "chase.h"

namespace recovered {
using namespace chase;
namespace {

constexpr auto bank = global(0x800C0D88);
constexpr auto random_index = revision(0x80068CD4, 0x80068D24);

void slow_contact(Scene scene) {
    auto [mem, cpu] = scene;
    SavedFrame frame{mem, cpu, 88, 72, 2};
    const uint32_t obstacle = cpu.r4;
    const Actor moving{uint32_t(cpu.r5)};
    const auto first_point = frame.base + 24, other_point = frame.base + 40, origin = frame.base + 56;
    if (!scene.touches(moving.base, obstacle, first_point)) {
        cpu.r2 = 0;
        return;
    }
    store(mem, origin, Vec3i{});
    mem.put32(frame.base + 16, 0xffff);
    scene.call(revision(0x8005EA68, 0x8005EAB8), first_point, moving.velocity(), other_point, origin);
    if (cpu.r2) {
        const auto velocity = integer_vector(mem, moving.velocity());
        cpu.r3 = extend(velocity.z >> 3);
        store(mem, moving.velocity(), Vec3i{
            velocity.x - (velocity.x >> 3),
            velocity.y - (velocity.y >> 3),
            velocity.z - (velocity.z >> 3),
        });
        cpu.r2 = 1;
    }
}

enum class PropType : unsigned { animated = 9, falling = 10 };

uint32_t spawn_prop(Scene scene, PropType type) {
    auto [mem, cpu] = scene;
    const bool animated = type == PropType::animated;
    const uint32_t settings = cpu.r4, stack = cpu.r29;
    const auto resources = mem.u32(bank);
    scene.call(revision(0x8005FF48, 0x8005FF98), resources, mem.u32(settings + (animated ? 72 : 36)));
    const uint32_t model = cpu.r2;
    if (!model) return 0;

    const uint32_t extension = animated ? 64 : 12;
    mem.put32(stack + 16, 0);
    mem.put32(stack + 20, 0);
    mem.put32(stack + 24, extension + 4 * mem.u32(model));
    scene.call(revision(0x8005AF7C,0x8005AFCC), global(0x800BBB18), unsigned(type),
               animated ? 0x800536E0 : 0x80053DA8, animated ? 0x800536C4 : 0x80053CD0);
    const Actor actor{uint32_t(cpu.r2)};
    if (!actor.base) return 0;

    const auto parts = actor.state() + extension;
    const auto models = mem.u32(bank);
    mem.put32(stack + 16, 0);
    scene.call(revision(0x80060590,0x800605E0), models, actor.base, model, parts);
    if (animated && cpu.r2) {
        const auto clips = mem.u32(bank);
        scene.call(revision(0x80060218,0x80060268), clips, mem.u32(settings + 76));
        mem.put32(actor.base + 220, cpu.r2);
    }
    if (!cpu.r2) {
        scene.call(remove_object, actor.base);
        return 0;
    }

    const auto copy_vector = [&](unsigned source, unsigned destination) {
        const auto value = integer_vector(mem, settings + source);
        cpu.r3 = extend(value.y);
        store(mem, actor.base + destination, value);
    };
    if (animated) {
        copy_vector(12, 12);
        copy_vector(0, 36);
        copy_vector(48, 192);
        copy_vector(60, 204);
        copy_vector(24, 168);
        copy_vector(36, 180);
        mem.put32(actor.base + 216, 0);
        mem.put32(actor.state(), 0);
        mem.put32(actor.base + 224, mem.u32(settings + 80));
        mem.put32(stack + 16, 0);
        scene.call(animate, actor.base, parts, mem.u32(actor.base + 220), 0);
    } else {
        copy_vector(0, 24);
        copy_vector(12, 36);
        copy_vector(24, 12);
        store(mem, actor.state(), Vec3i{});
    }
    scene.call(revision(0x8005BC00,0x8005BC50), actor.base);
    return actor.base;
}

int32_t truncate_double(double value) {
    return value >= -2147483648.0 && value < 2147483648.0 ? int32_t(value) : INT32_MIN;
}

// Select one component in a rectangular area. The original casts the index
// through a single before normalizing in double precision.
uint32_t sample_span(Scene scene, uint32_t span, uint32_t constants) {
    auto [mem, cpu] = scene;
    scene.call(random_index, unit);
    const float range = float(mem.s32(span));
    double sample = int32_t(cpu.r2);
    if (sample < 0) sample += read_double(mem, constants);
    const double fraction = double(float(sample)) / read_double(mem, constants + 8);
    const double value = double(range) * fraction;
    const double threshold = read_double(mem, constants + 16);
    if (value >= threshold) {
        cpu.f0.d = value - threshold;
        return uint32_t(truncate_double(cpu.f0.d)) | 0x80000000;
    }
    cpu.f0.d = threshold;
    cpu.f0.u32l = truncate_double(value);
    return cpu.f0.u32l;
}

void toss_prop(Scene scene, Actor actor, uint32_t stack, bool left) {
    auto [mem, cpu] = scene;
    const auto hand = actor.base + (left ? 244 : 248);
    const auto settings = stack + 24, start = stack + 48, landing = stack + 64;
    const auto bounds = actor.state() + 4;
    for (unsigned axis : {0u, 4u, 8u}) {
        const auto joint = mem.u32(hand);
        mem.put32(start + axis, mem.s32(joint + 196 + axis) / unit);
    }

    const auto end_x = mem.u32(bounds + 12);
    cpu.r3 = extend(mem.u32(bounds));
    mem.put32(landing, end_x - cpu.r3);
    scene.call(0x8004BCA0, mem.u32(actor.base + 224));
    mem.put32(landing + 4, cpu.r2);
    const auto end_z = mem.u32(bounds + 20);
    cpu.r3 = extend(mem.u32(bounds + 8));
    mem.put32(landing + 8, end_z - cpu.r3);
    cpu.r3 = extend(sample_span(scene, landing, global(0x80093D98)));
    mem.put32(landing, cpu.r3 + mem.u32(bounds));
    const auto offset_z = sample_span(scene, landing + 8, global(0x80093DB0));

    const auto height = mem.u32(landing + 4);
    cpu.r3 = extend(mem.u32(start + 4));
    uint32_t vertical = height - cpu.r3 - 625;
    if (int32_t(vertical) < 0) vertical = 0 - vertical;
    cpu.f12.fl = float(int32_t(vertical));
    float root = std::sqrt(cpu.f12.fl);
    mem.put32(landing + 8, offset_z + mem.u32(bounds + 8));
    if (std::isnan(root)) {
        scene.call(revision(0x800761F0,0x80076240), offset_z);
        root = cpu.f0.fl;
    }
    cpu.f0.u32l = truncate_word(root);
    const int32_t ticks = int32_t(cpu.f0.u32l + 25);
    const auto dx = mem.u32(landing) - mem.u32(start);
    const auto origin_z = mem.u32(start + 8);
    const auto dz = mem.u32(landing + 8) - origin_z;
    const int32_t vx = int32_t(dx << 12) / ticks;
    const int32_t vz = int32_t(dz << 12) / ticks;
    store(mem, settings, Vec3i{vx, 0x33000, vz});
    cpu.r3 = 0x33000;
    scene.call(random_index, 6, vx);
    mem.put32(stack + 60, mem.u32(global(0x80089EA0) + uint32_t(cpu.r2) * 4));
    scene.call(0x80053E00, settings);
    scene.call(random_index, 6);
    const auto cue = mem.u32(global(0x80089EB8) + uint32_t(cpu.r2) * 4);
    scene.call(sound, actor.base, cue, 0, unit);
}

} // namespace

void disable_prop_toss(uint8_t* ram, recomp_context* ctx) {
    Memory{ram, __func__}.put32(ctx->r4 + 164, 0);
}

void enable_prop_toss(uint8_t* ram, recomp_context* ctx) {
    ctx->r2 = 1;
    Memory{ram, __func__}.put32(ctx->r4 + 164, 1);
}

void toss_contact(uint8_t* ram, recomp_context* ctx) {
    slow_contact({{ram, __func__}, *ctx});
}

void falling_prop_contact(uint8_t* ram, recomp_context* ctx) {
    slow_contact({{ram, __func__}, *ctx});
}

void on_toss_contact(uint8_t* ram, recomp_context* ctx) {
    SavedFrame frame{{ram, __func__}, *ctx, 24, 16, 0};
    invoke(0x80053614, ram, ctx);
}

void on_falling_prop_contact(uint8_t* ram, recomp_context* ctx) {
    SavedFrame frame{{ram, __func__}, *ctx, 24, 16, 0};
    invoke(0x80053C20, ram, ctx);
}

void tick_prop_toss(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 96, 80, 2};
    Scene scene{mem, *ctx};
    const Actor actor{uint32_t(ctx->r4)};
    ctx->r2 = extend(mem.u32(actor.base + 108));
    if (ctx->r2) return;
    ctx->r2 = extend(mem.u32(actor.state()));
    if (!ctx->r2) return;
    const auto clip = actor.base + 220, cursor = actor.base + 216;
    ctx->r2 = extend(mem.u32(clip));
    if (!ctx->r2) return;
    mem.put32(frame.base + 16, 0);
    const auto animation = mem.u32(clip);
    scene.call(animate, actor.base, actor.base + 228, animation, mem.u32(cursor));
    const auto next = mem.u32(cursor) + 1;
    mem.put32(actor.base + 68, 0);
    mem.put32(cursor, next);
    if (next == 1 || next == 10) toss_prop(scene, actor, frame.base, next == 10);
    const auto current = mem.u32(clip);
    const auto index = mem.u32(cursor);
    ctx->r2 = extend(mem.u32(current));
    ctx->r3 = index < uint32_t(ctx->r2);
    if (!ctx->r3) mem.put32(cursor, 0);
}

void spawn_prop_toss(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 48, 32, 3};
    ctx->r2 = extend(spawn_prop({mem, *ctx}, PropType::animated));
}

void set_prop_gravity(uint8_t* ram, recomp_context* ctx) {
    ctx->r2 = extend(-2 * unit);
    Memory{ram, __func__}.put32(ctx->r5 + 4, ctx->r2);
}

void accelerate_falling_prop(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    const Actor actor{uint32_t(ctx->r4)};
    for (unsigned axis : {0u, 4u, 8u}) {
        const auto speed = mem.u32(actor.velocity() + axis);
        ctx->r3 = extend(mem.u32(ctx->r5 + axis));
        ctx->r2 = extend(speed + ctx->r3);
        mem.put32(actor.velocity() + axis, ctx->r2);
    }
}

void move_falling_prop(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 24, 16, 0};
    const Actor actor{uint32_t(ctx->r4)};
    int32_t speed = mem.s32(actor.velocity());
    for (unsigned axis : {0u, 4u, 8u}) {
        const auto position = mem.u32(actor.position() + axis);
        ctx->r3 = extend(speed / unit);
        ctx->r2 = extend(position + ctx->r3);
        if (axis < 8) speed = mem.s32(actor.velocity() + axis + 4);
        else ctx->r4 = extend(mem.u32(actor.position() + 4));
        mem.put32(actor.position() + axis, ctx->r2);
    }
    if (int32_t(ctx->r4) < 0) {
        const auto last_speed = uint32_t(speed) + (speed < 0 ? 0xfff : 0);
        Scene{mem,*ctx}.call(remove_object, actor.base, actor.base, last_speed);
    }
}

void tick_falling_prop(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 32, 16, 2};
    const Actor actor{uint32_t(ctx->r4)};
    ctx->r2 = extend(mem.u32(actor.base + 108));
    if (ctx->r2) return;
    Scene scene{mem, *ctx};
    scene.call(0x80053D2C, actor.base, actor.state());
    scene.call(0x80053CEC, actor.base, actor.state());
    scene.call(0x80053CF8, actor.base, actor.state());
    mem.put32(actor.base + 68, 0);
}

void spawn_falling_prop(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 48, 32, 3};
    ctx->r2 = extend(spawn_prop({mem, *ctx}, PropType::falling));
}

} // namespace recovered
