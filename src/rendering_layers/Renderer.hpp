#pragma once
#include <GpuAssetManager.hpp>
#include <PipelineManager.hpp>
#include <SceneDataManager.hpp>
#include <PipelineBuilder.hpp>
#include <ShaderLoader.hpp>
#include <cstdint>
#include <structTypes.hpp>
#include <vulkan/vulkan_raii.hpp>
#include "vulkan/vulkan.hpp"
#include "RenderGraph.hpp"
#include "Swapchain.hpp"
#include "FrameManager.hpp"
#include "RenderDevice.hpp"
#include "RendererConfig.hpp"
#include "Camera.hpp"


class Renderer{
    public:
        void RenderFrame(RenderDevice& coreLayer,vk::Extent2D requestedExtent, Camera camera);

        void init(RenderDevice& coreLayer, const RendererConfig& config);

        void AddResources();

        void AddPasses();


        vk::raii::ShaderModule createShaderModule(const std::string& filename, const vk::raii::Device& device);

        void UploadMesh(const Mesh& mesh);
        void UnloadMesh(uint32_t index);

        void UploadNodeInstance(const NodeInstance& node);
        void UnloadNodeInstance(uint32_t index);
        
        struct PushConstantsData{
            glm::mat4 modelMatrix;
            vk::DeviceAddress vertexAddress;
            vk::DeviceAddress sceneAddress;
            vk::DeviceAddress materialAddress;
            uint32_t materialAdress;
            uint32_t baseColorTex;
            uint32_t normalTex;
            uint32_t metallicRoughnessTex;
            uint32_t emissiveTex;
            uint32_t occlusionTex;
        };

        void PushConstants(vk::raii::CommandBuffer& cmd, uint32_t frameIndex,
                             vk::DeviceAddress vertexAddress,
                             vk::DeviceAddress materialAddress, const glm::mat4& model);
    ~Renderer(){
        renderGraph = RenderGraph{};
        
    }

    void updatePushConstants(glm::mat4 viewProj,glm::vec4 camPos){
        SceneDataManager::SceneData data = sceneDataManager.makeScenedata(viewProj,camPos);
        sceneDataManager.setSceneData(data, currentIndex);

    }

    uint32_t UploadEnvironment(RawImageData& hdrData, uint32_t size = 512, uint32_t cubemapSlot = 0);


    void     UploadTexture(RawImageData& textureData);
    void     UnloadTexture(uint32_t index);

    void     UploadMaterial(Material& material);
    void     UnloadMaterial(uint32_t index);
    private:
        RenderGraph renderGraph;
        Swapchain swapchain;
        FrameManager frameManager;
        // Variable de prueba, despues hay que cambiar y borrar
        vk::raii::Pipeline colorPipeline{nullptr};
        vk::raii::PipelineLayout layout{nullptr};
        vk::raii::Pipeline skyboxPipeline{nullptr};
        vk::raii::PipelineLayout skyboxLayout{nullptr};
        vk::raii::Pipeline tonemapPipeline{nullptr};
        vk::raii::PipelineLayout tonemapLayout{nullptr};
        vk::raii::Sampler tonemapSampler{nullptr};

        
        glm::mat4 currentSkyViewProj{1.0f};


        GpuAssetManager gpuAssetManager;
        SceneDataManager sceneDataManager;
        uint32_t currentIndex = 0;
        
        
};