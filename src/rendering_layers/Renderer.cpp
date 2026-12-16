#include "Renderer.hpp"
#include "vulkan/vulkan.hpp"
#include <Allocator.hpp>
#include <Camera.hpp>
#include <DescriptorManager.hpp>
#include <GpuAssetManager.hpp> 
#include <PipelineManager.hpp>
#include <RenderDevice.hpp>
#include <RenderGraph.hpp>
#include <cstdint>
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/fwd.hpp>

#include <structTypes.hpp>
#include <vulkan/vulkan_raii.hpp>





void Renderer::init(RenderDevice& coreLayer, const RendererConfig& config){
    RenderDevice::RenderContext context = coreLayer.context();

    swapchain.init(context.surface,
                context.physicalDevice,
                context.device,
                config.extent,
                context.graphicsIndex,
                context.presentIndex);

    
    frameManager.init(context.device,
                   context.graphicsIndex);
    
    
    
    gpuAssetManager.init(context.allocator,context.device,context.graphicsQueue,context.graphicsIndex);
    // Un renderFinished por imagen del swapchain
    frameManager.ensureRenderFinishedSemaphores(context.device, swapchain.getImages().size());
    AddResources();
    colorPipeline = PipelineManager::buildColorPipeline(context.device, gpuAssetManager.GetTextureManager().GetLayout(), swapchain.getFormat(), sizeof(PushConstantsData), layout);
    AddPasses();
    renderGraph.Compile(context.device, context.allocator);
    sceneDataManager.init(context.device, context.allocator);
    
    
}


void Renderer::AddResources(){
    auto extent = swapchain.getExtent();

    renderGraph.AddResource("depth", vk::Format::eD32Sfloat, extent,
                  vk::ImageUsageFlagBits::eDepthStencilAttachment | vk::ImageUsageFlagBits::eSampled,
                  vk::ImageLayout::eUndefined, vk::ImageLayout::eUndefined);

    


    renderGraph.AddResource("swapchain", swapchain.getFormat(), extent,
                  vk::ImageUsageFlagBits::eColorAttachment,
                  vk::ImageLayout::eUndefined, vk::ImageLayout::ePresentSrcKHR,true);


}

void Renderer::AddPasses(){
    //Por ahora este Pass es solo de prueba, no es el diseño final
    renderGraph.AddPass("TrianglePass", {}, {"swapchain","depth"},
    [this](vk::raii::CommandBuffer& cmd) {
        vk::ImageView view = renderGraph.GetResource("swapchain")->view;
        auto extent = swapchain.getExtent();

        vk::RenderingAttachmentInfo color{};
        color.setImageView(view);
        color.setImageLayout(vk::ImageLayout::eColorAttachmentOptimal);
        color.setLoadOp(vk::AttachmentLoadOp::eClear);
        color.setStoreOp(vk::AttachmentStoreOp::eStore);
        color.setClearValue(vk::ClearColorValue{std::array<float, 4>{0.0f, 0.0f, 0.0f, 1.f}}); 

        vk::RenderingInfo info{};
        info.setRenderArea({{0, 0}, extent});
        info.setLayerCount(1);
        info.setColorAttachments(color);

        vk::RenderingAttachmentInfo depthInfo;
        depthInfo.imageView = renderGraph.GetResource("depth")->view;
        depthInfo.imageLayout = vk::ImageLayout::eDepthStencilAttachmentOptimal;  
        depthInfo.setLoadOp(vk::AttachmentLoadOp::eClear);
        depthInfo.setStoreOp(vk::AttachmentStoreOp::eDontCare);
        depthInfo.clearValue = vk::ClearDepthStencilValue{1.0f,0};

        info.setPDepthAttachment( &depthInfo);

        cmd.beginRendering(info);
        cmd.bindPipeline(vk::PipelineBindPoint::eGraphics, colorPipeline);
        cmd.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, *layout,0, {*gpuAssetManager.GetTextureManager().GetDescriptorSet()}, {});
        cmd.setViewport(0, vk::Viewport{0.f, 0.f, (float)extent.width, (float)extent.height, 0.f, 1.f});
        cmd.setScissor(0, vk::Rect2D{{0, 0}, extent});

        
        for (const auto& node : gpuAssetManager.GetNodeManager().GetNodes()) {
            const auto& mesh = gpuAssetManager.GetMeshManager().GetMeshes()[node.meshIndex];
            cmd.bindIndexBuffer(mesh.indexBuffer.buffer, 0, vk::IndexType::eUint32);

            for (const Submesh& sub : mesh.submeshes) {
                if (sub.materialIndex == 21) continue;   // TEST: dirt_decal
                PushConstants(cmd, currentIndex, mesh.vertexBufferAddress,
                              gpuAssetManager.GetMaterialManager().getAddress(sub.materialIndex),
                            node.transform);
                cmd.drawIndexed(sub.indexCount, 1, sub.firstIndex, 0, 0);
            }
        }
        
        cmd.endRendering();
    });

    
}



