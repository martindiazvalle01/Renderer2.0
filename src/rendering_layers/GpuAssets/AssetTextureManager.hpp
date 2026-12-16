#pragma once
#include "DescriptorManager.hpp"
#include "GpuImage.hpp"
#include "vulkan/vulkan.hpp"
#include <Allocator.hpp>
#include <GpuImage.hpp>
#include <QueueSubmitter.hpp>
#include <cstdint>
#include <structTypes.hpp>
#include <vector>
#include <vulkan/vulkan_core.h>
#include <vulkan/vulkan_raii.hpp>


struct ImageCreateOptions {
            uint32_t arrayLayers    = 1;
            VkImageCreateFlags flags = 0;
            VkImageUsageFlags usage  = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
        };


// Clase que sube las texturas de los assets (KTX2 en RAM) a la GPU y las registra en el descriptor set bindless

class AssetTexutureManager{
    public:

        struct GpuTexture{
            GpuImage image;
            vk::raii::ImageView view = nullptr;
            vk::raii::Sampler sampler = nullptr;
            vk::Format format = vk::Format::eUndefined;
            vk::Extent2D extent{};
            uint32_t mipLevels = 0;
        };

        struct StagingBuffer{
            VmaAllocator allocator = nullptr;    
            VkBuffer stagingBuffer = VK_NULL_HANDLE;
            VmaAllocation stagingAllocation = nullptr;
            ~StagingBuffer() {
                if (stagingBuffer) vmaDestroyBuffer(allocator, stagingBuffer, stagingAllocation);
            }
        };

        
        void init(VmaAllocator allocator,const vk::raii::Device& device, uint32_t queueFamilyIndex);
        
        uint32_t StoreTexture(RawImageData& textureData,
                      QueueSubmitter& submitter,
                      vk::SamplerAddressMode addressMode = vk::SamplerAddressMode::eRepeat);
                      
        void UnloadTexture(uint32_t index);
        void StoreIblTexture(RawImageData& textureData, QueueSubmitter& submitter);
        const vk::raii::DescriptorSetLayout& GetLayout() const { return descriptorManager.GetLayout(); }
        const vk::raii::DescriptorSet& GetDescriptorSet() const { return descriptorManager.GetDescriptorSet(); }

        ~AssetTexutureManager(){
            for(auto& texture : textures){
                texture.view = nullptr;
                texture.sampler = nullptr;
                texture.format = vk::Format::eUndefined;
                texture.extent = vk::Extent2D{};
            }
        }

    private:
        GpuImage CreateImage(VmaAllocator allocator,
                     const RawImageData* textureData,
                     const ImageCreateOptions& options = {});
        StagingBuffer createBuffer(VmaAllocator allocator,const RawImageData *textureData);
        // Barrier de Imagen en Synchronization2 sobre todos los mips
        void imageBarrier(vk::raii::CommandBuffer& cmd,
                  vk::Image image,
                  uint32_t mipLevels,
                  vk::ImageLayout oldLayout,
                  vk::ImageLayout newLayout,
                  vk::PipelineStageFlags2 srcStage,
                  vk::AccessFlags2 srcAccess,
                  vk::PipelineStageFlags2 dstStage,
                  vk::AccessFlags2 dstAccess,
                  uint32_t layerCount = 1);
        
        std::vector<vk::BufferImageCopy> buildCopyRegions(const RawImageData& textureData,
                                                  uint32_t arrayLayers = 1);
                                        
        void uploadToGpu(vk::Image dstImage,
                 vk::Buffer srcBuffer,
                 uint32_t mipLevels,
                 uint32_t arrayLayers,
                 vk::ArrayProxy<const vk::BufferImageCopy> regions,
                 QueueSubmitter& submitter);
                
        vk::raii::ImageView createImageView(vk::Image image,
                                    vk::Format format,
                                    vk::ImageViewType viewType,
                                    uint32_t mipLevels,
                                    uint32_t arrayLayers = 1);

        vk::raii::Sampler createSampler(vk::SamplerAddressMode addressMode = vk::SamplerAddressMode::eRepeat);

        uint32_t storeInSlot(GpuImage&& image,
                     vk::raii::ImageView&& view,
                     vk::raii::Sampler&& sampler,
                     const RawImageData& textureData);

        VmaAllocator allocator = nullptr;
        const vk::raii::Device* device;
        std::vector<GpuTexture> textures;
        std::vector<uint32_t> freeSlots;
        vk::raii::CommandPool uploadPool = nullptr;
        uint32_t nextSlot = 0;
        DescriptorManager descriptorManager;

        GpuTexture hdrTexture;
        
};