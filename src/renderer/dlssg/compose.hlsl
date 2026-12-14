// Convert scene-space data to the exact viewport and crop RT64 used for
// the final VI. Letterbox pixels have no motion and sit at the far plane.
struct Layout {
    float4 destination;
    float4 crop;
    float4 source;
};
[[vk::push_constant]] ConstantBuffer<Layout> layout : register(b0);
Texture2D<float2> motion : register(t0);
Texture2D<float> depth : register(t1);
Texture2D<float4> withoutUI : register(t2);
Texture2D<float4> withUI : register(t3);

struct Frame {
    float2 vector : SV_Target0;
    float depth : SV_Target1;
    float4 ui : SV_Target2;
};

Frame ComposePS(float4 pixel : SV_Position) {
    Frame result;
    result.vector = 0.0;
    result.depth = 1.0;
    float2 uv = (pixel.xy - layout.destination.xy) / layout.destination.zw;
    if (all(pixel.xy >= layout.crop.xy) && all(pixel.xy < layout.crop.zw) &&
        all(uv >= 0) && all(uv < 1)) {
        int2 texel = min(int2(uv * layout.source.xy), int2(layout.source.zw) - 1);
        result.vector = motion.Load(int3(texel, 0)) * layout.destination.zw / layout.source.xy;
        result.depth = depth.Load(int3(texel, 0));
    }
    // Use the actual post-filter pixels. Retain every changed HUD pixel
    // as premultiplied opaque UI and leave all other pixels transparent.
    float3 a = withoutUI.Load(int3(pixel.xy, 0)).rgb;
    float3 b = withUI.Load(int3(pixel.xy, 0)).rgb;
    result.ui = any(abs(a - b) > 0.5 / 255.0) ? float4(b, 1) : 0;
    return result;
}
