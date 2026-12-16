#pragma once

#include <PipelineBuilder.hpp>
#include <ShaderLoader.hpp>
#include <vulkan/vulkan_raii.hpp>

class PipelineManager
{
public:
    PipelineManager() = delete; // solo funciones estaticas

    static vk::raii::Pipeline buildColorPipeline(
        const vk::raii::Device& device,
        vk::DescriptorSetLayout descriptorLayout,
        vk::Format colorFormat,
        uint32_t pushConstantSize,
        vk::raii::PipelineLayout& outLayout)
    {
    
        vk::raii::ShaderModule shader =
            ShaderLoader::createShaderModule("assets/shaders/core/Color.spv", device);

      
        vk::PushConstantRange range{
            vk::ShaderStageFlagBits::eVertex | vk::ShaderStageFlagBits::eFragment,
            0, pushConstantSize};

        vk::PipelineLayoutCreateInfo layoutInfo{};
        layoutInfo.setSetLayouts(descriptorLayout);
        layoutInfo.setPushConstantRanges(range);
        outLayout = vk::raii::PipelineLayout(device, layoutInfo);

        // Builder local: cada pipeline parte de cero
        PipelineBuilder builder;
        builder.setPipelineLayout(*outLayout);
        builder.setShaders(*shader, *shader, "vertexMain", "fragmentMain");
        builder.setInputTopology(vk::PrimitiveTopology::eTriangleList);
        builder.setPolygonMode(vk::PolygonMode::eFill);
        builder.setCullMode(vk::CullModeFlagBits::eNone, vk::FrontFace::eCounterClockwise);
        builder.setMultisamplingNone();
        builder.disableBending();

        vk::PipelineDepthStencilStateCreateInfo depthStencil{};
        depthStencil.setDepthTestEnable(vk::True);
        depthStencil.setDepthWriteEnable(vk::True);
        depthStencil.setDepthCompareOp(vk::CompareOp::eLess);
        depthStencil.setDepthBoundsTestEnable(vk::False);
        depthStencil.setStencilTestEnable(vk::False);
        depthStencil.setMaxDepthBounds(1.f);
        builder.setDepthStencil(depthStencil);

        builder.setDepthFormat(vk::Format::eD32Sfloat);
        builder.setColorAttachmentFormat(colorFormat);

        return builder.buildPipeline(device);
    }

    
};