#pragma once


#include "vulkan/vulkan.hpp"
#include <GpuAssetsStructs.hpp>
#include <GpuTexture.hpp>
#include <QueueSubmitter.hpp>
#include <cstdint>
#include <vulkan/vulkan_raii.hpp>
#include <GpuBuffer.hpp>
class IblBaker{
    public:
        struct IblMaps {
            GpuTextureData environment;  // cubemap con mips
            GpuTextureData irradiance;   // cubemap difuso (1 mip)
            GpuTextureData prefiltered;  // cubemap especular (5 mips)
            GpuTextureData brdfLut;      // 2D R16G16_SFLOAT
        };

        void init(const vk::raii::Device& device,
                    vk::DescriptorSetLayout descriptorLayout,
                    vk::DescriptorSet descriptorSet,
                    VmaAllocator allocator);

        // El hdr Index es donde se ubicara el hdr en el bindless texturing
        GpuTextureData bakeEnvironment(uint32_t hdrIndex, uint32_t size,QueueSubmitter& submitter,vk::raii::CommandPool& pool);
        GpuTextureData bakeIrradiance(uint32_t envCubeIndex, uint32_t size, QueueSubmitter& submitter,vk::raii::CommandPool& pool);
        GpuTextureData bakePreFiltered(uint32_t envCubeIndex, uint32_t size, uint32_t mipLevels,uint32_t sampleCount, QueueSubmitter& submitter,vk::raii::CommandPool& pool);
        GpuTextureData bakeBrdLut(uint32_t size,uint32_t sampleCount, QueueSubmitter& submitter,vk::raii::CommandPool& pool);
        void destroy();
        vk::Buffer getCubeVertexBuffer() const { return cubeVertexBuffer.buffer; }

        ~IblBaker(){
            destroy();
        }
    private:
        
        void generateCubeMipmaps(vk::raii::CommandBuffer& cmd,
                                   vk::Image image,
                                   uint32_t size,
                                   uint32_t mipLevels);

        template <typename PushFn>
        GpuTextureData renderCubemap(vk::Pipeline pipeline,
                                     vk::PipelineLayout layout,
                                     uint32_t size,
                                     uint32_t mipLevels,
                                     bool generateMips,
                                     QueueSubmitter& submitter,
                                     vk::raii::CommandPool& pool,
                                     PushFn&& pushConstantsFn);

        const vk::raii::Device* device;
        vk::DescriptorSetLayout descriptorLayout;
        vk::DescriptorSet descriptorSet = nullptr;
        VmaAllocator allocator;
        GpuBuffer cubeVertexBuffer{};
};