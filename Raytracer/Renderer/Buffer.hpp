#pragma once

#include "../Maths/Vector.hpp"

#include <vulkan/vulkan.h>
#include <vma/vk_mem_alloc.h>

#include <vector>

namespace Raytracer {
    class RenderContext;
    class Renderer;

    class Texture;

    class Buffer {
    public:
        Buffer(VkBufferUsageFlags bufferUsage, size_t size, VmaMemoryUsage memoryUsage = VMA_MEMORY_USAGE_CPU_TO_GPU, bool dedicated = false);
        ~Buffer();
        
        template<typename T>
        void setData(const T& data) {
            setData((void*)&data, sizeof(T));
        }
        
        template<typename T, typename A>
        void setData(const std::vector<T, A>& data) {
            setData((void*)data.data(), data.size() * sizeof(T));
        }
        
        template<typename T, size_t Size>
        void setData(const std::array<T, Size>& data) {
            setData((void*)data.data(), Size * sizeof(T));
        }
        
        template<typename T>
        void setData(const T& data, uint32_t bufferOffset, uint32_t dataOffset) {
            setData((void*)&data, sizeof(T), bufferOffset, dataOffset);
        }
        
        template<typename T, typename A>
        void setData(const std::vector<T, A>& data, uint32_t bufferOffset, uint32_t dataOffset) {
            setData((void*)data.data(), data.size() * sizeof(T), bufferOffset, dataOffset);
        }
        
        template<typename T, size_t Size>
        void setData(const std::array<T, Size>& data, uint32_t bufferOffset, uint32_t dataOffset) {
            setData((void*)data.data(), Size * sizeof(T), bufferOffset, dataOffset);
        }
        
        void setData(void* data, size_t newSize);
        void setData(void* data, size_t newSize, uint32_t bufferOffset, uint32_t dataOffset);
        
        void* getData();
        void* getData(uint32_t offset);
        
        void copy(Buffer* buffer_, size_t size_, size_t srcOffset = 0, size_t dstOffset = 0);
        void copy(Texture* src, iVector2 imageBounds, iVector2 srcOffset = iVector2(), size_t dstOffset = 0);
        
        VkBuffer getInternalBuffer() { return buffer; }
        const VkBuffer getInternalBuffer() const { return buffer; }
        
        VkBufferUsageFlags getUsageFlags() const { return bufferUsage; }
        
        size_t getSize() const { return size; }
        
    private:
        void createBuffer();
        
        size_t size;
        
        VmaMemoryUsage memoryUsage;
        
        bool dedicated;
        
        VkBuffer buffer;
        VkBufferUsageFlags bufferUsage;
        
        VmaAllocation bufferAllocation;
        VmaAllocationInfo allocationInfo{};
    };
}
