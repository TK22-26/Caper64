// RT64 renders current positions in N64 screen units and computes previous
// object positions in world space. Project those positions with the matched
// camera, retaining homogeneous coordinates until the fragment shader.
struct Draw {
    float4x4 transform;
    float4 size;        // framebuffer in N64 pixels, raster viewport in texels
    float4 rspViewport; // screen scale and translation
    float4 adjustment;  // RT64 coverage offset and per-call aspect adjustment
    float4 zRange;      // hardware viewport depth scale and translation
};
[[vk::push_constant]] ConstantBuffer<Draw> draw : register(b0);
Texture2D<float> sceneDepth : register(t0);
StructuredBuffer<float4> position : register(t1);
StructuredBuffer<float4> velocity : register(t2);

struct Motion {
    float2 vector : SV_Target0;
    float depth : SV_Target1;
};

float normalizedDepth(float d) {
    // Undo the N64 viewport's Z scale, which may stop just short of 1.
    return saturate((d - draw.zRange.y) * (0.5 / draw.zRange.x) + 0.5);
}

float2 displacement(float3 prev, float2 pixel) {
    if (prev.z <= 1e-5 || !all(isfinite(prev))) return 0.0;
    float2 prior = (prev.xy / prev.z * float2(0.5, -0.5) + 0.5) * draw.size.zw;
    return clamp(prior - pixel, -draw.size.zw, draw.size.zw);
}

// Initialize every texel, including visible surfaces without a matched mesh.
Motion CameraPS(float4 pixel : SV_Position) {
    Motion output;
    output.depth = normalizedDepth(sceneDepth.Load(int3(pixel.xy, 0)));
    float2 clip = pixel.xy / draw.size.zw * float2(2, -2) + float2(-1, 1);
    float4 previous = mul(draw.transform, float4(clip, output.depth, 1));
    output.vector = displacement(previous.xyw, pixel.xy);
    return output;
}

struct Vertex {
    float4 clip : SV_Position;
    float3 previous : TEXCOORD0;
};

Vertex ObjectVS(float4 screen : POSITION, uint id : SV_VertexID) {
    Vertex result;
    float2 offset = draw.size.xy * 0.5;
    float2 halfExtent = offset * float2(1, -1);
    float2 current = (screen.xy - offset) / halfExtent;
    current = current * draw.adjustment.xy + draw.adjustment.zw;
    // The vertex compiler flips SV_Position.y for Vulkan, just as in
    // RasterVS. The previous-position varying retains its original Y.
    result.clip = float4(float3(current, screen.z) * screen.w, screen.w);

    float4 prior = mul(draw.transform, position[id] - velocity[id]);
    float2 oldScreen = prior.xy * float2(1, -1) * draw.rspViewport.xy + draw.rspViewport.zw * prior.w;
    float2 previous = (oldScreen - offset * prior.w) / halfExtent;
    result.previous = float3(previous * draw.adjustment.xy + draw.adjustment.zw * prior.w, prior.w);
    return result;
}

Motion ObjectPS(Vertex v) {
    // The game's depth image already includes alpha kills and occlusion.
    // Ignore hidden triangles, including a cutout's transparent texels.
    float z = sceneDepth.Load(int3(v.clip.xy, 0));
    if (abs(z - v.clip.z) > 0.00001) discard;
    Motion output;
    output.depth = normalizedDepth(z);
    output.vector = displacement(v.previous, v.clip.xy);
    return output;
}
