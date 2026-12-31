#pragma once 

#include <array>
#include <cstddef>
#include <cstdint>

#include <GpuImage.hpp>
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/fwd.hpp>
#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>
#include <vulkan/vulkan.hpp>
#include <vulkan/vulkan_raii.hpp>

// Struct que se usara para crear la GpuTexture, teniendo un patron de diseño factory
struct ImageCreateOptions {
    vk::Format format               = vk::Format::eUndefined;
    vk::Extent2D extent{};
    uint32_t mipLevels              = 1;
    uint32_t arrayLayers            = 1;
    vk::ImageCreateFlags flags{};
    vk::ImageUsageFlags usage{};
    vk::ImageViewType type          = vk::ImageViewType::e2D;
    vk::ImageAspectFlags aspectMask = vk::ImageAspectFlagBits::eColor;
    vk::SamplerAddressMode samplerMode{};
};

struct GpuTextureData {
        GpuImage image;
        vk::raii::ImageView view  = nullptr;
        vk::raii::Sampler sampler = nullptr;
        vk::Format format         = vk::Format::eUndefined;
        vk::Extent2D extent{};
        uint32_t mipLevels        = 0;
    };


inline std::array<glm::mat4, 6> buildCaptureViewProjections() {
    glm::mat4 proj = glm::perspectiveRH_ZO(glm::radians(90.0f), 1.0f, 0.1f, 10.0f);
    const glm::vec3 o{0.0f};
    const std::array<glm::mat4, 6> views = {
        glm::lookAt(o, { 1, 0, 0}, {0, -1, 0}), // +X
        glm::lookAt(o, {-1, 0, 0}, {0, -1, 0}), // -X
        glm::lookAt(o, { 0, 1, 0}, {0,  0, 1}), // +Y
        glm::lookAt(o, { 0,-1, 0}, {0,  0,-1}), // -Y
        glm::lookAt(o, { 0, 0, 1}, {0, -1, 0}), // +Z
        glm::lookAt(o, { 0, 0,-1}, {0, -1, 0}), // -Z
    };
    std::array<glm::mat4, 6> vp{};
    for (size_t i = 0; i < 6; ++i) vp[i] = proj * views[i];
    return vp;
}

// 36 vértices (pos vec3) de un cubo unitario [-1, 1]
constexpr std::array<glm::vec3, 36> kUnitCubeVertices = {{
    // -Z
    {-1,-1,-1}, { 1, 1,-1}, { 1,-1,-1}, { 1, 1,-1}, {-1,-1,-1}, {-1, 1,-1},
    // +Z
    {-1,-1, 1}, { 1,-1, 1}, { 1, 1, 1}, { 1, 1, 1}, {-1, 1, 1}, {-1,-1, 1},
    // -X
    {-1, 1, 1}, {-1, 1,-1}, {-1,-1,-1}, {-1,-1,-1}, {-1,-1, 1}, {-1, 1, 1},
    // +X
    { 1, 1, 1}, { 1,-1,-1}, { 1, 1,-1}, { 1,-1,-1}, { 1, 1, 1}, { 1,-1, 1},
    // -Y
    {-1,-1,-1}, { 1,-1,-1}, { 1,-1, 1}, { 1,-1, 1}, {-1,-1, 1}, {-1,-1,-1},
    // +Y
    {-1, 1,-1}, { 1, 1, 1}, { 1, 1,-1}, { 1, 1, 1}, {-1, 1,-1}, {-1, 1, 1},
}}; // namespace

inline void imageBarrier(vk::raii::CommandBuffer& cmd,
                  vk::Image image,
                  uint32_t baseMip, uint32_t mipCount,
                  uint32_t baseLayer, uint32_t layerCount,
                  vk::ImageLayout oldLayout, vk::ImageLayout newLayout,
                  vk::PipelineStageFlags2 srcStage, vk::AccessFlags2 srcAccess,
                  vk::PipelineStageFlags2 dstStage, vk::AccessFlags2 dstAccess) {
    vk::ImageMemoryBarrier2 b{};
    b.setSrcStageMask(srcStage)
     .setSrcAccessMask(srcAccess)
     .setDstStageMask(dstStage)
     .setDstAccessMask(dstAccess)
     .setOldLayout(oldLayout)
     .setNewLayout(newLayout)
     .setSrcQueueFamilyIndex(VK_QUEUE_FAMILY_IGNORED)
     .setDstQueueFamilyIndex(VK_QUEUE_FAMILY_IGNORED)
     .setImage(image)
     .setSubresourceRange({vk::ImageAspectFlagBits::eColor, baseMip, mipCount, baseLayer, layerCount});

    vk::DependencyInfo dep{};
    dep.setImageMemoryBarriers(b);
    cmd.pipelineBarrier2(dep);
}

