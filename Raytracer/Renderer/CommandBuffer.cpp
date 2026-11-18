#include "CommandBuffer.hpp"

#include "../Application.hpp"

#include "Buffer.hpp"
#include "Texture.hpp"
#include "Framebuffer.hpp"

#include "Shader.hpp"

#include <iostream>

namespace Raytracer {
    CommandBuffer::CommandBuffer(bool oneTimeUsage) : oneTimeUsage(oneTimeUsage) {
        createCommandBuffer();
        createFence();
    }

    CommandBuffer::~CommandBuffer() {
        vkFreeCommandBuffers(Application::get()->getRenderContext().getDevice(), Application::get()->getRenderContext().getCommandPool(), 1, &buffer);
        vkDestroyFence(Application::get()->getRenderContext().getDevice(), fence, nullptr);
    }

    void CommandBuffer::begin() {
        VkCommandBufferBeginInfo beginInfo{};
        
        beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        if (oneTimeUsage) beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        
        CHECK_RESULT(vkBeginCommandBuffer(buffer, &beginInfo), "Failed to begin recording command buffer");
        
        VkRect2D scissor = { 0, 0, Application::get()->getRenderer().getWidth(), Application::get()->getRenderer().getHeight() };
        vkCmdSetScissor(buffer, 0, 1, &scissor);
        
        VkViewport viewport = { 0.0f, 0.0f, (float)Application::get()->getRenderer().getWidth(), (float)Application::get()->getRenderer().getHeight() };
        vkCmdSetViewport(buffer, 0, 1, &viewport);
    }

    void CommandBuffer::end() {
        CHECK_RESULT(vkEndCommandBuffer(buffer), "Failed to end recording");
    }

    void CommandBuffer::reset() {
        vkResetCommandBuffer(buffer, 0);
    }

    void CommandBuffer::execute() {
        VkSubmitInfo submitInfo{};
        
        submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        submitInfo.commandBufferCount = 1;
        submitInfo.pCommandBuffers = &buffer;
        
        //Get seperate queue later?
        CHECK_RESULT(vkQueueSubmit(Application::get()->getRenderer().getRenderQueue(), 1, &submitInfo, fence), "Couldn't submit the graphics queue");
        
        //Wait for the command buffer to finish execution
        vkWaitForFences(Application::get()->getRenderContext().getDevice(), 1, &fence, VK_TRUE, std::numeric_limits<uint64_t>::max());
        vkResetFences(Application::get()->getRenderContext().getDevice(), 1, &fence);
    }

    void CommandBuffer::execute(VkFence fence, VkSemaphore wait, VkSemaphore signal, VkPipelineStageFlags flags) {
        VkSubmitInfo submitInfo{};
        
        submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        submitInfo.commandBufferCount = 1;
        submitInfo.pCommandBuffers = &buffer;
        submitInfo.pWaitDstStageMask = &flags;
        submitInfo.waitSemaphoreCount = 1;
        submitInfo.pWaitSemaphores = &wait;
        submitInfo.signalSemaphoreCount = 1;
        submitInfo.pSignalSemaphores = &signal;
        
        CHECK_RESULT(vkQueueSubmit(Application::get()->getRenderer().getRenderQueue(), 1, &submitInfo, fence), "Failed to submit the graphics queue");
    }

    void CommandBuffer::beginRendering() {
        VkRenderingAttachmentInfoKHR attachmentInfo{};
        
        attachmentInfo.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
        attachmentInfo.imageView = Application::get()->getRenderer().getFramebuffer()->getImageView();
        attachmentInfo.imageLayout = Application::get()->getRenderer().getFramebuffer()->getImageLayout();
        attachmentInfo.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
        attachmentInfo.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        
        VkRenderingInfoKHR info{};
        
        info.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
        info.colorAttachmentCount = 1;
        info.pColorAttachments = &attachmentInfo;
        info.layerCount = 1;
        info.renderArea.extent.width = Application::get()->getRenderer().getWidth();
        info.renderArea.extent.height = Application::get()->getRenderer().getHeight();
        
        Application::get()->getRenderContext().beginRendering(buffer, &info);
    }

    void CommandBuffer::endRendering() {
        Application::get()->getRenderContext().endRendering(buffer);
    }

    void CommandBuffer::submit(Shader* shader, uint32_t workGroupX, uint32_t workGroupY, uint32_t workGroupZ) {
        auto descriptorSet = shader->getDescriptorSet();
        
        vkCmdBindPipeline(buffer, VK_PIPELINE_BIND_POINT_COMPUTE, shader->getPipeline());
        vkCmdBindDescriptorSets(buffer, VK_PIPELINE_BIND_POINT_COMPUTE, shader->getPipelineLayout(), 0, 1, &descriptorSet, 0, 0);
        
        vkCmdDispatch(buffer, workGroupX, workGroupY, workGroupZ);
    }

