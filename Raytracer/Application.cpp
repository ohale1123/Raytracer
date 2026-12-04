#include "Application.hpp"

#include "Renderer/Window.hpp"
#include "Renderer/RenderContext.hpp"
#include "Renderer/Renderer.hpp"
#include "Renderer/Buffer.hpp"
#include "Renderer/Framebuffer.hpp"

#include "Scene/Scene.hpp"
#include "Scene/GPUData.hpp"

#include "imgui.h"
#include "imgui_internal.h"

#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_vulkan.h"

#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION

#include "stb_image.h"
#include "stb_image_write.h"

namespace Raytracer {
    void Application::SceneRenderPass::onRender(CommandBuffer* commandBuffer) {
        commandBuffer->submit(Application::get()->scene.getActiveShader(), std::ceil(((float)Application::get()->parameters.viewportSize.x) / 8.0f), std::ceil(((float)Application::get()->parameters.viewportSize.y) / 8.0f), 1);
    }

    void Application::UIRenderPass::onRender(CommandBuffer* commandBuffer) {
        commandBuffer->blit(Application::get()->scene.getCurrentFrame(), Application::get()->scene.getPreviousFrame());
        Application::get()->getRenderer().getFramebuffer()->transitionLayout(VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, 0, 0);
        
        Application::get()->renderUI(commandBuffer);
        
        if (Application::get()->panel->hasConfimedScreenshot()) {
            saveScreenshot();
        }
        
        Application::get()->getRenderer().getFramebuffer()->transitionLayout(VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, 0, 0);
    }

    void Application::UIRenderPass::saveScreenshot() {
        if (Application::get()->panel->getScreenshotPath() == "") {
            return;
        }
        
        Application::get()->panel->setConfirmedScreenshot(false);
        Application::get()->unrequestScreenshot();
        
        Buffer buffer(VK_BUFFER_USAGE_TRANSFER_DST_BIT, Application::get()->parameters.viewportSize.x * Application::get()->parameters.viewportSize.y * Application::get()->scene.getCurrentFrame()->getColourDepth() * sizeof(stbi_uc), VMA_MEMORY_USAGE_GPU_TO_CPU);
        
        buffer.copy(Application::get()->scene.getCurrentFrame(), iVector2((int)Application::get()->parameters.viewportSize.x, (int)Application::get()->parameters.viewportSize.y));
        
        stbi_uc data[buffer.getSize() / sizeof(stbi_uc)];
        memcpy(&data, buffer.getData(), buffer.getSize());
        
        stbi_write_png(Application::get()->panel->getScreenshotPath().c_str(), (int)Application::get()->parameters.viewportSize.x, (int)Application::get()->parameters.viewportSize.y, 4, &data, (int)Application::get()->parameters.viewportSize.x * sizeof(stbi_uc) * 4);
    }

    Application* Application::raytracer = nullptr;

    Application::Application(const RaytracingParameters& parameters, uint32_t width, uint32_t height) : parameters(parameters), window((static_cast<void>(raytracer = this), Window("Raytracer", width, height))), renderContext(&window), renderer(&window) {
        
        ImGui::CreateContext();
        initImguiVulkan();
        
        viewport = std::make_unique<Viewport>(scene.getCurrentFrame());
        panel = std::make_unique<SceneHierarchyPanel>();
        menuBar = std::make_unique<MenuBar>(panel.get());
        
        renderer.addRenderPass(std::make_unique<SceneRenderPass>());
        renderer.addRenderPass(std::make_unique<UIRenderPass>());
        
        window.getEventDispatcher().addLayer(std::make_unique<UserInterfaceEventLayer>(viewport.get()));
        window.getEventDispatcher().addLayer(std::make_unique<SceneEventLayer>(window, viewport.get()));
        
        this->parameters.renderedFrames = 0;
        this->parameters.rngSeed = 0;
    }

    Application::~Application() {
        Material::clearTextureCache();
        
        ImGui_ImplVulkan_DestroyFontsTexture();
        
        ImGui_ImplGlfw_Shutdown();
        ImGui_ImplVulkan_Shutdown();
        
        vkDestroyDescriptorPool(renderContext.getDevice(), descriptorPool, nullptr);
        
        ImGui::DestroyContext();
    }

    Application* Application::init(const RaytracingParameters& parameters, uint32_t width, uint32_t height) {
        if (raytracer) {
            throw std::runtime_error("Trying to create multiple instances of the raytracer");
        }
        return new Application(parameters, width, height);
    }

    void Application::deinit() {
        if (!raytracer) {
            throw std::runtime_error("Trying to delete the raytracer multiple times");
        }
        
        delete raytracer;
        raytracer = nullptr;
    }

