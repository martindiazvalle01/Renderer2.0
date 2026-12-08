#pragma once
#include <glm/fwd.hpp>
#include "vulkan/vulkan.hpp"
#include <cstdint>
#include <vector>
#include <vulkan/vulkan.h>
#include <vulkan/vulkan_raii.hpp>
#include <glm/glm.hpp>
#include <Allocator.hpp>
#include <ResourceLayer/structTypes.hpp>
#include "QueueSubmitter.hpp"
#include "GpuBuffer.hpp"

#define MaxMeshes 100000000

class AssetMeshManager{
    public:
        // Contiene los recursos necesarios para un mesh
        struct GpuMeshBuffers {
            GpuBuffer indexBuffer;
            GpuBuffer vertexBuffer;
            vk::DeviceAddress vertexBufferAddress = 0;
            uint32_t indexCount = 0;
            std::vector<Submesh> submeshes;
        };

        //Retorna todos los Meshes que se han subido
        const std::vector<GpuMeshBuffers>& GetMeshes() const{ return meshes;}

        void init(VmaAllocator allocator, const vk::raii::Device& device, uint32_t queueFamilyIndex);
        void uploadMesh(const Mesh& mesh, QueueSubmitter& submitter);
        void destroyMesh(uint32_t index);

        

        ~AssetMeshManager(){
            for(auto& mesh : meshes){
                if (mesh.indexBuffer.buffer) {
                    GpuBuffer::Destroy(allocator, mesh.indexBuffer);
                }
                if (mesh.vertexBuffer.buffer) {
                    GpuBuffer::Destroy(allocator, mesh.vertexBuffer);
                }
                mesh.vertexBufferAddress = 0;
                mesh.indexCount = 0;
                mesh.submeshes.clear();
            }
        }

    private:
        VmaAllocator            allocator = nullptr;
        const vk::raii::Device* device    = nullptr;
        vk::raii::CommandPool   uploadPool{nullptr};
        
        std::vector<GpuMeshBuffers> meshes;
        std::vector<uint32_t> freeSlots;
        uint32_t nextSlot = 0;
};