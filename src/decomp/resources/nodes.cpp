#include "scene.hpp"

namespace recovered {
using namespace scene;

namespace {
void append_node(Memory m, Address owner, Address node, recomp_context& cpu) {
    const Address last = m.u32(owner+Object::last_node);
    m.put32(node+Node::older,last);
    if (last) m.put32(last+Node::newer,node);
    m.put32(node+Node::newer,0);
    m.put32(owner+Object::last_node,node);
    cpu.r2 = extend(last);
}

Address child_slot(Address owner, Address parent) {
    return parent ? parent+Node::child : owner+Object::root;
}

void unlink_hierarchy(Memory m, Address node, recomp_context& cpu) {
    const Address parent = m.u32(node+Node::parent);
    const Address list = child_slot(parent ? 0 : m.u32(node+Node::owner),parent);
    Address previous = 0;
    Address current = m.u32(list);
    while (current && current!=node) {
        previous = current;
        current = m.u32(current+Node::sibling);
    }
    cpu.r4 = extend(current);
    cpu.r5 = extend(previous);
    cpu.r3 = 0;
    if (!current) {
        cpu.r2 = node!=0;
        return;
    }
    Address slot;
    if (previous) {
        slot = previous+Node::sibling;
    } else {
        // Re-read the list owner when unlinking the head.
        const Address p = m.u32(node+Node::parent);
        const Address container = p ? p : m.u32(node+Node::owner);
        slot = container+(p ? Node::child : Object::root);
        cpu.r3 = extend(container);
    }
    const Address sibling = m.u32(node+Node::sibling);
    m.put32(slot,sibling);
    cpu.r2 = extend(sibling);
}

void remove_node(Frame& f, Address node) {
    f.call(entry::detach,node);
    f.call(entry::destroy_node,node);
}

void change_node_flag(Memory m, Address node, bool enable, bool subtree, recomp_context& cpu) {
    // Bit 4 propagates independently of the model's dependency-table flag.
    constexpr uint32_t bit = 0x10;
    const uint32_t flags = m.u32(node+Node::flags);
    const uint32_t updated = enable ? flags|bit : flags&~bit;
    m.put32(node+Node::flags,updated);
    cpu.r2 = extend(updated);
    if (!enable || !subtree) cpu.r3 = extend(~bit);
}
} // namespace

void node_attach_child(uint8_t* ram, recomp_context* ctx) {
    const Memory m{ram,__func__};
    const Address owner = uint32_t(ctx->r4), parent = uint32_t(ctx->r5), node = uint32_t(ctx->r6);
    const Address slot = child_slot(owner,parent);
    m.put32(node+Node::sibling,m.u32(slot));
    m.put32(slot,node);
    append_node(m,owner,node,*ctx);
    m.put32(node+Node::parent,parent);
    m.put32(node+Node::owner,owner);
}

void node_insert_sibling(uint8_t* ram, recomp_context* ctx) {
    const Memory m{ram,__func__};
    const Address owner = uint32_t(ctx->r4), after = uint32_t(ctx->r5), node = uint32_t(ctx->r6);
    const Address slot = after ? after+Node::sibling : owner+Object::root;
    m.put32(node+Node::sibling,m.u32(slot));
    m.put32(node+Node::parent,after ? m.u32(after+Node::parent) : 0);
    m.put32(slot,node);
    append_node(m,owner,node,*ctx);
    m.put32(node+Node::owner,owner);
}

void node_detach(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,24,16,1};
    const auto m = f.mem;
    const Address node = uint32_t(ctx->r4);
    while (m.u32(node+Node::child))
        f.call(entry::detach,m.u32(node+Node::child));

    // Detaching a node does not free its storage or erase its own links.
    const Address newer = m.u32(node+Node::newer);
    const Address link = newer ? newer+Node::older : m.u32(node+Node::owner)+Object::last_node;
    m.put32(link,m.u32(node+Node::older));
    if (const Address older = m.u32(node+Node::older))
        m.put32(older+Node::newer,m.u32(node+Node::newer));
    unlink_hierarchy(m,node,*ctx);
}

