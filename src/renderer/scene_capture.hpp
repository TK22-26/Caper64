#pragma once
#include "vertex_motion.hpp"
#include "hle/rt64_application.h"
#include <cstdio>

namespace caper::motion {
// Follow the actual F3DEX2 matrix stack and vertex cache. Scene rendering
// can reorder passes, change display buffers, or reuse an earlier joint.
struct Capture {
    Submissions frames;
    VertexMotion vertices;
    const Submission* frame=nullptr;
    MotionCounts counts{};
    MotionCounts totals{};
    uint32_t samples=0;
    uint32_t firstView=0;
    uint32_t before=0, source=0, operation=0;

    void reset() {
        frames.reset();
        vertices.reset();
        frame=nullptr;
    }

    void begin(uint32_t list,bool enabled) {
        counts={};
        frame=enabled ? frames.take(list) : nullptr;
        vertices.begin();
        firstView=operation=0;
    }

    void prepare(const RT64::RSP& rsp,const RT64::DrawData& data,uint32_t w0,uint32_t w1) {
        operation=w0>>24;
        if(operation==0x01) { // G_VTX
            before=data.vertexCount();
            source=w1;
        }
        else if(operation==0x02) { // G_MODIFYVTX may duplicate a used vertex
            const uint32_t slot=(w0>>1)&0x7fff;
            before=data.vertexCount();
            source=slot<rsp.indices.size()?rsp.indices[slot]:UINT32_MAX;
        }
        else if(operation==0xDA && (w0&6)!=2) {
            // A billboard multiply retains its owning node.
            operation=0;
        }
    }

    void complete(const RT64::RSP& rsp,const RT64::DrawData& data) {
        if(operation==0xDA || operation==0xD8) {
            const auto& stack=rsp.modelMatrixPhysicalAddressStack;
            const auto size=rsp.modelMatrixStackSize;
            vertices.bind(size>0 && size_t(size)<=stack.size()?frame->at(stack[size-1]):Joint{});
        }
        else if(operation==0x01) {
            vertices.load(before,data.vertexCount(),source);
            if(!firstView && before<data.vertexCount()) firstView=data.viewProjIndices[before];
        }
        else if(operation==0x02 && data.vertexCount()==before+1 && source<before)
            vertices.duplicate(before,source);
    }

    void finish(RT64::DrawData& data,bool world,bool continuous) {
        if(!frame || !world) {
            vertices.reset();
            frame=nullptr;
            return;
        }
        // Workload::uploadDrawData will upload our velocities with the
        // original positions. Ignore automatic model matching only for
        // these transforms, and keep RT64's camera and texture pipeline.
        RT64::TransformGroup owned;
        owned.matrixId=G_EX_ID_IGNORE;
        const auto group=uint32_t(data.transformGroups.size());
        data.transformGroups.push_back(owned);
        counts=vertices.apply(data,*frame,continuous,group);
        if(continuous && samples<120) {
            totals.vertices+=counts.vertices;
            totals.matched+=counts.matched;
            totals.held+=counts.held;
            totals.conflicts+=counts.conflicts;
            if(++samples==120)
                std::fprintf(stderr,"Native motion over 120 updates: %zu/%zu vertices matched, %zu held, %zu conflicting.\n",
                    totals.matched,totals.vertices,totals.held,totals.conflicts);
        }
        // Tag the view used for the room. A new limb, pass or draw count
        // must not move the camera to a different sample than the actor.
        if(firstView && firstView<data.viewProjTransformGroups.size()) {
            auto camera=data.transformGroups[data.viewProjTransformGroups[firstView]];
            camera.matrixId=worldCameraId;
            camera.decompose=false;
            camera.positionInterpolation=camera.rotationInterpolation=G_EX_COMPONENT_INTERPOLATE;
            data.viewProjTransformGroups[firstView]=uint32_t(data.transformGroups.size());
            data.transformGroups.push_back(camera);
        }
        frame=nullptr;
    }
};
} // namespace caper::motion
