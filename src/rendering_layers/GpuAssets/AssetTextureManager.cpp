#include "AssetTextureManager.hpp"
#include "spdlog/spdlog.h"
#include "vulkan/vulkan.hpp"
#include <DescriptorManager.hpp>
#include <GpuImage.hpp>


#include <algorithm>
#include <cassert>
#include <cstdint>
#include <stdexcept>
#include <structTypes.hpp>
#include <utility>
#include <vulkan/vulkan_core.h>
#include <vulkan/vulkan_raii.hpp>

void AssetTexutureManager::init(VmaAllocator allocator,const vk::raii::Device& device, uint32_t queueFamilyIndex){
    descriptorManager.init(device);
    this->allocator = allocator;
    this->device = &device;

    vk::CommandPoolCreateInfo poolInfo{};
    poolInfo.setFlags(vk::CommandPoolCreateFlagBits::eTransient);
    poolInfo.setQueueFamilyIndex(queueFamilyIndex);
    

    uploadPool = vk::raii::CommandPool(device,poolInfo);

    // Colocamos como el maximo de texturas Max_textures
    textures.resize(Max_Textures);
    iblBaker.init(device, descriptorManager.GetLayout(), descriptorManager.GetDescriptorSet(), allocator);
    
}

// Barrier de Imagen en Synchronization2 sobre todos los mips
void AssetTexutureManager::imageBarrier(vk::raii::CommandBuffer& cmd,
                                        vk::Image image,
                                        uint32_t mipLevels,
                                        vk::ImageLayout oldLayout,
                                        vk::ImageLayout newLayout,
                                        vk::PipelineStageFlags2 srcStage,
                                        vk::AccessFlags2 srcAccess,
                                        vk::PipelineStageFlags2 dstStage,
                                        vk::AccessFlags2 dstAccess,
                                        uint32_t layerCount) {
    vk::ImageMemoryBarrier2 barrier{};
    barrier.setSrcStageMask(srcStage);
    barrier.setSrcAccessMask(srcAccess);
    barrier.setDstStageMask(dstStage);
    barrier.setDstAccessMask(dstAccess);
    barrier.setOldLayout(oldLayout);
    barrier.setNewLayout(newLayout);
    barrier.setSrcQueueFamilyIndex(VK_QUEUE_FAMILY_IGNORED);
    barrier.setDstQueueFamilyIndex(VK_QUEUE_FAMILY_IGNORED);
    barrier.setImage(image);
    barrier.setSubresourceRange({ vk::ImageAspectFlagBits::eColor, 0, mipLevels, 0, layerCount });

    vk::DependencyInfo dep{};
    dep.setImageMemoryBarriers(barrier);
    cmd.pipelineBarrier2(dep);
}

uint32_t AssetTexutureManager::StoreTexture(RawImageData& textureData,
                                            QueueSubmitter& submitter,
                                            vk::SamplerAddressMode addressMode) {
    ImageCreateOptions options{};
    options.format      = textureData.format;
    options.extent      = vk::Extent2D{ textureData.width, textureData.height };
    options.mipLevels   = textureData.mipLevels;
    options.arrayLayers = 1;
    options.usage       = vk::ImageUsageFlagBits::eTransferDst | vk::ImageUsageFlagBits::eSampled;
    options.type        = vk::ImageViewType::e2D;
    options.aspectMask  = vk::ImageAspectFlagBits::eColor;
    options.samplerMode = addressMode;

    auto texData          = GpuTexture::CreateGpuTexture(allocator, *device, options);
    StagingBuffer staging = createBuffer(allocator, &textureData);
    auto regions          = buildCopyRegions(textureData, 1);

    uploadToGpu(texData.image.get(), staging.stagingBuffer, textureData.mipLevels, 1, regions, submitter);

    uint32_t index = storeInSlot(std::move(texData.image), std::move(texData.view), std::move(texData.sampler), textureData);
    descriptorManager.storeTexture(index, *textures[index].view, textures[index].sampler);
    return index;
}

