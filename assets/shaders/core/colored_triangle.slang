struct Vertex {
    float3 position;
    float3 normal;
    float4 tangent;
    float2 uv0;
    float2 uv1;
    float4 color;
    uint   boneIndices[2];
    float  boneWeights[4];
};

struct SceneData {
    float4x4 viewProj;
    float4   camPos;
};

// Mismo orden y tamaño que el GpuMaterial de C++ (80 bytes)
struct GpuMaterial {
    float4 baseColorFactor;
    float4 emissive;                 // xyz = emissiveFactor * emissiveStrength

    uint baseColorTex;
    uint normalTex;
    uint metallicRoughnessTex;
    uint emissiveTex;

    uint  occlusionTex;
    float metallicFactor;
    float roughnessFactor;
    float normalScale;

    float occlusionStrength;
    float alphaCutoff;
    uint  alphaMode;                 // 0 Opaque, 1 Mask, 2 Blend
    uint  pad;
};

struct PushConstants {
    float4x4     model;
    Vertex*      vertices;
    SceneData*   scene;
    GpuMaterial* material;
};

[[vk::push_constant]] ConstantBuffer<PushConstants> pc;
[[vk::binding(0, 0)]] Sampler2D textures[];

struct VSOut {
    float4 pos     : SV_Position;
    float3 normal  : NORMAL;
    float4 tangent : TANGENT;
    float2 uv      : TEXCOORD0;
};

[shader("vertex")]
VSOut vertexMain(uint vid : SV_VertexID) {
    Vertex v = pc.vertices[vid];

    float4 world = mul(pc.model, float4(v.position, 1.0));

    VSOut o;
    o.pos     = mul(pc.scene->viewProj, world);
    o.normal  = mul((float3x3)pc.model, v.normal);
    o.tangent = float4(mul((float3x3)pc.model, v.tangent.xyz), v.tangent.w);
    o.uv      = v.uv0;
    return o;
}

[shader("fragment")]
float4 fragmentMain(VSOut i) : SV_Target {
    GpuMaterial m = pc.material[0];

    // Como el material es el mismo para todo el draw, el índice es uniforme
    // y no hace falta NonUniformResourceIndex.
    float4 baseColor = textures[m.baseColorTex].Sample(i.uv) * m.baseColorFactor;

    // Alpha test (alphaMode == 1). Blend (2) se resuelve con el blend state del pipeline.
    if (m.alphaMode == 1 && baseColor.a < m.alphaCutoff)
        discard;

    // Normal mapping (tangent space -> world)
    float3 n = normalize(i.normal);
    float3 t = normalize(i.tangent.xyz);
    float3 b = cross(n, t) * i.tangent.w;
    float3 tn = textures[m.normalTex].Sample(i.uv).xyz * 2.0 - 1.0;
    tn.xy *= m.normalScale;
    n = normalize(t * tn.x + b * tn.y + n * tn.z);

    // Oclusión (canal R) y emisivo
    float  ao       = lerp(1.0, textures[m.occlusionTex].Sample(i.uv).r, m.occlusionStrength);
    float3 emissive = textures[m.emissiveTex].Sample(i.uv).rgb * m.emissive.rgb;

    // TEMPORAL: luz direccional fija para ver el efecto del normal map.
    // metallicRoughness queda para cuando hagas el PBR.
    float ndl = max(dot(n, normalize(float3(0.4, 0.8, 0.6))), 0.0);
    float3 color = baseColor.rgb * (0.15 + 0.85 * ndl) * ao + emissive;

    return float4(color, baseColor.a);
}