#include "AssetMaterialManager.hpp"
#include "vulkan/vulkan.hpp"
#include <AssetMeshManager.hpp>
#include <cstdint>
#include <cstring>
#include <structTypes.hpp>


void AssetMaterialManager::init(VmaAllocator allocator, const vk::raii::Device& device,
                              uint32_t queueFamilyIndex){

    this->allocator = allocator;
    this->device = &device;

    materials.resize(MaxMaterials);

    vk::CommandPoolCreateInfo poolInfo{};
    poolInfo.flags = vk::CommandPoolCreateFlagBits::eTransient;
    poolInfo.queueFamilyIndex = queueFamilyIndex;
    uploadPool = vk::raii::CommandPool(device, poolInfo);
}

void AssetMaterialManager::uploadMaterial(const Material& material, QueueSubmitter& submitter){
    //Usamos el Gpu Material en lugar del material de Cpu
    GpuMaterial gpuMaterial = toGpu(material);

    // Calculamos el tamaño de Material en bytes
    const vk::DeviceSize materialBufferSize = sizeof(gpuMaterial);

    GpuMaterialBuffers newMaterial;

    newMaterial.material = gpuMaterial;
    
    //Creamos el material buffer
    newMaterial.materialBuffer = GpuBuffer::Create(allocator, materialBufferSize, vk::BufferUsageFlagBits::eStorageBuffer | vk::BufferUsageFlagBits::eTransferDst | vk::BufferUsageFlagBits::eShaderDeviceAddress,
                                                   VMA_MEMORY_USAGE_AUTO);

    vk::BufferDeviceAddressInfo materialDeviceAddressInfo;
    materialDeviceAddressInfo.sType = vk::StructureType::eBufferDeviceAddressInfo;
    materialDeviceAddressInfo.buffer = newMaterial.materialBuffer.buffer;

    newMaterial.materialDeviceAdress = device->getBufferAddress(materialDeviceAddressInfo);
    GpuBuffer staging = GpuBuffer::Create(allocator,materialBufferSize , vk::BufferUsageFlagBits::eTransferSrc, VMA_MEMORY_USAGE_CPU_ONLY, VMA_ALLOCATION_CREATE_MAPPED_BIT);


    memcpy(staging.info.pMappedData, &gpuMaterial , materialBufferSize);

    submitter.submitAndWait(uploadPool, [&](vk::raii::CommandBuffer& cmd) {
        cmd.copyBuffer(staging.buffer, newMaterial.materialBuffer.buffer,
                       vk::BufferCopy{ 0, 0, materialBufferSize });
    });

    GpuBuffer::Destroy(allocator, staging);

    // Elegimos el slot
    uint32_t index;
    if(!freeSlots.empty()){
        index = freeSlots.back();
        freeSlots.pop_back();
    }else{
        if(nextSlot >= MaxMaterials){
            throw std::runtime_error("Meshes: Se alcanzo el limite de meshes en la GPU");
        }
        index = nextSlot++;
    }

    materials[index] = std::move(newMaterial);

}

AssetMaterialManager::GpuMaterial AssetMaterialManager::toGpu(const Material& m) {
    GpuMaterial g{};
    g.baseColorFactor      = m.baseColorFactor;
    g.emissive             = glm::vec4(m.emissiveFactor * m.emissiveStrength, 0.0f);
    g.baseColorTex         = m.texture;
    g.normalTex            = m.normal;
    g.metallicRoughnessTex = m.metallicRoughness;
    g.emissiveTex          = m.emissive;
    g.occlusionTex         = m.occlusion;
    g.metallicFactor       = m.metallicFactor;
    g.roughnessFactor      = m.roughnessFactor;
    g.normalScale          = m.normalScale;
    g.occlusionStrength    = m.occlusionStrength;
    g.alphaCutoff          = m.alphaCutoff;
    g.alphaMode            = static_cast<uint32_t>(m.alphaMode);
    g.texCoordMask         = m.texCoordMask;
    return g;
}

void AssetMaterialManager::unloadMaterial(uint32_t index){
    if (materials[index].materialBuffer.buffer) {
        GpuBuffer::Destroy(allocator, materials[index].materialBuffer);
        materials[index].material = {};
    }
    materials[index].materialDeviceAdress = 0;
    freeSlots.push_back(index);
}