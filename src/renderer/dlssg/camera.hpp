#pragma once
#include <algorithm>
#include <cmath>

namespace caper::dlssg::detail {
using Matrix=hlslpp::float4x4;

inline bool store_matrix(float* dst,const Matrix& source) {
    for(int r=0;r<4;++r) for(int c=0;c<4;++c) {
        const float f=float(source[r][c]);
        if(!std::isfinite(f)) return false;
        dst[4*r+c]=f;
    }
    return true;
}

// RT64's projection matrices are row-vector transforms. N64 clip Z is
// [-w,+w], while the exported depth and the camera constants use [0,w].
inline Matrix clip_projection(Matrix projection) {
    for(int i=0;i<4;++i)
        projection[i][2]=(float(projection[i][2])+float(projection[i][3]))*0.5f;
    return projection;
}

inline bool camera_data(Camera& out,const RT64::DrawData& data,uint32_t index,bool& cut) {
    if(index>=data.modViewTransforms.size() || index>=data.prevViewTransforms.size() ||
       index>=data.modProjTransforms.size() || index>=data.prevProjTransforms.size()) return false;
    const auto& view=data.modViewTransforms[index];
    const auto& previous=data.prevViewTransforms[index];
    const auto proj=clip_projection(data.modProjTransforms[index]);
    const auto prev_proj=clip_projection(data.prevProjTransforms[index]);
    const auto camera_to_world=hlslpp::inverse(view);
    const auto clip_to_camera=hlslpp::inverse(proj);
    const auto clip_to_previous=hlslpp::mul(hlslpp::mul(clip_to_camera,camera_to_world),
                                           hlslpp::mul(previous,prev_proj));
    if(!store_matrix(out.cameraToClip,proj) || !store_matrix(out.clipToCamera,clip_to_camera) ||
       !store_matrix(out.clipToPrevClip,clip_to_previous) ||
       !store_matrix(out.prevClipToClip,hlslpp::inverse(clip_to_previous))) return false;
    const float x=float(proj[0][0]),y=float(proj[1][1]);
    const float z=float(proj[2][2]),w=float(proj[2][3]),t=float(proj[3][2]);
    if(!x || !y || !w || !z || z==w || std::abs(float(proj[3][3]))>1e-5f) return false;
    out.nearZ=std::abs(t/z);
    out.farZ=std::abs(t/(z-w));
    out.inverted=false;
    out.fovY=2.0f*std::atan(std::abs(w/y));
    out.aspect=std::abs(y/x);
    if(!(out.nearZ>0 && out.farZ>out.nearZ && std::isfinite(out.farZ) &&
         out.fovY>0 && out.aspect>0 && std::isfinite(out.aspect))) return false;

    // Objects are expressed relative to the camera's position. Translation
    // between frames is already included in their current/previous worlds.
    float delta=0.0f;
    for(int i=0;i<3;++i) {
        out.position[i]=float(camera_to_world[3][i]);
        out.right[i]=float(camera_to_world[0][i]);
        out.up[i]=float(camera_to_world[1][i]);
        out.forward[i]=std::copysign(1.0f,w)*float(camera_to_world[2][i]);
        for(int j=0;j<3;++j) {
            const float d=float(view[i][j])-float(previous[i][j]);
            delta+=d*d;
        }
    }
    // Match the angular discontinuity test used by native interpolation.
    cut=cut || delta>=0.25f || std::abs(y-float(prev_proj[1][1]))>0.1f*std::abs(y);
    return true;
}
} // namespace caper::dlssg::detail
