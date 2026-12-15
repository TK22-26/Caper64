#pragma once
#include "hle/rt64_game_frame.h"

namespace caper {
inline void interpolate_motion(RT64::GameFrame& frame,bool cut) {
    // Keep RT64's workload mapping so it uploads the current matrices. At
    // a cut discard each object's match and velocity. Otherwise the next
    // frame can move a streetlight to a different instance across the room.
    // One actor uses many small, separately matched vertex groups. RT64's
    // acceleration test can snap some limbs to the end of a step while the
    // rest are still moving. Interpolate plausible displacements together,
    // including the first step after a cut when there is no prior velocity.
    // Allow 128 world units per game tick for a running animation. Discard
    // larger jumps between instances, including their velocity prediction.
    constexpr float max_step=128.0f;
    for(auto& batch:frame.frameMap.workloads) {
        if(!batch.mapped) continue;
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
