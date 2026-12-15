#pragma once
#include "camera_shot.hpp"
#include "hle/rt64_game_frame.h"
#include "hle/rt64_workload_queue.h"

namespace caper {
inline uint32_t world_view(const RT64::DrawData& data) {
    for(uint32_t i=1;i<data.viewProjTransformGroups.size();++i)
        if(data.transformGroups[data.viewProjTransformGroups[i]].matrixId==worldCameraId) return i;
    return 0;
}

inline void interpolate_motion(RT64::GameFrame& frame,RT64::WorkloadQueue& queue,bool cut) {
    constexpr float max_step=128.0f;
    for(auto w:frame.workloads) {
        auto& batch=frame.frameMap.workloads[w];
        if(!batch.mapped) continue;
        const auto& current=queue.workloads[w].drawData;
        const auto view=world_view(current);
        if(cut) {
            for(auto& pair:batch.viewProjections) pair={};
        } else if(view) {
            auto& pair=batch.viewProjections[view];
            const auto prior=world_view(queue.workloads[batch.prevWorkloadIndex].drawData);
            pair={};
            if(prior) {
                pair.mapped=true;
                pair.prevTransformIndex=prior;
                pair.rigidBody.lerpDecompose=false;
                pair.rigidBody.lerpTranslation=pair.rigidBody.lerpRotation=true;
            }
        }
        // Tagged models already have vertex velocities. Let RT64 handle
        // rigid motion for effects and lists without model information.
        for(auto& match:batch.transforms) {
            if(!match.mapped) continue;
            auto& body=match.rigidBody;
            const auto velocity=body.linearVelocity;
            if(!cut && float(hlslpp::dot(velocity,velocity))<max_step*max_step) {
                body.lerpTranslation=true;
            } else {
                match.mapped=false;
                body={};
            }
        }
    }
}
} // namespace caper
