#include "GpuAssetManager.hpp"

void GpuAssetManager::init(VmaAllocator allocator, const vk::raii::Device& device,
          const vk::raii::Queue& queue, uint32_t queueFamilyIndex){

    
    meshManager.init(allocator,device, queueFamilyIndex);
    textureManager.init(allocator,device,queueFamilyIndex);
    materialManager.init(allocator, device, queueFamilyIndex);
    queueSubmitter.init(device, queue);

}