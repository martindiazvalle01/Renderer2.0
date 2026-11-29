#include "AssetMeshManager.hpp"
#include "vulkan/vulkan.hpp"
#include <Allocator.hpp>

#include <cstdint>
#include <cstring>

#include <structTypes.hpp>
#include <utility>



void AssetMeshManager::init(VmaAllocator allocator, const vk::raii::Device& device,
                              uint32_t queueFamilyIndex) {
    this->allocator = allocator;
    this->device = &device;
    

    vk::CommandPoolCreateInfo poolInfo{};
    poolInfo.flags = vk::CommandPoolCreateFlagBits::eTransient;
    poolInfo.queueFamilyIndex = queueFamilyIndex;
    uploadPool = vk::raii::CommandPool(device, poolInfo);
}

void AssetMeshManager::uploadMesh(const Mesh& mesh, QueueSubmitter& submitter){
    // Calculamos el tamaño en bytes de los vertices e indices que seran subidos a la GPU
    const vk::DeviceSize vertexBufferSize = mesh.vertices.size() * sizeof(Vertex);
    const vk::DeviceSize indexBufferSize  = mesh.indices.size() * sizeof(uint32_t);

    GpuMeshBuffers newSurface;
    newSurface.indexCount = static_cast<uint32_t>(mesh.indices.size());
    //Creamos el vertex buffer
    newSurface.vertexBuffer = GpuBuffer::Create(allocator,vertexBufferSize, vk::BufferUsageFlagBits::eStorageBuffer | vk::BufferUsageFlagBits::eTransferDst | vk::BufferUsageFlagBits::eShaderDeviceAddress,
		VMA_MEMORY_USAGE_AUTO);

    //Encontramos la direccion de el vertex buffer
    vk::BufferDeviceAddressInfo vertexDeviceAddressInfo;
    vertexDeviceAddressInfo.sType = vk::StructureType::eBufferDeviceAddressInfo;
    vertexDeviceAddressInfo.buffer = newSurface.vertexBuffer.buffer;
    newSurface.vertexBufferAddress = device->getBufferAddress(vertexDeviceAddressInfo); 

    // creamos el index buffer
    newSurface.indexBuffer = GpuBuffer::Create(allocator,indexBufferSize, vk::BufferUsageFlagBits::eIndexBuffer | vk::BufferUsageFlagBits::eTransferDst, VMA_MEMORY_USAGE_GPU_ONLY);
    

    GpuBuffer staging = GpuBuffer::Create(allocator,vertexBufferSize + indexBufferSize , vk::BufferUsageFlagBits::eTransferSrc, VMA_MEMORY_USAGE_CPU_ONLY, VMA_ALLOCATION_CREATE_MAPPED_BIT);

    void* data = staging.info.pMappedData;

    //Subo los submeshes
    newSurface.submeshes = mesh.submeshes;

    // Copiamos el vertex Buffer
    memcpy(data,mesh.vertices.data(), vertexBufferSize);
    // Copiamos el Index Buffer
    memcpy((char*)data + vertexBufferSize,mesh.indices.data() , indexBufferSize);

    
    
    submitter.submitAndWait(uploadPool, [&](vk::raii::CommandBuffer& cmd) {
        cmd.copyBuffer(staging.buffer, newSurface.vertexBuffer.buffer,
                       vk::BufferCopy{ 0, 0, vertexBufferSize });
        cmd.copyBuffer(staging.buffer, newSurface.indexBuffer.buffer,
                       vk::BufferCopy{ vertexBufferSize, 0, indexBufferSize });
    });

    // Destruimos el staging buffer porque es simplemente un lugar donde copiar los datos, una vez la GPU termina de copiar los datos que viven
    // en la RAM, no nos sirve de nada conservarlo
    GpuBuffer::Destroy(allocator, staging);


    // Elegir el slot
    uint32_t index;

    if(!freeSlots.empty()){
        index = freeSlots.back();
        freeSlots.pop_back();
    }else{
        if(nextSlot >= MaxMeshes){
            throw std::runtime_error("Meshes: Se alcanzo el limite de meshes en la GPU");
        }
        index = nextSlot++;
    }

    if (index >= meshes.size()) meshes.resize(index + 1);
    meshes[index] = std::move(newSurface);

}


void AssetMeshManager::destroyMesh(uint32_t index) {
    if (meshes[index].indexBuffer.buffer) {
        GpuBuffer::Destroy(allocator, meshes[index].indexBuffer);
        meshes[index].indexBuffer = {};
    }
    if (meshes[index].vertexBuffer.buffer) {
        GpuBuffer::Destroy(allocator, meshes[index].vertexBuffer);
        meshes[index].vertexBuffer = {};
    }
    meshes[index].vertexBufferAddress = 0;
    meshes[index].indexCount = 0;

    freeSlots.push_back(index);
}