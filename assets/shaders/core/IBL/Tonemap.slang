[[vk::binding(1, 0)]] Sampler2D iblTextures[];

struct VSOutput {
    float4 position : SV_Position;
    [[vk::location(0)]] float2 uv;
};

[shader("vertex")]
VSOutput vertexMain(uint id : SV_VertexID) {
    VSOutput o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.position = float4(o.uv * 2.0 - 1.0, 0.0, 1.0);
    return o;
}

[shader("fragment")]
float4 fragmentMain(VSOutput i) : SV_Target {
    float3 hdr = iblTextures[1].Sample(i.uv).rgb; // slot 1 = hdrColor
    float3 mapped = hdr / (hdr + float3(1.0));    // Reinhard simple
    // Descomentar SOLO si la swapchain NO es Srgb (ej. eB8G8R8A8Unorm):
    // mapped = pow(mapped, float3(1.0 / 2.2));
    return float4(mapped, 1.0);
}