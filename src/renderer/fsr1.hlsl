// AMD FidelityFX Super Resolution 1.0.2 spatial upscaling for RT64's VI.
// Caper64 targets Vulkan. Full precision avoids a shaderFloat16 requirement.
#include "shared/rt64_video_interface.h"
#define A_GPU 1
#define A_HLSL 1
#include "ffx_a.h"
#define FSR_EASU_F 1
#include "ffx_fsr1.h"

[[vk::push_constant]] ConstantBuffer<VideoInterfaceCB> gConstants : register(b0);
Texture2D<float4> gInput : register(t1);
SamplerState gSampler : register(s2);

// EASU works in perceptual space. Apply the VI transfer function to input
// samples before finding edges. The VI uses identity or a 1/2.2 exponent.
float4 transfer(float4 color) {
    return gConstants.gamma == 1.0 ? color : pow(max(color, 0.0), gConstants.gamma);
}
// The pinned FSR 1.0.2 kernel requests red, green, then blue together
// per coordinate. Gather full texels once and retain the remaining channels
// for this invocation. Some Vulkan drivers return the red component for
// all three native gather operations. Explicit loads avoid that ambiguity.
static float4 green, blue;
float4 FsrEasuRF(float2 p) {
    const int2 at = int2(floor(p * gConstants.textureResolution - 0.5));
    const float3 a = transfer(gInput.Load(int3(at + int2(0,1),0))).rgb;
    const float3 b = transfer(gInput.Load(int3(at + int2(1,1),0))).rgb;
    const float3 c = transfer(gInput.Load(int3(at + int2(1,0),0))).rgb;
    const float3 d = transfer(gInput.Load(int3(at,0))).rgb;
    green = float4(a.g,b.g,c.g,d.g);
    blue = float4(a.b,b.b,c.b,d.b);
    return float4(a.r,b.r,c.r,d.r);
}
float4 FsrEasuGF(float2 p) { return green; }
float4 FsrEasuBF(float2 p) { return blue; }

float4 PSMain(float4 pos : SV_Position, float2 uv : TEXCOORD0) : SV_TARGET {
    const float2 video = gConstants.videoResolution;
    const float2 textureSize = gConstants.textureResolution;
    const float2 center = uv * video;
    if (any(center >= video)) return float4(0,0,0,1);

    // The allocated texture may hold unused rows and columns beyond the VI.
    // Use a single clamped sample at the edges where EASU's 12 taps would
    // otherwise read those pixels or the sampler's black border.
    if (any(center < 1.5) || any(center >= video - 1.5)) {
        const float2 tc = clamp(center, 0.5, video - 0.5) / textureSize;
        return float4(transfer(gInput.SampleLevel(gSampler,tc,0)).rgb, 1);
    }

    uint4 con0,con1,con2,con3;
    FsrEasuCon(con0,con1,con2,con3,video.x,video.y,textureSize.x,textureSize.y,video.x,video.y);
    // The rasterizer already maps output pixels into source UVs, including
    // fractional viewport offsets, letterboxing and VI crop. Pass the source
    // pixel center as the offset of pixel (0,0) instead of quantizing it.
    con0.zw = asuint(center - 0.5);
    float3 color;
    FsrEasuF(color, uint2(0,0), con0,con1,con2,con3);
    return float4(color, 1);
}