AssetTexutureManager::StagingBuffer AssetTexutureManager::createBuffer(VmaAllocator allocator,const RawImageData* textureData){
    StagingBuffer buffer;
    VmaAllocationCreateInfo allocInfo{};
    allocInfo.usage = VMA_MEMORY_USAGE_AUTO;
    allocInfo.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | 
                       VMA_ALLOCATION_CREATE_MAPPED_BIT;

    VkBufferCreateInfo bufferInfo{};
    bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bufferInfo.size = textureData->size;
    bufferInfo.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;

    VmaAllocation stagingAlloc;
    VkBuffer stagingBuffer;

    vmaCreateBuffer(allocator, &bufferInfo, &allocInfo, &stagingBuffer, &stagingAlloc, nullptr);

    void* data;
    vmaMapMemory(allocator, stagingAlloc, &data);

    spdlog::info("UPLOAD: tex={} pData={} dataSize={}",
    (void*)textureData, (void*)textureData->data, textureData->size);
    if (!textureData)
        throw std::runtime_error("RawImageData es nullptr (la textura nunca se cargó)");
    if (!textureData->data || textureData->size == 0)
        throw std::runtime_error("KTX sin datos de imagen");

    memcpy(data, textureData->data, textureData->size);

    vmaUnmapMemory(allocator, stagingAlloc);

    buffer.stagingAllocation = stagingAlloc;
    buffer.stagingBuffer = stagingBuffer;
    buffer.allocator = allocator;

    return buffer;

}

void AssetTexutureManager::UnloadTexture(uint32_t index){
    assert(index < Max_Textures);
    GpuTextureData& t = textures[index];
    if(!t.image.get()) return; // el slot ya esta vacio

    device->waitIdle();

    // Destruir view y sampler antes de la Imagen
    t.view      = nullptr;
    t.sampler   = nullptr;
    t.image     = GpuImage{};
    t.format    = vk::Format::eUndefined;
    t.extent    = vk::Extent2D{};
    t.mipLevels = 0;

    freeSlots.push_back(index);
}

void AssetTexutureManager::StoreIblTexture(RawImageData& textureData, QueueSubmitter& submitter) {
    ImageCreateOptions options{};
    options.format      = textureData.format;
    options.extent      = vk::Extent2D{ textureData.width, textureData.height };
    options.mipLevels   = textureData.mipLevels;
    options.arrayLayers = 1;
    options.usage       = vk::ImageUsageFlagBits::eTransferDst | vk::ImageUsageFlagBits::eSampled;
    options.type        = vk::ImageViewType::e2D;
    options.aspectMask  = vk::ImageAspectFlagBits::eColor;
    options.samplerMode = vk::SamplerAddressMode::eClampToEdge;

    auto texData          = GpuTexture::CreateGpuTexture(allocator, *device, options);
    StagingBuffer staging = createBuffer(allocator, &textureData);
    auto regions          = buildCopyRegions(textureData, 1);

    uploadToGpu(texData.image.get(), staging.stagingBuffer, textureData.mipLevels, 1, regions, submitter);

    hdrTexture = std::move(texData);
    descriptorManager.storeIblTexture(0, *hdrTexture.view, *hdrTexture.sampler);
}

std::vector<vk::BufferImageCopy> AssetTexutureManager::buildCopyRegions(const RawImageData& textureData,
                                                                        uint32_t arrayLayers) {
    std::vector<vk::BufferImageCopy> regions;
    regions.reserve(textureData.mipLevels * arrayLayers);

    for (uint32_t level = 0; level < textureData.mipLevels; ++level) {
        const size_t mipStart = textureData.mipOffsets[level];
        const size_t mipEnd   = (level + 1 < textureData.mipLevels)
                                  ? textureData.mipOffsets[level + 1]
                                  : textureData.size;
        const size_t layerSize = (mipEnd - mipStart) / arrayLayers;

        const uint32_t mipWidth  = std::max(1u, textureData.width >> level);
        const uint32_t mipHeight = std::max(1u, textureData.height >> level);

        for (uint32_t layer = 0; layer < arrayLayers; ++layer) {
            vk::BufferImageCopy region{};
            region.setBufferOffset(mipStart + layer * layerSize);
            region.setImageSubresource({ vk::ImageAspectFlagBits::eColor, level, layer, 1 });
            region.setImageExtent({ mipWidth, mipHeight, 1 });
            regions.push_back(region);
        }
    }

    return regions;
}

