#include "scene.hpp"

namespace recovered {
using namespace scene;

namespace {
struct Observer {
    static constexpr uint32_t subject=0, notify=4, next=8, previous=12;
};

struct Links {
    uint32_t prev, next;
    // Each owner stores only the head. Objects can be removed during
    // callbacks, so the head address is resolved lazily for the first item.
    template<class Head>
    void remove(Memory m, Address item, Head head, recomp_context& cpu) const {
        const Address previous = m.u32(item+prev);
        const Address slot = previous ? previous+next : head();
        const Address successor = m.u32(item+next);
        m.put32(slot,successor);
        cpu.r3 = extend(previous);
        cpu.r2 = extend(successor);
        if (!successor) return;

        const Address following = m.u32(item+next);
        if (previous) {
            const Address before = m.u32(item+prev);
            m.put32(following+prev,before);
            cpu.r3 = extend(following);
            cpu.r2 = extend(before);
        } else {
            m.put32(following+prev,0);
            cpu.r2 = extend(following);
        }
    }

    Address prepend(Memory m, Address head, Address item) const {
        const Address old = m.u32(head);
        m.put32(item+next,old);
        if (old) m.put32(m.u32(head)+prev,item);
        m.put32(head,item);
        return old;
    }
};

constexpr Links ownership{Object::previous,Object::next};
constexpr Links groups{Object::group_previous,Object::group_next};
constexpr Links siblings{Object::prev_sibling,Object::next_sibling};
constexpr Links updates{Object::update_previous,Object::update_next};
constexpr Links observers{Observer::previous,Observer::next};

Address group_slot(uint32_t group) { return group_heads+4*group; }

void unregister_group(Memory m, Address item, recomp_context& cpu) {
    groups.remove(m,item,[&]{return group_slot(m.u32(item+Object::group));},cpu);
}

Address register_update(Memory m, Address item, bool clear_previous) {
    const Address old = m.u32(update_head);
    if (clear_previous) m.put32(item+Object::update_previous,0);
    m.put32(item+Object::update_next,old);
    if (old) m.put32(old+Object::update_previous,item);
    m.put32(update_head,item);
    return old;
}

void orphan_children(Memory m, Address item, recomp_context& cpu) {
    Address child = m.u32(item+Object::child);
    while (child) {
        const Address next = m.u32(child+Object::next_sibling);
        m.put32(child+Object::parent,0);
        m.put32(child+Object::prev_sibling,0);
        m.put32(child+Object::next_sibling,0);
        child = next;
    }
    cpu.r3 = 0;
}

void notify_watchers(Frame& f, Address item) {
    const auto m = f.mem;
    while (const Address observer = m.u32(item+Object::watchers)) {
        const Address next = m.u32(observer+Observer::next);
        m.put32(item+Object::watchers,next);
        if (next) m.put32(next+Observer::previous,0);
        const Address callback = m.u32(observer+Observer::notify);
        m.put32(observer+Observer::subject,0);
        if (callback) f.call(callback,item,observer);
    }
    f.cpu.r5 = 0;
}

void pause_except(Memory m, Address head, uint32_t next, recomp_context& cpu) {
    for (Address item=m.u32(head); item; item=m.u32(item+next)) {
        cpu.r3 = 1;
        if (item!=uint32_t(cpu.r4)) m.put32(item+Object::paused,1);
    }
    cpu.r2 = 0;
}

// The global cursor is itself a watcher. A callback that deletes the
// successor or unregisters its update can move the cursor on safely.
Address visit_object(Frame& f, Address item, bool walk) {
    f.call(watch,f.mem.u32(item+Object::update_next),update_cursor);
    if (!f.mem.u32(item+Object::paused))
        f.call(f.mem.u32(item+Object::update),item);
    const Address successor = walk ? f.mem.u32(update_cursor+Observer::subject) : 0;
    f.call(unwatch,update_cursor);
    return successor;
}
} // namespace

void object_unparent(uint8_t* ram, recomp_context* ctx) {
    const Memory m{ram,__func__};
    const Address item = uint32_t(ctx->r4);
    const Address parent = m.u32(item+Object::parent);
    ctx->r5 = extend(parent);
    if (!parent) return;
    siblings.remove(m,item,[&]{return parent+Object::child;},*ctx);
    m.put32(item+Object::parent,0);
}

void object_set_parent(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,32,16,2};
    const Address parent = uint32_t(ctx->r4), item = uint32_t(ctx->r5);
    f.call(unparent,item);
    f.mem.put32(item+Object::parent,parent);
    const Address old = f.mem.u32(parent+Object::child);
    f.mem.put32(item+Object::next_sibling,old);
    if (old) f.mem.put32(old+Object::prev_sibling,item);
    f.mem.put32(item+Object::prev_sibling,0);
    f.mem.put32(parent+Object::child,item);
    ctx->r2 = extend(old);
}

void object_watch(uint8_t* ram, recomp_context* ctx) {
    const Memory m{ram,__func__};
    const Address item = uint32_t(ctx->r4), observer = uint32_t(ctx->r5);
    m.put32(observer+Observer::subject,item);
    if (!item) return;
    ctx->r2 = extend(observers.prepend(m,item+Object::watchers,observer));
    m.put32(observer+Observer::previous,0);
}

void object_unwatch(uint8_t* ram, recomp_context* ctx) {
    const Memory m{ram,__func__};
    const Address observer = uint32_t(ctx->r4);
    const Address item = m.u32(observer+Observer::subject);
    ctx->r5 = extend(item);
    if (!item) return;
    observers.remove(m,observer,[&]{return item+Object::watchers;},*ctx);
    m.put32(observer+Observer::subject,0);
}

