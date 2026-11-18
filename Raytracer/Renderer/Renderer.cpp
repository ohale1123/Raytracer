#include "Renderer.hpp"

#include "../Application.hpp"

#include "Window.hpp"
#include "Shader.hpp"
#include "Buffer.hpp"
#include "Framebuffer.hpp"
#include "CommandBuffer.hpp"

#include "imgui.h"

#include <GLFW/glfw3.h>
#include <vulkan/vk_enum_string_helper.h>

#include <iostream>

namespace Raytracer {
    Renderer::Renderer(Window* window) : window(window), commandBuffer(std::make_unique<CommandBuffer>(this)) {
        createQueues();
        std::tie(width, height) = calculateSwapchainDimensions();
        createSwapchain();
        createFramebuffers();
        
        scaling.x = std::max((float)width / (float)window->getWidth(), 1.0f);
        scaling.y = std::max((float)height / (float)window->getHeight(), 1.0f);
        
        previousFrame = imageCount - 1;
    }

    Renderer::~Renderer() {
        for (int i = 0; i < renderPasses.size(); i++) {
            if (i == 0) vkDestroySemaphore(Application::get()->getRenderContext().getDevice(), waitSemaphores[i], nullptr);
            vkDestroySemaphore(Application::get()->getRenderContext().getDevice(), signalSemaphores[i], nullptr);
            vkDestroyFence(Application::get()->getRenderContext().getDevice(), fences[i], nullptr);
            
            signalSemaphores[i] = nullptr;
        }
        
        vkDestroySwapchainKHR(Application::get()->getRenderContext().getDevice(), swapchain, nullptr);
    }

    size_t Renderer::align(size_t size, size_t alignment) {
        return ((size + alignment - 1) / alignment) * alignment;
    }

    void Renderer::beginFrame() {
        vkWaitForFences(Application::get()->getRenderContext().getDevice(), 1, &fences.back(), VK_TRUE, std::numeric_limits<uint64_t>::max());
        vkResetFences(Application::get()->getRenderContext().getDevice(), 1, &fences.back());
        
        getNextImage();
    }

    void Renderer::endFrame() {
        presentImage();
    
        previousFrame = frame;
        frame = (frame + 1) % imageCount; //Allows functions outside the render pass to access the current frame
    }

    void Renderer::render() {
        beginFrame();
        
        for (int i = 0; i < renderPasses.size(); i++) {
            commandBuffer->reset();
            commandBuffer->begin();
            
            renderPasses[i]->onRender(commandBuffer.get());
            
            commandBuffer->end();
            commandBuffer->execute(fences[i], waitSemaphores[i], signalSemaphores[i]);
            
            if (i < renderPasses.size() - 1) {
                vkWaitForFences(Application::get()->getRenderContext().getDevice(), 1, &fences[i], VK_TRUE, std::numeric_limits<uint64_t>::max());
                vkResetFences(Application::get()->getRenderContext().getDevice(), 1, &fences[i]);
            }
        }
        
        endFrame();
    }

    void Renderer::addRenderPass(std::unique_ptr<RenderPass> pass) {
        if (renderPasses.size() > 0) {
            waitSemaphores.push_back(signalSemaphores.back());
            vkResetFences(Application::get()->getRenderContext().getDevice(), 1, &fences.back());
            fences.push_back(createFence());
        }
        else {
            waitSemaphores.push_back(createSemaphore());
            fences.push_back(createFence());
        }
        
        signalSemaphores.push_back(createSemaphore());
        
        renderPasses.push_back(std::move(pass));
    }

    void Renderer::finishTasks() {
        vkDeviceWaitIdle(Application::get()->getRenderContext().getDevice());
    }

    void Renderer::waitForPasses() {
        vkWaitForFences(Application::get()->getRenderContext().getDevice(), 1, &fences.back(), VK_TRUE, std::numeric_limits<uint64_t>::max());
    }

    void Renderer::createQueues() {
        vkGetDeviceQueue(Application::get()->getRenderContext().getDevice(), Application::get()->getRenderContext().getQueueFamilyIndices().first, 0, &renderQueue);
        vkGetDeviceQueue(Application::get()->getRenderContext().getDevice(), Application::get()->getRenderContext().getQueueFamilyIndices().second, 0, &presentQueue);
    }

    void Renderer::createSwapchain() {
        VkSwapchainCreateInfoKHR swapchainInfo{};
        
        swapchainInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
        swapchainInfo.surface = Application::get()->getRenderContext().getSurface();
        swapchainInfo.imageFormat = Application::get()->getRenderContext().getSurfaceFormat().format;
        swapchainInfo.imageColorSpace = Application::get()->getRenderContext().getSurfaceFormat().colorSpace;
        
        swapchainInfo.imageExtent = VkExtent2D { width, height };
        swapchainInfo.imageArrayLayers = 1;
        swapchainInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        
        auto [graphicsQueue, presentQueue] = Application::get()->getRenderContext().getQueueFamilyIndices();
        
        if (graphicsQueue == presentQueue) {
            swapchainInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
        }
        else {
            uint32_t values[] = { graphicsQueue, presentQueue };
            
            swapchainInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
            swapchainInfo.pQueueFamilyIndices = (uint32_t*)values;
            swapchainInfo.queueFamilyIndexCount = 2;
        }
        
        auto surfaceCapabilities = Application::get()->getRenderContext().getSurfaceCapabilities();
        imageCount = surfaceCapabilities.minImageCount + 1;
        
        swapchainInfo.minImageCount = imageCount;
        swapchainInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
        swapchainInfo.presentMode = VK_PRESENT_MODE_FIFO_KHR;
        swapchainInfo.preTransform = surfaceCapabilities.currentTransform;
        swapchainInfo.clipped = VK_TRUE;
        swapchainInfo.oldSwapchain = swapchain;
        
        CHECK_RESULT(vkCreateSwapchainKHR(Application::get()->getRenderContext().getDevice(), &swapchainInfo, nullptr, &swapchain), "Failed to create a swapchain");
    }

