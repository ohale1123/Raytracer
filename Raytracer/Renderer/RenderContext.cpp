#define VMA_IMPLEMENTATION

#include "RenderContext.hpp"

#include "Window.hpp"

#include <GLFW/glfw3.h>
#include <iostream>

namespace Raytracer {
    DescriptorSetAllocator::DescriptorSetAllocator(RenderContext* context, uint32_t currentCapacity, uint32_t descriptorSize) : context(context), currentCapacity(currentCapacity), descriptorSize(descriptorSize) {
        createPool();
        pools.push_back(currentPool);
    }

    VkDescriptorSet DescriptorSetAllocator::createSet(VkDescriptorSetLayout layout) {
        VkDescriptorSetAllocateInfo descriptorSetInfo{};
        
        descriptorSetInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
        descriptorSetInfo.descriptorPool = currentPool;
        descriptorSetInfo.descriptorSetCount = 1;
        descriptorSetInfo.pSetLayouts = &layout;
        
        VkDescriptorSet descriptorSet;
        auto result = vkAllocateDescriptorSets(context->getDevice(), &descriptorSetInfo, &descriptorSet);
        
        switch (result) {
            case VK_SUCCESS:
                return descriptorSet;
            case VK_ERROR_FRAGMENTED_POOL:
            case VK_ERROR_OUT_OF_POOL_MEMORY: {
                currentCapacity *= 2;
                createPool();
                pools.push_back(currentPool);
                return createSet(layout);
            }
            default:
                throw std::runtime_error("Couldn't allocate descriptor pool");
        }
    }

    void DescriptorSetAllocator::createPool() {
        std::vector<VkDescriptorPoolSize> poolSizes(4);
        
        poolSizes[0].type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        poolSizes[0].descriptorCount = 10;

        poolSizes[1].type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        poolSizes[1].descriptorCount = 10;

        poolSizes[2].type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        poolSizes[2].descriptorCount = 640;
        
        poolSizes[3].type = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
        poolSizes[3].descriptorCount = 10;
        
        VkDescriptorPoolCreateInfo descriptorPoolInfo{};
        
        descriptorPoolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
        descriptorPoolInfo.flags = VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT;
        descriptorPoolInfo.poolSizeCount = poolSizes.size();
        descriptorPoolInfo.pPoolSizes = poolSizes.data();
        descriptorPoolInfo.maxSets = currentCapacity;
        
        CHECK_RESULT(vkCreateDescriptorPool(context->getDevice(), &descriptorPoolInfo, nullptr, &currentPool), "Couldn't create a descriptor pool");
    }

    DescriptorSetAllocator::~DescriptorSetAllocator() {
        for (auto& pool : pools) {
            vkDestroyDescriptorPool(context->getDevice(), pool, nullptr);
        }
    }

    RenderContext::RenderContext(Window* window) {
        createInstance();
        createSurface(window->getGLFWWindow());
        selectPhysicalDevice();
        createDevice();
        createAllocator();
        createCommandPool();
        
        beginRenderingFn = (PFN_vkCmdBeginRenderingKHR)vkGetDeviceProcAddr(device, "vkCmdBeginRenderingKHR");
        endRenderingFn = (PFN_vkCmdEndRenderingKHR)vkGetDeviceProcAddr(device, "vkCmdEndRenderingKHR");
        
        descriptorAllocator = new DescriptorSetAllocator(this);
    }

    RenderContext::~RenderContext() {
        delete descriptorAllocator;
        
        vkDestroyCommandPool(device, commandPool, nullptr);
        vmaDestroyAllocator(allocator);
        vkDestroySurfaceKHR(instance, surface, nullptr);
        vkDestroyDevice(device, nullptr);
        vkDestroyInstance(instance, nullptr);
    }

    VkPhysicalDeviceProperties RenderContext::getPhysicalDeviceProperties() {
        VkPhysicalDeviceProperties properties{};
        vkGetPhysicalDeviceProperties(physicalDevice, &properties);
        
        return properties;
    }

    VkPhysicalDeviceDescriptorIndexingProperties RenderContext::getDescriptorIndexingProperties() {
        VkPhysicalDeviceDescriptorIndexingProperties properties{};
        
        properties.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_INDEXING_PROPERTIES;
        
        VkPhysicalDeviceProperties2 deviceProperties{};
        
        deviceProperties.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
        deviceProperties.pNext = &properties;
        
        vkGetPhysicalDeviceProperties2(physicalDevice, &deviceProperties);
        
        return properties;
    }

    std::pair<int, int> RenderContext::getQueueFamilies(VkPhysicalDevice currentDevice) {
        uint32_t queueFamilyCount = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(currentDevice, &queueFamilyCount, nullptr);
        
        std::vector<VkQueueFamilyProperties> queueFamilyProperties(queueFamilyCount);
        vkGetPhysicalDeviceQueueFamilyProperties(currentDevice, &queueFamilyCount, queueFamilyProperties.data());
        
        return selectQueueFamilies(currentDevice, queueFamilyProperties);
    }