    void CommandBuffer::copy(Buffer* src, Buffer* dst, size_t size, size_t srcOffset, size_t dstOffset) {
        if (srcOffset + size > src->getSize()) {
            std::cout << "The region of memory to copy + srcOffset (size: " << size << ", offset: " << srcOffset << ") that is bigger than the source buffer (size: " << src->getSize() << ")" << std::endl;
            return;
        }
        else if (dstOffset + size > dst->getSize()) {
            std::cout << "The region of memory to copy + dstOffset (size: " << size << ", offset: " << dstOffset << ") is bigger than the destination buffer (size: " << dst->getSize() << ")" << std::endl;
            return;
        }
        
        VkBufferCopy bufferCopy{};
        
        bufferCopy.size = size;
        bufferCopy.srcOffset = (VkDeviceSize)srcOffset;
        bufferCopy.dstOffset = (VkDeviceSize)dstOffset;
        
        vkCmdCopyBuffer(buffer, src->getInternalBuffer(), dst->getInternalBuffer(), 1, &bufferCopy);
    }

    void CommandBuffer::copy(Texture* src, Texture* dst, iVector2 bounds, iVector2 srcOffset, iVector2 dstOffset) {
        if (srcOffset.x + bounds.x > src->getWidth() || srcOffset.y + bounds.y > src->getHeight()) {
            std::cout << "The region of the image to copy + srcOffset (width: " << bounds.x << ", height: " << bounds.y << "), offset: (" << srcOffset.x << ", " << srcOffset.y << ") that is bigger than the source image (width: " << src->getWidth() << ", height: " << src->getHeight() << ")" << std::endl;
            return;
        }
        else if (dstOffset.x + bounds.x > dst->getWidth() || dstOffset.y + bounds.y > dst->getHeight()) {
            std::cout << "The region of the image to copy + dstOffset (width: " << bounds.x << ", height: " << bounds.y << "), offset: (" << dstOffset.x << ", " << dstOffset.y << ") that is bigger than the destination image (width: " << dst->getWidth() << ", height: " << dst->getHeight() << ")" << std::endl;
            return;
        }
        
        VkImageCopy imageCopy{};
        
        imageCopy.srcOffset.x = srcOffset.x;
        imageCopy.srcOffset.y = srcOffset.y;
        imageCopy.srcOffset.z = 0;
        imageCopy.dstOffset.x = dstOffset.x;
        imageCopy.dstOffset.y = dstOffset.y;
        imageCopy.dstOffset.z = 0;
        
        imageCopy.extent.width = bounds.x;
        imageCopy.extent.height = bounds.y;
        imageCopy.extent.depth = 1;
        
        imageCopy.srcSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        imageCopy.srcSubresource.layerCount = 1;
        
        imageCopy.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        imageCopy.dstSubresource.layerCount = 1;
        
        vkCmdCopyImage(buffer, src->getImage(), src->getImageLayout(), dst->getImage(), dst->getImageLayout(), 1, &imageCopy);
    }

    void CommandBuffer::copy(Buffer* src, Texture* dst, iVector2 imageBounds, size_t srcOffset, iVector2 dstOffset) {
        size_t size = imageBounds.x * imageBounds.y * dst->getColourDepth();
        
        if (srcOffset + size > src->getSize()) {
            std::cout << "The region of memory to copy + srcOffset (size: " << size << ", offset: " << srcOffset << ") that is bigger than the source buffer (size: " << src->getSize() << ")" << std::endl;
            return;
        }
        else if (dstOffset.x + imageBounds.x > dst->getWidth() || dstOffset.y + imageBounds.y > dst->getHeight()) {
            std::cout << "The region of the memory to copy + dstOffset (width: " << imageBounds.x << ", height: " << imageBounds.y << ", offset: (" << dstOffset.x << ", " << dstOffset.y << ") that is bigger than the destination image (width: " << dst->getWidth() << ", height: " << dst->getHeight() << ")" << std::endl;
            return;
        }
        
        VkBufferImageCopy bufferImageCopy{};
        
        bufferImageCopy.bufferOffset = srcOffset;
        bufferImageCopy.bufferRowLength = 0;
        bufferImageCopy.bufferImageHeight = 0;
        
        bufferImageCopy.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        bufferImageCopy.imageSubresource.mipLevel = 0;
        bufferImageCopy.imageSubresource.baseArrayLayer = 0;
        bufferImageCopy.imageSubresource.layerCount = 1;
        bufferImageCopy.imageOffset.x = dstOffset.x;
        bufferImageCopy.imageOffset.y = dstOffset.y;
        bufferImageCopy.imageOffset.z = 0;
        bufferImageCopy.imageExtent.width = imageBounds.x;
        bufferImageCopy.imageExtent.height = imageBounds.y;
        bufferImageCopy.imageExtent.depth = 1;
        
        vkCmdCopyBufferToImage(buffer, src->getInternalBuffer(), dst->getImage(), dst->getImageLayout(), 1, &bufferImageCopy);
    }

