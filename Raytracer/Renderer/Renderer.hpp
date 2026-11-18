#pragma once

#include "../Maths/Vector.hpp"

#include <vulkan/vulkan.h>

#include <vector>

class GLFWwindow;

namespace Raytracer {
    class RenderContext;
    class Window;
    class Shader;
    class Buffer;
    class CommandBuffer;
    class Framebuffer;

    class Renderer;

    class RenderPass {
    public:
        RenderPass() = default;
        
        virtual void onRender(CommandBuffer* commandBuffer) = 0;
    };

    class Renderer {
    public:
        Renderer(Window* window);
        ~Renderer();
        
        static size_t align(size_t size, size_t alignment);
        
        void beginFrame();
        void endFrame();
        
        void render();
        
        void addRenderPass(std::unique_ptr<RenderPass> pass);
        
        void finishTasks();
        
        Window* getWindow() { return window; }
        const Window* getWindow() const { return window; }
        
        Framebuffer* getFramebuffer() { return framebuffers[frame].get(); }
        const Framebuffer* getFramebuffer() const { return framebuffers[frame].get(); }
        
        Framebuffer* getPreviousFramebuffer() { return framebuffers[previousFrame].get(); }
        const Framebuffer* getPreviousFramebuffer() const { return framebuffers[previousFrame].get(); }
        
        VkQueue getRenderQueue() { return renderQueue; }
        const VkQueue getGraphicsQueue() const { return renderQueue; }
        
        VkQueue getPresentQueue() { return presentQueue; }
        const VkQueue getPresentQueue() const { return presentQueue; }
        
        VkSwapchainKHR getSwapchain() { return swapchain; }
        const VkSwapchainKHR getSwapchain() const { return swapchain; }
        
        const uint32_t* getCurrentImagePtr() const { return &imageIndex; }
        
        void waitForPasses();
        
        template<typename Vector2>
        Vector2 getFramebufferSize(const Vector2& size) {
            return Vector2(std::ceil(size.x * scaling.x), std::ceil(size.y * scaling.y));
        }
        
        uint32_t getWidth() const { return width; }
        uint32_t getHeight() const { return height; }
        
        uint32_t getImageCount() const { return imageCount; }
        
    private:
        void createQueues();
        void createSwapchain();
        
        VkSemaphore createSemaphore();
        VkFence createFence();

        void createFramebuffers();
        
        void recreateSwapchain(std::pair<uint32_t, uint32_t> dimensions);
        void recreateFramebuffers();
        
        void recreateSemaphore(VkSemaphore& semaphore);
        
        void getNextImage();
        void presentImage();
        
        std::pair<uint32_t, uint32_t> calculateSwapchainDimensions();
        std::vector<VkImage> getSwapchainImages();
        
        Window* window;
        
        uint32_t width;
        uint32_t height;
        
        VkQueue renderQueue;
        VkQueue presentQueue;
        
        VkSwapchainKHR swapchain = nullptr;
        
        std::vector<std::unique_ptr<Framebuffer>> framebuffers;
        
        std::vector<std::unique_ptr<RenderPass>> renderPasses;
        
        std::vector<VkSemaphore> signalSemaphores;
        std::vector<VkSemaphore> waitSemaphores;
        
        std::vector<VkFence> fences;
        
        std::unique_ptr<CommandBuffer> commandBuffer;
        
        Vector2 scaling;
        
        uint32_t imageCount;
        uint32_t imageIndex;
        
        uint32_t frame = 0;
        uint32_t previousFrame;
    };
}
