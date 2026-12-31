struct CubeToSkyPC
{
    float4x4 viewProjection;
};
[[vk::push_constant]] ConstantBuffer<CubeToSkyPC> pc;

struct VSInput
{
    [[vk::location(0)]] float3 pos : POSITION;
};

[[vk::binding(2, 0)]] SamplerCube cubemaps[];

struct VSOutput
{
    float4 position : SV_Position;
    [[vk::location(0)]] float3 localPos;

};

[shader("vertex")]
VSOutput vertexMain(VSInput input) {
    VSOutput output;
    float4 clipPos = mul(pc.viewProjection, float4(input.pos, 1.0));
    output.position = clipPos.xyww;
    output.localPos = input.pos;
    return output;
}

[shader("fragment")]
float4 fragmentMain(VSOutput i) : SV_Target {
    float3 envColor = cubemaps[0].Sample(i.localPos).rgb;
    return float4(envColor, 1.0);
}