#pragma once

#include "../Scene/Scene.hpp"

#include <vulkan/vulkan.h>

namespace Raytracer {
    class RenderContext;
    class Renderer;

    class SceneNode;
    class Sphere;
    class Mesh;

    class SceneHierarchyPanel : public SceneVisitor {
    public:
        SceneHierarchyPanel() = default;
        
        virtual void visit(SceneNode* node) override;
        virtual void visit(Sphere* sphere) override;
        virtual void visit(Mesh* mesh) override;
        
        void render();
        
        void renderScreenshotPanel();
        void renderSaveScenePanel();
        void renderLoadScenePanel();
        void renderNewScenePanel();
        
        void setScreenshotPath(const std::string& filepath) { screenshotPath = filepath; }
        const std::string& getScreenshotPath() const { return screenshotPath; }
        
        bool hasConfimedScreenshot() const { return confirmedScreenshot; }
        void setConfirmedScreenshot(bool confirmScreenshot) { confirmedScreenshot = confirmScreenshot; }
        
    private:
        bool drawTreeNode(void* ptr, const char* name);
        void drawNodeButtons(SceneNode* node);
        
        void renderMaterialProperties(Material& material);
        
        void drawMeshAddMenu(SceneNode* node);
        
        std::string screenshotPath = "";
        std::string sceneFilepath = "";
        std::string objFilepath = "";
        
        std::string imageFilepath = "";
        std::string errorMessage = "";
        
        bool confirmedScreenshot = false;
        
        friend class MenuBar;
    };

    class MenuBar {
    public:
        MenuBar(SceneHierarchyPanel* panel) : panel(panel) { menuBarSize = calculateMenuBarSize(); }
        
        void render();
        
        size_t getMenuBarSize() const { return menuBarSize; }
        
    private:
        size_t calculateMenuBarSize();
        
        SceneHierarchyPanel* panel;
        size_t menuBarSize = 0;
    };
}
