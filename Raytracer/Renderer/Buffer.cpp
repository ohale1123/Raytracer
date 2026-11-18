#include "Buffer.hpp"

#include "../Application.hpp"

#include "CommandBuffer.hpp"

#include <iostream>

namespace Raytracer {
    Buffer::Buffer(VkBufferUsageFlags bufferUsage, size_t size, VmaMemoryUsage memoryUsage, bool dedicated) : bufferUsage(bufferUsage), size(size), memoryUsage(memoryUsage), dedicated(dedicated) {
        createBuffer();
    }

    Buffer::~Buffer() {
        vkDestroyBuffer(Application::get()->getRenderContext().getDevice(), buffer, nullptr);
        vmaFreeMemory(Application::get()->getRenderContext().getAllocator(), bufferAllocation);
    }

    void Buffer::setData(void* data, size_t dataSize) {
        if (dataSize > size) {
            std::cout << "Cannot upload data to the buffer as size of the data is bigger than the size of the buffer" << std::endl;
            return;
        }
        
        if (!data) {
            std::cout << "Cannot upload null data" << std::endl;
            return;
        }
        else if (memoryUsage == VMA_MEMORY_USAGE_GPU_ONLY) {
            std::cout << "Cannot directly upload to device memory" << std::endl;
            return;
        }
        
        memcpy(allocationInfo.pMappedData, data, dataSize);
    }

    void Buffer::setData(void* data, size_t dataSize, uint32_t bufferOffset, uint32_t dataOffset) {
        if (dataSize + dataOffset > size + bufferOffset) {
            std::cout << "Cannot upload data to the buffer as size of the data is bigger than the size of the buffer" << std::endl;
            return;
        }
        
        if (!data) {
            std::cout << "Cannot upload null data" << std::endl;
            return;
        }
        else if (memoryUsage == VMA_MEMORY_USAGE_GPU_ONLY) {
            std::cout << "Cannot directly upload to device memory" << std::endl;
            return;
        }
        
        memcpy((char*)allocationInfo.pMappedData + bufferOffset, (char*)data + dataOffset, dataSize);
    }

    void* Buffer::getData() {
        if (memoryUsage == VMA_MEMORY_USAGE_GPU_ONLY) {
            throw std::runtime_error("Cannot read data directly from the gpu to the cpu");
        }
        
        return allocationInfo.pMappedData;
    }

    void* Buffer::getData(uint32_t offset) {
        if (memoryUsage == VMA_MEMORY_USAGE_GPU_ONLY) {
            throw std::runtime_error("Cannot read data directly from the gpu to the cpu");
        }
        
        return (char*)allocationInfo.pMappedData + offset;
    }

    void Buffer::copy(Buffer* buffer_, size_t size_, size_t srcOffset, size_t dstOffset) {
        CommandBuffer commandBuffer(true);
        
        commandBuffer.begin();
        commandBuffer.copy(buffer_, this, size_, srcOffset, dstOffset);
        commandBuffer.end();
        
        commandBuffer.execute();
    }

    void Buffer::copy(Texture* src, iVector2 imageBounds, iVector2 srcOffset, size_t dstOffset) {
        CommandBuffer commandBuffer(true);
        
        commandBuffer.begin();
        commandBuffer.copy(src, this, imageBounds, srcOffset, dstOffset);
        commandBuffer.end();
        
        commandBuffer.execute();
    }

    void Buffer::createBuffer() {
        VmaAllocationCreateInfo allocationCreateInfo{};
        
        allocationCreateInfo.usage = memoryUsage;
        if (dedicated) allocationCreateInfo.flags = VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT;
        
        if (memoryUsage == VMA_MEMORY_USAGE_CPU_TO_GPU || memoryUsage == VMA_MEMORY_USAGE_GPU_TO_CPU) {
            allocationCreateInfo.flags |= VMA_ALLOCATION_CREATE_MAPPED_BIT | VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT;
        }
        
        VkBufferCreateInfo bufferInfo{};
        
        bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        bufferInfo.size = (VkDeviceSize)size;
        bufferInfo.usage = bufferUsage;
        bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        
        CHECK_RESULT(vmaCreateBuffer(Application::get()->getRenderContext().getAllocator(), &bufferInfo, &allocationCreateInfo, &buffer, &bufferAllocation, &allocationInfo), "Failed to create a buffer");
    }
}
