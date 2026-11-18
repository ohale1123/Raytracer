#pragma once

#include "../Maths/Vector.hpp"

#include <vulkan/vulkan.h>
#include <vma/vk_mem_alloc.h>

#include <vector>

namespace Raytracer {
    class Renderer;
    class RenderContext;
    class CommandBuffer;

    class Buffer;

    //Add a 2D texture subclass later
    class Texture {
    public:
        Texture(VkFormat format, VkImageUsageFlags usage, size_t width, size_t height, size_t colourDepth, VmaMemoryUsage memoryUsage = VMA_MEMORY_USAGE_GPU_ONLY);
        virtual ~Texture() = default;
        
        virtual void setImageData(void* data, size_t size) = 0;
        virtual void setImageData(void* data, size_t size, size_t dataOffset, size_t textureOffset) = 0;
        
        virtual void* getImageData(size_t offset = 0) = 0;
        
        virtual void copy(Texture* src, iVector2 imageBounds, iVector2 srcOffset = iVector2(), iVector2 dstOffset = iVector2()) = 0;
        virtual void copy(Buffer* src, iVector2 imageBounds, size_t srcOffset = 0, iVector2 dstOffset = iVector2()) = 0;
        
        void transitionLayout(VkImageLayout newLayout, VkAccessFlags srcAccess, VkAccessFlags dstAccess);
        
        size_t getWidth() const { return width; }
        size_t getHeight() const { return height; }
        
        size_t getColourDepth() const { return colourDepth; }
        
        size_t getSize() const { return width * height * colourDepth; }
        
        VkImage getImage() { return image; }
        const VkImage getImage() const { return image; }
        
        VkImageView getImageView() { return imageView; }
        const VkImageView getImageView() const { return imageView; }
        
        VkSampler getImageSampler() { return sampler; }
        const VkSampler getImageSampler() const { return sampler; }
        
        VkFormat getImageFormat() const { return format; }
        VkImageUsageFlags getUsageFlags() const { return usage; }
        VkImageLayout getImageLayout() const { return layout; }
        
    protected:
        void createImageView();
        void createSampler();
        
        VkPipelineStageFlags getStage(VkAccessFlags flags);
        
        size_t width;
        size_t height;
        
        size_t colourDepth;
        
        VkImage image;
        VkImageView imageView;
        VkSampler sampler = nullptr;
        
        VmaMemoryUsage memoryUsage;
        
        VkFormat format;
        VkImageLayout layout;
        
        VkImageUsageFlags usage;
    };

    class Texture2D : public Texture {
    public:
        Texture2D(VkFormat format, VkImageUsageFlags usage, size_t width, size_t height, size_t colourDepth, VmaMemoryUsage memoryUsage = VMA_MEMORY_USAGE_GPU_ONLY);
        ~Texture2D();
        
        virtual void setImageData(void* data, size_t size) override;
        virtual void setImageData(void* data, size_t size, size_t dataOffset, size_t textureOffset) override;
        
        virtual void* getImageData(size_t offset = 0) override;
        
        virtual void copy(Texture* src, iVector2 imageBounds, iVector2 srcOffset = iVector2(), iVector2 dstOffset = iVector2()) override;
        virtual void copy(Buffer* src, iVector2 imageBounds, size_t srcOffset = 0, iVector2 dstOffset = iVector2()) override;
        
    private:
        void createImage();
        
        VmaAllocationInfo allocationInfo;
        VmaAllocation allocation;
    };
}
