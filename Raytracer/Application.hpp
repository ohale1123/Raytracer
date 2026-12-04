#pragma once

#include "Renderer/Window.hpp"
#include "Renderer/RenderContext.hpp"
#include "Renderer/Renderer.hpp"

#include "UserInterface/UserInterface.hpp"
#include "UserInterface/Viewport.hpp"

#include "Scene/Scene.hpp"
#include <vector>

namespace Raytracer {
    class Viewport;
    class SceneHierarchyPanel;
    class MenuBar;

    class Application {
    public:
        static Application* init(const RaytracingParameters& parameters, uint32_t width, uint32_t height);
        static void deinit();
        
        static Application* get() { return raytracer; }
        static std::string getProjectDir();
        
        
        Window& getWindow() { return window; }
        const Window& getWindow() const { return window; }
        
        RenderContext& getRenderContext() { return renderContext; }
        const RenderContext& getRenderContext() const { return renderContext; }
        
        Renderer& getRenderer() { return renderer; }
        const Renderer& getRenderer() const { return renderer; }
        
        Scene& getScene() { return scene; }
        const Scene& getScene() const { return scene; }
        
        bool loadScene(const std::string& filepath) { return sceneManager.load(filepath); }
        bool saveScene(const std::string& filepath) { return sceneManager.save(filepath); }
        
        void recoverSceneManager() { sceneManager.recover(); }
        
        void resetScene();
        
        //Allows the application to keep track of certain events and process them later
        void requestScreenshot() { requestedScreenshot = true; }
        void unrequestScreenshot() { requestedScreenshot = false; }
        
        bool hasRequestedScreenshot() const { return requestedScreenshot; }
        
        void requestSave() { requestedSave = true; }
        void unrequestSave() { requestedSave = false; }
        
        bool hasRequestedSave() const { return requestedSave; }
        
        void requestLoad() { requestedLoad = true; }
        void unrequestLoad() { requestedLoad = false; }
        
        bool hasRequestedLoad() const { return requestedLoad; }
        
        void requestNewScene() { requestedNewScene = true; }
        void unrequestNewScene() { requestedNewScene = false; }
        
        bool hasRequestedNewScene() const { return requestedNewScene; }
        
        void run();
        
        void renderUI(CommandBuffer* commandBuffer);
        
        RaytracingParameters parameters;
        float downscaling = 1.0f;
        
    private:
        Application(const RaytracingParameters& parameters, uint32_t width, uint32_t height);
        ~Application();
        
        class SceneRenderPass : public RenderPass {
        public:
            SceneRenderPass() = default;
            
            virtual void onRender(CommandBuffer* commandBuffer) override;
        };

        class UIRenderPass : public RenderPass {
        public:
            UIRenderPass() = default;
            
            virtual void onRender(CommandBuffer* commandBuffer) override;
            
        private:
            void saveScreenshot();
        };
        
        void initImguiVulkan();
        
        void beginUI();
        void endUI(CommandBuffer* commandBuffer);
        
        static Application* raytracer;
        
        Window window;
        RenderContext renderContext;
        Renderer renderer;
        
        SceneManager sceneManager;
        Scene scene;
        
        //Must be initialised at end of constructor
        std::unique_ptr<Viewport> viewport;
        std::unique_ptr<MenuBar> menuBar;
        std::unique_ptr<SceneHierarchyPanel> panel;
        
        VkFormat format;
        VkDescriptorPool descriptorPool;
        
        bool requestedScreenshot = false;
        bool requestedSave = false;
        bool requestedLoad = false;
        
        bool requestedNewScene = false;
    };
}