    void CommandBuffer::copy(Texture* src, Buffer* dst, iVector2 imageBounds, iVector2 srcOffset, size_t dstOffset) {
        size_t size = imageBounds.x * imageBounds.y * src->getColourDepth();
        
        if (srcOffset.x + imageBounds.x > src->getWidth() || srcOffset.y + imageBounds.y > src->getHeight()) {
            std::cout << "The region of the memory to copy + dstOffset (width: " << imageBounds.x << ", height: " << imageBounds.y << ", offset: (" << srcOffset.x << ", " << srcOffset.y << ") that is bigger than the destination image (width: " << src->getWidth() << ", height: " << src->getHeight() << ")" << std::endl;
            return;
        }
        else if (dstOffset + size > dst->getSize()) {
            std::cout << "The region of memory to copy + srcOffset (size: " << size << ", offset: " << dstOffset << ") that is bigger than the source buffer (size: " << dst->getSize() << ")" << std::endl;
            return;
        }
        
        VkBufferImageCopy bufferImageCopy{};
        
        bufferImageCopy.bufferOffset = dstOffset;
        bufferImageCopy.bufferRowLength = 0;
        bufferImageCopy.bufferImageHeight = 0;
        
        bufferImageCopy.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        bufferImageCopy.imageSubresource.mipLevel = 0;
        bufferImageCopy.imageSubresource.baseArrayLayer = 0;
        bufferImageCopy.imageSubresource.layerCount = 1;
        bufferImageCopy.imageOffset.x = srcOffset.x;
        bufferImageCopy.imageOffset.y = srcOffset.y;
        bufferImageCopy.imageOffset.z = 0;
        bufferImageCopy.imageExtent.width = imageBounds.x;
        bufferImageCopy.imageExtent.height = imageBounds.y;
        bufferImageCopy.imageExtent.depth = 1;
        
        vkCmdCopyImageToBuffer(buffer, src->getImage(), src->getImageLayout(), dst->getInternalBuffer(), 1, &bufferImageCopy);
    }

    void CommandBuffer::blit(Texture* src, Texture* dst) {
        blit(src, dst, iVector2((int32_t)src->getWidth(), (int32_t)src->getHeight()), iVector2((int32_t)dst->getWidth(), (int32_t)dst->getHeight()));
    }

    void CommandBuffer::blit(Texture* src, Texture* dst, iVector2 srcBounds, iVector2 dstBounds, iVector2 srcOffset, iVector2 dstOffset) {
        if (srcOffset.x + srcBounds.x > src->getWidth() || srcOffset.y + srcBounds.y > src->getHeight()) {
            std::cout << "The region of the image to copy + srcOffset (width: " << srcBounds.x << ", height: " << srcBounds.y << ", offset: (" << srcOffset.x << ", " << srcOffset.y << ") that is bigger than the source image (width: " << src->getWidth() << ", height: " << src->getHeight() << ")" << std::endl;
            return;
        }
        else if (dstOffset.x + dstBounds.x > dst->getWidth() || dstOffset.y + dstBounds.y > dst->getHeight()) {
            std::cout << "The region of the image to copy + dstOffset (width: " << dstBounds.x << ", height: " << dstBounds.y << ", offset: (" << dstOffset.x << ", " << dstOffset.y << ") that is bigger than the destination image (width: " << dst->getWidth() << ", height: " << dst->getHeight() << ")" << std::endl;
            return;
        }
        
        VkImageBlit imageBlit{};
        
        imageBlit.srcSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        imageBlit.srcSubresource.layerCount = 1;
        imageBlit.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        imageBlit.dstSubresource.layerCount = 1;
        
        imageBlit.srcOffsets[0].x = srcOffset.x;
        imageBlit.srcOffsets[0].y = srcOffset.y;
        
        imageBlit.srcOffsets[1].x = srcOffset.x + srcBounds.x;
        imageBlit.srcOffsets[1].y = srcOffset.y + srcBounds.y;
        imageBlit.srcOffsets[1].z = 1;
        
        imageBlit.dstOffsets[0].x = dstOffset.x;
        imageBlit.dstOffsets[0].y = dstOffset.y;
        
        imageBlit.dstOffsets[1].x = dstOffset.x + dstBounds.x;
        imageBlit.dstOffsets[1].y = dstOffset.y + dstBounds.y;
        imageBlit.dstOffsets[1].z = 1;
        
        vkCmdBlitImage(buffer, src->getImage(), src->getImageLayout(), dst->getImage(), dst->getImageLayout(), 1, &imageBlit, VK_FILTER_LINEAR);
    }

    void CommandBuffer::createCommandBuffer() {
        VkCommandBufferAllocateInfo commandBufferInfo{};
        
        commandBufferInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        commandBufferInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        commandBufferInfo.commandBufferCount = 1;
        commandBufferInfo.commandPool = Application::get()->getRenderContext().getCommandPool();
        
        CHECK_RESULT(vkAllocateCommandBuffers(Application::get()->getRenderContext().getDevice(), &commandBufferInfo, &buffer), "Couldn't allocate command buffer");
    }

    void CommandBuffer::createFence() {
        VkFenceCreateInfo fenceInfo{};
        
        fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
        
        CHECK_RESULT(vkCreateFence(Application::get()->getRenderContext().getDevice(), &fenceInfo, nullptr, &fence), "Failed to create a fence");
    }
}