    VkSurfaceCapabilitiesKHR RenderContext::getSurfaceCapabilities() {
        VkSurfaceCapabilitiesKHR surfaceCapabilities;
        vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physicalDevice, surface, &surfaceCapabilities);
        
        return surfaceCapabilities;
    }

    void RenderContext::createInstance() {
        VkApplicationInfo appInfo{};
        appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
        appInfo.apiVersion = VK_API_VERSION_1_3;
        appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
        appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);
        
        VkInstanceCreateInfo instanceInfo{};
        instanceInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
        instanceInfo.pApplicationInfo = &appInfo;
        
        auto extensions = getExtensions();
        
        instanceInfo.enabledExtensionCount = extensions.size();
        instanceInfo.ppEnabledExtensionNames = extensions.data();
        
#ifdef DEBUG
        const char* layer = "VK_LAYER_KHRONOS_validation";
        
        std::cout << "Validation" << std::endl;
        
        instanceInfo.enabledLayerCount = 1;
        instanceInfo.ppEnabledLayerNames = &layer;
#endif
        
        instanceInfo.flags = VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR;
        
        CHECK_RESULT(vkCreateInstance(&instanceInfo, nullptr, &instance), "Failed to create an instance");
    }

    void RenderContext::selectPhysicalDevice() {
        uint32_t availableDevices;
        vkEnumeratePhysicalDevices(instance, &availableDevices, nullptr);
        
        //Vector handles allocating and deallocating a buffer instead of doing it manually -> cleaner code
        std::vector<VkPhysicalDevice> devices(availableDevices);
        vkEnumeratePhysicalDevices(instance, &availableDevices, devices.data());
        
        if (availableDevices == 0) {
            throw std::runtime_error("No devices found");
        }
        
        physicalDevice = selectPhysicalDevice(devices);
        format = getSupportedFormat();
    }

    void RenderContext::createDevice() {
        VkDeviceQueueCreateInfo queueInfo{};
        queueInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        queueInfo.queueFamilyIndex = queueFamilies.first;
        queueInfo.queueCount = 1;
        
        float priority = 1.0f;
        queueInfo.pQueuePriorities = &priority;
        
        VkPhysicalDeviceFeatures deviceFeatures{};
        
        deviceFeatures.samplerAnisotropy = VK_TRUE;
        
        VkPhysicalDeviceVulkan12Features features{};
        
        features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;
        features.descriptorIndexing = VK_TRUE;
        features.runtimeDescriptorArray = VK_TRUE;
        features.descriptorBindingPartiallyBound = VK_TRUE;
        features.descriptorBindingUniformBufferUpdateAfterBind = VK_TRUE;
        features.descriptorBindingStorageBufferUpdateAfterBind = VK_TRUE;
        features.descriptorBindingSampledImageUpdateAfterBind = VK_TRUE;
        features.descriptorBindingStorageImageUpdateAfterBind = VK_TRUE;
        
        VkPhysicalDeviceDynamicRenderingFeaturesKHR dynamicRenderingFeatures{};
        
        dynamicRenderingFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_FEATURES_KHR;
        dynamicRenderingFeatures.dynamicRendering = VK_TRUE;
        dynamicRenderingFeatures.pNext = &features;
        
        VkDeviceCreateInfo deviceInfo{};
        deviceInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
        deviceInfo.pQueueCreateInfos = &queueInfo;
        deviceInfo.queueCreateInfoCount = 1;
        deviceInfo.pEnabledFeatures = &deviceFeatures;
        deviceInfo.pNext = &dynamicRenderingFeatures;
        
        const char* extensions[] = { "VK_KHR_portability_subset", "VK_KHR_swapchain", "VK_KHR_dynamic_rendering", "VK_EXT_descriptor_indexing" };
        
        deviceInfo.ppEnabledExtensionNames = (const char**)extensions;
        deviceInfo.enabledExtensionCount = 4;
        
        CHECK_RESULT(vkCreateDevice(physicalDevice, &deviceInfo, nullptr, &device), "Couldn't create a device");
    }

    void RenderContext::createSurface(GLFWwindow* window) {
        CHECK_RESULT(glfwCreateWindowSurface(instance, window, nullptr, &surface), "Failed to create a surface");
    }

    void RenderContext::createAllocator() {
        VmaAllocatorCreateInfo allocatorInfo{};
        
        allocatorInfo.instance = instance;
        allocatorInfo.device = device;
        allocatorInfo.physicalDevice = physicalDevice;
        
        CHECK_RESULT(vmaCreateAllocator(&allocatorInfo, &allocator), "Couldn't create an allocator");
    }

    void RenderContext::createCommandPool() {
        VkCommandPoolCreateInfo commandPoolInfo{};
        
        commandPoolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
        commandPoolInfo.queueFamilyIndex = queueFamilies.first;
        commandPoolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
        
        CHECK_RESULT(vkCreateCommandPool(device, &commandPoolInfo, nullptr, &commandPool), "Couldn't create a command pool");
    }

    bool RenderContext::supportsSwapchains(VkPhysicalDevice currentDevice) {
        uint32_t supportedExtensionCount;
        vkEnumerateDeviceExtensionProperties(currentDevice, nullptr, &supportedExtensionCount, nullptr);
        
        std::vector<VkExtensionProperties> extensions(supportedExtensionCount);
        vkEnumerateDeviceExtensionProperties(currentDevice, nullptr, &supportedExtensionCount, extensions.data());
        
        for (auto& extension : extensions) {
            if (std::strcmp(extension.extensionName, VK_KHR_SWAPCHAIN_EXTENSION_NAME) == 0) return true;
        }
        
        return false;
    }

    bool RenderContext::supportsNeccessaryFeatures(VkPhysicalDevice currentDevice) {
        auto queueFamilies_ = getQueueFamilies(currentDevice);
        if (queueFamilies_.first < 0 || queueFamilies_.second < 0) return false;
        
        if (!(supportsSwapchains(currentDevice))) return false;
        
        queueFamilies = queueFamilies_;
        return true;
    }

    VkSurfaceFormatKHR RenderContext::getSupportedFormat() {
        uint32_t supportedFormatCount;
        vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &supportedFormatCount, nullptr);
        
        std::vector<VkSurfaceFormatKHR> surfaceFormats(supportedFormatCount);
        vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &supportedFormatCount, surfaceFormats.data());
        
        for (auto& format : surfaceFormats) {
            if (format.format == VK_FORMAT_R8G8B8A8_UNORM && format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) return format;
            else if (format.format == VK_FORMAT_B8G8R8A8_UNORM && format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) return format;
        }
        
        std::cout << "Using a non optimal color format. Objects may render slightly differently" << std::endl;
        return surfaceFormats[0];
    }


    std::pair<int, int> RenderContext::selectQueueFamilies(VkPhysicalDevice currentDevice, const std::vector<VkQueueFamilyProperties>& queueFamilyProperties) {
        std::pair<int, int> queues = std::make_pair(-1, -1);
        
        for (int i = 0; i < queueFamilyProperties.size(); i++) {
            if ((queueFamilyProperties[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) == VK_QUEUE_GRAPHICS_BIT && (queueFamilyProperties[i].queueFlags & VK_QUEUE_COMPUTE_BIT) == VK_QUEUE_COMPUTE_BIT) {
                queues.first = i;
            }
            
            VkBool32 support;
            vkGetPhysicalDeviceSurfaceSupportKHR(currentDevice, i, surface, &support);
            
            if (support) {
                queues.second = i;
            }
        }
        
        return queues;
    }

    VkPhysicalDevice RenderContext::selectPhysicalDevice(const std::vector<VkPhysicalDevice>& devices) {
        unsigned maxScore = 0;
        int index = -1;
        
        //Select the best GPU if multiple are available
        for (int i = 0; i < devices.size(); i++) {
            VkPhysicalDeviceProperties properties;
            vkGetPhysicalDeviceProperties(devices[i], &properties);
            
            //Prefer descrete gpus as they tend to offer better performance and also GPUs that support more resources being passed into shaders.
            unsigned score = properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 250 : 0;
            score += properties.limits.maxComputeWorkGroupCount[0] + properties.limits.maxComputeWorkGroupCount[1] + properties.limits.maxComputeWorkGroupCount[2];
            
            if (score > maxScore && supportsNeccessaryFeatures(devices[i])) {
                maxScore = score;
                index = i;
            }
        }
        
        if (index < 0) {
            throw std::runtime_error("Failed to find a physical device");
        }
        
        return devices[index];
    }

    std::vector<const char*> RenderContext::getExtensions() {
        if (glfwVulkanSupported()) {
            uint32_t count;
            const char** extensions = glfwGetRequiredInstanceExtensions(&count);
            
            std::vector<const char*> extensionsVector(extensions, extensions + count);
            
            //https://stackoverflow.com/questions/58732459/vk-error-incompatible-driver-with-mac-os-and-vulkan-moltenvk
            extensionsVector.push_back(VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME);
            extensionsVector.push_back(VK_KHR_GET_PHYSICAL_DEVICE_PROPERTIES_2_EXTENSION_NAME);
            
            return extensionsVector;
        }
        else {
            throw std::runtime_error("Vulkan not supported");
        }
    }
}
