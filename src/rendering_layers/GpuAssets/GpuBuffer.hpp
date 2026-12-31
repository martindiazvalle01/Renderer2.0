#pragma once
#include "vulkan/vulkan.hpp"
#include <Allocator.hpp>
#include <stdexcept>

//Clase que es para el buffer que se usara en el mesh y en materials
class GpuBuffer {
    public:
        static GpuBuffer Create(VmaAllocator allocator, vk::DeviceSize size,
                            vk::BufferUsageFlags usage, VmaMemoryUsage memoryUsage,
                            VmaAllocationCreateFlags flags = 0){
                                //Se asigna el buffer de memoria

            vk::BufferCreateInfo bufferInfo;
            bufferInfo.sType = vk::StructureType::eBufferCreateInfo;
            bufferInfo.pNext = nullptr;
            bufferInfo.size = size;

            bufferInfo.usage = usage;

            VmaAllocationCreateInfo vmaAllocInfo = {};
    
            vmaAllocInfo.usage = memoryUsage;
            vmaAllocInfo.flags = flags;

            GpuBuffer newBuffer;

            VkBufferCreateInfo cBufferInfo = bufferInfo;   // vk::BufferCreateInfo -> VkBufferCreateInfo (conversión implícita)
            VkBuffer rawBuffer = VK_NULL_HANDLE;

            // Conversion de vulkan de C normal a C++
            vk::Result result = static_cast<vk::Result>(
                vmaCreateBuffer(allocator, &cBufferInfo, &vmaAllocInfo,
                            &rawBuffer, &newBuffer.allocation, &newBuffer.info)
            );
            if (result != vk::Result::eSuccess) {
                throw std::runtime_error("vmaCreateBuffer falló");
            }
            newBuffer.buffer = rawBuffer;                  // VkBuffer -> vk::Buffer

            return newBuffer;
        }

        static void Destroy(VmaAllocator allocator,GpuBuffer& buffer){
            vmaDestroyBuffer(allocator, buffer.buffer, buffer.allocation);
            buffer.buffer = nullptr;
            buffer.allocation = nullptr;
        }

        

        vk::Buffer buffer = nullptr;
        VmaAllocation allocation = nullptr;
        VmaAllocationInfo info{};


};