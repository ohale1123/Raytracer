#include "Texture.hpp"

#include "../Application.hpp"

#include "CommandBuffer.hpp"

#include <iostream>

#define HAS_VALUE(flag, value) (flag & value) == value

namespace Raytracer {
    Texture::Texture(VkFormat format, VkImageUsageFlags usage, size_t width, size_t height, size_t colourDepth, VmaMemoryUsage memoryUsage) : format(format), usage(usage), layout(VK_IMAGE_LAYOUT_UNDEFINED), width(width), height(height), colourDepth(colourDepth), memoryUsage(memoryUsage) {}

    void Texture::transitionLayout(VkImageLayout newLayout, VkAccessFlags srcAccess, VkAccessFlags dstAccess) {
        CommandBuffer commandBuffer(true);
        commandBuffer.begin();
        
        VkImageMemoryBarrier barrier{};
        
        barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        barrier.image = image;
        barrier.oldLayout = layout;
        barrier.newLayout = newLayout;
        barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        barrier.subresourceRange.baseMipLevel = 0;
        barrier.subresourceRange.levelCount = 1;
        barrier.subresourceRange.baseArrayLayer = 0;
        barrier.subresourceRange.layerCount = 1;
        barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.srcAccessMask = srcAccess;
        barrier.dstAccessMask = dstAccess;
        
        vkCmdPipelineBarrier(commandBuffer.getInternalBuffer(), getStage(srcAccess), getStage(dstAccess), 0, 0, nullptr, 0, nullptr, 1, &barrier);
        
        commandBuffer.end();
        commandBuffer.execute();
        
        layout = newLayout;
    }

    void Texture::createImageView() {
        VkImageViewCreateInfo imageInfo{};
        
        imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        imageInfo.image = image;
        imageInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        imageInfo.subresourceRange.baseMipLevel = 0;
        imageInfo.subresourceRange.levelCount = 1;
        imageInfo.subresourceRange.baseArrayLayer = 0;
        imageInfo.subresourceRange.layerCount = 1;
        imageInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
        imageInfo.format = format;
        
        CHECK_RESULT(vkCreateImageView(Application::get()->getRenderContext().getDevice(), &imageInfo, nullptr, &imageView), "Failed to create an image view");
    }

    void Texture::createSampler() {
        VkSamplerCreateInfo samplerInfo{};
        
        samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
        samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
        samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
        samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
        samplerInfo.minFilter = VK_FILTER_LINEAR;
        samplerInfo.magFilter = VK_FILTER_LINEAR;
        samplerInfo.anisotropyEnable = VK_TRUE;
        samplerInfo.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
        samplerInfo.compareEnable = VK_FALSE;
        samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
        samplerInfo.maxAnisotropy = Application::get()->getRenderContext().getPhysicalDeviceProperties().limits.maxSamplerAnisotropy;
        
        CHECK_RESULT(vkCreateSampler(Application::get()->getRenderContext().getDevice(), &samplerInfo, nullptr, &sampler), "Failed to create a sampler");
    }

    VkPipelineStageFlags Texture::getStage(VkAccessFlags flags) {
        if (HAS_VALUE(flags, VK_ACCESS_HOST_READ_BIT) || HAS_VALUE(flags, VK_ACCESS_HOST_WRITE_BIT)) {
            return VK_PIPELINE_STAGE_HOST_BIT;
        }
        else if (HAS_VALUE(flags, VK_ACCESS_TRANSFER_READ_BIT) || HAS_VALUE(flags, VK_ACCESS_TRANSFER_WRITE_BIT)) {
            return VK_PIPELINE_STAGE_TRANSFER_BIT;
        }
        else if (HAS_VALUE(flags, VK_ACCESS_SHADER_READ_BIT) || HAS_VALUE(flags, VK_ACCESS_SHADER_WRITE_BIT)) {
            return VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT;
        }
        
        return VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
    }

    Texture2D::Texture2D(VkFormat format, VkImageUsageFlags usage, size_t width, size_t height, size_t colourDepth, VmaMemoryUsage memoryUsage) : Texture(format, usage, width, height, colourDepth, memoryUsage) {
        createImage();
        createImageView();
        if ((usage & VK_IMAGE_USAGE_SAMPLED_BIT) == VK_IMAGE_USAGE_SAMPLED_BIT) {
            createSampler();
        }
    }

    Texture2D::~Texture2D() {
        vkDestroyImageView(Application::get()->getRenderContext().getDevice(), imageView, nullptr);
        vkDestroyImage(Application::get()->getRenderContext().getDevice(), image, nullptr);
        vmaFreeMemory(Application::get()->getRenderContext().getAllocator(), allocation);
        if (sampler) vkDestroySampler(Application::get()->getRenderContext().getDevice(), sampler, nullptr);
    }

    void Texture2D::setImageData(void* data, size_t size) {
        if (size > getSize()) {
            std::cout << "Cannot upload data to the texture as size of the data is bigger than the size of the texture" << std::endl;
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
        
        memcpy(allocationInfo.pMappedData, data, size);
    }

    void Texture2D::setImageData(void* data, size_t size, size_t dataOffset, size_t textureOffset) {
        if (size + dataOffset > getSize() + textureOffset) {
            std::cout << "Cannot upload data to the texture as size of the data is bigger than the size of the texture" << std::endl;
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
        
        memcpy((char*)allocationInfo.pMappedData + textureOffset, (char*)data + dataOffset, size);
    }

    void* Texture2D::getImageData(size_t offset) {
        if (memoryUsage == VMA_MEMORY_USAGE_GPU_ONLY) {
            throw std::runtime_error("Cannot read image data directly from the gpu to the cpu");
        }
        
        return (char*)allocationInfo.pMappedData + offset;
    }

    void Texture2D::copy(Texture* src, iVector2 imageBounds, iVector2 srcOffset, iVector2 dstOffset) {
        CommandBuffer commandBuffer(true);
        commandBuffer.begin();
        
        commandBuffer.copy(src, this, imageBounds, srcOffset, dstOffset);
        
        commandBuffer.end();
        commandBuffer.execute();
    }

    void Texture2D::copy(Buffer* src, iVector2 imageBounds, size_t srcOffset, iVector2 dstOffset) {
        CommandBuffer commandBuffer(true);
        commandBuffer.begin();
        
        commandBuffer.copy(src, this, imageBounds, srcOffset, dstOffset);
        
        commandBuffer.end();
        commandBuffer.execute();
    }

    void Texture2D::createImage() {
        VkImageCreateInfo imageInfo{};
        
        imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
        imageInfo.format = format;
        imageInfo.extent.width = (uint32_t)width;
        imageInfo.extent.height = (uint32_t)height;
        imageInfo.extent.depth = 1;
        imageInfo.mipLevels = 1;
        imageInfo.arrayLayers = 1;
        imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        imageInfo.usage = usage;
        imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
        imageInfo.imageType = VK_IMAGE_TYPE_2D;
        imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
        
        VmaAllocationCreateInfo info{};
        
        info.usage = memoryUsage;
        
        if (memoryUsage == VMA_MEMORY_USAGE_CPU_TO_GPU || memoryUsage == VMA_MEMORY_USAGE_GPU_TO_CPU) {
            info.flags = VMA_ALLOCATION_CREATE_MAPPED_BIT | VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT;
        }
        
        CHECK_RESULT(vmaCreateImage(Application::get()->getRenderContext().getAllocator(), &imageInfo, &info, &image, &allocation, &allocationInfo), "Failed to create an image");
    }
}
