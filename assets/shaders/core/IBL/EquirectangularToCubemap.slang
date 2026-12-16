struct Camera
{
    float4x4 projection;
    float4x4 view;
};

[[vk::binding(0, 0)]]
ConstantBuffer<Camera> camera;

struct VSInput
{
    [[vk::location(0)]] float3 pos : POSITION;
};

[[vk::binding(1, 0)]] Sampler2D equirectangularMap;

struct VSOutput
{
    float4 position : SV_Position;
    [[vk::location(0)]] float3 localPos;
};

static const float2 invAtan = float2(0.1591, 0.3183);

[shader("vertex")]
VSOutput vertexMain(VSInput input)
{
    VSOutput output;
    output.localPos = input.pos;
    output.position = mul(camera.projection, mul(camera.view, float4(input.pos, 1.0)));
    return output;
}

float2 SampleSphericalMap(float3 v) {
    float2 uv = float2(atan2(v.z, v.x), asin(v.y));
    uv *= invAtan;
    uv += 0.5;
    return uv;
}

[shader("fragment")]
float4 fragmentMain(VSOutput i) : SV_Target {
    float2 uv = SampleSphericalMap(normalize(i.localPos));
    float3 color = equirectangularMap.Sample(uv).rgb;

    return float4(color, 1.0);
}

    