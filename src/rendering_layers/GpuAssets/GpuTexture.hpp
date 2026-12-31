#pragma once


#include <stdexcept>

#include <vk_mem_alloc.h>
#include <vulkan/vulkan_raii.hpp>

#include <GpuAssetsStructs.hpp>
#include <GpuImage.hpp>

class GpuTexture {
public:


    static GpuTextureData CreateGpuTexture(VmaAllocator allocator,
                                           const vk::raii::Device& device,
                                           const ImageCreateOptions& options) {
        if (options.format == vk::Format::eUndefined) {
            throw std::runtime_error("CreateGpuTexture: Formato Vulkan indefinido");
        }

        GpuTextureData result{};
        result.image     = createImage(allocator, options);
        result.view      = createImageView(device, result.image.get(), options);
        result.sampler   = createSampler(device, options.samplerMode);
        result.format    = options.format;
        result.extent    = options.extent;
        result.mipLevels = options.mipLevels;

        return result;
    }

private:
    static GpuImage createImage(VmaAllocator allocator,
                                const ImageCreateOptions& options) {
        VkImageCreateInfo imageInfo{};
        imageInfo.sType         = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
        imageInfo.flags         = static_cast<VkImageCreateFlags>(options.flags);
        imageInfo.imageType     = VK_IMAGE_TYPE_2D;
        imageInfo.extent        = { options.extent.width, options.extent.height, 1 };
        imageInfo.mipLevels     = options.mipLevels;
        imageInfo.arrayLayers   = options.arrayLayers;
        imageInfo.format        = static_cast<VkFormat>(options.format);
        imageInfo.tiling        = VK_IMAGE_TILING_OPTIMAL;
        imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        imageInfo.usage         = static_cast<VkImageUsageFlags>(options.usage);
        imageInfo.samples       = VK_SAMPLE_COUNT_1_BIT;

        VmaAllocationCreateInfo imgAllocInfo{};
        imgAllocInfo.usage = VMA_MEMORY_USAGE_AUTO;

        return GpuImage(allocator, imageInfo, imgAllocInfo);
    }

    static vk::raii::ImageView createImageView(const vk::raii::Device& device,
                                               vk::Image image,
                                               const ImageCreateOptions& options) {
        vk::ImageViewCreateInfo viewInfo{};
        viewInfo.setImage(image);
        viewInfo.setViewType(options.type);
        viewInfo.setFormat(options.format);
        viewInfo.setSubresourceRange({
            options.aspectMask,
            0, options.mipLevels,
            0, options.arrayLayers
        });

        return vk::raii::ImageView(device, viewInfo);
    }

    static vk::raii::Sampler createSampler(const vk::raii::Device& device,
                                           vk::SamplerAddressMode addressMode) {
        vk::SamplerCreateInfo samplerInfo{};
        samplerInfo.setMagFilter(vk::Filter::eLinear);
        samplerInfo.setMinFilter(vk::Filter::eLinear);
        samplerInfo.setMipmapMode(vk::SamplerMipmapMode::eLinear);
        samplerInfo.setAddressModeU(addressMode);
        samplerInfo.setAddressModeV(addressMode);
        samplerInfo.setAddressModeW(addressMode);
        samplerInfo.setMinLod(0.0f);
        samplerInfo.setMaxLod(VK_LOD_CLAMP_NONE);
        samplerInfo.setBorderColor(vk::BorderColor::eIntOpaqueBlack);

        return vk::raii::Sampler(device, samplerInfo);
    }
};