    std::string Application::getProjectDir() {
        if (const char* env = std::getenv("PROJECT_DIR"))
            return env;
    #ifdef PROJECT_DIR_DEFAULT
        return PROJECT_DIR_DEFAULT;
    #else
        return ".";
    #endif
    }

    void Application::resetScene() {
        scene.setRootNode(nullptr);
        scene.setRootNode(std::make_unique<SceneNode>());
        
        scene.getGPUData()->invalidateBVHCache();
        scene.setUpdated();
        
        parameters.bounces = 5;
        parameters.raysPerPixel = 1;
        
        downscaling = 1.0f;
    }

    void Application::run() {
        while (!window.shouldClose()) {
            window.pollEvents();
            scene.update();
            renderer.render();
        }
        
        renderer.finishTasks();
    }

    void Application::renderUI(CommandBuffer* commandBuffer) {
        beginUI();
        
        ImGuiWindowFlags flags = ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus | ImGuiWindowFlags_MenuBar;
        
        ImGuiViewport* mainViewport = ImGui::GetMainViewport();
        
        ImGui::SetNextWindowPos(ImVec2(mainViewport->Pos.x, mainViewport->Pos.y));
        ImGui::SetNextWindowSize(ImVec2(mainViewport->Size.x, mainViewport->Size.y));
        
        ImGui::Begin("Root", nullptr, flags);
        
        menuBar->render();
        
        ImGuiID ID = ImGui::GetID("Root");
        ImGui::DockSpace(ID);
        
        ImGui::End();
        
        viewport->render();
        panel->render();
        
        ImGui::ShowMetricsWindow();
        
        endUI(commandBuffer);
    }

    void Application::beginUI() {
        ImGui_ImplVulkan_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        
        ImGui::NewFrame();
    }

    void Application::endUI(CommandBuffer* commandBuffer) {
        ImGui::Render();
        
        commandBuffer->beginRendering();
        ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), commandBuffer->getInternalBuffer());
        commandBuffer->endRendering();
        
        ImGui::EndFrame();
        
        if ((ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_ViewportsEnable) == ImGuiConfigFlags_ViewportsEnable) {
            ImGui::UpdatePlatformWindows();
            ImGui::RenderPlatformWindowsDefault();
        }
    }

    void Application::initImguiVulkan() {
        auto& io = ImGui::GetIO();
        
        io.ConfigFlags = ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_ViewportsEnable | ImGuiConfigFlags_DockingEnable;
        
        ImGui_ImplGlfw_InitForVulkan(window.getGLFWWindow(), true);
        
        VkDescriptorPoolSize poolSizes[] = {
            { VK_DESCRIPTOR_TYPE_SAMPLER, 100 },
            { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 100 },
            { VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 100 },
            { VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 100 },
            { VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER, 100 },
            { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 100 },
            { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, 100 },
            { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC, 100 },
            { VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, 100 },
        };
        
        VkDescriptorPoolCreateInfo poolInfo{};
        
        poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
        poolInfo.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
        poolInfo.maxSets = 100;
        poolInfo.poolSizeCount = 9;
        poolInfo.pPoolSizes = (VkDescriptorPoolSize*)poolSizes;
        
        CHECK_RESULT(vkCreateDescriptorPool(renderContext.getDevice(), &poolInfo, nullptr, &descriptorPool), "Couldn't create a descriptor pool");
        
        ImGui_ImplVulkan_InitInfo initInfo{};
        
        initInfo.Instance = renderContext.getInstance();
        initInfo.Device = renderContext.getDevice();
        
        auto surfaceCapabilities = renderContext.getSurfaceCapabilities();
        
        initInfo.MinImageCount = surfaceCapabilities.minImageCount;
        initInfo.ImageCount = renderer.getImageCount();
        initInfo.PhysicalDevice = renderContext.getPhysicalDevice();
        initInfo.Device = renderContext.getDevice();
        initInfo.QueueFamily = renderContext.getQueueFamilyIndices().first;
        initInfo.Queue = renderer.getRenderQueue();
        initInfo.DescriptorPool = descriptorPool;
        initInfo.MSAASamples = VK_SAMPLE_COUNT_1_BIT;
        initInfo.UseDynamicRendering = true;
        
        format = renderContext.getSurfaceFormat().format;

        initInfo.PipelineRenderingCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
        initInfo.PipelineRenderingCreateInfo.colorAttachmentCount = 1;
        initInfo.PipelineRenderingCreateInfo.pColorAttachmentFormats = &format;
        
        ImGui_ImplVulkan_Init(&initInfo);
        ImGui_ImplVulkan_CreateFontsTexture();
    }
}
