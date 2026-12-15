#pragma once
#include "scene_submission.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <unordered_set>
#include <vector>

namespace caper::motion {
// The same logical vertex can be loaded into multiple RSP slots or duplicated
// by a UV edit. Its model-relative address survives both operations, unlike
// the order of the draws and the alternating packed-matrix buffer.
struct Vertex {
    Joint joint{};
    uint32_t source=0;

    bool operator==(const Vertex& b) const {
        return source==b.source && joint.owner==b.joint.owner &&
               joint.node==b.joint.node && joint.model==b.joint.model;
    }
    size_t hash() const {
        uint64_t h=joint.owner ^ (uint64_t(joint.node)<<32) ^ joint.model;
        h=(h^(h>>29))*0xbf58476d1ce4e5b9ULL;
        h=(h^source^(h>>30))*0x94d049bb133111ebULL;
        return size_t(h^(h>>32));
    }
};

struct Point {
    float x=0,y=0,z=0;
    Point operator+(Point p) const { return {x+p.x,y+p.y,z+p.z}; }
    Point operator-(Point p) const { return {x-p.x,y-p.y,z-p.z}; }
    Point operator*(float s) const { return {x*s,y*s,z*s}; }
    float dot(Point p) const { return x*p.x+y*p.y+z*p.z; }
    Point cross(Point p) const { return {y*p.z-z*p.y,z*p.x-x*p.z,x*p.y-y*p.x}; }
    float squared() const { return dot(*this); }
    bool finite() const { return std::isfinite(x) && std::isfinite(y) && std::isfinite(z); }
};

// The game packs translation relative to the eye. RT64's shader subtracts
// velocity in model space before applying the current matrix. Transform the
// endpoint difference by the inverse basis, once per matrix for all its uses.
struct Pose {
    Point x,y,z,t,ix,iy,iz;
    bool invertible=false;

    template<class Matrix> void set(const Matrix& m) {
        auto row=[&](int i){return Point{float(m[i][0]),float(m[i][1]),float(m[i][2])};};
        x=row(0); y=row(1); z=row(2); t=row(3);
        const Point yz=y.cross(z);
        const float determinant=x.dot(yz);
        invertible=std::isfinite(determinant) && std::abs(determinant)>1e-12f && t.finite();
        if(!invertible) return;
        const float scale=1.f/determinant;
        ix=yz*scale; iy=z.cross(x)*scale; iz=x.cross(y)*scale;
    }
    Point transform(const float* v) const { return x*v[0]+y*v[1]+z*v[2]+t; }
    Point local(Point delta) const { return {ix.dot(delta),iy.dot(delta),iz.dot(delta)}; }
};

// Reuse two contiguous tables. No per-vertex allocation or pointer to the
// preceding workload survives the handoff to the asynchronous renderer.
class Endpoints {
    struct Entry { Vertex key; Point point; };
    std::vector<Entry> table;
    size_t mask=0;

    size_t slot(Vertex v) const {
        size_t i=v.hash()&mask;
        while(table[i].key.joint.owner && !(table[i].key==v)) i=(i+1)&mask;
        return i;
    }
public:
    void clear(size_t count) {
        size_t n=16;
        while(n<count*2) n*=2;
        table.assign(n,Entry{});
        mask=n-1;
    }
    const Point* find(Vertex v) const {
        if(table.empty()) return nullptr;
        const auto& e=table[slot(v)];
        return e.key.joint.owner ? &e.point : nullptr;
    }
    bool record(Vertex v,Point p) {
        auto& e=table[slot(v)];
        if(e.key.joint.owner) return (e.point-p).squared()<=1e-8f;
        e={v,p};
        return true;
    }
};

struct MotionCounts {
    size_t vertices=0, matched=0, held=0, conflicts=0;
};

class VertexMotion {
    Endpoints previous, next;
    std::vector<Vertex> vertices;
    std::vector<Pose> poses;
    std::vector<Point> deltas;
    std::unordered_set<uint64_t> blocked, conflicts, invalid;
    Joint active{};
    std::array<int32_t,3> oldEye{};
    uint64_t serial=0;

public:
    void begin() {
        vertices.clear();
        active={};
    }
    void reset() {
        serial=0;
        begin();
    }
    void bind(Joint joint) { active=joint; }

    void load(uint32_t start,uint32_t end,uint32_t source) {
        if(!active.owner || end<=start) return;
        vertices.resize(end);
        for(uint32_t i=start;i<end;++i) vertices[i]={active,source+16*(i-start)};
    }
    void duplicate(uint32_t index,uint32_t source) {
        if(source>=vertices.size() || !vertices[source].joint.owner) return;
        vertices.resize(index+1);
        vertices[index]=vertices[source];
    }

    template<class DrawData>
    MotionCounts apply(DrawData& data,const Submission& frame,bool continuous,uint32_t group) {
        MotionCounts stats;
        const auto count=vertices.size();
        if(count==0 || count>data.worldIndices.size() || count*3>data.posFloats.size() ||
           count*3>data.velFloats.size() || data.worldTransformGroups.size()!=data.worldTransforms.size()) {
            reset();
            return stats;
        }
        const bool connected=continuous && serial && serial+1==frame.serial;
        const auto eye=[&](size_t i){ return float(int64_t(frame.eye[i])-oldEye[i])/4096.f; };
        const Point eyeStep{eye(0),eye(1),eye(2)};
        oldEye=frame.eye;
        serial=frame.serial;

        poses.resize(data.worldTransforms.size());
        for(size_t i=0;i<poses.size();++i) poses[i].set(data.worldTransforms[i]);
        deltas.resize(count);
        blocked.clear();
        conflicts.clear();
        next.clear(count);
        for(size_t i=0;i<count;++i) {
            const Vertex key=vertices[i];
            const auto owner=key.joint.owner;
            if(!owner) continue;
            ++stats.vertices;
            const auto t=data.worldIndices[i];
            if(t>=poses.size()) { conflicts.insert(owner); continue; }
            // Do not let RT64 also move the same joint as a rigid body.
            data.worldTransformGroups[t]=group;
            const auto& pose=poses[t];
            const Point p=pose.transform(&data.posFloats[3*i]);
            if(!pose.invertible || !p.finite() || !next.record(key,p)) {
                conflicts.insert(owner);
                continue;
            }

            if(!connected) continue;
            const auto* old=previous.find(key);
            if(!old || invalid.count(owner)) { blocked.insert(owner); continue; }
            const Point delta=p-*old;
            // Reject teleports in world coordinates. Camera translation
            // alone must never cause a joint to miss a step.
            const Point velocity=pose.local(delta);
            if((delta+eyeStep).squared()>128.f*128.f || !velocity.finite()) {
                blocked.insert(owner);
                continue;
            }
            deltas[i]=velocity;
        }

        // Decide for the entire model before writing any velocities. If one
        // joint appeared this tick, the others must not keep walking ahead.
        if(connected) for(size_t i=0;i<count;++i) {
            const auto owner=vertices[i].joint.owner;
            if(!owner) continue;
            Point velocity{};
            if(conflicts.count(owner)) ++stats.conflicts;
            else if(blocked.count(owner)) {
                velocity=poses[data.worldIndices[i]].local(eyeStep*(-1.f));
                ++stats.held;
            }
            else { velocity=deltas[i]; ++stats.matched; }
            auto* out=&data.velFloats[3*i];
            out[0]=velocity.x; out[1]=velocity.y; out[2]=velocity.z;
        }
        invalid.swap(conflicts);
        std::swap(previous,next);
        return stats;
    }
};
} // namespace caper::motion
