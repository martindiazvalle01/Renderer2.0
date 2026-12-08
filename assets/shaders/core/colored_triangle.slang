struct Vertex {
    float4 position;
    float4 normal;
    float4 tangent;
    float4 uv0_uv1;
    float4 color;
};

struct SceneData {
    column_major float4x4 viewProj;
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
    uint texCoordMask;
};

struct PushConstants {
    column_major float4x4     model;
    Vertex*      vertex;
    SceneData*   scene;
    GpuMaterial* material;
};

[[vk::push_constant]] ConstantBuffer<PushConstants> pc;
[[vk::binding(0, 0)]] Sampler2D textures[];

struct VSOut {
    float4 pos      : SV_Position;
    float3 normal   : NORMAL;
    float4 tangent  : TANGENT;
    float4 uv       : TEXCOORD0;
    float3 worldPos : TEXCOORD1;
};

//-----------------------------------------------------------------//
//-----------------------------------------------------------------//
//                          Vertex Shader
//-----------------------------------------------------------------//
//-----------------------------------------------------------------//

[shader("vertex")]
VSOut vertexMain(uint vid : SV_VertexID) {
    Vertex v = pc.vertex[vid];

    // Multiplicar solo el xyz de la posición
    float4 world = mul(pc.model, float4(v.position.xyz, 1.0));

    VSOut o;
    o.pos     = mul(pc.scene->viewProj, world);
    o.normal  = mul((float3x3)pc.model, v.normal.xyz);
    o.tangent = float4(mul((float3x3)pc.model, v.tangent.xyz), v.tangent.w);
    
    
    o.uv = v.uv0_uv1;
    
    o.worldPos = world.xyz;
    return o;
}

//-----------------------------------------------------------------//
//-----------------------------------------------------------------//
//                         Fragment Shader
//-----------------------------------------------------------------//
//-----------------------------------------------------------------//
float2 pickUV(float4 uv, uint mask, uint bit) {
    return ((mask >> bit) & 1u) != 0 ? uv.zw : uv.xy;
}

static const float PI = 3.14159265358979323846;

// Bloque de la Funcion Normal de Distribucion D
//----------------------------------------------------//
float DistributionGGX(float3 N, float3 H, float roughness)
{
    float r2 = roughness * roughness;
    float NdotH = max(dot(N, H), 0.0);
    float NdotH2 = NdotH * NdotH;
    float nom = r2;
    float denom = (NdotH2 * (r2 - 1.0) + 1.0);
    denom = PI * denom * denom;
    return nom / denom;
}

//----------------------------------------------------//
// Bloque de Geometria
//----------------------------------------------------//
float GeometrySchlickGGX(float NdotV, float k)
{
    float nom = NdotV;
    float denom = NdotV * (1.0 - k) + k;
    return nom / denom;
}

float GeometrySmith(float3 N, float3 V, float3 L, float k)
{
    float NdotV = max(dot(N, V), 0.0);
    float NdotL = max(dot(N, L), 0.0);
    float ggx1 = GeometrySchlickGGX(NdotV, k);
    float ggx2 = GeometrySchlickGGX(NdotL, k);
    return ggx1 * ggx2;
}

float createKDirect(float roughness)
{
    float nom = pow((roughness + 1.0), 2.0);
    return nom / 8.0;
}

//----------------------------------------------------//
// Bloque del Fresnel Schlick F
//----------------------------------------------------//
float3 FresnelSchlick(float3 H, float3 V, float3 F0)
{
    float HdotV = max(dot(H, V), 0.0);
    return F0 + (1.0 - F0) * pow(1.0 - HdotV, 5.0);
}
//----------------------------------------------------//

[shader("fragment")]
float4 fragmentMain(VSOut i) : SV_Target {

    // 1. Arreglo del TBN (Lengyel)
    //---------------------------------------
    float3 N = normalize(i.normal);
    float3 T = normalize(i.tangent.xyz);
    T = normalize(T - N * dot(N, T));
    float3 B = cross(N, T) * i.tangent.w;
    // Construir la matriz por columnas para que la multiplicación sea correcta
    float3x3 TBN = float3x3(T.x, B.x, N.x,
                            T.y, B.y, N.y,
                            T.z, B.z, N.z);

    GpuMaterial m = pc.material[0];
    
    
    // Si hay textura normal, usarla. Si no, usar la normal geométrica.
    float3 worldNormal = N;
    if (m.normalTex != 0xFFFFFFFF) { 
        float3 tangentNormal = textures[m.normalTex].Sample(pickUV(i.uv, m.texCoordMask, 1)).rgb * 2.0 - 1.0;
        worldNormal = normalize(mul(tangentNormal, TBN));
    }

    float3 viewDir = normalize(pc.scene.camPos.xyz - i.worldPos.xyz);
    
    // 2. Lectura de Materiales
    //---------------------------------------
    float4 baseColor = m.baseColorFactor;
    if (m.baseColorTex != 0xFFFFFFFF) {
        baseColor *= textures[m.baseColorTex].Sample(pickUV(i.uv, m.texCoordMask, 0));
    }
    float alpha = (m.alphaMode == 0) ? 1.0 : baseColor.a;
    if (m.alphaMode == 1 && alpha < m.alphaCutoff) discard;

    float2 mr = float2(m.roughnessFactor, m.metallicFactor);
    if (m.metallicRoughnessTex != 0xFFFFFFFF) {
        mr = textures[m.metallicRoughnessTex].Sample(pickUV(i.uv, m.texCoordMask, 2)).gb;
        mr.x *= m.roughnessFactor;
        mr.y *= m.metallicFactor;
    }
    float roughness = max(mr.x, 0.01);
    float metallic = mr.y;
    
    // 3. Iluminación (Cook-Torrance)
    //---------------------------------------
    float3 lightDir = normalize(float3(0.5, 1.0, 0.5));
    float3 lightColor = float3(1, 1, 1) * 2.0;

    float3 fLambert = baseColor.rgb / PI;
    float3 vectorIntermedio = normalize(lightDir + viewDir);
    
    float3 F0 = float3(0.04);
    F0 = lerp(F0, baseColor.rgb, metallic);

    float D = DistributionGGX(worldNormal, vectorIntermedio, roughness);
    float3 F = FresnelSchlick(vectorIntermedio, viewDir, F0);
    float k = createKDirect(roughness);
    float G = GeometrySmith(worldNormal, viewDir, lightDir, k);

    float3 kS = F;
    float3 kD = (1.0 - kS) * (1.0 - metallic);

    float denominador = 4.0 * max(dot(worldNormal, viewDir), 0.0) * max(dot(worldNormal, lightDir), 0.0) + 0.0001;
    float3 numerador = D * G * F;
    float3 cookTerrance = numerador / denominador;
    float3 lo = (kD * fLambert + cookTerrance) * lightColor * max(dot(worldNormal, lightDir), 0.0);

    // 4. Luz Ambiental
    //---------------------------------------
    float3 ambientSpecular = F0 * (1.0 - roughness) * float3(0.1);
    float ao = 1.0;
    float3 ambientdiffuse = baseColor.rgb * 0.15 * ao;
    float3 ambient = ambientdiffuse + ambientSpecular; // SUMA, no multiplicación

    // 5. Resultado Final
    //---------------------------------------
    float3 color = ambient + lo;
    
    // Modo Debug: Si quieres ver la textura sin luz, deja esta línea.
    // Si quieres ver la luz, comenta esta y descomenta la de abajo.
    return float4(baseColor.rgb, 1.0);
    //return float4(baseColor.rgb, 1.0); 
    //return float4(color, baseColor.a);
}