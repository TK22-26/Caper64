#pragma once
#include "catalog.hpp"

namespace recovered::scene {
using namespace resources;

// Objects take part in four independent lists. An object owns its nodes
// twice: by hierarchy for traversal and by creation order for destruction.
struct Object {
    static constexpr uint32_t bytes = 0xa4;
    static constexpr uint32_t id=0, group=4, scale=0x30, paused=0x4c;
    static constexpr uint32_t root=0x50, last_node=0x54;
    static constexpr uint32_t owner=0x58, previous=0x5c, next=0x60;
    static constexpr uint32_t group_previous=0x64, group_next=0x68;
    static constexpr uint32_t parent=0x6c, prev_sibling=0x70, next_sibling=0x74, child=0x78;
    static constexpr uint32_t update_previous=0x7c, update_next=0x80;
    static constexpr uint32_t update=0x8c, on_destroy=0x94, watchers=0x9c;
};

struct Node {
    static constexpr uint32_t bytes = 0xe0;
    static constexpr uint32_t owner=0x48, parent=0x4c, sibling=0x50, child=0x54;
    static constexpr uint32_t newer=0x58, older=0x5c;
    static constexpr uint32_t scale=0x78, flags=0x84, model=0x88, dependencies=0x8c;
    static constexpr uint32_t buffers=0xd4;
};

constexpr Address group_heads = revision(0x800BBA10,0x800BBA70);
constexpr Address update_head = revision(0x800BAF84,0x800BAFE4);
constexpr Address update_stop = revision(0x800BFD48,0x800BFDA8);
constexpr Address next_id = revision(0x80095B80,0x80095BE0);
constexpr Address update_cursor = revision(0x80095B88,0x80095BE8);
constexpr Address release_buffers = revision(0x8005AAB8,0x8005AB08);
constexpr Address destroy_siblings = revision(0x8005AC20,0x8005AC70);
constexpr Address clear_nodes = revision(0x8005ACC8,0x8005AD18);
constexpr Address unparent = revision(0x8005AD1C,0x8005AD6C);
constexpr Address watch = revision(0x8005ADC0,0x8005AE10);
constexpr Address unwatch = revision(0x8005ADEC,0x8005AE3C);
constexpr Address destroy_object = revision(0x8005B10C,0x8005B15C);
constexpr Address watch_successor = revision(0x8005B310,0x8005B360);
constexpr Address set_tree_flag = revision(0x8005B32C,0x8005B37C);
} // namespace recovered::scene
