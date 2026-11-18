#pragma once

#include "../Maths/Vector.hpp"

#include <vulkan/vulkan.h>
#include <vector>

namespace Raytracer {
    class Renderer;
    class RenderContext;

    class Shader;
    class Buffer;
    class Texture;

    class CommandBuffer {
    public:
        CommandBuffer(bool oneTimeUsage = false);
        ~CommandBuffer();
        
        void begin();
        void end();
        
        void reset();
        
        void execute();
        void execute(VkFence fence, VkSemaphore wait, VkSemaphore signal, VkPipelineStageFlags flags = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT);
        
        //For ImGui
        void beginRendering();
        void endRendering();
        
        void submit(Shader* shader, uint32_t workGroupX, uint32_t workGroupY, uint32_t workGroupZ);
        
        void copy(Buffer* src, Buffer* dst, size_t size, size_t srcOffset = 0, size_t dstOffset = 0);
        void copy(Texture* src, Texture* dst, iVector2 bounds, iVector2 srcOffset = iVector2(), iVector2 dstOffset = iVector2());
        void copy(Buffer* src, Texture* dst, iVector2 imageBounds, size_t srcOffset = 0, iVector2 dstOffset = iVector2());
        void copy(Texture* src, Buffer* dst, iVector2 imageBounds, iVector2 srcOffset = iVector2(), size_t dstOffset = 0);
        
        void blit(Texture* src, Texture* dst);
        void blit(Texture* src, Texture* dst, iVector2 srcBounds, iVector2 dstBounds, iVector2 srcOffset = iVector2(), iVector2 dstOffset = iVector2());
        
        VkCommandBuffer getInternalBuffer() { return buffer; }
        const VkCommandBuffer getInternalBuffer() const { return buffer; }
        
    private:
        void createCommandBuffer();
        void createFence();
        
        bool oneTimeUsage;
        
        VkFence fence;
        VkCommandBuffer buffer;
    };
}
