#include "catalog.hpp"

namespace recovered {
using namespace resources;

namespace {
constexpr uint32_t offset_mask = 0x00ffffff;
constexpr uint32_t separate_dependencies = 8;
enum class DisplayOp : uint8_t {
    vertices = 0x01, end_list = 0xdf, texture_image = 0xfd
};

struct Model {
    Memory mem;
    Address at;
    bool has_dependency_list() const { return (mem.u32(at+0x24)&separate_dependencies)!=0; }
    uint16_t dependency_count() const { return mem.u16(at+0x30); }
    Address dependency_slot(unsigned i) const { return at+0x34+i*4; }
};

struct Bundle {
    Memory mem;
    Address at;
    uint32_t size() const { return mem.u32(at); }
    // High byte is the signed parent index. The low 24 bits locate a model
    // within this bundle, independent of where the game allocated it.
    uint32_t descriptor(unsigned i) const { return mem.u32(at+4+4*i); }
};

bool relocate_model(Frame& f, Catalog catalog, Model model) {
    const auto m = f.mem;
    for (unsigned i=0; i<4; ++i) {
        const Address slot = model.at+4*i;
        const uint32_t offset = m.u32(slot);
        if (!offset) {
            // The final slot's raw offset survives in a2 at the next call.
            if (i==3) f.cpu.r6 = 0;
            continue;
        }
        const Address list = model.at+offset;
        m.put32(slot,list);
        f.call(entry::relocate_list,catalog.at,model.at,list+8);
    }

    // Unlike the optional lists, these two offsets always need rebasing.
    const Address first = model.at+m.u32(model.at+0x10);
    const Address second = model.at+m.u32(model.at+0x14);
    const bool has_list = model.has_dependency_list();
    m.put32(model.at+0x10,first);
    m.put32(model.at+0x14,second);
    f.cpu.r3 = extend(second);
    if (has_list) {
        for (unsigned i=0; i<model.dependency_count(); ++i) {
            const Address slot = model.dependency_slot(i);
            const auto record = catalog.dependency(m.u32(slot));
            const auto data = f.call(entry::load_record,catalog.at,record);
            m.put32(slot,data);
            if (!data) return false;
        }
    }
    return true;
}

// Each group has its own byte extent. Its command count is authoritative:
// even reserved opcodes consume a count while the byte cursor stays put.
bool relocate_group(Frame& f, Catalog catalog, Address group) {
    const auto m = f.mem;
    Address cmd = group+4;
    for (unsigned i=0; i<m.u16(group); ++i) {
        const auto opcode = m.u8(cmd);
        f.cpu.r3 = extend(opcode-1u);
        switch (opcode) {
        case 1: case 2: case 4: cmd += 8; break;
        case 3: case 5: case 6: cmd += 14; break;
        case 7: cmd += 20; break;
        case 8: case 17: cmd += 4; break;
        case 16: {
            // A 14-byte command can leave this address halfword-aligned.
            const auto high = m.u16(cmd+4);
            const auto low = m.u16(cmd+6);
            const auto offset = (uint32_t(high)<<16) | low;
            const Address data = f.call(entry::load_record,catalog.at,catalog.dependency(offset));
            f.cpu.r3 = extend(data);
            if (!data) return false;
            m.put16(cmd+4,uint16_t(data>>16));
            m.put16(cmd+6,uint16_t(data));
            cmd += 8;
            break;
        }
        default: break;
        }
    }
    return true;
}

// A bundle can be instantiated into a fresh zeroed array or into an array
// supplied by the caller. Only the first entry point owns the array itself.
bool populate_nodes(Frame& f, Address scene, Bundle models, Address nodes, Address parent) {
    const auto m = f.mem;
    const Address mask_slot = f.sp+0x14;
    m.put32(mask_slot,offset_mask);
    for (unsigned i=0; i<models.size(); ++i) {
        const auto part = models.descriptor(i);
        const int8_t parent_index = int8_t(part>>24);
        const Address model = models.at + (part&m.u32(mask_slot));
        const Address node = f.call(entry::create_node,model);
        f.cpu.r6 = extend(node);
        m.put32(nodes+4*i,node);
        if (!node) {
            for (unsigned j=0; j<models.size(); ++j) {
                const Address slot = nodes+4*j;
                if (const Address created = m.u32(slot)) {
                    f.call(entry::detach,created);
                    f.call(entry::destroy_node,m.u32(slot));
                }
            }
            return false;
        }
        if (parent_index>=0) {
            const Address local_parent = m.u32(nodes+4*parent_index);
            f.call(entry::attach_child,scene,local_parent,node);
        } else if (parent) {
            f.call(entry::attach_child,scene,parent,node);
        } else {
            f.call(entry::attach_root,scene,0,node);
        }
    }

    // Each node points into the last instance in the same bundle.
    unsigned i = 0;
    for (;; ++i) {
        const uint32_t count = models.size();
        if (i>=count) {
            f.cpu.r3 = extend(count);
            f.cpu.r4 = extend(nodes+4*i);
            return true;
        }
        const Address node = m.u32(nodes+4*i);
        const Address last = m.u32(nodes+4*(count-1));
        m.put32(node+0x44,last+0x40);
    }
}
} // namespace

void resource_relocate_display_list(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,56,16,9};
    const Catalog catalog{f.mem,uint32_t(ctx->r4)};
    const Model model{f.mem,uint32_t(ctx->r5)};
    Address texture = 0;
    for (Address cmd=uint32_t(ctx->r6); ; cmd+=8) {
        const auto opcode = DisplayOp(f.mem.u8(cmd));
        const Address operand = cmd+4;
        switch (opcode) {
        case DisplayOp::end_list:
            ctx->r2 = 1;
            ctx->r3 = ctx->r7 = uint8_t(opcode);
            ctx->r4 = extend(texture);
            return;
        case DisplayOp::vertices:
            f.mem.put32(operand,(model.at&offset_mask)+f.mem.u32(operand));
            break;
        case DisplayOp::texture_image:
            if (!model.has_dependency_list()) {
                const uint32_t ref = f.mem.u32(operand);
                if (ref&0x80000000) {
                    // A flagged reference is relative to the last image.
                    f.mem.put32(operand,texture+(ref&0x7fffffff));
                } else {
                    ctx->r7 = 1;
                    const auto image = f.call(entry::load_record,catalog.at,catalog.dependency(ref));
                    texture = (image&offset_mask)+8;
                    f.mem.put32(operand,texture);
                }
            }
            break;
        default: break;
        }
    }
}

