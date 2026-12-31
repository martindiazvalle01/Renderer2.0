#pragma once

#include <glm/glm.hpp>
#include <vulkan/vulkan.hpp>

struct ColorPushConstantsData{      
    glm::mat4 modelMatrix;              //  64 bytes
    vk::DeviceAddress vertexAddress;    //  8 bytes
    vk::DeviceAddress sceneAddress;     //  8 bytes
    vk::DeviceAddress materialAddress;  //  8 bytes
    uint32_t materialAdress;            //  4 bytes
    uint32_t baseColorTex;              //  4 bytes
    uint32_t normalTex;                 //  4 bytes
    uint32_t metallicRoughnessTex;      //  4 bytes
    uint32_t emissiveTex;               //  4 bytes
    uint32_t occlusionTex;              //  4 bytes
    // Total 112 bytes
};

struct EqToCubePushConstants {
    glm::mat4 viewProjection;   // 64 bytes
    uint32_t  hdrIndex;         // 4 bytes
    // Total 68
};


struct CubeToSkyBoxPushConstants {
    glm::mat4 viewProjection;   //64 Bytes
};

struct PrefilterPushConstants {
    glm::mat4 viewProjection;
    float roughness;
    uint32_t envIndex;
    uint32_t envResolution;
    uint32_t sampleCount;
};

struct BrdfLutPushConstants {
    uint32_t sampleCount;
};