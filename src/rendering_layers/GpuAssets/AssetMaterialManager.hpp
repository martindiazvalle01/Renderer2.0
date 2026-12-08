#pragma once

#include <Allocator.hpp>
#include <AssetMeshManager.hpp>
#include <QueueSubmitter.hpp>
#include <cstdint>
#include <glm/ext/vector_float4.hpp>
#include <structTypes.hpp>
#include <vector>

#define MaxMaterials 1000000
class AssetMaterialManager{
    public:
        void init(VmaAllocator allocator,const vk::raii::Device& device,
                              uint32_t queueFamilyIndex);
        struct GpuMaterial {
            glm::vec4 baseColorFactor;       // = Material::baseColorFactor
            glm::vec4 emissive;              // xyz = emissiveFactor * emissiveStrength, w sin usar

            uint32_t baseColorTex;           // índices (los 5 Handle<Texture>)
            uint32_t normalTex;
            uint32_t metallicRoughnessTex;
            uint32_t emissiveTex;

            uint32_t occlusionTex;
            float    metallicFactor;
            float    roughnessFactor;
            float    normalScale;

            float    occlusionStrength;
            float    alphaCutoff;
            uint32_t alphaMode;              // el enum AlphaMode como entero; 0: Opaque, 1:Mask, 2:Blend 
            uint32_t texCoordMask;
        };

        struct  GpuMaterialBuffers{
            GpuMaterial material;
            GpuBuffer materialBuffer;
            vk::DeviceAddress materialDeviceAdress = 0;
        };

        void uploadMaterial(const Material& material, QueueSubmitter& submitter);
        
        GpuMaterial toGpu(const Material& m);
        void unloadMaterial(uint32_t);


        ~AssetMaterialManager(){
            for(auto& material : materials){
                material.material = {};
                if(material.materialBuffer.buffer){
                    GpuBuffer::Destroy(allocator, material.materialBuffer);
                }
                material.materialDeviceAdress = 0;
            }
        }

        vk::DeviceAddress getAddress(uint32_t index){return materials[index].materialDeviceAdress;}

    private:
        const vk::raii::Device*  device    = nullptr;
        vk::raii::CommandPool    uploadPool {nullptr};
        VmaAllocator             allocator = nullptr;

        std::vector<GpuMaterialBuffers> materials;
        std::vector<uint32_t> freeSlots;
        uint32_t nextSlot = 0;
};