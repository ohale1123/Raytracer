#pragma once

#include <vulkan/vulkan.h>
#include <vma/vk_mem_alloc.h>

#include <vector>
#include <unordered_map>

#define CHECK_RESULT(call, msg) if (call != VK_SUCCESS) throw std::runtime_error(msg)

class GLFWwindow;

namespace Raytracer {
    class Window;
    class RenderContext;

    class DescriptorSetAllocator {
    public:
        DescriptorSetAllocator(RenderContext* context, uint32_t currentCapacity = 2, uint32_t descriptorSize = 2048);
        ~DescriptorSetAllocator();
        
        VkDescriptorSet createSet(VkDescriptorSetLayout layout);
        
        uint32_t getDescriptorSize() const { return descriptorSize; }
        void setDescriptorSize(uint32_t size) { descriptorSize = size; }
        
    private:
        void createPool();
        
        VkDescriptorPool currentPool = nullptr;
        
        std::vector<VkDescriptorPool> pools;
        
        uint32_t currentCapacity;
        uint32_t descriptorSize;
        
        RenderContext* context;
    };

    class RenderContext {
    public:
        RenderContext(Window* window);
        ~RenderContext();
        
        RenderContext(const RenderContext&) = delete;
        RenderContext& operator=(const RenderContext&) = delete;
        
        std::pair<uint32_t, uint32_t> getQueueFamilyIndices() { return std::make_pair((uint32_t)queueFamilies.first, (uint32_t)queueFamilies.second); }
        
        DescriptorSetAllocator* getDescriptorAllocator() { return descriptorAllocator; }
        
        VkPhysicalDeviceProperties getPhysicalDeviceProperties();
        
        VkSurfaceCapabilitiesKHR getSurfaceCapabilities();
        VkPhysicalDeviceDescriptorIndexingProperties getDescriptorIndexingProperties();
        
        VkSurfaceFormatKHR getSurfaceFormat() const { return format; }
        
        void beginRendering(VkCommandBuffer buffer, VkRenderingInfoKHR* info) { beginRenderingFn(buffer, info); }
        void endRendering(VkCommandBuffer buffer) { endRenderingFn(buffer); }
        
        VkInstance getInstance() { return instance; }
        const VkInstance getInstance() const { return instance; }
        
        VkSurfaceKHR getSurface() { return surface; }
        const VkSurfaceKHR getSurface() const { return surface; }
        
        VkPhysicalDevice getPhysicalDevice() { return physicalDevice; }
        const VkPhysicalDevice getPhysicalDevice() const { return physicalDevice; }
        
        VkDevice getDevice() { return device; }
        const VkDevice getDevice() const { return device; }
        
        VkCommandPool getCommandPool() { return commandPool; }
        const VkCommandPool getCommandPool() const { return commandPool; }
        
        VmaAllocator getAllocator() { return allocator; }
        const VmaAllocator getAllocator() const { return allocator; }
        
    private:
        void createInstance();
        void selectPhysicalDevice();
        void createDevice();
        void createSurface(GLFWwindow* window);
        void createAllocator();
        void createCommandPool();
        
        bool supportsSwapchains(VkPhysicalDevice currentDevice);
        bool supportsNeccessaryFeatures(VkPhysicalDevice currentDevice);
        
        VkSurfaceFormatKHR getSupportedFormat();
        
        std::pair<int, int> getQueueFamilies(VkPhysicalDevice currentDevice);
        
        VkPhysicalDevice selectPhysicalDevice(const std::vector<VkPhysicalDevice>& devices);
        std::pair<int, int> selectQueueFamilies(VkPhysicalDevice currentDevice, const std::vector<VkQueueFamilyProperties>& queueFamilyProperties);
        
        std::vector<const char*> getExtensions();
        
        std::pair<int, int> queueFamilies;
        
        DescriptorSetAllocator* descriptorAllocator;
        
        VkInstance instance;
        VkPhysicalDevice physicalDevice;
        VkDevice device;
        VkCommandPool commandPool;
        
        VmaAllocator allocator;
        
        VkSurfaceKHR surface;
        VkSurfaceFormatKHR format;
        
        PFN_vkCmdBeginRenderingKHR beginRenderingFn;
        PFN_vkCmdEndRenderingKHR endRenderingFn;
        
        friend class Renderer;
    };
}