void AssetTexutureManager::uploadToGpu(vk::Image dstImage,
                                       vk::Buffer srcBuffer,
                                       uint32_t mipLevels,
                                       uint32_t arrayLayers,
                                       vk::ArrayProxy<const vk::BufferImageCopy> regions,
                                       QueueSubmitter& submitter) {

    submitter.submitAndWait(uploadPool, [&](vk::raii::CommandBuffer& cmd) {
        imageBarrier(cmd, dstImage, mipLevels,
                     vk::ImageLayout::eUndefined, vk::ImageLayout::eTransferDstOptimal,
                     vk::PipelineStageFlagBits2::eNone, vk::AccessFlagBits2::eNone,
                     vk::PipelineStageFlagBits2::eCopy, vk::AccessFlagBits2::eTransferWrite,
                     arrayLayers);

        cmd.copyBufferToImage(srcBuffer, dstImage, vk::ImageLayout::eTransferDstOptimal, regions);

        vk::PipelineStageFlags2 shaderStages =
              vk::PipelineStageFlagBits2::eVertexShader
            | vk::PipelineStageFlagBits2::eFragmentShader
            | vk::PipelineStageFlagBits2::eComputeShader;

        imageBarrier(cmd, dstImage, mipLevels,
                     vk::ImageLayout::eTransferDstOptimal, vk::ImageLayout::eShaderReadOnlyOptimal,
                     vk::PipelineStageFlagBits2::eCopy, vk::AccessFlagBits2::eTransferWrite,
                     shaderStages, vk::AccessFlagBits2::eShaderSampledRead,
                     arrayLayers);
    });
}



uint32_t AssetTexutureManager::storeInSlot(GpuImage&& image,
                                           vk::raii::ImageView&& view,
                                           vk::raii::Sampler&& sampler,
                                           const RawImageData& textureData) {
    uint32_t index;
    if (!freeSlots.empty()) {
        index = freeSlots.back();
        freeSlots.pop_back();
    } else {
        if (nextSlot >= Max_Textures) {
            throw std::runtime_error("AssetTexutureManager: Se alcanzo el maximo de texturas disponibles");
        }
        index = nextSlot++;
    }

    GpuTextureData& slot = textures[index];
    slot.image     = std::move(image);
    slot.view      = std::move(view);
    slot.sampler   = std::move(sampler);
    slot.format    = textureData.format;
    slot.extent    = vk::Extent2D{ textureData.width, textureData.height };
    slot.mipLevels = textureData.mipLevels;

    return index;
}

uint32_t AssetTexutureManager::CreateEnvironment(uint32_t hdrIndex,
                                                   uint32_t size,
                                                   QueueSubmitter& submitter,
                                                   uint32_t cubemapSlot) {
    if (envTexture.image.get()) {
        device->waitIdle(); // por si se recarga un skybox mientras la GPU usa el anterior
    }

    // bakeEnvironment deja la imagen (todos sus mips y 6 caras) en eShaderReadOnlyOptimal
    envTexture = iblBaker.bakeEnvironment(hdrIndex, size, submitter, uploadPool);

    // Sube view y sampler a cubemaps[cubemapSlot] (binding 2)
    descriptorManager.storeCubemap(cubemapSlot, *envTexture.view, *envTexture.sampler);
    return cubemapSlot;
}