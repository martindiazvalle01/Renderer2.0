#pragma once

#include "vulkan/vulkan.hpp"
#include <PipelineBuilder.hpp>
#include <ShaderLoader.hpp>
#include <glm/fwd.hpp>
#include <vulkan/vulkan_raii.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "PushConstants.hpp"
class PipelineManager
{
public:
    PipelineManager() = delete; // solo funciones estaticas

    static vk::raii::Pipeline buildColorPipeline(
        const vk::raii::Device& device,
        vk::DescriptorSetLayout descriptorLayout,
        vk::Format colorFormat,
        vk::raii::PipelineLayout& outLayout)
    {
    
        vk::raii::ShaderModule shader =
            ShaderLoader::createShaderModule("assets/shaders/core/Color.spv", device);

      
        vk::PushConstantRange range{
            vk::ShaderStageFlagBits::eVertex | vk::ShaderStageFlagBits::eFragment,
            0, sizeof(ColorPushConstantsData)};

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

    static vk::raii::Pipeline buildEqToCube(
        const vk::raii::Device& device,
        vk::DescriptorSetLayout descriptorLayout,
        vk::raii::PipelineLayout& outLayout
        )
    { 
        vk::raii::ShaderModule shader =
        ShaderLoader::createShaderModule("assets/shaders/core/IBL/EquirectangularToCubemap.spv", device);
        vk::PushConstantRange range{vk::ShaderStageFlagBits::eVertex | vk::ShaderStageFlagBits::eFragment,0,sizeof(EqToCubePushConstants)}; 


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
        builder.setVertexInput({{0, 3 * sizeof(float), vk::VertexInputRate::eVertex}},
                                        {{0, 0, vk::Format::eR32G32B32Sfloat, 0}});

        vk::PipelineDepthStencilStateCreateInfo depthStencil{};
        depthStencil.setDepthTestEnable(vk::True);
        depthStencil.setDepthWriteEnable(vk::True);
        depthStencil.setDepthCompareOp(vk::CompareOp::eLess);
        depthStencil.setDepthBoundsTestEnable(vk::False);
        depthStencil.setStencilTestEnable(vk::False);
        depthStencil.setMaxDepthBounds(1.f);
        builder.setDepthStencil(depthStencil);

        builder.disableDepthTest();
        builder.setColorAttachmentFormat(vk::Format::eR16G16B16A16Sfloat);

        return builder.buildPipeline(device);
    }

    static vk::raii::Pipeline buildCubeToSkyBox(
            const vk::raii::Device& device,
            vk::DescriptorSetLayout descriptorLayout,
            vk::Format colorFormat,
            vk::raii::PipelineLayout& outLayout)
    {
        vk::raii::ShaderModule shader =
            ShaderLoader::createShaderModule("assets/shaders/core/IBL/CubeMapToSkyBox.spv", device);
        vk::PushConstantRange range{
            vk::ShaderStageFlagBits::eVertex, 0, sizeof(CubeToSkyBoxPushConstants)};

        vk::PipelineLayoutCreateInfo layoutInfo{};
        layoutInfo.setSetLayouts(descriptorLayout);
        layoutInfo.setPushConstantRanges(range);
        outLayout = vk::raii::PipelineLayout(device, layoutInfo);

        PipelineBuilder builder;
        builder.setPipelineLayout(*outLayout);
        builder.setShaders(*shader, *shader, "vertexMain", "fragmentMain");
        builder.setInputTopology(vk::PrimitiveTopology::eTriangleList);
        builder.setPolygonMode(vk::PolygonMode::eFill);
        builder.setCullMode(vk::CullModeFlagBits::eNone, vk::FrontFace::eCounterClockwise);
        builder.setMultisamplingNone();
        builder.disableBending();
        builder.setVertexInput({{0, 3 * sizeof(float), vk::VertexInputRate::eVertex}},
                               {{0, 0, vk::Format::eR32G32B32Sfloat, 0}});

        vk::PipelineDepthStencilStateCreateInfo depthStencil{};
        depthStencil.setDepthTestEnable(vk::True);
        depthStencil.setDepthWriteEnable(vk::False);
        depthStencil.setDepthCompareOp(vk::CompareOp::eLessOrEqual);
        depthStencil.setDepthBoundsTestEnable(vk::False);
        depthStencil.setStencilTestEnable(vk::False);
        depthStencil.setMaxDepthBounds(1.f);
        builder.setDepthStencil(depthStencil);

        builder.setDepthFormat(vk::Format::eD32Sfloat);
        builder.setColorAttachmentFormat(colorFormat);

        return builder.buildPipeline(device);
    }

    static vk::raii::Pipeline buildTonemapPipeline(
        const vk::raii::Device& device,
        vk::DescriptorSetLayout descriptorLayout,
        vk::Format swapchainFormat,
        vk::raii::PipelineLayout& outLayout)
    {
        vk::raii::ShaderModule shader =
            ShaderLoader::createShaderModule("assets/shaders/core/IBL/Tonemap.spv", device);

        vk::PipelineLayoutCreateInfo layoutInfo{};
        layoutInfo.setSetLayouts(descriptorLayout); // sin push constants
        outLayout = vk::raii::PipelineLayout(device, layoutInfo);

        PipelineBuilder builder;
        builder.setPipelineLayout(*outLayout);
        builder.setShaders(*shader, *shader, "vertexMain", "fragmentMain");
        builder.setInputTopology(vk::PrimitiveTopology::eTriangleList);
        builder.setPolygonMode(vk::PolygonMode::eFill);
        builder.setCullMode(vk::CullModeFlagBits::eNone, vk::FrontFace::eCounterClockwise);
        builder.setMultisamplingNone();
        builder.disableBending();
        builder.disableDepthTest(); // no usamos depth en tonemap
        builder.setColorAttachmentFormat(swapchainFormat);

        return builder.buildPipeline(device);
    }
};


