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
    float2 uv       : TEXCOORD0;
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

    float4 world = mul(pc.model, float4(v.position, 1.0));

    VSOut o;
    o.pos     = mul(pc.scene->viewProj, world);
    o.normal  = mul((float3x3)pc.model, v.normal);
    o.tangent = float4(mul((float3x3)pc.model, v.tangent.xyz), v.tangent.w);
    o.uv = v.uv0;
    o.worldPos = world.xyz;
    return o;
}

//-----------------------------------------------------------------//
//-----------------------------------------------------------------//
//                         Fragment Shader
//-----------------------------------------------------------------//
//-----------------------------------------------------------------//
static const float PI = 3.14159265358979323846;

// Bloque de la Funcion Normal de Distribucion D
//----------------------------------------------------//
// N = Normal H = Vector intermedio entre la camara y la luz
// roughness = la medida de rugosidad de la superficie
float DistributionGGX(float3 N, float3 H, float roughness)
{
    float r2 = roughness * roughness;
    // Producto Punto
    float NdotH = max(dot(N, H), 0.0);
    float NdotH2 = NdotH * NdotH;
    // nominador
    float nom = r2;
    // denominador
    float denom = (NdotH2 * (r2 - 1.0) + 1.0);
    denom = PI * denom * denom;

    return nom / denom;
}

//----------------------------------------------------//
// Bloque de Geometria se sombras con el metodo Smith G
// Con Schlick-GGX como G sub
//----------------------------------------------------//

float GeometrySchlickGGX(float NdotV, float k)
{
    // nominador
    float nom = NdotV;
    // denominador
    float denom = NdotV * (1.0 - k) + k;
    return nom / denom;
}

// N = Normal, V = Vector de la vista de la camara, L = Vector de la luz
// k = reasignacion de la rugosidad para un mejor calculo
//  TODO: Cambiar la formula de K de directa roughness IBL cuando se implemente IBL
float GeometrySmith(float3 N, float3 V, float3 L, float k)
{
    // Producto Punto entre ambos vectores
    float NdotV = max(dot(N, V), 0.0);
    float NdotL = max(dot(N, L), 0.0);

    float ggx1 = GeometrySchlickGGX(NdotV, k);
    float ggx2 = GeometrySchlickGGX(NdotL, k);

    return ggx1 * ggx2;
}

// roughness = rugosidad, en este caso entre 2 vectores
    float createKDirect(float roughness)
{
    float nom = pow((roughness + 1.0), 2.0);
    return nom / 8.0;
}

//----------------------------------------------------//
// Bloque del Fresnel Schlick F
//----------------------------------------------------//
// H = Vector intermedio entre camara y luz
// V = Vector de vista/camara
float3 FresnelSchlick(float3 H, float3 V, float3 F0)
{
    float HdotV = max(dot(H, V), 0.0);
    return F0 + (1.0 - F0) * pow(1.0 - HdotV, 5.0);
}
//----------------------------------------------------//



[shader("fragment")]
float4 fragmentMain(VSOut i) : SV_Target {



    //Bloque se calculo de la normalizacion de una superficie
    //Agregandole la textura normal para que parezca de de 3 Dimensiones
    //Usando Lengyel/TBN
    //---------------------------------------
    float3 N = normalize(i.normal);
    float3 T = normalize(i.tangent.xyz);
    T = normalize(T - N * dot(N, T));
    float3 B = cross(N, T) * i.tangent.w;
    float3x3 TBN = float3x3(T, B, N);

    GpuMaterial m = pc.material[0];

    float3 tangentNormal = textures[m.normalTex].Sample(i.uv).rgb * 2.0 - 1.0;
    float3 worldNormal = normalize(mul(tangentNormal, TBN));
  

    // Direccion en la que ve la camara normalizado
    float3 viewDir = normalize(pc.scene.camPos.xyz - i.worldPos.xyz);
    //---------------------------------------

    // bloque para sacar el color de la superficie
    // calculando su metalidad y rugosidad
    //---------------------------------------
    float4 baseColor = textures[m.baseColorTex].Sample(i.uv) * m.baseColorFactor;
    float2 mr = textures[m.metallicRoughnessTex].Sample(i.uv).gb; // g=roughness, b=metallic
    float roughness = mr.x * m.roughnessFactor;
    
    float metallic = mr.y * m.metallicFactor;
    //---------------------------------------

    // Calcular que tan emmisivo es la textura
    float3 emissive = textures[m.emissiveTex].Sample(i.uv).rgb * m.emissive.rgb;

    // TODO: Cambiar light color para que sea modificable desde Imgui
    float3 lightDir = normalize(float3(0.5, 1.0, 0.8));
    float3 lightColor = float3(1, 1, 1) * 2;

    // TODO: Arreglar para no repetir los calculos de producto Punto
    // Formula luz
    //---------------------------------------
    // TODO:crear el for para la suma de reimann
    // se usa vec3 porque el alpha(transparencia) se calcula fuera de la formula cook-terrance
    float3 fLambert = baseColor.rgb / PI;

    // Parte Dos DFG/(4(w_0 * n)(w_i * n))
    // w_i esta hardcodeado por ahora, cuando se creen objetos con
    // luminosidad hay que cambiarlo
    normalize(lightDir);
    float3 vectorIntermedio = (lightDir + viewDir) / length(lightDir + viewDir);
    float3 F0 = float3(0.04);

    F0 = lerp(F0, baseColor.rgb, metallic);

    float D = DistributionGGX(worldNormal, vectorIntermedio, roughness);

    float3 F = FresnelSchlick(vectorIntermedio, viewDir, F0);

    // k de la reasignaacion de rugosidad
    float k = createKDirect(roughness);
    float G = GeometrySmith(worldNormal, viewDir, lightDir, k);

    float3 kS = F;
    float3 kD = (1.0 - kS) * (1.0 - metallic);

    // Se usa 0.0001 de suma por si el denominador termina en 0
    // no importa que se divida por 0.00001 pues el nominador igualmente sera 0 por Geometry Smith
    float denominador = 4.0 * max(dot(worldNormal, viewDir), 0.0) * max(dot(worldNormal, lightDir), 0.0) + 0.00001;
    float3 numerador = D * G * F;
    float3 cookTerrance = numerador / denominador;
    float3 lo = (kD * fLambert + cookTerrance) * lightColor * max(dot(worldNormal, lightDir), 0.0);

    //---------------------------------------

    // Una simple simulacion de brillo ambiental
    // Temporal hasta agregar ibl
    float3 ambientSpecular = F0 * (1.0 - roughness) * float3(0.1); // constante de "cielo" simple
    float ao = textures[m.occlusionTex].Sample(i.uv).r;
    float3 ambientdiffuse = baseColor.rgb * 0.15 * ao;
    float3 ambient = ambientdiffuse * ambientSpecular;

    // Correccion del gamma y el tonemap para que las luces no se vean quemadas o con un contraste raro
    float3 color = ambient + lo + emissive;
    // color = color / (color + vec3(1.0)); // tonemap Reinhard simple
    // color = pow(color, vec3(1.0/2.2));    // gamma correction

     return float4(color, baseColor.a);
   
}