void resource_relocate_models(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,56,16,8};
    const Catalog catalog{f.mem,uint32_t(ctx->r4)};
    const Bundle models{f.mem,uint32_t(ctx->r5)};
    for (unsigned i=0; i<models.size(); ++i) {
        const Address model = models.at+(models.descriptor(i)&offset_mask);
        if (!relocate_model(f,catalog,{f.mem,model})) {
            ctx->r2 = 0;
            return;
        }
    }
    ctx->r3 = 0xff0000; // upper half of the offset mask in the exit branch
    ctx->r2 = 1;
}

void resource_relocate_commands(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,56,16,8};
    const Catalog catalog{f.mem,uint32_t(ctx->r4)};
    const Address commands = uint32_t(ctx->r5);
    Address group = commands+8;
    for (unsigned i=0; i<f.mem.u32(commands); ++i) {
        const bool ok = relocate_group(f,catalog,group);
        group += f.mem.u16(group+2);
        if (!ok) {
            ctx->r2 = 0;
            return;
        }
    }
    ctx->r2 = 1;
}

void resource_create_nodes(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,72,32,9};
    const Address scene = uint32_t(ctx->r5), name = uint32_t(ctx->r6), parent = uint32_t(ctx->r7);
    const Address data = f.call(entry::load_models,ctx->r4,name);
    if (!data) return;
    const Bundle models{f.mem,data};
    const Address nodes = f.call(entry::allocate_zero,4*models.size());
    if (!nodes) return;
    if (populate_nodes(f,scene,models,nodes,parent)) {
        ctx->r2 = extend(nodes);
    } else {
        f.call(entry::release,nodes);
        ctx->r2 = 0;
    }
}

void resource_populate_nodes(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,72,32,9};
    const Address parent = f.mem.u32(f.sp+0x58);
    const Address scene = uint32_t(ctx->r5), nodes = uint32_t(ctx->r7);
    const Bundle models{f.mem,uint32_t(ctx->r6)};
    ctx->r2 = populate_nodes(f,scene,models,nodes,parent);
}

} // namespace recovered