void object_set_group(uint8_t* ram, recomp_context* ctx) {
    const Memory m{ram,__func__};
    const Address item = uint32_t(ctx->r4);
    const uint32_t group = uint32_t(ctx->r5);
    unregister_group(m,item,*ctx);
    const Address head = group_slot(group);
    m.put32(item+Object::group_previous,0);
    ctx->r2 = extend(groups.prepend(m,head,item));
    ctx->r3 = extend(head);
    m.put32(item+Object::group,group);
}

void object_set_update(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,32,16,2};
    const auto m = f.mem;
    const Address item = uint32_t(ctx->r4), callback = uint32_t(ctx->r5);
    const Address current = m.u32(item+Object::update);
    ctx->r2 = extend(current);
    if (current) {
        m.put32(item+Object::update,callback);
        if (m.u32(update_cursor+Observer::subject)==item)
            f.call(watch,m.u32(item+Object::update_next),update_cursor);
        updates.remove(m,item,[]{return update_head;},*ctx);
    }
    m.put32(item+Object::update,callback);
    if (callback) ctx->r2 = extend(register_update(m,item,true));
}

void object_create(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,48,16,6};
    const auto m = f.mem;
    const Address owner = uint32_t(ctx->r4), update = uint32_t(ctx->r6);
    const uint32_t group = uint32_t(ctx->r5), extra = m.u32(f.sp+0x48);
    const Address callback = uint32_t(ctx->r7), destroy = m.u32(f.sp+0x40), final = m.u32(f.sp+0x44);
    const Address item = f.call(entry::allocate,Object::bytes+extra);
    ctx->r4 = extend(item);
    if (!item) return;
    const uint32_t id = m.u32(next_id);
    m.put32(item+Object::group,group);
    for (unsigned at=8; at<Object::scale; at+=4) m.put32(item+at,0);
    for (unsigned i=0; i<3; ++i) m.put32(item+Object::scale+4*i,0x1000);
    m.put32(item+Object::paused,0);
    for (unsigned at=0x3c; at<0x4c; at+=4) m.put32(item+at,0);
    m.put32(item+Object::root,0);
    m.put32(item+Object::last_node,0);
    m.put32(item+0xa0,0x1000);
    m.put32(item+Object::previous,0);
    m.put32(item+Object::owner,owner);
    m.put32(next_id,id+1);
    m.put32(item+Object::id,id);
    ownership.prepend(m,owner,item);
    m.put32(item+Object::group_previous,0);
    groups.prepend(m,group_slot(group),item);
    ctx->r3 = extend(group_slot(group));
    for (unsigned at=Object::parent; at<=Object::update_previous; at+=4)
        m.put32(item+at,0);
    m.put32(item+Object::update,update);
    if (update) register_update(m,item,false);
    else m.put32(item+Object::update_next,0);
    m.put32(item+0x90,callback);
    m.put32(item+Object::on_destroy,destroy);
    m.put32(item+0x98,final);
    m.put32(item+Object::watchers,0);
    ctx->r2 = extend(item);
}

void object_destroy(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,24,16,1};
    const auto m = f.mem;
    const Address item = uint32_t(ctx->r4);
    notify_watchers(f,item);
    if (const Address callback = m.u32(item+Object::on_destroy)) f.call(callback,item);
    ownership.remove(m,item,[&]{return m.u32(item+Object::owner);},*ctx);
    unregister_group(m,item,*ctx);
    if (const Address parent = m.u32(item+Object::parent))
        siblings.remove(m,item,[&]{return parent+Object::child;},*ctx);
    orphan_children(m,item,*ctx);
    if (m.u32(item+Object::update)) updates.remove(m,item,[]{return update_head;},*ctx);
    f.call(clear_nodes,item);
    f.call(entry::release,item);
}

void object_destroy_all(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,24,16,1};
    const Address owner = uint32_t(ctx->r4);
    while (f.mem.u32(owner)) f.call(destroy_object,f.mem.u32(owner));
    ctx->r2 = 0;
}

void object_watch_successor(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,24,16,0};
    f.call(watch,f.mem.u32(uint32_t(ctx->r4)+Object::update_next));
}

void object_pause_others(uint8_t* ram, recomp_context* ctx) {
    pause_except({ram,__func__},update_head,Object::update_next,*ctx);
}
void object_pause_group(uint8_t* ram, recomp_context* ctx) {
    pause_except({ram,__func__},group_slot(uint32_t(ctx->r5)),Object::group_next,*ctx);
}
void object_resume_all(uint8_t* ram, recomp_context* ctx) {
    const Memory m{ram,__func__};
    for (Address item=m.u32(update_head); item; item=m.u32(item+Object::update_next))
        m.put32(item+Object::paused,0);
    ctx->r2 = 0;
}

void object_update_all(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,32,16,2};
    Address item = f.mem.u32(update_head);
    bool stopped = f.mem.u32(update_stop)!=0;
    f.mem.put32(update_cursor+Observer::notify,watch_successor);
    while (!stopped && item) {
        item = visit_object(f,item,true);
        stopped = f.mem.u32(update_stop)!=0;
    }
    ctx->r2 = 0;
    ctx->r3 = item!=0;
}

void object_update_one(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,32,16,2};
    const Address item = uint32_t(ctx->r4);
    f.mem.put32(update_cursor+Observer::notify,watch_successor);
    if (item) visit_object(f,item,false);
    else ctx->r2 = extend(watch_successor);
}
} // namespace recovered
