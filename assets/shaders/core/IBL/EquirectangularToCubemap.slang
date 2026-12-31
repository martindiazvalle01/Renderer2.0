struct EqToCubePC
{
    float4x4 viewProjection;
    uint hdrIndex;
};
[[vk::push_constant]] ConstantBuffer<EqToCubePC> pc;


struct VSInput
{
    [[vk::location(0)]] float3 pos : POSITION;
};


[[vk::binding(1, 0)]] Sampler2D iblTextures[];

struct VSOutput
{
    float4 position : SV_Position;
    [[vk::location(0)]] float3 localPos;
};

static const float2 invAtan = float2(0.15915494309, 0.31830988618);

[shader("vertex")]
VSOutput vertexMain(VSInput input)
{
    VSOutput output;
    output.localPos = input.pos;
    output.position = mul(pc.viewProjection, float4(input.pos, 1.0));
    return output;
}

float2 SampleSphericalMap(float3 v) {
    float2 uv = float2(atan2(v.z, v.x), asin(clamp(v.y, -1.0, 1.0)));
    uv *= invAtan;
    // Sin flip vertical al cargar el .hdr. Si ves el cielo al revés, usa: uv.y + 0.5
    return float2(uv.x + 0.5, 0.5 - uv.y);
}

[shader("fragment")]
float4 fragmentMain(VSOutput i) : SV_Target {
    float2 uv = SampleSphericalMap(normalize(i.localPos));
    float3 color = iblTextures[pc.hdrIndex].SampleLevel(uv, 0).rgb;

    return float4(color, 1.0);
}

