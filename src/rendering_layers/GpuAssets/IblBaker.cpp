#include <IblBaker.hpp>
#include <PipelineManager.hpp>
#include <PushConstants.hpp>

#include <array>
#include <cstring>
#include <vector>

void IblBaker::init(const vk::raii::Device& device,
                    vk::DescriptorSetLayout descriptorLayout,
                    vk::DescriptorSet descriptorSet,
                    VmaAllocator allocator) {
    destroy();
    this->device = &device;
    this->descriptorLayout = descriptorLayout;
    this->descriptorSet = descriptorSet;
    this->allocator = allocator;

    cubeVertexBuffer = GpuBuffer::Create(
        allocator,
        sizeof(kUnitCubeVertices),
        vk::BufferUsageFlagBits::eVertexBuffer,
        VMA_MEMORY_USAGE_AUTO,
        VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT |
            VMA_ALLOCATION_CREATE_MAPPED_BIT
    );
    std::memcpy(cubeVertexBuffer.info.pMappedData,
                kUnitCubeVertices.data(),
                sizeof(kUnitCubeVertices));
    vmaFlushAllocation(allocator, cubeVertexBuffer.allocation, 0, VK_WHOLE_SIZE);
}

void IblBaker::destroy() {
    if (allocator && cubeVertexBuffer.buffer) {
        GpuBuffer::Destroy(allocator, cubeVertexBuffer);
    }
}

GpuTextureData IblBaker::bakeEnvironment(uint32_t hdrIndex, uint32_t size,
                                         QueueSubmitter& submitter,
                                         vk::raii::CommandPool& pool) {
    vk::raii::PipelineLayout layout{nullptr};
    vk::raii::Pipeline pipeline = PipelineManager::buildEqToCube(*device, descriptorLayout, layout);

    ImageCreateOptions options{};
    options.flags       = vk::ImageCreateFlagBits::eCubeCompatible;
    options.format      = vk::Format::eR16G16B16A16Sfloat;
    options.extent      = vk::Extent2D{size, size};
    options.mipLevels   = 1;
    options.arrayLayers = 6;
    options.type        = vk::ImageViewType::eCube;
    options.usage       = vk::ImageUsageFlagBits::eColorAttachment | vk::ImageUsageFlagBits::eSampled;
    options.aspectMask  = vk::ImageAspectFlagBits::eColor;
    options.samplerMode = vk::SamplerAddressMode::eClampToEdge;

    auto cube = GpuTexture::CreateGpuTexture(allocator, *device, options);

    std::vector<vk::raii::ImageView> faceViews;
    faceViews.reserve(6);
    for (uint32_t i = 0; i < 6; ++i) {
        vk::ImageViewCreateInfo viewInfo{};
        viewInfo.setImage(cube.image.get())
                .setViewType(vk::ImageViewType::e2D)
                .setFormat(options.format)
                .setSubresourceRange({vk::ImageAspectFlagBits::eColor, 0, 1, i, 1});
        faceViews.emplace_back(*device, viewInfo);
    }

    const auto viewProjections = buildCaptureViewProjections();

    submitter.submitAndWait(pool, [&](vk::raii::CommandBuffer& cmd) {
        imageBarrier(cmd, cube.image.get(), 0, 1, 0, 6,
                     vk::ImageLayout::eUndefined, vk::ImageLayout::eColorAttachmentOptimal,
                     vk::PipelineStageFlagBits2::eNone, vk::AccessFlagBits2::eNone,
                     vk::PipelineStageFlagBits2::eColorAttachmentOutput,
                     vk::AccessFlagBits2::eColorAttachmentWrite);

        const vk::Rect2D area{{0, 0}, {size, size}};
        const vk::Viewport viewport{0.0f, 0.0f, float(size), float(size), 0.0f, 1.0f};

        for (uint32_t i = 0; i < 6; ++i) {
            vk::RenderingAttachmentInfo color{};
            color.setImageView(*faceViews[i])
                 .setImageLayout(vk::ImageLayout::eColorAttachmentOptimal)
                 .setLoadOp(vk::AttachmentLoadOp::eClear)
                 .setStoreOp(vk::AttachmentStoreOp::eStore)
                 .setClearValue(vk::ClearColorValue{std::array<float, 4>{0, 0, 0, 1}});

            vk::RenderingInfo ri{};
            ri.setRenderArea(area).setLayerCount(1).setColorAttachments(color);

            cmd.beginRendering(ri);
            cmd.setViewport(0, viewport);
            cmd.setScissor(0, area);
            cmd.bindPipeline(vk::PipelineBindPoint::eGraphics, *pipeline);
            cmd.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, *layout, 0, descriptorSet, {});

            EqToCubePushConstants pc{viewProjections[i], hdrIndex};
            cmd.pushConstants<EqToCubePushConstants>(
                *layout,
                vk::ShaderStageFlagBits::eVertex | vk::ShaderStageFlagBits::eFragment,
                0, pc);

            cmd.bindVertexBuffers(0, cubeVertexBuffer.buffer, vk::DeviceSize{0});
            cmd.draw(36, 1, 0, 0);
            cmd.endRendering();
        }

        imageBarrier(cmd, cube.image.get(), 0, 1, 0, 6,
                     vk::ImageLayout::eColorAttachmentOptimal,
                     vk::ImageLayout::eShaderReadOnlyOptimal,
                     vk::PipelineStageFlagBits2::eColorAttachmentOutput,
                     vk::AccessFlagBits2::eColorAttachmentWrite,
                     vk::PipelineStageFlagBits2::eFragmentShader,
                     vk::AccessFlagBits2::eShaderSampledRead);
    });

    return cube;
}