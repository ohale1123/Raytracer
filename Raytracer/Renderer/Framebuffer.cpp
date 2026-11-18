#include "Framebuffer.hpp"

#include "../Application.hpp"

#include <iostream>

namespace Raytracer {
    Framebuffer::Framebuffer(VkImage image_, VkFormat format, VkImageUsageFlags usage, size_t width, size_t height, size_t colourDepth) : Texture(format, usage, width, height, colourDepth, VMA_MEMORY_USAGE_GPU_ONLY) {
        image = image_;
        
        createImageView();
        if ((usage & VK_IMAGE_USAGE_SAMPLED_BIT) == VK_IMAGE_USAGE_SAMPLED_BIT) createSampler();
    }

    Framebuffer::~Framebuffer() {
        vkDestroyImageView(Application::get()->getRenderContext().getDevice(), imageView, nullptr);
        if (sampler) vkDestroySampler(Application::get()->getRenderContext().getDevice(), sampler, nullptr);
    }

    void Framebuffer::setImageData(void* data, size_t size) {
        std::cout << "Cannot directly modify a framebuffer" << std::endl;
    }

    void Framebuffer::setImageData(void* data, size_t size, size_t dataOffset, size_t textureOffset) {
        std::cout << "Cannot directly modify a framebuffer" << std::endl;
    }

    void* Framebuffer::getImageData(size_t offset) {
        void* data = nullptr;
        
        return data;
    }

    void Framebuffer::copy(Texture* src, iVector2 imageBounds, iVector2 srcOffset, iVector2 dstOffset) {
        std::cout << "Not implemented yet" << std::endl;
    }

    void Framebuffer::copy(Buffer* src, iVector2 imageBounds, size_t srcOffset, iVector2 dstOffset) {
        std::cout << "Not implemented yet" << std::endl;
    }
}