void Renderer::PushConstants(vk::raii::CommandBuffer& cmd, uint32_t frameIndex,
                             vk::DeviceAddress vertexAddress,
                             vk::DeviceAddress materialAddress, const glm::mat4& model)
{
    PushConstantsData pc{};
    pc.modelMatrix = model;
    pc.vertexAddress   = vertexAddress;                      // el del mesh actual
    pc.sceneAddress    = sceneDataManager.getAdress(frameIndex);   // igual para todo el frame
    pc.materialAddress = materialAddress;                    // el del submesh actual
    
    cmd.pushConstants<PushConstantsData>(*layout,
        vk::ShaderStageFlagBits::eVertex | vk::ShaderStageFlagBits::eFragment, 0, pc);
}

void Renderer::RenderFrame(RenderDevice& coreLayer,vk::Extent2D requestedExtent, Camera camera){
    
    // Empezamos el frame tomando el imageIndex
    auto imageIndex = frameManager.beginFrame(coreLayer.context().device, swapchain.get());
    
    //Revisamos si retorna algo
    if(!imageIndex){
        swapchain.recreate(coreLayer.context().device, coreLayer.context().physicalDevice, coreLayer.context().surface, 
                           coreLayer.context().graphicsIndex, coreLayer.context().presentIndex, requestedExtent);
        frameManager.ensureRenderFinishedSemaphores(coreLayer.context().device, swapchain.getImages().size());
        return;
    }

    uint32_t index = *imageIndex;

    currentIndex = index;

    float aspect = (float)requestedExtent.width / (float)requestedExtent.height;
    glm::mat4 projectionMatrix = camera.getProjectionMatrix(aspect);
    projectionMatrix[1][1] *= -1;
    glm::mat4 viewProj = projectionMatrix * camera.getViewMatrix();
  
    updatePushConstants(viewProj, glm::vec4(camera.getPosition(), 1.f));
    

    renderGraph.setImportedImage("swapchain", swapchain.getImages()[index], *swapchain.getImageViews()[index]);

    renderGraph.Execute(frameManager.currentCmd());

    bool result = frameManager.submitFrame(coreLayer.context().graphicsQueue, swapchain.get(), index);

    if(!result){
        swapchain.recreate(coreLayer.context().device, coreLayer.context().physicalDevice, coreLayer.context().surface, 
                           coreLayer.context().graphicsIndex, coreLayer.context().presentIndex, requestedExtent);
        frameManager.ensureRenderFinishedSemaphores(coreLayer.context().device, swapchain.getImages().size());
    }
    
    
}

//Esta clase literalmente sube el mesh a la GPU y borra el 
void Renderer::UploadMesh(const Mesh& mesh){
    gpuAssetManager.UploadMesh(mesh);
    
    
}

void Renderer::UnloadMesh(uint32_t index){
    gpuAssetManager.UnloadMesh(index);
}

void Renderer::UploadTexture(RawImageData& textureData){
    gpuAssetManager.UploadTexture(textureData);
}

void Renderer::UnloadTexture(uint32_t index){
    gpuAssetManager.UnloadTexture(index);
}

void Renderer::UploadMaterial(Material& material){
    gpuAssetManager.UploadMaterial(material);
}

void Renderer::UnloadMaterial(uint32_t index){
    gpuAssetManager.UnloadMaterial(index);
}

void Renderer::UploadNodeInstance(const NodeInstance& node){
    gpuAssetManager.UploadNode(node);
}

void Renderer::UnloadNodeInstance(uint32_t index){
    gpuAssetManager.UnloadNode(index);
}