    void Renderer::createFramebuffers() {
        framebuffers.resize(imageCount);
        recreateFramebuffers();
    }

    VkSemaphore Renderer::createSemaphore() {
        VkSemaphore semaphore;
        
        VkSemaphoreCreateInfo semaphoreInfo{};
        
        semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
        semaphoreInfo.flags = VK_SEMAPHORE_TYPE_BINARY;
        
        CHECK_RESULT(vkCreateSemaphore(Application::get()->getRenderContext().getDevice(), &semaphoreInfo, nullptr, &semaphore), "Failed to create a semaphore for presenting a frame");
        
        return semaphore;
    }

    VkFence Renderer::createFence() {
        VkFence fence;
        
        VkFenceCreateInfo fenceInfo{};
        
        fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
        fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;
        
        CHECK_RESULT(vkCreateFence(Application::get()->getRenderContext().getDevice(), &fenceInfo, nullptr, &fence), "Couldn't create a fence");
        
        return fence;
    }

    void Renderer::recreateSwapchain(std::pair<uint32_t, uint32_t> dimensions) {
        vkDeviceWaitIdle(Application::get()->getRenderContext().getDevice());
        
        std::tie(width, height) = dimensions;
        
        VkSwapchainKHR oldSwapchain = swapchain;
        createSwapchain();
        
        recreateFramebuffers();
        
        vkDestroySwapchainKHR(Application::get()->getRenderContext().getDevice(), oldSwapchain, nullptr);
    }

    void Renderer::recreateFramebuffers() {
        auto images = getSwapchainImages();
        
        for (int i = 0; i < imageCount; i++) {
            framebuffers[i] = std::make_unique<Framebuffer>(images[i], Application::get()->getRenderContext().getSurfaceFormat().format, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, width, height, 4);
            framebuffers[i]->transitionLayout(VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, 0, 0);
        }
    }

    void Renderer::recreateSemaphore(VkSemaphore& semaphore) {
        vkDestroySemaphore(Application::get()->getRenderContext().getDevice(), semaphore, nullptr);
        semaphore = createSemaphore();
    }

    std::vector<VkImage> Renderer::getSwapchainImages() {
       vkGetSwapchainImagesKHR(Application::get()->getRenderContext().getDevice(), swapchain, &imageCount, nullptr);
        
       std::vector<VkImage> images(imageCount);
        
       vkGetSwapchainImagesKHR(Application::get()->getRenderContext().getDevice(), swapchain, &imageCount, images.data());
       return images;
   }

    void Renderer::presentImage() {
        //Waits for the next image to be aquired before presenting it
        VkPresentInfoKHR presentInfo{};
        
        presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
        presentInfo.waitSemaphoreCount = 1;
        //Wait until the graphics queue has submitted
        presentInfo.pWaitSemaphores = &signalSemaphores.back();
        presentInfo.swapchainCount = 1;
        presentInfo.pSwapchains = &swapchain;
        presentInfo.pImageIndices = &imageIndex;
        
        switch (vkQueuePresentKHR(presentQueue, &presentInfo)) {
            case VK_SUCCESS:
                return;
            case VK_SUBOPTIMAL_KHR:
            case VK_ERROR_OUT_OF_DATE_KHR: {
                auto dimensions = calculateSwapchainDimensions();
                recreateSwapchain(dimensions);
                break;
            }
            default:
                throw std::runtime_error("Couldn't submit the queue");
        }
    }

    void Renderer::getNextImage() {
        while (true) {
            //This should signal to the semaphore that the next image is being obtained
            switch (vkAcquireNextImageKHR(Application::get()->getRenderContext().getDevice(), swapchain, std::numeric_limits<uint64_t>::max(), waitSemaphores.front(), nullptr, &imageIndex)) {
                case VK_SUCCESS:
                    return;
                case VK_SUBOPTIMAL_KHR:
                case VK_ERROR_OUT_OF_DATE_KHR: {
                    auto dimensions = calculateSwapchainDimensions();
                    recreateSwapchain(dimensions);
                    recreateSemaphore(waitSemaphores.front());
                    break;
                }
                default:
                    std::cout << "Couldn't aquire the next image" << std::endl;
                    break;
            }
        }
    }

    std::pair<uint32_t, uint32_t> Renderer::calculateSwapchainDimensions() {
        return std::make_pair(
            std::max(window->getFramebufferWidth(), Application::get()->getRenderContext().getSurfaceCapabilities().minImageExtent.width),
            std::max(window->getFramebufferHeight(), Application::get()->getRenderContext().getSurfaceCapabilities().minImageExtent.height)
        );
    }
}
