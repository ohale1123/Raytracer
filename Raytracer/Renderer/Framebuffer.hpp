#pragma once

#include "Texture.hpp"

namespace Raytracer {
    class Framebuffer : public Texture {
    public:
        Framebuffer(VkImage image_, VkFormat format, VkImageUsageFlags usage, size_t width, size_t height, size_t colourDepth);
        ~Framebuffer();
        
        virtual void setImageData(void* data, size_t size) override;
        virtual void setImageData(void* data, size_t size, size_t dataOffset, size_t textureOffset) override;
        
        virtual void* getImageData(size_t offset = 0) override;
        
        virtual void copy(Texture* src, iVector2 imageBounds, iVector2 srcOffset = iVector2(), iVector2 dstOffset = iVector2()) override;
        virtual void copy(Buffer* src, iVector2 imageBounds, size_t srcOffset = 0, iVector2 dstOffset = iVector2()) override;
    };
}