void node_allocate_buffers(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,24,16,1};
    const Address node = uint32_t(ctx->r4);
    constexpr uint32_t stride[]{24,76};
    bool requested = false;
    for (unsigned i=0; i<2; ++i) {
        const Address slot = node+Node::buffers+4*i;
        if (f.mem.u32(slot)) continue;
        const Address model = f.mem.u32(node+Node::model);
        const unsigned count = f.mem.u16(model+0x28+2*i);
        if (!count) continue;
        f.mem.put32(slot,f.call(entry::allocate,count*stride[i]));
        requested = true;
    }
    // The result reports an attempted allocation, even on exhaustion.
    ctx->r2 = ctx->r3 = requested;
}

void node_release_buffers(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,24,16,1};
    const Address node = uint32_t(ctx->r4);
    for (unsigned i=0; i<2; ++i) {
        const Address slot = node+Node::buffers+4*i;
        if (const auto buffer = f.mem.u32(slot)) {
            f.call(entry::release,buffer);
            f.mem.put32(slot,0);
        }
    }
}

void node_create(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,32,16,2};
    const auto m = f.mem;
    const Address model = uint32_t(ctx->r4);
    const Address node = f.call(entry::allocate,Node::bytes);
    if (!node) return;

    for (unsigned at=Node::owner; at<Node::scale; at+=4) m.put32(node+at,0);
    for (unsigned i=0; i<3; ++i) m.put32(node+Node::scale+i*4,0x1000); // unit Q12
    m.put32(node+Node::model,model);
    m.put32(node+Node::flags,m.u32(model+0x24));
    const uint32_t flags = m.u32(node+Node::flags);
    m.put32(node+Node::buffers,0);
    m.put32(node+Node::buffers+4,0);
    m.put32(node+Node::dependencies,0);
    if (flags&8) {
        const auto count = m.u16(m.u32(node+Node::model)+0x30);
        const Address copy = f.call(entry::allocate,count*4);
        m.put32(node+Node::dependencies,copy);
        if (copy) {
            const Address source = m.u32(node+Node::model);
            f.call(0x80054B88,source+0x34,copy,m.u16(source+0x30)*4);
        }
    }
    ctx->r2 = extend(node);
}

void node_destroy(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,24,16,1};
    const Address node = uint32_t(ctx->r4);
    f.call(release_buffers,node);
    if (const Address deps = f.mem.u32(node+Node::dependencies))
        f.call(entry::release,deps);
    f.call(entry::release,node);
}

void node_destroy_siblings(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,32,16,2};
    Address node = uint32_t(ctx->r4);
    // Only the first sibling has an explicit recursive call here. The
    // following detach operations process any remaining child links.
    if (const auto child = f.mem.u32(node+Node::child)) f.call(destroy_siblings,child);
    while (node) {
        const Address next = f.mem.u32(node+Node::sibling);
        remove_node(f,node);
        node = next;
    }
}

void node_destroy_branch(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,24,16,1};
    const Address node = uint32_t(ctx->r4);
    if (const auto child = f.mem.u32(node+Node::child)) f.call(destroy_siblings,child);
    remove_node(f,node);
}

void object_clear_nodes(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,32,16,2};
    const Address owner = uint32_t(ctx->r4);
    Address node = f.mem.u32(owner+Object::last_node);
    while (node) {
        const Address older = f.mem.u32(node+Node::older);
        f.call(entry::destroy_node,node);
        node = older;
    }
    f.mem.put32(owner+Object::root,0);
    f.mem.put32(owner+Object::last_node,0);
}

void node_set_tree_flag(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,32,16,2};
    const Address node = uint32_t(ctx->r4);
    const uint32_t enable = uint32_t(ctx->r5);
    change_node_flag(f.mem,node,enable!=0,true,*ctx);
    for (auto child=f.mem.u32(node+Node::child); child; child=f.mem.u32(child+Node::sibling))
        f.call(set_tree_flag,child,enable);
}

void node_set_flag(uint8_t* ram, recomp_context* ctx) {
    change_node_flag({ram,__func__},uint32_t(ctx->r4),ctx->r5!=0,false,*ctx);
}

} // namespace recovered
